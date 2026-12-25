/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#include "load_common.h"

void Load_XPartBits( bool atStreamStart )
{
	Load_Stream( atStreamStart, varXPartBits, sizeof( XPartBits ) );
	varint = *varXPartBits;
	Load_intArray( false, 4 );
}

void Load_XPartBitsArray( bool atStreamStart, int count )
{
	XPartBits *var;
	int i;
	Load_StreamArray( atStreamStart, varXPartBits, count, sizeof( XPartBits ) );
	var = varXPartBits;
	for ( i = 0; i < count; ++i )
	{
		varXPartBits = var;
		Load_XPartBits( false );
		++var;
	}
}

void Load_XSurfaceCollisionLeaf( bool atStreamStart )
{
	Load_Stream( atStreamStart, varXSurfaceCollisionLeaf, sizeof( XSurfaceCollisionLeaf ) );
	varuint16_t = &varXSurfaceCollisionLeaf->triangleBeginIndex;
	Load_uint16_t( false );
}

void Load_XBlendInfo( bool atStreamStart )
{
	Load_Stream( atStreamStart, varXBlendInfo, sizeof( XBlendInfo ) );
	varUnsignedShort = varXBlendInfo;
	Load_UnsignedShort( false );
}

void Load_r_index_t( bool atStreamStart )
{
	Load_Stream( atStreamStart, varr_index_t, sizeof( r_index16_t ) );
	varUnsignedShort = varr_index_t;
	Load_UnsignedShort( false );
}

void Load_r_index16_t( bool atStreamStart )
{
	Load_Stream( atStreamStart, varr_index16_t, sizeof( r_index16_t ) );
	varUnsignedShort = varr_index16_t;
	Load_UnsignedShort( false );
}

void Load_XBoneInfo( bool atStreamStart )
{
	Load_Stream( atStreamStart, varXBoneInfo, sizeof( XBoneInfo ) );
	varvec3_t = varXBoneInfo->bounds;
	Load_vec3_tArray( false, 2 );
	varvec3_t = &varXBoneInfo->offset;
	Load_vec3_t( false );
	varfloat = &varXBoneInfo->radiusSquared;
	Load_float( false );
}

void Load_XBoneInfoArray( bool atStreamStart, int count )
{
	XBoneInfo *var;
	int i;
	Load_StreamArray( atStreamStart, varXBoneInfo, count, sizeof( XBoneInfo ) );
	var = varXBoneInfo;
	for ( i = 0; i < count; ++i )
	{
		varXBoneInfo = var;
		Load_XBoneInfo( false );
		++var;
	}
}

void Load_DObjAnimMat( bool atStreamStart )
{
	Load_Stream( atStreamStart, varDObjAnimMat, sizeof( DObjAnimMat ) );
	varfloat = varDObjAnimMat->quat;
	Load_floatArray( false, 4 );
	varfloat = varDObjAnimMat->trans;
	Load_floatArray( false, 3 );
	varfloat = &varDObjAnimMat->transWeight;
	Load_float( false );
}

void Load_DObjAnimMatArray( bool atStreamStart, int count )
{
	DObjAnimMat *var;
	int i;
	Load_StreamArray( atStreamStart, varDObjAnimMat, count, sizeof( DObjAnimMat ) );
	var = varDObjAnimMat;
	for ( i = 0; i < count; ++i )
	{
		varDObjAnimMat = var;
		Load_DObjAnimMat( false );
		++var;
	}
}

void Load_XSurfaceCollisionAabb( bool atStreamStart )
{
	Load_Stream( atStreamStart, varXSurfaceCollisionAabb, sizeof( XSurfaceCollisionAabb ) );
	varuint16_t = varXSurfaceCollisionAabb->mins;
	Load_uint16_tArray( false, 3 );
	varuint16_t = varXSurfaceCollisionAabb->maxs;
	Load_uint16_tArray( false, 3 );
}

void Load_XSurfaceCollisionLeafArray( bool atStreamStart, int count )
{
	XSurfaceCollisionLeaf *var;
	int i;
	Load_StreamArray( atStreamStart, varXSurfaceCollisionLeaf, count, sizeof( XSurfaceCollisionLeaf ) );
	var = varXSurfaceCollisionLeaf;
	for ( i = 0; i < count; ++i )
	{
		varXSurfaceCollisionLeaf = var;
		Load_XSurfaceCollisionLeaf( false );
		++var;
	}
}

