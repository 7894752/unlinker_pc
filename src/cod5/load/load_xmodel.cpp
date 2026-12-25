/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#include "load_common.h"

void Load_XModel( bool atStreamStart )
{
	DB_RecursionGuard recursionGuard;
	DB_AssetScope assetScope( ASSET_TYPE_XMODEL, varXModel );
	Load_Stream( atStreamStart, varXModel, sizeof( XModel ) );
	DB_PushStreamPos( XFILE_BLOCK_VIRTUAL );
	varXString = &varXModel->name;
	Load_XString( false );
	if ( varXModel->boneNames )
	{
		if ( DB_IsFollowingPtr( varXModel->boneNames ) )
		{
			varXModel->boneNames = AllocLoad_ScriptString();
			DB_RegisterPointerTarget( varXModel->boneNames, "u16" );
			varScriptString = varXModel->boneNames;
			Load_ScriptStringArray( true, varXModel->numBones );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varXModel->boneNames, "u16", varXModel->numBones );
		}
	}
	else if ( varXModel->numBones )
	{
		DB_Fail( "XModel->boneNames is missing" );
	}
	if ( varXModel->parentList )
	{
		if ( DB_IsFollowingPtr( varXModel->parentList ) )
		{
			varXModel->parentList = AllocLoad_byte();
			DB_RegisterPointerTarget( varXModel->parentList, "u8" );
			varbyte = varXModel->parentList;
			Load_byteArray( true, varXModel->numBones - varXModel->numRootBones );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varXModel->parentList, "u8", varXModel->numBones - varXModel->numRootBones );
		}
	}
	else if ( varXModel->numBones - varXModel->numRootBones )
	{
		DB_Fail( "XModel->parentList is missing" );
	}
	if ( varXModel->quats )
	{
		if ( DB_IsFollowingPtr( varXModel->quats ) )
		{
			varXModel->quats = AllocLoad_short();
			DB_RegisterPointerTarget( varXModel->quats, "u16" );
			varshort = varXModel->quats;
			Load_shortArray( true, ( varXModel->numBones - varXModel->numRootBones ) * 4 );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varXModel->quats, "u16", ( varXModel->numBones - varXModel->numRootBones ) * 4 );
		}
	}
	else if ( ( varXModel->numBones - varXModel->numRootBones ) * 4 )
	{
		DB_Fail( "XModel->quats is missing" );
	}
	if ( varXModel->trans )
	{
		if ( DB_IsFollowingPtr( varXModel->trans ) )
		{
			varXModel->trans = AllocLoad_float();
			DB_RegisterPointerTarget( varXModel->trans, "f32" );
			varfloat = varXModel->trans;
			Load_floatArray( true, ( varXModel->numBones - varXModel->numRootBones ) * 4 );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varXModel->trans, "f32", ( varXModel->numBones - varXModel->numRootBones ) * 4 );
		}
	}
	else if ( ( varXModel->numBones - varXModel->numRootBones ) * 4 )
	{
		DB_Fail( "XModel->trans is missing" );
	}
	if ( varXModel->partClassification )
	{
		if ( DB_IsFollowingPtr( varXModel->partClassification ) )
		{
			varXModel->partClassification = AllocLoad_byte();
			DB_RegisterPointerTarget( varXModel->partClassification, "u8" );
			varbyte = varXModel->partClassification;
			Load_byteArray( true, varXModel->numBones );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varXModel->partClassification, "u8", varXModel->numBones );
		}
	}
	else if ( varXModel->numBones )
	{
		DB_Fail( "XModel->partClassification is missing" );
	}
	if ( varXModel->baseMat )
	{
		if ( DB_IsFollowingPtr( varXModel->baseMat ) )
		{
			varXModel->baseMat = AllocLoad_DObjAnimMat();
			DB_RegisterPointerTarget( varXModel->baseMat, "DObjAnimMat" );
			varDObjAnimMat = varXModel->baseMat;
			Load_DObjAnimMatArray( true, varXModel->numBones );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varXModel->baseMat, "DObjAnimMat", varXModel->numBones );
		}
	}
	else if ( varXModel->numBones )
	{
		DB_Fail( "XModel->baseMat is missing" );
	}
	if ( varXModel->surfs )
	{
		if ( DB_IsFollowingPtr( varXModel->surfs ) )
		{
			varXModel->surfs = AllocLoad_XSurface();
			DB_RegisterPointerTarget( varXModel->surfs, "XSurface" );
			varXSurface = varXModel->surfs;
			Load_XSurfaceArray( true, varXModel->numsurfs );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varXModel->surfs, "XSurface", varXModel->numsurfs );
		}
	}
	else if ( varXModel->numsurfs )
	{
		DB_Fail( "XModel->surfs is missing" );
	}
	if ( varXModel->materialHandles )
	{
		if ( DB_IsFollowingPtr( varXModel->materialHandles ) )
		{
			varXModel->materialHandles = AllocLoad_MaterialHandle();
			DB_RegisterPointerTarget( varXModel->materialHandles, "MaterialHandle" );
			varMaterialHandle = varXModel->materialHandles;
			Load_MaterialHandleArray( true, varXModel->numsurfs );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varXModel->materialHandles, "MaterialHandle", varXModel->numsurfs );
		}
	}
	else if ( varXModel->numsurfs )
	{
		DB_Fail( "XModel->materialHandles is missing" );
	}
	varXModelLodInfo = varXModel->lodInfo;
	Load_XModelLodInfoArray( false, 4 );
	varint = &varXModel->numCollSurfs;
	Load_int( false );
	if ( varXModel->collSurfs )
	{
		if ( DB_IsFollowingPtr( varXModel->collSurfs ) )
		{
			varXModel->collSurfs = AllocLoad_XModelCollSurf();
			DB_RegisterPointerTarget( varXModel->collSurfs, "XModelCollSurf" );
			varXModelCollSurf = varXModel->collSurfs;
			Load_XModelCollSurfArray( true, varXModel->numCollSurfs );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varXModel->collSurfs, "XModelCollSurf", varXModel->numCollSurfs );
		}
	}
	else if ( varXModel->numCollSurfs )
	{
		DB_Fail( "XModel->collSurfs is missing" );
	}
	varint = &varXModel->contents;
	Load_int( false );
	if ( varXModel->boneInfo )
	{
		if ( DB_IsFollowingPtr( varXModel->boneInfo ) )
		{
			varXModel->boneInfo = AllocLoad_XBoneInfo();
			DB_RegisterPointerTarget( varXModel->boneInfo, "XBoneInfo" );
			varXBoneInfo = varXModel->boneInfo;
			Load_XBoneInfoArray( true, varXModel->numBones );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varXModel->boneInfo, "XBoneInfo", varXModel->numBones );
		}
	}
	else if ( varXModel->numBones )
	{
		DB_Fail( "XModel->boneInfo is missing" );
	}
	varfloat = &varXModel->radius;
	Load_float( false );
	varvec3_t = &varXModel->mins;
	Load_vec3_t( false );
	varvec3_t = &varXModel->maxs;
	Load_vec3_t( false );
	varshort = &varXModel->numLods;
	Load_short( false );
	varshort = &varXModel->collLod;
	Load_short( false );
	varint = &varXModel->memUsage;
	Load_int( false );
	varPhysPresetPtr = &varXModel->physPreset;
	Load_PhysPresetPtr( false );
	if ( varXModel->physGeoms )
	{
		if ( DB_IsFollowingPtr( varXModel->physGeoms ) )
		{
			varXModel->physGeoms = AllocLoad_PhysGeomList();
			DB_RegisterPointerTarget( varXModel->physGeoms, "PhysGeomList" );
			varPhysGeomList = varXModel->physGeoms;
			Load_PhysGeomList( true );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varXModel->physGeoms, "PhysGeomList" );
		}
	}
	if ( varXModel->collmap )
	{
		if ( DB_IsFollowingPtr( varXModel->collmap ) )
		{
			varXModel->collmap = AllocLoad_PhysGeomList();
			DB_RegisterPointerTarget( varXModel->collmap, "PhysGeomList" );
			varPhysGeomList = varXModel->collmap;
			Load_PhysGeomList( true );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varXModel->collmap, "PhysGeomList" );
		}
	}
	varPhysConstraintsPtr = &varXModel->physConstraints;
	Load_PhysConstraintsPtr( false );
	DB_PopStreamPos();
}

