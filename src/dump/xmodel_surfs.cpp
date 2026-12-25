/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#include "xmodel_surfs.h"

#include "engine.h"
#include "core/dump.h"
#include "vertex_packing.h"
#include "xsurface_order.h"

#include <algorithm>
#include <cmath>
#include <numeric>
#include <string>
#include <vector>

namespace
{
	constexpr int16_t SURFS_VERSION = 25;

	// the games have a matrix of this size for every bone; the vertices have the offset of theirs
	constexpr int BONE_MATRIX_SIZE = 64;

	constexpr int MAX_EXTRA_BONES = 3;

	// the linker has no room for more
	constexpr size_t MAX_RIGID_LISTS = 127;

	// The bones that move a vertex. The first one has the weight that the others leave.
	struct VertBones
	{
		uint16_t bone = 0;
		int extraCount = 0;
		uint16_t extraBones[MAX_EXTRA_BONES] = {};
		uint16_t extraWeights[MAX_EXTRA_BONES] = {};
	};

	// Successive vertices that only hang on this bone
	struct RigidVerts
	{
		uint16_t vertCount;
		uint16_t bone;
	};

	// The vertices are sorted by their number of bones.
	bool ReadVertBones( const XSurface &surf, std::vector< VertBones > &verts )
	{
		const short *vertCounts = surf.vertInfo.vertCount;
		const uint16_t *blend = surf.vertInfo.vertsBlend;
		const bool hasNegative = std::any_of( vertCounts, vertCounts + MAX_EXTRA_BONES + 1, []( short count ) { return count < 0; } );
		if ( hasNegative || std::accumulate( vertCounts, vertCounts + MAX_EXTRA_BONES + 1, 0 ) != surf.vertCount )
			return false;

		for ( int extraCount = 0; extraCount <= MAX_EXTRA_BONES; ++extraCount )
		{
			for ( int i = 0; i < vertCounts[extraCount]; ++i )
			{
				VertBones vert;
				vert.bone = *blend++ / BONE_MATRIX_SIZE;
				vert.extraCount = extraCount;
				for ( int extra = 0; extra < extraCount; ++extra )
				{
					vert.extraBones[extra] = *blend++ / BONE_MATRIX_SIZE;
					vert.extraWeights[extra] = *blend++;
				}
				verts.push_back( vert );
			}
		}
		return true;
	}

	// The same for a surface that does not bend. All of its vertices are in lists.
	bool ReadRigidLists( const XSurface &surf, std::vector< RigidVerts > &lists, std::vector< VertBones > &verts )
	{
		if ( surf.vertListCount > MAX_RIGID_LISTS )
			return false;
		for ( unsigned int i = 0; i < surf.vertListCount; ++i )
		{
			RigidVerts list{ surf.vertList[i].vertCount, static_cast< uint16_t >( surf.vertList[i].boneOffset / BONE_MATRIX_SIZE ) };
			if ( !list.vertCount || verts.size() + list.vertCount > surf.vertCount )
				return false;
			VertBones vert;
			vert.bone = list.bone;
			verts.insert( verts.end(), list.vertCount, vert );
			lists.push_back( list );
		}
		return verts.size() == surf.vertCount;
	}