void Load_XSurfaceCollisionNode( bool atStreamStart )
{
	Load_Stream( atStreamStart, varXSurfaceCollisionNode, sizeof( XSurfaceCollisionNode ) );
	varXSurfaceCollisionAabb = &varXSurfaceCollisionNode->aabb;
	Load_XSurfaceCollisionAabb( false );
	varuint16_t = &varXSurfaceCollisionNode->childBeginIndex;
	Load_uint16_t( false );
	varuint16_t = &varXSurfaceCollisionNode->childCount;
	Load_uint16_t( false );
}

void Load_XSurfaceCollisionNodeArray( bool atStreamStart, int count )
{
	XSurfaceCollisionNode *var;
	int i;
	Load_StreamArray( atStreamStart, varXSurfaceCollisionNode, count, sizeof( XSurfaceCollisionNode ) );
	var = varXSurfaceCollisionNode;
	for ( i = 0; i < count; ++i )
	{
		varXSurfaceCollisionNode = var;
		Load_XSurfaceCollisionNode( false );
		++var;
	}
}

XSurfaceCollisionLeaf * AllocLoad_XSurfaceCollisionLeaf()
{
	return reinterpret_cast< XSurfaceCollisionLeaf * >( DB_AllocStreamPos( 1 ) );
}

XSurfaceCollisionNode * AllocLoad_XSurfaceCollisionNode()
{
	return reinterpret_cast< XSurfaceCollisionNode * >( DB_AllocStreamPos( 15 ) );
}

void Load_XSurfaceCollisionTree( bool atStreamStart )
{
	DB_RecursionGuard recursionGuard;
	Load_Stream( atStreamStart, varXSurfaceCollisionTree, sizeof( XSurfaceCollisionTree ) );
	varvec3_t = &varXSurfaceCollisionTree->trans;
	Load_vec3_t( false );
	varvec3_t = &varXSurfaceCollisionTree->scale;
	Load_vec3_t( false );
	varuint32_t = &varXSurfaceCollisionTree->nodeCount;
	Load_uint32_t( false );
	if ( varXSurfaceCollisionTree->nodes )
	{
		if ( DB_IsFollowingPtr( varXSurfaceCollisionTree->nodes ) )
		{
			varXSurfaceCollisionTree->nodes = AllocLoad_XSurfaceCollisionNode();
			DB_RegisterPointerTarget( varXSurfaceCollisionTree->nodes, "XSurfaceCollisionNode" );
			varXSurfaceCollisionNode = varXSurfaceCollisionTree->nodes;
			Load_XSurfaceCollisionNodeArray( true, varXSurfaceCollisionTree->nodeCount );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varXSurfaceCollisionTree->nodes, "XSurfaceCollisionNode", varXSurfaceCollisionTree->nodeCount );
		}
	}
	else if ( varXSurfaceCollisionTree->nodeCount )
	{
		DB_Fail( "XSurfaceCollisionTree->nodes is missing" );
	}
	varuint32_t = &varXSurfaceCollisionTree->leafCount;
	Load_uint32_t( false );
	if ( varXSurfaceCollisionTree->leafs )
	{
		if ( DB_IsFollowingPtr( varXSurfaceCollisionTree->leafs ) )
		{
			varXSurfaceCollisionTree->leafs = AllocLoad_XSurfaceCollisionLeaf();
			DB_RegisterPointerTarget( varXSurfaceCollisionTree->leafs, "XSurfaceCollisionLeaf" );
			varXSurfaceCollisionLeaf = varXSurfaceCollisionTree->leafs;
			Load_XSurfaceCollisionLeafArray( true, varXSurfaceCollisionTree->leafCount );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varXSurfaceCollisionTree->leafs, "XSurfaceCollisionLeaf", varXSurfaceCollisionTree->leafCount );
		}
	}
	else if ( varXSurfaceCollisionTree->leafCount )
	{
		DB_Fail( "XSurfaceCollisionTree->leafs is missing" );
	}
}

XSurfaceCollisionTree * AllocLoad_XSurfaceCollisionTree()
{
	return reinterpret_cast< XSurfaceCollisionTree * >( DB_AllocStreamPos( 3 ) );
}