void Load_XModelPtr( bool atStreamStart )
{
	DB_RecursionGuard recursionGuard;
	Load_Stream( atStreamStart, varXModelPtr, sizeof( XModel * ) );
	DB_PushStreamPos( XFILE_BLOCK_TEMP );
	if ( *varXModelPtr )
	{
		if ( DB_IsFollowingPtr( *varXModelPtr ) || DB_IsInsertedPtr( *varXModelPtr ) )
		{
			const bool isInserted = DB_IsInsertedPtr( *varXModelPtr );
			*varXModelPtr = AllocLoad_XModel();
			varXModel = *varXModelPtr;
			if ( isInserted )
			{
				void **insertSlot = DB_InsertPointer();
				*insertSlot = const_cast< void * >( reinterpret_cast< const void * >( *varXModelPtr ) );
				DB_RegisterAliasSlot( insertSlot, "XModel" );
			}
			else
			{
				DB_RegisterAliasSlot( const_cast< void ** >( reinterpret_cast< const void *const * >( &*varXModelPtr ) ), "XModel" );
			}
			Load_XModel( true );
		}
		else
		{
			DB_ConvertOffsetToAliasT( *varXModelPtr, "XModel" );
		}
	}
	DB_PopStreamPos();
}

void Load_XModelPtrArray( bool atStreamStart, int count )
{
	XModel * *var;
	int i;
	Load_StreamArray( atStreamStart, varXModelPtr, count, sizeof( XModel * ) );
	var = varXModelPtr;
	for ( i = 0; i < count; ++i )
	{
		varXModelPtr = var;
		Load_XModelPtr( false );
		++var;
	}
}