	/*
	The file of a surface that bends also has a list of the vertices that hang on one bone together with a whole triangle; they come first. The
	linker throws it away.
	*/
	std::vector< RigidVerts > FindRigidLists( const XSurface &surf, int triCount, const std::vector< VertBones > &verts )
	{
		std::vector< bool > isRigid( verts.size(), false );
		for ( int tri = 0; tri < triCount; ++tri )
		{
			const uint16_t *indices = &surf.triIndices[tri * 3];
			const uint16_t bone = verts[indices[0]].bone;
			if ( std::all_of( indices, indices + 3, [&]( uint16_t vert ) { return verts[vert].extraCount == 0 && verts[vert].bone == bone; } ) )
				isRigid[indices[0]] = isRigid[indices[1]] = isRigid[indices[2]] = true;
		}

		std::vector< RigidVerts > lists;
		for ( size_t vert = 0; vert < verts.size() && isRigid[vert]; ++vert )
		{
			if ( vert > 0 && verts[vert].bone == verts[vert - 1].bone )
				++lists.back().vertCount;
			else if ( lists.size() < MAX_RIGID_LISTS )
				lists.push_back( { 1, verts[vert].bone } );
			else
				break;
		}

		// with all vertices in the lists the linker would take the surface for a rigid one
		const auto addCount = []( size_t sum, const RigidVerts &list ) { return sum + list.vertCount; };
		if ( std::accumulate( lists.begin(), lists.end(), size_t( 0 ), addCount ) == verts.size() )
			lists.pop_back();
		return lists;
	}

	// The linker makes the number of triangles even with one that repeats the last index of the file three times.
	int GetFileTriCount( const XSurface &surf )
	{
		if ( surf.triCount < 2 || surf.triCount % 2 != 0 )
			return surf.triCount;
		if ( !surf.deformed )
		{
			// the lists were made before
			const XRigidVertList &lastList = surf.vertList[surf.vertListCount - 1];
			if ( lastList.triOffset + lastList.triCount != surf.triCount - 1 )
				return surf.triCount;
		}
		const uint16_t *lastTri = &surf.triIndices[( surf.triCount - 1 ) * 3];
		const bool isAdded = std::all_of( lastTri, lastTri + 3, [&]( uint16_t index ) { return index == lastTri[-1]; } );
		return isAdded ? surf.triCount - 1 : surf.triCount;
	}

	/*
	The linker moves the texture coordinates of a surface by a whole number if they are too far away from 0. It wants to look at the average of
	all vertices, but takes the first one again and again.
	*/
	bool StaysInPlace( float firstCoord, int vertCount )
	{
		if ( firstCoord >= 0.0f && firstCoord <= 1.0f )
			return true;
		float sum = 0.0f;
		for ( int i = 0; i < vertCount; ++i )
			sum += firstCoord;
		const float average = sum * ( 1.0f / static_cast< float >( vertCount ) );
		return std::floor( static_cast< float >( average + 0.5 ) ) == 0.0f;
	}

	void WriteLists( BinaryWriter &out, const std::vector< RigidVerts > &lists )
	{
		for ( const RigidVerts &list : lists )
		{
			out.WriteU16( list.vertCount );
			out.WriteU16( list.bone );
		}
		out.WriteU16( 0 );
	}

	void WriteBones( BinaryWriter &out, const VertBones &bones, const float position[3] )
	{
		out.WriteU8( static_cast< uint8_t >( bones.extraCount ) );
		out.WriteU16( bones.bone );
		for ( int i = 0; i < 3; ++i )
			out.WriteFloat( position[i] );
		for ( int extra = 0; extra < bones.extraCount; ++extra )
		{
			out.WriteU16( bones.extraBones[extra] );
			out.WriteU16( bones.extraWeights[extra] );
		}
	}
}

// The inverse of XSurfaceTransfer.
void XModelSurfsFile::WriteVertex( const GfxPackedVertex &vert )
{
	float normal[3], tangent[3], binormal[3];
	m_isExact &= UnpackOrthogonalNormalTangent( vert.normal.packed, vert.tangent.packed, vert.binormalSign, normal, tangent, binormal );
	float texCoords[2];
	UnpackTexCoords( vert.texCoord.packed, texCoords );

	for ( float coordinate : normal )
		m_out.WriteFloat( coordinate );
	m_out.WriteU32( vert.color.packed );
	for ( float coordinate : texCoords )
		m_out.WriteFloat( coordinate );
	for ( float coordinate : binormal )
		m_out.WriteFloat( coordinate );
	for ( float coordinate : tangent )
		m_out.WriteFloat( coordinate );
}

