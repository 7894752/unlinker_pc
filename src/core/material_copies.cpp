/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#include "material_copies.h"
#include "asset_index.h"
#include "text.h"

#include <algorithm>
#include <cstring>
#include <map>
#include <set>
#include <vector>

namespace
{
	std::string FileNameOfCopy( std::string_view file, int number )
	{
		constexpr size_t MAX_LENGTH = 60;		// linker_pc cuts names after 63 characters, up to three of them are the folder
		const std::string suffix = "_copy" + std::to_string( number );
		return std::string( file.substr( 0, MAX_LENGTH - suffix.size() ) ) + suffix;
	}

	bool IsSameTexture( const MaterialTextureDef &a, const MaterialTextureDef &b )
	{
		// every material with water has a water image of its own
		return a.nameHash == b.nameHash && a.semantic == b.semantic && ( a.semantic == TS_WATER_MAP || a.u.image == b.u.image );
	}

	bool IsSameConstant( const MaterialConstantDef &a, const MaterialConstantDef &b )
	{
		return a.nameHash == b.nameHash && std::memcmp( a.literal, b.literal, sizeof( a.literal ) ) == 0;
	}

	// compares what linker_pc takes from the file in the same way for all kinds of geometry
	bool HasSameContent( const Material &a, const Material &b )
	{
		return a.info.sortKey == b.info.sortKey && a.info.surfaceTypeBits == b.info.surfaceTypeBits
			&& a.info.textureAtlasRowCount == b.info.textureAtlasRowCount && a.info.textureAtlasColumnCount == b.info.textureAtlasColumnCount
			&& std::equal( a.textureTable, a.textureTable + a.textureCount, b.textureTable, b.textureTable + b.textureCount, IsSameTexture )
			&& std::equal( a.constantTable, a.constantTable + a.constantCount, b.constantTable, b.constantTable + b.constantCount, IsSameConstant );
	}

	struct MaterialFile
	{
		std::set< std::string > folders;			// of all materials made from it, also when they belong to another fastfile
		std::vector< Material * > materials;		// only those of this fastfile

		bool CanContain( const std::string &folder, const Material &material ) const
		{
			return !folders.count( folder ) && ( materials.empty() || HasSameContent( *materials.front(), material ) );
		}
	};

	// all files with the same name inside, by this name
	using MaterialFiles = std::map< std::string, std::vector< MaterialFile > >;

	MaterialFiles FindMaterialFiles( const LoadedZone &zone )
	{
		MaterialFiles files;
		std::vector< Material * > materials;
		for ( const ZoneAsset &asset : zone.allAssets )
		{
			// a layered material ("*12n_3n") has no file, linker_pc makes it from others
			if ( asset.type != ASSET_TYPE_MATERIAL || !asset.header.material->info.name || asset.header.material->info.name[0] == '*' )
				continue;
			if ( !IsStub( asset ) )
			{
				materials.push_back( asset.header.material );
				continue;
			}
			// the file of another fastfile keeps its name, so it has to be the first one
			const MaterialName name = SplitMaterialName( WithoutStubMark( asset.header.material->info.name ) );
			std::vector< MaterialFile > &sameName = files[AssetKey( name.file )];
			sameName.resize( 1 );
			sameName.front().folders.insert( AssetKey( name.folder ) );
		}
		for ( Material *material : materials )
		{
			const MaterialName name = SplitMaterialName( material->info.name );
			const std::string folder = AssetKey( name.folder );
			std::vector< MaterialFile > &sameName = files[AssetKey( name.file )];
			auto file = std::find_if( sameName.begin(), sameName.end(), [&]( const MaterialFile &entry ) { return entry.CanContain( folder, *material ); } );
			if ( file == sameName.end() )
				file = sameName.emplace( file );
			file->folders.insert( folder );
			file->materials.push_back( material );
		}
		return files;
	}
}

MaterialCopies::MaterialCopies( const LoadedZone &zone )
{
	const MaterialFiles files = FindMaterialFiles( zone );
	std::set< std::string > usedNames;
	for ( const auto &[name, sameName] : files )
		usedNames.insert( name );
	for ( const auto &[name, sameName] : files )
	{
		int number = 1;
		for ( size_t i = 1; i < sameName.size(); ++i )
		{
			std::string newName;
			do
			{
				newName = FileNameOfCopy( name, ++number );
			}
			while ( !usedNames.insert( newName ).second );
			for ( Material *material : sameName[i].materials )
			{
				Copy &copy = m_copies[material];
				copy.nameInFile = material->info.name;
				copy.name = std::string( SplitMaterialName( copy.nameInFile ).folder ) + newName;
				material->info.name = copy.name.c_str();
			}
		}
	}
}

std::string_view MaterialCopies::NameInFile( const Material &material ) const
{
	const auto copy = m_copies.find( &material );
	return copy == m_copies.end() ? std::string_view( material.info.name ) : copy->second.nameInFile;
}
