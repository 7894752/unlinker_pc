/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#include "engine.h"
#include "binary_util.h"
#include "core/dump.h"
#include "core/hash.h"
#include "core/text.h"
#include "xmodel_collision.h"
#include "xmodel_parts.h"
#include "xmodel_surfs.h"

#include <algorithm>
#include <array>
#include <bit>
#include <cstdio>
#include <cstring>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <unordered_map>
#include <vector>

namespace
{
	constexpr int16_t MODEL_VERSION = 25;

	// The names of the files with the surfaces. The bones are in a file with the name of the first one
	using LodNames = std::array< std::string, MAX_LODS >;

	/*
	The names of the files with the bones and the surfaces of a model are not in the fastfile, but it still shows which models share a file: the
	linker loads it only once. The key is the address of the first list of vertices or weights of a LOD. Cleared at the end of a fastfile.
	*/
	std::map< const void *, std::string > s_surfsNames;
	std::set< std::string > s_partsNames;

	// The same for the models of other fastfiles that this one refers to, as far as their files are already there
	struct ForeignLods
	{
		std::unordered_map< uint64_t, std::string > names;	// by the hash of the file
		std::set< std::string > withBones;					// the first LODs
	};
	std::optional< ForeignLods > s_foreignLods;

	// Names like most of the original ones have them: the first digit is the LOD, the 1 behind it stands for an animated model.
	std::string MakeLodName( std::string_view modelName, int lod )
	{
		constexpr size_t MAX_LENGTH = 51;
#ifdef GAME_COD4
		std::string end = "_lod";
#else
		std::string end = "_LOD";
#endif
		end.append( std::to_string( lod ) ).append( "1" );
		if ( modelName.size() + end.size() > MAX_LENGTH )
		{
			char hash[16];
			std::snprintf( hash, sizeof( hash ), "_%08x", HashAssetName( modelName ) );
			end.insert( 0, hash );
			modelName = modelName.substr( 0, MAX_LENGTH - end.size() );
		}
		return std::string( modelName ) + end;
	}

	// the key for s_surfsNames
	const void *GetLodKey( const XModel &model, int lod )
	{
		const XModelLodInfo &info = model.lodInfo[lod];
		if ( info.numsurfs == 0 )
			return nullptr;
		const XSurface &surf = model.surfs[info.surfIndex];
		return surf.vertList ? static_cast< const void * >( surf.vertList ) : surf.vertInfo.vertsBlend;
	}

	// Reads the names out of a model file, see WriteModel
	bool ReadLodNames( std::string_view file, LodNames &names )
	{
		const size_t headerSize = sizeof( MODEL_VERSION ) + sizeof( XModel::flags ) + 6 * sizeof( float );
		if ( file.size() < headerSize || std::memcmp( file.data(), &MODEL_VERSION, sizeof( MODEL_VERSION ) ) != 0 )
			return false;
		file.remove_prefix( headerSize );

		const auto readText = [&]() {
			const std::string text( file.substr( 0, file.find( '\0' ) ) );
			file.remove_prefix( std::min( file.size(), text.size() + 1 ) );
			return text;
		};
		readText();		// the physics preset
#ifdef GAME_COD5
		readText();		// the physics constraints
#endif
		for ( std::string &name : names )
		{
			file.remove_prefix( std::min( file.size(), sizeof( float ) ) );
			name = readText();
		}
		return !file.empty();
	}

	const ForeignLods &GetForeignLods( const DumpContext &context )
	{
		if ( !s_foreignLods )
		{
			s_foreignLods.emplace();
			for ( std::string_view model : context.ForeignAssets( ASSET_TYPE_XMODEL ) )
			{
				LodNames names;
				if ( !ReadLodNames( context.ReadRawFile( "xmodel/" + std::string( model ) ), names ) )
					continue;
				s_foreignLods->withBones.insert( names[0] );
				for ( const std::string &name : names )
				{
					const std::string file = name.empty() ? "" : context.ReadRawFile( "xmodelsurfs/" + name );
					if ( !file.empty() )
						s_foreignLods->names.emplace( HashBytes( file.data(), file.size() ), name );
				}
			}
		}
		return *s_foreignLods;
	}