void Load_XRigidVertList( bool atStreamStart )
{
	DB_RecursionGuard recursionGuard;
	Load_Stream( atStreamStart, varXRigidVertList, sizeof( XRigidVertList ) );
	varUnsignedShort = &varXRigidVertList->boneOffset;
	Load_UnsignedShort( false );
	varUnsignedShort = &varXRigidVertList->vertCount;
	Load_UnsignedShort( false );
	varUnsignedShort = &varXRigidVertList->triOffset;
	Load_UnsignedShort( false );
	varUnsignedShort = &varXRigidVertList->triCount;
	Load_UnsignedShort( false );
	if ( varXRigidVertList->collisionTree )
	{
		if ( DB_IsFollowingPtr( varXRigidVertList->collisionTree ) )
		{
			varXRigidVertList->collisionTree = reinterpret_cast< XSurfaceCollisionTree * >( AllocLoad_XSurfaceCollisionTree() );
			DB_RegisterPointerTarget( varXRigidVertList->collisionTree, "XSurfaceCollisionTree" );
			varXSurfaceCollisionTree = reinterpret_cast< XSurfaceCollisionTree * >( varXRigidVertList->collisionTree );
			Load_XSurfaceCollisionTree( true );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varXRigidVertList->collisionTree, "XSurfaceCollisionTree" );
		}
	}
}

void Load_XRigidVertListArray( bool atStreamStart, int count )
{
	XRigidVertList *var;
	int i;
	Load_StreamArray( atStreamStart, varXRigidVertList, count, sizeof( XRigidVertList ) );
	var = varXRigidVertList;
	for ( i = 0; i < count; ++i )
	{
		varXRigidVertList = var;
		Load_XRigidVertList( false );
		++var;
	}
}

void Load_XBlendInfoArray( bool atStreamStart, int count )
{
	XBlendInfo *var;
	int i;
	Load_StreamArray( atStreamStart, varXBlendInfo, count, sizeof( XBlendInfo ) );
	var = varXBlendInfo;
	for ( i = 0; i < count; ++i )
	{
		varXBlendInfo = var;
		Load_XBlendInfo( false );
		++var;
	}
}

XBlendInfo * AllocLoad_XBlendInfo()
{
	return reinterpret_cast< XBlendInfo * >( DB_AllocStreamPos( 1 ) );
}

void Load_XSurfaceVertexInfo( bool atStreamStart )
{
	DB_RecursionGuard recursionGuard;
	Load_Stream( atStreamStart, varXSurfaceVertexInfo, sizeof( XSurfaceVertexInfo ) );
	varshort = varXSurfaceVertexInfo->vertCount;
	Load_shortArray( false, 4 );
	if ( varXSurfaceVertexInfo->vertsBlend )
	{
		if ( DB_IsFollowingPtr( varXSurfaceVertexInfo->vertsBlend ) )
		{
			varXSurfaceVertexInfo->vertsBlend = AllocLoad_XBlendInfo();
			DB_RegisterPointerTarget( varXSurfaceVertexInfo->vertsBlend, "u16" );
			varXBlendInfo = varXSurfaceVertexInfo->vertsBlend;
			Load_XBlendInfoArray( true, varXSurfaceVertexInfo->vertCount[0] + 3 * varXSurfaceVertexInfo->vertCount[1] + 5 * varXSurfaceVertexInfo->vertCount[2] + 7 * varXSurfaceVertexInfo->vertCount[3] );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varXSurfaceVertexInfo->vertsBlend, "u16", varXSurfaceVertexInfo->vertCount[0] + 3 * varXSurfaceVertexInfo->vertCount[1] + 5 * varXSurfaceVertexInfo->vertCount[2] + 7 * varXSurfaceVertexInfo->vertCount[3] );
		}
	}
	else if ( varXSurfaceVertexInfo->vertCount[0] + 3 * varXSurfaceVertexInfo->vertCount[1] + 5 * varXSurfaceVertexInfo->vertCount[2] + 7 * varXSurfaceVertexInfo->vertCount[3] )
	{
		DB_Fail( "XSurfaceVertexInfo->vertsBlend is missing" );
	}
}

void Load_r_index_tArray( bool atStreamStart, int count )
{
	r_index16_t *var;
	int i;
	Load_StreamArray( atStreamStart, varr_index_t, count, sizeof( r_index16_t ) );
	var = varr_index_t;
	for ( i = 0; i < count; ++i )
	{
		varr_index_t = var;
		Load_r_index_t( false );
		++var;
	}
}

void Load_r_index16_tArray( bool atStreamStart, int count )
{
	r_index16_t *var;
	int i;
	Load_StreamArray( atStreamStart, varr_index16_t, count, sizeof( r_index16_t ) );
	var = varr_index16_t;
	for ( i = 0; i < count; ++i )
	{
		varr_index16_t = var;
		Load_r_index16_t( false );
		++var;
	}
}