// The inverse of XModelReadSurface.
bool XModelSurfsFile::WriteSurface( const XSurface &surf )
{
	if ( !surf.vertCount || !surf.triCount )
		return false;
	const int indexCount = surf.triCount * 3;
	if ( *std::max_element( surf.triIndices, surf.triIndices + indexCount ) >= surf.vertCount )
		return false;

	std::vector< VertBones > bones;
	std::vector< RigidVerts > lists;
	if ( surf.deformed ? !ReadVertBones( surf, bones ) : !ReadRigidLists( surf, lists, bones ) )
		return false;
	const int triCount = GetFileTriCount( surf );
	if ( surf.deformed )
		lists = FindRigidLists( surf, triCount, bones );
	const bool hasOneBone = !surf.deformed && lists.size() == 1;

	std::vector< uint16_t > fileNumber( surf.vertCount );
	std::iota( fileNumber.begin(), fileNumber.end(), static_cast< uint16_t >( 0 ) );
#ifdef GAME_COD5
	if ( hasOneBone )
		m_keepsOrder &= FindXSurfaceVertexNumbers( surf.triIndices, triCount, surf.vertCount, fileNumber );
#endif
	std::vector< uint16_t > vertOfNumber( surf.vertCount );
	for ( int vert = 0; vert < surf.vertCount; ++vert )
		vertOfNumber[fileNumber[vert]] = static_cast< uint16_t >( vert );

	// the linker ignores the two bytes after the first one; the exporter wrote what was in its memory
	m_out.WriteU8( surf.tileMode );
	m_out.WriteU16( 0 );
	m_out.WriteU16( surf.vertCount );
	m_out.WriteU16( static_cast< uint16_t >( triCount ) );
	WriteLists( m_out, lists );
	if ( !hasOneBone )
	{
		const auto addExtra = []( int sum, const VertBones &vert ) { return sum + vert.extraCount; };
		m_out.WriteU16( static_cast< uint16_t >( std::accumulate( bones.begin(), bones.end(), 0, addExtra ) ) );
	}

	float firstCoords[2];
	UnpackTexCoords( surf.verts0[0].texCoord.packed, firstCoords );
	m_isExact &= StaysInPlace( firstCoords[0], surf.vertCount ) && StaysInPlace( firstCoords[1], surf.vertCount );
	for ( uint16_t vert : vertOfNumber )
	{
		const GfxPackedVertex &packed = surf.verts0[vert];
		WriteVertex( packed );
		if ( !hasOneBone )
			WriteBones( m_out, bones[vert], packed.xyz );
		else
		{
			for ( float coordinate : packed.xyz )
				m_out.WriteFloat( coordinate );
		}
	}
	for ( int i = 0; i < triCount * 3; ++i )
		m_out.WriteU16( fileNumber[surf.triIndices[i]] );
	return true;
}

bool XModelSurfsFile::Make( const XModel &model, int lod )
{
	const XModelLodInfo &info = model.lodInfo[lod];
	m_out.WriteI16( SURFS_VERSION );
	m_out.WriteI16( static_cast< int16_t >( info.numsurfs ) );
	const XSurface *surfs = model.surfs + info.surfIndex;
	return std::all_of( surfs, surfs + info.numsurfs, [this]( const XSurface &surf ) { return WriteSurface( surf ); } );
}

bool XModelSurfsFile::Write( std::string_view surfsName, DumpContext &context ) const
{
	if ( !m_isExact )
		context.Loss( "verts0", "a surface was not made by linker_pc and changes a little when the model is built again" );
	if ( !m_keepsOrder )
		context.Loss( "triIndices", "the triangles of a surface have another order when the model is built again; it looks the same" );
	return context.WriteData( "xmodelsurfs/" + std::string( surfsName ), m_out.Data(), m_out.Size() );
}