	// What the linker adds to memUsage when it loads the file with the bones
	int64_t GetSizeOfBones( const XModel &model )
	{
		constexpr int64_t SIZE_OF_HEADER = 28;		// XModelPartsLoad
		constexpr int64_t SIZE_OF_BONE = sizeof( uint16_t ) + sizeof( DObjAnimMat ) + sizeof( uint8_t );
		constexpr int64_t SIZE_OF_CHILD_BONE = sizeof( uint8_t ) + 4 * sizeof( int16_t ) + 4 * sizeof( float );
		return SIZE_OF_HEADER + model.numBones * SIZE_OF_BONE + ( model.numBones - model.numRootBones ) * SIZE_OF_CHILD_BONE;
	}

	// What the linker adds to memUsage when it loads the file with the surfaces of a LOD
	int64_t GetSizeOfLod( const XModel &model, int lod )
	{
		constexpr int64_t SIZE_OF_HEADER = 20;		// XModelSurfs
		const XModelLodInfo &info = model.lodInfo[lod];
		int64_t size = SIZE_OF_HEADER;
		for ( int i = info.surfIndex; i < info.surfIndex + info.numsurfs; ++i )
		{
			const XSurface &surf = model.surfs[i];
			size += sizeof( XSurface ) + surf.vertCount * sizeof( GfxPackedVertex );
			for ( int extraBones = 0; surf.deformed && extraBones < std::ssize( surf.vertInfo.vertCount ); ++extraBones )
				size += surf.vertInfo.vertCount[extraBones] * static_cast< int64_t >( ( 1 + 2 * extraBones ) * sizeof( uint16_t ) );
		}
		return size;
	}

	/*
	The linker adds the size of a file to memUsage when it loads the file for a model. When a file is missing there, another model before it has
	the same one. When that is none of this fastfile, it belongs to another one, and only its name is left here. The files have to get the same
	names again, which is possible when the other fastfile was unlinked before and has the same version of them.
	*/
	void FindForeignLods( const XModel &model, const DumpContext &context )
	{
		const auto isKnown = [&]( int lod ) { return s_surfsNames.contains( GetLodKey( model, lod ) ); };
		int64_t missingSize = sizeof( XModel ) + model.numBones * sizeof( XBoneInfo ) - static_cast< int64_t >( model.memUsage );
		if ( !isKnown( 0 ) )
			missingSize += GetSizeOfBones( model );
		for ( int lod = 0; lod < model.numLods; ++lod )
			missingSize += isKnown( lod ) ? 0 : GetSizeOfLod( model, lod );
		if ( missingSize <= 0 )
			return;

		const ForeignLods &foreignLods = GetForeignLods( context );
		LodNames names;
		unsigned int sharedLods = 0;
		for ( int lod = 0; lod < model.numLods; ++lod )
		{
			XModelSurfsFile file;
			if ( !GetLodKey( model, lod ) || isKnown( lod ) || !file.Make( model, lod ) )
				continue;
			const auto foreign = foreignLods.names.find( HashBytes( file.Content().data(), file.Content().size() ) );
			if ( foreign == foreignLods.names.end() )
				continue;
			names[lod] = foreign->second;
			sharedLods |= 1u << lod;
		}

		const bool hasForeignBones = foreignLods.withBones.contains( names[0] );
		const auto sizeOf = [&]( unsigned int lods )
		{
			int64_t size = ( lods & 1 ) && hasForeignBones ? GetSizeOfBones( model ) : 0;
			for ( int lod = 0; lod < model.numLods; ++lod )
				size += ( lods >> lod & 1 ) ? GetSizeOfLod( model, lod ) : 0;
			return size;
		};
		unsigned int lods = sharedLods;
		while ( lods && sizeOf( lods ) != missingSize )
			lods = ( lods - 1 ) & sharedLods;

		if ( ( lods & 1 ) && hasForeignBones )
		{
			XModelPartsFile parts;
			if ( !parts.Make( model, context ) || parts.Content() != context.ReadRawFile( "xmodelparts/" + names[0] ) )
				return;
			s_partsNames.insert( names[0] );
		}
		for ( int lod = 0; lod < model.numLods; ++lod )
		{
			if ( lods >> lod & 1 )
				s_surfsNames.emplace( GetLodKey( model, lod ), names[lod] );
		}
	}