XRigidVertList * AllocLoad_XRigidVertList()
{
	return reinterpret_cast< XRigidVertList * >( DB_AllocStreamPos( 3 ) );
}

r_index16_t * AllocLoad_r_index16_t()
{
	return reinterpret_cast< r_index16_t * >( DB_AllocStreamPos( 15 ) );
}

void Load_XSurface( bool atStreamStart )
{
	DB_RecursionGuard recursionGuard;
	Load_Stream( atStreamStart, varXSurface, sizeof( XSurface ) );
	varUnsignedShort = &varXSurface->vertCount;
	Load_UnsignedShort( false );
	varUnsignedShort = &varXSurface->triCount;
	Load_UnsignedShort( false );
	varXSurfaceVertexInfo = &varXSurface->vertInfo;
	Load_XSurfaceVertexInfo( false );
	varuint = &varXSurface->vertListCount;
	Load_uint( false );
	if ( varXSurface->verts0 )
	{
		if ( DB_IsFollowingPtr( varXSurface->verts0 ) )
		{
			varXSurface->verts0 = AllocLoad_GfxPackedVertex0();
			DB_RegisterPointerTarget( varXSurface->verts0, "GfxPackedVertex" );
			varGfxPackedVertex0 = varXSurface->verts0;
			Load_GfxPackedVertex0Array( true, varXSurface->vertCount );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varXSurface->verts0, "GfxPackedVertex", varXSurface->vertCount );
		}
	}
	else if ( varXSurface->vertCount )
	{
		DB_Fail( "XSurface->verts0 is missing" );
	}
	if ( varXSurface->vertList )
	{
		if ( DB_IsFollowingPtr( varXSurface->vertList ) )
		{
			varXSurface->vertList = AllocLoad_XRigidVertList();
			DB_RegisterPointerTarget( varXSurface->vertList, "XRigidVertList" );
			varXRigidVertList = varXSurface->vertList;
			Load_XRigidVertListArray( true, varXSurface->vertListCount );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varXSurface->vertList, "XRigidVertList", varXSurface->vertListCount );
		}
	}
	else if ( varXSurface->vertListCount )
	{
		DB_Fail( "XSurface->vertList is missing" );
	}
	if ( varXSurface->triIndices )
	{
		if ( DB_IsFollowingPtr( varXSurface->triIndices ) )
		{
			varXSurface->triIndices = AllocLoad_r_index16_t();
			DB_RegisterPointerTarget( varXSurface->triIndices, "u16" );
			varr_index16_t = varXSurface->triIndices;
			Load_r_index16_tArray( true, varXSurface->triCount * 3 );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varXSurface->triIndices, "u16", varXSurface->triCount * 3 );
		}
	}
	else if ( varXSurface->triCount * 3 )
	{
		DB_Fail( "XSurface->triIndices is missing" );
	}
	varXPartBits = &varXSurface->partBits;
	Load_XPartBits( false );
}

void Load_XSurfaceArray( bool atStreamStart, int count )
{
	XSurface *var;
	int i;
	Load_StreamArray( atStreamStart, varXSurface, count, sizeof( XSurface ) );
	var = varXSurface;
	for ( i = 0; i < count; ++i )
	{
		varXSurface = var;
		Load_XSurface( false );
		++var;
	}
}

XPartBits * AllocLoad_XPartBits()
{
	return reinterpret_cast< XPartBits * >( DB_AllocStreamPos( 3 ) );
}

XBoneInfo * AllocLoad_XBoneInfo()
{
	return reinterpret_cast< XBoneInfo * >( DB_AllocStreamPos( 3 ) );
}

DObjAnimMat * AllocLoad_DObjAnimMat()
{
	return reinterpret_cast< DObjAnimMat * >( DB_AllocStreamPos( 3 ) );
}

XSurfaceCollisionAabb * AllocLoad_XSurfaceCollisionAabb()
{
	return reinterpret_cast< XSurfaceCollisionAabb * >( DB_AllocStreamPos( 3 ) );
}

XSurfaceVertexInfo * AllocLoad_XSurfaceVertexInfo()
{
	return reinterpret_cast< XSurfaceVertexInfo * >( DB_AllocStreamPos( 3 ) );
}

r_index16_t * AllocLoad_r_index_t()
{
	return reinterpret_cast< r_index16_t * >( DB_AllocStreamPos( 1 ) );
}

XSurface * AllocLoad_XSurface()
{
	return reinterpret_cast< XSurface * >( DB_AllocStreamPos( 3 ) );
}