void Load_XModelPiece( bool atStreamStart )
{
	Load_Stream( atStreamStart, varXModelPiece, sizeof( XModelPiece ) );
	varXModelPtr = &varXModelPiece->model;
	Load_XModelPtr( false );
	varvec3_t = &varXModelPiece->offset;
	Load_vec3_t( false );
}

void Load_XModelPieceArray( bool atStreamStart, int count )
{
	XModelPiece *var;
	int i;
	Load_StreamArray( atStreamStart, varXModelPiece, count, sizeof( XModelPiece ) );
	var = varXModelPiece;
	for ( i = 0; i < count; ++i )
	{
		varXModelPiece = var;
		Load_XModelPiece( false );
		++var;
	}
}

void Load_XModelPieces( bool atStreamStart )
{
	DB_RecursionGuard recursionGuard;
	DB_AssetScope assetScope( ASSET_TYPE_XMODELPIECES, varXModelPieces );
	Load_Stream( atStreamStart, varXModelPieces, sizeof( XModelPieces ) );
	varXString = &varXModelPieces->name;
	Load_XString( false );
	varint = &varXModelPieces->numpieces;
	Load_int( false );
	if ( varXModelPieces->pieces )
	{
		if ( DB_IsFollowingPtr( varXModelPieces->pieces ) )
		{
			varXModelPieces->pieces = AllocLoad_XModelPiece();
			DB_RegisterPointerTarget( varXModelPieces->pieces, "XModelPiece" );
			varXModelPiece = varXModelPieces->pieces;
			Load_XModelPieceArray( true, varXModelPieces->numpieces );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varXModelPieces->pieces, "XModelPiece", varXModelPieces->numpieces );
		}
	}
	else if ( varXModelPieces->numpieces )
	{
		DB_Fail( "XModelPieces->pieces is missing" );
	}
}

void Load_XModelPiecesPtr( bool atStreamStart )
{
	DB_RecursionGuard recursionGuard;
	Load_Stream( atStreamStart, varXModelPiecesPtr, sizeof( XModelPieces * ) );
	if ( *varXModelPiecesPtr )
	{
		if ( DB_IsFollowingPtr( *varXModelPiecesPtr ) )
		{
			*varXModelPiecesPtr = AllocLoad_XModelPieces();
			DB_RegisterPointerTarget( *varXModelPiecesPtr, "XModelPieces" );
			varXModelPieces = *varXModelPiecesPtr;
			Load_XModelPieces( true );
		}
		else
		{
			DB_ConvertOffsetToPointerT( *varXModelPiecesPtr, "XModelPieces" );
		}
	}
}