	// Finds the name of the file with the surfaces of a LOD and writes the file if no other model has done it.
	bool DumpLod( const XModel &model, std::string_view modelName, int lod, std::string &surfsName, DumpContext &context )
	{
		const void *key = GetLodKey( model, lod );
		const auto present = s_surfsNames.find( key );
		if ( present != s_surfsNames.end() )
		{
			surfsName = present->second;
			return true;
		}
		surfsName = MakeLodName( modelName, lod );
		if ( key )
			s_surfsNames.emplace( key, surfsName );
		XModelSurfsFile file;
		return file.Make( model, lod ) && file.Write( surfsName, context );
	}

	// The coordinates of all vertices of the LOD that the collision was made from, from the smallest to the largest
	std::vector< float > GetSortedCoordinates( const XModel &model, int axis )
	{
		std::vector< float > coordinates;
		const XModelLodInfo &info = model.lodInfo[std::clamp< int >( model.collLod, 0, model.numLods - 1 )];
		for ( int i = info.surfIndex; i < info.surfIndex + info.numsurfs; ++i )
		{
			const XSurface &surf = model.surfs[i];
			for ( int vert = 0; vert < surf.vertCount; ++vert )
			{
				const float coordinate = surf.verts0[vert].xyz[axis];
				if ( coordinate == coordinate )
					coordinates.push_back( coordinate );
			}
		}
		std::sort( coordinates.begin(), coordinates.end() );
		return coordinates;
	}

	/*
	The linker makes the box around a part of the collision a little larger. The original box always ends at a vertex of the model, so the
	coordinate of a vertex is better than another float with the same result.
	*/
	bool FindBound( const std::vector< float > &coordinates, float enlarged, float margin, float &bound )
	{
		const auto isBelow = [&]( float coordinate, float limit ) { return static_cast< float >( coordinate + margin ) < limit; };
		const auto vertex = std::lower_bound( coordinates.begin(), coordinates.end(), enlarged, isBelow );
		if ( vertex != coordinates.end() && static_cast< float >( *vertex + margin ) == enlarged )
		{
			bound = *vertex;
			return true;
		}

		constexpr int MAX_STEPS = 4;
		const uint32_t middle = std::bit_cast< uint32_t >( enlarged - margin );
		for ( int step = 0; step <= MAX_STEPS * 2; ++step )
		{
			bound = std::bit_cast< float >( middle + ( step % 2 ? step / 2 + 1 : -( step / 2 ) ) );
			if ( HasSameBits( bound + margin, enlarged ) )
				return true;
		}
		bound = enlarged - margin;
		return false;
	}

	/*
	The collision for bullets. The linker takes the bits of CONTENTS_TRANSLUCENT and CONTENTS_NONCOLLIDING away, so nobody can see that they were
	set. Only CONTENTS_NONCOLLIDING was in all the original files that have nothing left.
	*/
	void WriteCollision( BinaryWriter &out, const XModel &model, DumpContext &context )
	{
		constexpr float MARGIN = 0.001f;
		static_assert( sizeof( XModelCollTri_s ) == 12 * sizeof( float ) );

		std::vector< float > coordinates[3];
		for ( int axis = 0; model.numCollSurfs > 0 && axis < 3; ++axis )
			coordinates[axis] = GetSortedCoordinates( model, axis );
		bool isExact = true;

		out.WriteI32( model.numCollSurfs );
		for ( int i = 0; i < model.numCollSurfs; ++i )
		{
			const XModelCollSurf_s &surf = model.collSurfs[i];
			out.WriteI32( surf.numCollTris );
			out.WriteBytes( surf.collTris, surf.numCollTris * sizeof( XModelCollTri_s ) );

			float mins[3], maxs[3];
			for ( int axis = 0; axis < 3; ++axis )
			{
				isExact &= FindBound( coordinates[axis], surf.mins[axis], -MARGIN, mins[axis] );
				isExact &= FindBound( coordinates[axis], surf.maxs[axis], MARGIN, maxs[axis] );
			}
			out.WriteBytes( mins, sizeof( mins ) );
			out.WriteBytes( maxs, sizeof( maxs ) );
			out.WriteI32( surf.boneIdx );
			out.WriteI32( surf.contents ? surf.contents : CONTENTS_NONCOLLIDING );
			out.WriteI32( surf.surfFlags );
		}
		if ( !isExact )
			context.Loss( "collSurfs", "the box around a part of the collision was not made by linker_pc and changes in the last digit" );
	}

	// The names of the materials without the folder that the linker puts in front
	void WriteMaterials( BinaryWriter &out, const XModel &model, DumpContext &context )
	{
		constexpr std::string_view FOLDER = "mc/";
		bool isExact = true;
		for ( int lod = 0; lod < model.numLods; ++lod )
		{
			const XModelLodInfo &info = model.lodInfo[lod];
			out.WriteU16( info.numsurfs );
			for ( int i = info.surfIndex; i < info.surfIndex + info.numsurfs; ++i )
			{
				const Material *material = model.materialHandles[i];
				std::string_view name = material ? WithoutStubMark( material->info.name ) : std::string_view();
				if ( name.starts_with( FOLDER ) )
					name.remove_prefix( FOLDER.size() );
				else
					isExact = false;
				out.WriteCString( name );
			}
		}
		if ( !isExact )
			context.Loss( "materialHandles", "a material is not one for models; linker_pc looks for one of the same name with \"mc/\" in front" );
	}

	// The inverse of XModelLoadFile without the files that it reads in between.
	bool WriteModel( const XModel &model, const std::string &modelName, const LodNames &lodNames, DumpContext &context )
	{
		BinaryWriter out;
		out.WriteI16( MODEL_VERSION );
		out.WriteU8( model.flags );

		// a box with the radius as half of its size; the linker looks at one of the numbers only
		for ( float sign : { -1.0f, -1.0f, -1.0f, 1.0f, 1.0f, 1.0f } )
			out.WriteFloat( model.radius * sign );

		const bool hasPhysPreset = model.physPreset && !context.HadNoPhysicsPreset( model );
		out.WriteCString( hasPhysPreset ? WithoutStubMark( model.physPreset->name ) : std::string_view() );
#ifdef GAME_COD5
		out.WriteCString( model.physConstraints ? WithoutStubMark( model.physConstraints->name ) : std::string_view() );
#endif

		for ( int lod = 0; lod < MAX_LODS; ++lod )
		{
			// the linker's number for a LOD without end; the files have 0
			constexpr float NO_END = 1000000.0f;
			const float distance = model.lodInfo[lod].dist;
			out.WriteFloat( distance == NO_END ? 0.0f : distance );
			out.WriteCString( lodNames[lod] );
		}
		out.WriteI32( model.collLod );
		WriteCollision( out, model, context );
		WriteMaterials( out, model, context );
		for ( int bone = 0; bone < model.numBones; ++bone )
			out.WriteBytes( model.boneInfo[bone].bounds, sizeof( model.boneInfo[bone].bounds ) );
		return context.WriteData( "xmodel/" + modelName, out.Data(), out.Size() );
	}

	bool HasValidLods( const XModel &model )
	{
		if ( model.numLods < 1 || model.numLods > MAX_LODS )
			return false;
		return std::all_of( model.lodInfo, model.lodInfo + model.numLods, [&]( const XModelLodInfo &info ) {
			return info.surfIndex + info.numsurfs <= model.numsurfs;
		} );
	}
}

DUMP_ASSET( ASSET_TYPE_XMODEL, XModel )
{
	if ( !HasValidLods( *asset ) )
		return false;

	const std::string modelName( WithoutStubMark( asset->name ) );
	FindForeignLods( *asset, context );
	LodNames lodNames;
	for ( int lod = 0; lod < asset->numLods; ++lod )
	{
		if ( !DumpLod( *asset, modelName, lod, lodNames[lod], context ) )
			return false;
	}

	// the bones are in the file of the first LOD
	XModelPartsFile parts;
	if ( s_partsNames.insert( lodNames[0] ).second && !( parts.Make( *asset, context ) && parts.Write( lodNames[0], context ) ) )
		return false;
	if ( asset->physGeoms && asset->physGeoms->count && !DumpXModelCollision( *asset->physGeoms, "phys_collmaps", modelName, context ) )
		return false;
#ifdef GAME_COD5
	if ( asset->collmap && asset->collmap->count && !DumpXModelCollision( *asset->collmap, "collmaps", modelName, context ) )
		return false;
#endif
	return WriteModel( *asset, modelName, lodNames, context );
}

DUMP_FLUSH( ASSET_TYPE_XMODEL, XModel )
{
	(void)context;
	s_surfsNames.clear();
	s_partsNames.clear();
	s_foreignLods.reset();
	return true;
}