void Load_Short3( bool atStreamStart )
{
	Load_Stream( atStreamStart, varShort3, sizeof( Short3 ) );
	varshort = *varShort3;
	Load_shortArray( false, 3 );
}

void Load_XModelLodInfo( bool atStreamStart )
{
	Load_Stream( atStreamStart, varXModelLodInfo, sizeof( XModelLodInfo ) );
	varfloat = &varXModelLodInfo->dist;
	Load_float( false );
	varushort = &varXModelLodInfo->numsurfs;
	Load_ushort( false );
	varushort = &varXModelLodInfo->surfIndex;
	Load_ushort( false );
	varXPartBits = reinterpret_cast< XPartBits * >( &varXModelLodInfo->partBits );
	Load_XPartBits( false );
}

void Load_XModelLodInfoArray( bool atStreamStart, int count )
{
	XModelLodInfo *var;
	int i;
	Load_StreamArray( atStreamStart, varXModelLodInfo, count, sizeof( XModelLodInfo ) );
	var = varXModelLodInfo;
	for ( i = 0; i < count; ++i )
	{
		varXModelLodInfo = var;
		Load_XModelLodInfo( false );
		++var;
	}
}

void Load_XModelCollTri( bool atStreamStart )
{
	Load_Stream( atStreamStart, varXModelCollTri, sizeof( XModelCollTri ) );
	varvec4_t = &varXModelCollTri->plane;
	Load_vec4_t( false );
	varvec4_t = &varXModelCollTri->svec;
	Load_vec4_t( false );
	varvec4_t = &varXModelCollTri->tvec;
	Load_vec4_t( false );
}

void Load_XModelCollTriArray( bool atStreamStart, int count )
{
	XModelCollTri *var;
	int i;
	Load_StreamArray( atStreamStart, varXModelCollTri, count, sizeof( XModelCollTri ) );
	var = varXModelCollTri;
	for ( i = 0; i < count; ++i )
	{
		varXModelCollTri = var;
		Load_XModelCollTri( false );
		++var;
	}
}

XModelCollTri * AllocLoad_XModelCollTri()
{
	return reinterpret_cast< XModelCollTri * >( DB_AllocStreamPos( 3 ) );
}

void Load_XModelCollSurf( bool atStreamStart )
{
	DB_RecursionGuard recursionGuard;
	Load_Stream( atStreamStart, varXModelCollSurf, sizeof( XModelCollSurf ) );
	varint = &varXModelCollSurf->numCollTris;
	Load_int( false );
	if ( varXModelCollSurf->collTris )
	{
		if ( DB_IsFollowingPtr( varXModelCollSurf->collTris ) )
		{
			varXModelCollSurf->collTris = AllocLoad_XModelCollTri();
			DB_RegisterPointerTarget( varXModelCollSurf->collTris, "XModelCollTri" );
			varXModelCollTri = varXModelCollSurf->collTris;
			Load_XModelCollTriArray( true, varXModelCollSurf->numCollTris );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varXModelCollSurf->collTris, "XModelCollTri", varXModelCollSurf->numCollTris );
		}
	}
	else if ( varXModelCollSurf->numCollTris )
	{
		DB_Fail( "XModelCollSurf->collTris is missing" );
	}
	varvec3_t = &varXModelCollSurf->mins;
	Load_vec3_t( false );
	varvec3_t = &varXModelCollSurf->maxs;
	Load_vec3_t( false );
	varint = &varXModelCollSurf->boneIdx;
	Load_int( false );
	varint = &varXModelCollSurf->contents;
	Load_int( false );
	varint = &varXModelCollSurf->surfFlags;
	Load_int( false );
}

void Load_XModelCollSurfArray( bool atStreamStart, int count )
{
	XModelCollSurf *var;
	int i;
	Load_StreamArray( atStreamStart, varXModelCollSurf, count, sizeof( XModelCollSurf ) );
	var = varXModelCollSurf;
	for ( i = 0; i < count; ++i )
	{
		varXModelCollSurf = var;
		Load_XModelCollSurf( false );
		++var;
	}
}

void Load_Short3Array( bool atStreamStart, int count )
{
	Short3 *var;
	int i;
	Load_StreamArray( atStreamStart, varShort3, count, sizeof( Short3 ) );
	var = varShort3;
	for ( i = 0; i < count; ++i )
	{
		varShort3 = var;
		Load_Short3( false );
		++var;
	}
}

void Load_BrushWrapper( bool atStreamStart )
{
	DB_RecursionGuard recursionGuard;
	Load_Stream( atStreamStart, varBrushWrapper, sizeof( BrushWrapper ) );
	varvec3_t = &varBrushWrapper->mins;
	Load_vec3_t( false );
	varint = &varBrushWrapper->contents;
	Load_int( false );
	varvec3_t = &varBrushWrapper->maxs;
	Load_vec3_t( false );
	varuint = &varBrushWrapper->numsides;
	Load_uint( false );
	if ( varBrushWrapper->sides )
	{
		if ( DB_IsFollowingPtr( varBrushWrapper->sides ) )
		{
			varBrushWrapper->sides = AllocLoad_cbrushside_t();
			DB_RegisterPointerTarget( varBrushWrapper->sides, "cbrushside_t" );
			varcbrushside_t = varBrushWrapper->sides;
			Load_cbrushside_tArray( true, varBrushWrapper->numsides );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varBrushWrapper->sides, "cbrushside_t", varBrushWrapper->numsides );
		}
	}
	else if ( varBrushWrapper->numsides )
	{
		DB_Fail( "BrushWrapper->sides is missing" );
	}
	varShort3 = varBrushWrapper->axialMaterialNum;
	Load_Short3Array( false, 2 );
	if ( varBrushWrapper->baseAdjacentSide )
	{
		if ( DB_IsFollowingPtr( varBrushWrapper->baseAdjacentSide ) )
		{
			varBrushWrapper->baseAdjacentSide = AllocLoad_cbrushedge_t();
			DB_RegisterPointerTarget( varBrushWrapper->baseAdjacentSide, "u8" );
			varcbrushedge_t = varBrushWrapper->baseAdjacentSide;
			Load_cbrushedge_tArray( true, varBrushWrapper->totalEdgeCount );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varBrushWrapper->baseAdjacentSide, "u8", varBrushWrapper->totalEdgeCount );
		}
	}
	else if ( varBrushWrapper->totalEdgeCount )
	{
		DB_Fail( "BrushWrapper->baseAdjacentSide is missing" );
	}
	varShort3 = varBrushWrapper->firstAdjacentSideOffsets;
	Load_Short3Array( false, 2 );
	varuint = &varBrushWrapper->numverts;
	Load_uint( false );
	if ( varBrushWrapper->verts )
	{
		if ( DB_IsFollowingPtr( varBrushWrapper->verts ) )
		{
			varBrushWrapper->verts = AllocLoad_shared_vec3_t();
			DB_RegisterPointerTarget( varBrushWrapper->verts, "vec3_t" );
			varshared_vec3_t = varBrushWrapper->verts;
			Load_shared_vec3_tArray( true, varBrushWrapper->numverts );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varBrushWrapper->verts, "vec3_t", varBrushWrapper->numverts );
		}
	}
	else if ( varBrushWrapper->numverts )
	{
		DB_Fail( "BrushWrapper->verts is missing" );
	}
	varint = &varBrushWrapper->totalEdgeCount;
	Load_int( false );
	if ( varBrushWrapper->planes )
	{
		if ( DB_IsFollowingPtr( varBrushWrapper->planes ) )
		{
			varBrushWrapper->planes = AllocLoad_cplane_t();
			DB_RegisterPointerTarget( varBrushWrapper->planes, "cplane_t" );
			varcplane_t = varBrushWrapper->planes;
			Load_cplane_tArray( true, varBrushWrapper->numsides );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varBrushWrapper->planes, "cplane_t", varBrushWrapper->numsides );
		}
	}
	else if ( varBrushWrapper->numsides )
	{
		DB_Fail( "BrushWrapper->planes is missing" );
	}
}

BrushWrapper * AllocLoad_BrushWrapper()
{
	return reinterpret_cast< BrushWrapper * >( DB_AllocStreamPos( 3 ) );
}

void Load_PhysGeomInfo( bool atStreamStart )
{
	DB_RecursionGuard recursionGuard;
	Load_Stream( atStreamStart, varPhysGeomInfo, sizeof( PhysGeomInfo ) );
	if ( varPhysGeomInfo->brush )
	{
		if ( DB_IsFollowingPtr( varPhysGeomInfo->brush ) )
		{
			varPhysGeomInfo->brush = AllocLoad_BrushWrapper();
			DB_RegisterPointerTarget( varPhysGeomInfo->brush, "BrushWrapper" );
			varBrushWrapper = varPhysGeomInfo->brush;
			Load_BrushWrapper( true );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varPhysGeomInfo->brush, "BrushWrapper" );
		}
	}
	varint = &varPhysGeomInfo->type;
	Load_int( false );
	varvec3_t = varPhysGeomInfo->orientation;
	Load_vec3_tArray( false, 3 );
	varvec3_t = &varPhysGeomInfo->offset;
	Load_vec3_t( false );
	varvec3_t = &varPhysGeomInfo->halfLengths;
	Load_vec3_t( false );
}

void Load_PhysGeomInfoArray( bool atStreamStart, int count )
{
	PhysGeomInfo *var;
	int i;
	Load_StreamArray( atStreamStart, varPhysGeomInfo, count, sizeof( PhysGeomInfo ) );
	var = varPhysGeomInfo;
	for ( i = 0; i < count; ++i )
	{
		varPhysGeomInfo = var;
		Load_PhysGeomInfo( false );
		++var;
	}
}

PhysGeomInfo * AllocLoad_PhysGeomInfo()
{
	return reinterpret_cast< PhysGeomInfo * >( DB_AllocStreamPos( 3 ) );
}

void Load_PhysGeomList( bool atStreamStart )
{
	DB_RecursionGuard recursionGuard;
	Load_Stream( atStreamStart, varPhysGeomList, sizeof( PhysGeomList ) );
	varuint = &varPhysGeomList->count;
	Load_uint( false );
	if ( varPhysGeomList->geoms )
	{
		if ( DB_IsFollowingPtr( varPhysGeomList->geoms ) )
		{
			varPhysGeomList->geoms = AllocLoad_PhysGeomInfo();
			DB_RegisterPointerTarget( varPhysGeomList->geoms, "PhysGeomInfo" );
			varPhysGeomInfo = varPhysGeomList->geoms;
			Load_PhysGeomInfoArray( true, varPhysGeomList->count );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varPhysGeomList->geoms, "PhysGeomInfo", varPhysGeomList->count );
		}
	}
	else if ( varPhysGeomList->count )
	{
		DB_Fail( "PhysGeomList->geoms is missing" );
	}
	varPhysMass = &varPhysGeomList->mass;
	Load_PhysMass( false );
}

Short3 * AllocLoad_Short3()
{
	return reinterpret_cast< Short3 * >( DB_AllocStreamPos( 1 ) );
}

XModelLodInfo * AllocLoad_XModelLodInfo()
{
	return reinterpret_cast< XModelLodInfo * >( DB_AllocStreamPos( 3 ) );
}

XModelCollSurf * AllocLoad_XModelCollSurf()
{
	return reinterpret_cast< XModelCollSurf * >( DB_AllocStreamPos( 3 ) );
}

PhysGeomList * AllocLoad_PhysGeomList()
{
	return reinterpret_cast< PhysGeomList * >( DB_AllocStreamPos( 3 ) );
}

XModel * AllocLoad_XModel()
{
	return reinterpret_cast< XModel * >( DB_AllocStreamPos( 3 ) );
}

XModel * * AllocLoad_XModelPtr()
{
	return reinterpret_cast< XModel * * >( DB_AllocStreamPos( 3 ) );
}

XModelPiece * AllocLoad_XModelPiece()
{
	return reinterpret_cast< XModelPiece * >( DB_AllocStreamPos( 3 ) );
}

XModelPieces * AllocLoad_XModelPieces()
{
	return reinterpret_cast< XModelPieces * >( DB_AllocStreamPos( 3 ) );
}

XModelPieces * * AllocLoad_XModelPiecesPtr()
{
	return reinterpret_cast< XModelPieces * * >( DB_AllocStreamPos( 3 ) );
}
