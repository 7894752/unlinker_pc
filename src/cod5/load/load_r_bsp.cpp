/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#include "load_common.h"

void Load_GfxSurface( bool atStreamStart )
{
	Load_Stream( atStreamStart, varGfxSurface, sizeof( GfxSurface ) );
	varsrfTriangles_t = &varGfxSurface->tris;
	Load_srfTriangles_t( false );
	varMaterialHandle = &varGfxSurface->material;
	Load_MaterialHandle( false );
	varvec3_t = varGfxSurface->bounds;
	Load_vec3_tArray( false, 2 );
}

void Load_GfxSurfaceArray( bool atStreamStart, int count )
{
	GfxSurface *var;
	int i;
	Load_StreamArray( atStreamStart, varGfxSurface, count, sizeof( GfxSurface ) );
	var = varGfxSurface;
	for ( i = 0; i < count; ++i )
	{
		varGfxSurface = var;
		Load_GfxSurface( false );
		++var;
	}
}

void Load_GfxLightmapArray( bool atStreamStart )
{
	Load_Stream( atStreamStart, varGfxLightmapArray, sizeof( GfxLightmapArray ) );
	varGfxImagePtr = &varGfxLightmapArray->primary;
	Load_GfxImagePtr( false );
	varGfxImagePtr = &varGfxLightmapArray->secondary;
	Load_GfxImagePtr( false );
}

void Load_GfxLightmapArrayArray( bool atStreamStart, int count )
{
	GfxLightmapArray *var;
	int i;
	Load_StreamArray( atStreamStart, varGfxLightmapArray, count, sizeof( GfxLightmapArray ) );
	var = varGfxLightmapArray;
	for ( i = 0; i < count; ++i )
	{
		varGfxLightmapArray = var;
		Load_GfxLightmapArray( false );
		++var;
	}
}

void Load_GfxStaticModelDrawInst( bool atStreamStart )
{
	Load_Stream( atStreamStart, varGfxStaticModelDrawInst, sizeof( GfxStaticModelDrawInst ) );
	varfloat = &varGfxStaticModelDrawInst->cullDist;
	Load_float( false );
	varGfxPackedPlacement = &varGfxStaticModelDrawInst->placement;
	Load_GfxPackedPlacement( false );
	varXModelPtr = &varGfxStaticModelDrawInst->model;
	Load_XModelPtr( false );
}

void Load_GfxStaticModelDrawInstArray( bool atStreamStart, int count )
{
	GfxStaticModelDrawInst *var;
	int i;
	Load_StreamArray( atStreamStart, varGfxStaticModelDrawInst, count, sizeof( GfxStaticModelDrawInst ) );
	var = varGfxStaticModelDrawInst;
	for ( i = 0; i < count; ++i )
	{
		varGfxStaticModelDrawInst = var;
		Load_GfxStaticModelDrawInst( false );
		++var;
	}
}

void Load_GfxReflectionProbe( bool atStreamStart )
{
	Load_Stream( atStreamStart, varGfxReflectionProbe, sizeof( GfxReflectionProbe ) );
	varvec3_t = &varGfxReflectionProbe->origin;
	Load_vec3_t( false );
	varGfxImagePtr = &varGfxReflectionProbe->reflectionImage;
	Load_GfxImagePtr( false );
}

void Load_GfxReflectionProbeArray( bool atStreamStart, int count )
{
	GfxReflectionProbe *var;
	int i;
	Load_StreamArray( atStreamStart, varGfxReflectionProbe, count, sizeof( GfxReflectionProbe ) );
	var = varGfxReflectionProbe;
	for ( i = 0; i < count; ++i )
	{
		varGfxReflectionProbe = var;
		Load_GfxReflectionProbe( false );
		++var;
	}
}

void Load_sunflare_t( bool atStreamStart )
{
	Load_Stream( atStreamStart, varsunflare_t, sizeof( sunflare_t ) );
	varMaterialHandle = &varsunflare_t->spriteMaterial;
	Load_MaterialHandle( false );
	varMaterialHandle = &varsunflare_t->flareMaterial;
	Load_MaterialHandle( false );
	varfloat = &varsunflare_t->spriteSize;
	Load_float( false );
	varfloat = &varsunflare_t->flareMinSize;
	Load_float( false );
	varfloat = &varsunflare_t->flareMinDot;
	Load_float( false );
	varfloat = &varsunflare_t->flareMaxSize;
	Load_float( false );
	varfloat = &varsunflare_t->flareMaxDot;
	Load_float( false );
	varfloat = &varsunflare_t->flareMaxAlpha;
	Load_float( false );
	varint = &varsunflare_t->flareFadeInTime;
	Load_int( false );
	varint = &varsunflare_t->flareFadeOutTime;
	Load_int( false );
	varfloat = &varsunflare_t->blindMinDot;
	Load_float( false );
	varfloat = &varsunflare_t->blindMaxDot;
	Load_float( false );
	varfloat = &varsunflare_t->blindMaxDarken;
	Load_float( false );
	varint = &varsunflare_t->blindFadeInTime;
	Load_int( false );
	varint = &varsunflare_t->blindFadeOutTime;
	Load_int( false );
	varfloat = &varsunflare_t->glareMinDot;
	Load_float( false );
	varfloat = &varsunflare_t->glareMaxDot;
	Load_float( false );
	varfloat = &varsunflare_t->glareMaxLighten;
	Load_float( false );
	varint = &varsunflare_t->glareFadeInTime;
	Load_int( false );
	varint = &varsunflare_t->glareFadeOutTime;
	Load_int( false );
	varvec3_t = &varsunflare_t->sunFxPosition;
	Load_vec3_t( false );
}

void Load_GfxCell( bool atStreamStart )
{
	DB_RecursionGuard recursionGuard;
	DB_RegisterPointerTarget( varGfxCell, "GfxCell" );
	Load_Stream( atStreamStart, varGfxCell, sizeof( GfxCell ) );
	varvec3_t = &varGfxCell->mins;
	Load_vec3_t( false );
	varvec3_t = &varGfxCell->maxs;
	Load_vec3_t( false );
	varint = &varGfxCell->aabbTreeCount;
	Load_int( false );
	if ( varGfxCell->aabbTree )
	{
		if ( DB_IsFollowingPtr( varGfxCell->aabbTree ) )
		{
			varGfxCell->aabbTree = AllocLoad_GfxAabbTree();
			DB_RegisterPointerTarget( varGfxCell->aabbTree, "GfxAabbTree" );
			varGfxAabbTree = varGfxCell->aabbTree;
			Load_GfxAabbTreeArray( true, varGfxCell->aabbTreeCount );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varGfxCell->aabbTree, "GfxAabbTree", varGfxCell->aabbTreeCount );
		}
	}
	else if ( varGfxCell->aabbTreeCount )
	{
		DB_Fail( "GfxCell->aabbTree is missing" );
	}
	varint = &varGfxCell->portalCount;
	Load_int( false );
	if ( varGfxCell->portals )
	{
		if ( DB_IsFollowingPtr( varGfxCell->portals ) )
		{
			varGfxCell->portals = AllocLoad_GfxPortal();
			DB_RegisterPointerTarget( varGfxCell->portals, "GfxPortal" );
			varGfxPortal = varGfxCell->portals;
			Load_GfxPortalArray( true, varGfxCell->portalCount );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varGfxCell->portals, "GfxPortal", varGfxCell->portalCount );
		}
	}
	else if ( varGfxCell->portalCount )
	{
		DB_Fail( "GfxCell->portals is missing" );
	}
	varint = &varGfxCell->cullGroupCount;
	Load_int( false );
	if ( varGfxCell->cullGroups )
	{
		if ( DB_IsFollowingPtr( varGfxCell->cullGroups ) )
		{
			varGfxCell->cullGroups = AllocLoad_int();
			DB_RegisterPointerTarget( varGfxCell->cullGroups, "u32" );
			varint = varGfxCell->cullGroups;
			Load_intArray( true, varGfxCell->cullGroupCount );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varGfxCell->cullGroups, "u32", varGfxCell->cullGroupCount );
		}
	}
	else if ( varGfxCell->cullGroupCount )
	{
		DB_Fail( "GfxCell->cullGroups is missing" );
	}
	if ( varGfxCell->reflectionProbes )
	{
		if ( DB_IsFollowingPtr( varGfxCell->reflectionProbes ) )
		{
			varGfxCell->reflectionProbes = AllocLoad_byte();
			DB_RegisterPointerTarget( varGfxCell->reflectionProbes, "u8" );
			varbyte = varGfxCell->reflectionProbes;
			Load_byteArray( true, varGfxCell->reflectionProbeCount );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varGfxCell->reflectionProbes, "u8", varGfxCell->reflectionProbeCount );
		}
	}
	else if ( varGfxCell->reflectionProbeCount )
	{
		DB_Fail( "GfxCell->reflectionProbes is missing" );
	}
}

void Load_GfxCellArray( bool atStreamStart, int count )
{
	GfxCell *var;
	int i;
	Load_StreamArray( atStreamStart, varGfxCell, count, sizeof( GfxCell ) );
	for ( i = 0; i < count; ++i )
	{
		DB_RegisterPointerTarget( &varGfxCell[i], "GfxCell" );
	}
	var = varGfxCell;
	for ( i = 0; i < count; ++i )
	{
		varGfxCell = var;
		Load_GfxCell( false );
		++var;
	}
}

void Load_MaterialMemory( bool atStreamStart )
{
	Load_Stream( atStreamStart, varMaterialMemory, sizeof( MaterialMemory ) );
	varMaterialHandle = &varMaterialMemory->material;
	Load_MaterialHandle( false );
	varint = &varMaterialMemory->memory;
	Load_int( false );
}

void Load_MaterialMemoryArray( bool atStreamStart, int count )
{
	MaterialMemory *var;
	int i;
	Load_StreamArray( atStreamStart, varMaterialMemory, count, sizeof( MaterialMemory ) );
	var = varMaterialMemory;
	for ( i = 0; i < count; ++i )
	{
		varMaterialMemory = var;
		Load_MaterialMemory( false );
		++var;
	}
}

void Load_GfxWorldDpvsStatic( bool atStreamStart )
{
	DB_RecursionGuard recursionGuard;
	Load_Stream( atStreamStart, varGfxWorldDpvsStatic, sizeof( GfxWorldDpvsStatic ) );
	varuint = &varGfxWorldDpvsStatic->smodelCount;
	Load_uint( false );
	varuint = &varGfxWorldDpvsStatic->staticSurfaceCount;
	Load_uint( false );
	varuint = &varGfxWorldDpvsStatic->litSurfsBegin;
	Load_uint( false );
	varuint = &varGfxWorldDpvsStatic->litSurfsEnd;
	Load_uint( false );
	varuint = &varGfxWorldDpvsStatic->decalSurfsBegin;
	Load_uint( false );
	varuint = &varGfxWorldDpvsStatic->decalSurfsEnd;
	Load_uint( false );
	varuint = &varGfxWorldDpvsStatic->emissiveSurfsBegin;
	Load_uint( false );
	varuint = &varGfxWorldDpvsStatic->emissiveSurfsEnd;
	Load_uint( false );
	varuint = &varGfxWorldDpvsStatic->smodelVisDataCount;
	Load_uint( false );
	varuint = &varGfxWorldDpvsStatic->surfaceVisDataCount;
	Load_uint( false );
	DB_PushStreamPos( XFILE_BLOCK_RUNTIME );
	if ( varGfxWorldDpvsStatic->smodelVisData[SCENE_VIEW_CAMERA] )
	{
		if ( DB_IsFollowingPtr( varGfxWorldDpvsStatic->smodelVisData[SCENE_VIEW_CAMERA] ) )
		{
			varGfxWorldDpvsStatic->smodelVisData[SCENE_VIEW_CAMERA] = AllocLoad_raw_byte();
			DB_RegisterPointerTarget( varGfxWorldDpvsStatic->smodelVisData[SCENE_VIEW_CAMERA], "u8" );
			varraw_byte = varGfxWorldDpvsStatic->smodelVisData[SCENE_VIEW_CAMERA];
			Load_raw_byteArray( true, varGfxWorldDpvsStatic->smodelCount );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varGfxWorldDpvsStatic->smodelVisData[SCENE_VIEW_CAMERA], "u8", varGfxWorldDpvsStatic->smodelCount );
		}
	}
	else if ( varGfxWorldDpvsStatic->smodelCount )
	{
		DB_Fail( "GfxWorldDpvsStatic->smodelVisData[SCENE_VIEW_CAMERA] is missing" );
	}
	DB_PopStreamPos();
	DB_PushStreamPos( XFILE_BLOCK_RUNTIME );
	if ( varGfxWorldDpvsStatic->smodelVisData[SCENE_VIEW_SUNSHADOW_0] )
	{
		if ( DB_IsFollowingPtr( varGfxWorldDpvsStatic->smodelVisData[SCENE_VIEW_SUNSHADOW_0] ) )
		{
			varGfxWorldDpvsStatic->smodelVisData[SCENE_VIEW_SUNSHADOW_0] = AllocLoad_raw_byte();
			DB_RegisterPointerTarget( varGfxWorldDpvsStatic->smodelVisData[SCENE_VIEW_SUNSHADOW_0], "u8" );
			varraw_byte = varGfxWorldDpvsStatic->smodelVisData[SCENE_VIEW_SUNSHADOW_0];
			Load_raw_byteArray( true, varGfxWorldDpvsStatic->smodelCount );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varGfxWorldDpvsStatic->smodelVisData[SCENE_VIEW_SUNSHADOW_0], "u8", varGfxWorldDpvsStatic->smodelCount );
		}
	}
	else if ( varGfxWorldDpvsStatic->smodelCount )
	{
		DB_Fail( "GfxWorldDpvsStatic->smodelVisData[SCENE_VIEW_SUNSHADOW_0] is missing" );
	}
	DB_PopStreamPos();
	DB_PushStreamPos( XFILE_BLOCK_RUNTIME );
	if ( varGfxWorldDpvsStatic->smodelVisData[SCENE_VIEW_SUNSHADOW_1] )
	{
		if ( DB_IsFollowingPtr( varGfxWorldDpvsStatic->smodelVisData[SCENE_VIEW_SUNSHADOW_1] ) )
		{
			varGfxWorldDpvsStatic->smodelVisData[SCENE_VIEW_SUNSHADOW_1] = AllocLoad_raw_byte();
			DB_RegisterPointerTarget( varGfxWorldDpvsStatic->smodelVisData[SCENE_VIEW_SUNSHADOW_1], "u8" );
			varraw_byte = varGfxWorldDpvsStatic->smodelVisData[SCENE_VIEW_SUNSHADOW_1];
			Load_raw_byteArray( true, varGfxWorldDpvsStatic->smodelCount );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varGfxWorldDpvsStatic->smodelVisData[SCENE_VIEW_SUNSHADOW_1], "u8", varGfxWorldDpvsStatic->smodelCount );
		}
	}
	else if ( varGfxWorldDpvsStatic->smodelCount )
	{
		DB_Fail( "GfxWorldDpvsStatic->smodelVisData[SCENE_VIEW_SUNSHADOW_1] is missing" );
	}
	DB_PopStreamPos();
	DB_PushStreamPos( XFILE_BLOCK_RUNTIME );
	if ( varGfxWorldDpvsStatic->surfaceVisData[SCENE_VIEW_CAMERA] )
	{
		if ( DB_IsFollowingPtr( varGfxWorldDpvsStatic->surfaceVisData[SCENE_VIEW_CAMERA] ) )
		{
			varGfxWorldDpvsStatic->surfaceVisData[SCENE_VIEW_CAMERA] = AllocLoad_raw_byte();
			DB_RegisterPointerTarget( varGfxWorldDpvsStatic->surfaceVisData[SCENE_VIEW_CAMERA], "u8" );
			varraw_byte = varGfxWorldDpvsStatic->surfaceVisData[SCENE_VIEW_CAMERA];
			Load_raw_byteArray( true, varGfxWorldDpvsStatic->staticSurfaceCount );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varGfxWorldDpvsStatic->surfaceVisData[SCENE_VIEW_CAMERA], "u8", varGfxWorldDpvsStatic->staticSurfaceCount );
		}
	}
	else if ( varGfxWorldDpvsStatic->staticSurfaceCount )
	{
		DB_Fail( "GfxWorldDpvsStatic->surfaceVisData[SCENE_VIEW_CAMERA] is missing" );
	}
	DB_PopStreamPos();
	DB_PushStreamPos( XFILE_BLOCK_RUNTIME );
	if ( varGfxWorldDpvsStatic->surfaceVisData[SCENE_VIEW_SUNSHADOW_0] )
	{
		if ( DB_IsFollowingPtr( varGfxWorldDpvsStatic->surfaceVisData[SCENE_VIEW_SUNSHADOW_0] ) )
		{
			varGfxWorldDpvsStatic->surfaceVisData[SCENE_VIEW_SUNSHADOW_0] = AllocLoad_raw_byte();
			DB_RegisterPointerTarget( varGfxWorldDpvsStatic->surfaceVisData[SCENE_VIEW_SUNSHADOW_0], "u8" );
			varraw_byte = varGfxWorldDpvsStatic->surfaceVisData[SCENE_VIEW_SUNSHADOW_0];
			Load_raw_byteArray( true, varGfxWorldDpvsStatic->staticSurfaceCount );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varGfxWorldDpvsStatic->surfaceVisData[SCENE_VIEW_SUNSHADOW_0], "u8", varGfxWorldDpvsStatic->staticSurfaceCount );
		}
	}
	else if ( varGfxWorldDpvsStatic->staticSurfaceCount )
	{
		DB_Fail( "GfxWorldDpvsStatic->surfaceVisData[SCENE_VIEW_SUNSHADOW_0] is missing" );
	}
	DB_PopStreamPos();
	DB_PushStreamPos( XFILE_BLOCK_RUNTIME );
	if ( varGfxWorldDpvsStatic->surfaceVisData[SCENE_VIEW_SUNSHADOW_1] )
	{
		if ( DB_IsFollowingPtr( varGfxWorldDpvsStatic->surfaceVisData[SCENE_VIEW_SUNSHADOW_1] ) )
		{
			varGfxWorldDpvsStatic->surfaceVisData[SCENE_VIEW_SUNSHADOW_1] = AllocLoad_raw_byte();
			DB_RegisterPointerTarget( varGfxWorldDpvsStatic->surfaceVisData[SCENE_VIEW_SUNSHADOW_1], "u8" );
			varraw_byte = varGfxWorldDpvsStatic->surfaceVisData[SCENE_VIEW_SUNSHADOW_1];
			Load_raw_byteArray( true, varGfxWorldDpvsStatic->staticSurfaceCount );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varGfxWorldDpvsStatic->surfaceVisData[SCENE_VIEW_SUNSHADOW_1], "u8", varGfxWorldDpvsStatic->staticSurfaceCount );
		}
	}
	else if ( varGfxWorldDpvsStatic->staticSurfaceCount )
	{
		DB_Fail( "GfxWorldDpvsStatic->surfaceVisData[SCENE_VIEW_SUNSHADOW_1] is missing" );
	}
	DB_PopStreamPos();
	DB_PushStreamPos( XFILE_BLOCK_RUNTIME );
	if ( varGfxWorldDpvsStatic->lodData )
	{
		if ( DB_IsFollowingPtr( varGfxWorldDpvsStatic->lodData ) )
		{
			varGfxWorldDpvsStatic->lodData = AllocLoad_raw_uint128();
			DB_RegisterPointerTarget( varGfxWorldDpvsStatic->lodData, "u32" );
			varraw_uint128 = varGfxWorldDpvsStatic->lodData;
			Load_raw_uint128Array( true, varGfxWorldDpvsStatic->smodelVisDataCount * 2 );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varGfxWorldDpvsStatic->lodData, "u32", varGfxWorldDpvsStatic->smodelVisDataCount * 2 );
		}
	}
	else if ( varGfxWorldDpvsStatic->smodelVisDataCount * 2 )
	{
		DB_Fail( "GfxWorldDpvsStatic->lodData is missing" );
	}
	DB_PopStreamPos();
	if ( varGfxWorldDpvsStatic->sortedSurfIndex )
	{
		if ( DB_IsFollowingPtr( varGfxWorldDpvsStatic->sortedSurfIndex ) )
		{
			varGfxWorldDpvsStatic->sortedSurfIndex = AllocLoad_ushort();
			DB_RegisterPointerTarget( varGfxWorldDpvsStatic->sortedSurfIndex, "u16" );
			varushort = varGfxWorldDpvsStatic->sortedSurfIndex;
			Load_ushortArray( true, varGfxWorldDpvsStatic->staticSurfaceCount );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varGfxWorldDpvsStatic->sortedSurfIndex, "u16", varGfxWorldDpvsStatic->staticSurfaceCount );
		}
	}
	else if ( varGfxWorldDpvsStatic->staticSurfaceCount )
	{
		DB_Fail( "GfxWorldDpvsStatic->sortedSurfIndex is missing" );
	}
	if ( varGfxWorldDpvsStatic->smodelInsts )
	{
		if ( DB_IsFollowingPtr( varGfxWorldDpvsStatic->smodelInsts ) )
		{
			varGfxWorldDpvsStatic->smodelInsts = AllocLoad_GfxStaticModelInst();
			DB_RegisterPointerTarget( varGfxWorldDpvsStatic->smodelInsts, "GfxStaticModelInst" );
			varGfxStaticModelInst = varGfxWorldDpvsStatic->smodelInsts;
			Load_GfxStaticModelInstArray( true, varGfxWorldDpvsStatic->smodelCount );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varGfxWorldDpvsStatic->smodelInsts, "GfxStaticModelInst", varGfxWorldDpvsStatic->smodelCount );
		}
	}
	else if ( varGfxWorldDpvsStatic->smodelCount )
	{
		DB_Fail( "GfxWorldDpvsStatic->smodelInsts is missing" );
	}
	if ( varGfxWorldDpvsStatic->surfaces )
	{
		if ( DB_IsFollowingPtr( varGfxWorldDpvsStatic->surfaces ) )
		{
			varGfxWorldDpvsStatic->surfaces = AllocLoad_GfxSurface();
			DB_RegisterPointerTarget( varGfxWorldDpvsStatic->surfaces, "GfxSurface" );
			varGfxSurface = varGfxWorldDpvsStatic->surfaces;
			Load_GfxSurfaceArray( true, varGfxWorld->surfaceCount );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varGfxWorldDpvsStatic->surfaces, "GfxSurface", varGfxWorld->surfaceCount );
		}
	}
	else if ( varGfxWorld->surfaceCount )
	{
		DB_Fail( "GfxWorldDpvsStatic->surfaces is missing" );
	}
	if ( varGfxWorldDpvsStatic->cullGroups )
	{
		if ( DB_IsFollowingPtr( varGfxWorldDpvsStatic->cullGroups ) )
		{
			varGfxWorldDpvsStatic->cullGroups = AllocLoad_GfxCullGroup();
			DB_RegisterPointerTarget( varGfxWorldDpvsStatic->cullGroups, "GfxCullGroup" );
			varGfxCullGroup = varGfxWorldDpvsStatic->cullGroups;
			Load_GfxCullGroupArray( true, varGfxWorld->cullGroupCount );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varGfxWorldDpvsStatic->cullGroups, "GfxCullGroup", varGfxWorld->cullGroupCount );
		}
	}
	else if ( varGfxWorld->cullGroupCount )
	{
		DB_Fail( "GfxWorldDpvsStatic->cullGroups is missing" );
	}
	if ( varGfxWorldDpvsStatic->smodelDrawInsts )
	{
		if ( DB_IsFollowingPtr( varGfxWorldDpvsStatic->smodelDrawInsts ) )
		{
			varGfxWorldDpvsStatic->smodelDrawInsts = AllocLoad_GfxStaticModelDrawInst();
			DB_RegisterPointerTarget( varGfxWorldDpvsStatic->smodelDrawInsts, "GfxStaticModelDrawInst" );
			varGfxStaticModelDrawInst = varGfxWorldDpvsStatic->smodelDrawInsts;
			Load_GfxStaticModelDrawInstArray( true, varGfxWorldDpvsStatic->smodelCount );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varGfxWorldDpvsStatic->smodelDrawInsts, "GfxStaticModelDrawInst", varGfxWorldDpvsStatic->smodelCount );
		}
	}
	else if ( varGfxWorldDpvsStatic->smodelCount )
	{
		DB_Fail( "GfxWorldDpvsStatic->smodelDrawInsts is missing" );
	}
	DB_PushStreamPos( XFILE_BLOCK_RUNTIME );
	if ( varGfxWorldDpvsStatic->surfaceMaterials )
	{
		if ( DB_IsFollowingPtr( varGfxWorldDpvsStatic->surfaceMaterials ) )
		{
			varGfxWorldDpvsStatic->surfaceMaterials = AllocLoad_GfxDrawSurf();
			DB_RegisterPointerTarget( varGfxWorldDpvsStatic->surfaceMaterials, "GfxDrawSurf" );
			varGfxDrawSurf = varGfxWorldDpvsStatic->surfaceMaterials;
			Load_GfxDrawSurfArray( true, varGfxWorldDpvsStatic->staticSurfaceCount );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varGfxWorldDpvsStatic->surfaceMaterials, "GfxDrawSurf", varGfxWorldDpvsStatic->staticSurfaceCount );
		}
	}
	else if ( varGfxWorldDpvsStatic->staticSurfaceCount )
	{
		DB_Fail( "GfxWorldDpvsStatic->surfaceMaterials is missing" );
	}
	DB_PopStreamPos();
	DB_PushStreamPos( XFILE_BLOCK_RUNTIME );
	if ( varGfxWorldDpvsStatic->surfaceCastsSunShadow )
	{
		if ( DB_IsFollowingPtr( varGfxWorldDpvsStatic->surfaceCastsSunShadow ) )
		{
			varGfxWorldDpvsStatic->surfaceCastsSunShadow = AllocLoad_raw_uint128();
			DB_RegisterPointerTarget( varGfxWorldDpvsStatic->surfaceCastsSunShadow, "u32" );
			varraw_uint128 = varGfxWorldDpvsStatic->surfaceCastsSunShadow;
			Load_raw_uint128Array( true, varGfxWorldDpvsStatic->surfaceVisDataCount );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varGfxWorldDpvsStatic->surfaceCastsSunShadow, "u32", varGfxWorldDpvsStatic->surfaceVisDataCount );
		}
	}
	else if ( varGfxWorldDpvsStatic->surfaceVisDataCount )
	{
		DB_Fail( "GfxWorldDpvsStatic->surfaceCastsSunShadow is missing" );
	}
	DB_PopStreamPos();
}

void Load_GfxWorld( bool atStreamStart )
{
	DB_RecursionGuard recursionGuard;
	DB_AssetScope assetScope( ASSET_TYPE_GFXWORLD, varGfxWorld );
	Load_Stream( atStreamStart, varGfxWorld, sizeof( GfxWorld ) );
	DB_PushStreamPos( XFILE_BLOCK_VIRTUAL );
	varXString = &varGfxWorld->name;
	Load_XString( false );
	varXString = &varGfxWorld->baseName;
	Load_XString( false );
	varint = &varGfxWorld->planeCount;
	Load_int( false );
	varint = &varGfxWorld->nodeCount;
	Load_int( false );
	varint = &varGfxWorld->indexCount;
	Load_int( false );
	if ( varGfxWorld->indices )
	{
		if ( DB_IsFollowingPtr( varGfxWorld->indices ) )
		{
			varGfxWorld->indices = AllocLoad_r_index_t();
			DB_RegisterPointerTarget( varGfxWorld->indices, "u16" );
			varr_index_t = varGfxWorld->indices;
			Load_r_index_tArray( true, varGfxWorld->indexCount );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varGfxWorld->indices, "u16", varGfxWorld->indexCount );
		}
	}
	else if ( varGfxWorld->indexCount )
	{
		DB_Fail( "GfxWorld->indices is missing" );
	}
	varint = &varGfxWorld->surfaceCount;
	Load_int( false );
	varint = &varGfxWorld->skySurfCount;
	Load_int( false );
	if ( varGfxWorld->skyStartSurfs )
	{
		if ( DB_IsFollowingPtr( varGfxWorld->skyStartSurfs ) )
		{
			varGfxWorld->skyStartSurfs = AllocLoad_int();
			DB_RegisterPointerTarget( varGfxWorld->skyStartSurfs, "u32" );
			varint = varGfxWorld->skyStartSurfs;
			Load_intArray( true, varGfxWorld->skySurfCount );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varGfxWorld->skyStartSurfs, "u32", varGfxWorld->skySurfCount );
		}
	}
	else if ( varGfxWorld->skySurfCount )
	{
		DB_Fail( "GfxWorld->skyStartSurfs is missing" );
	}
	varGfxImagePtr = &varGfxWorld->skyImage;
	Load_GfxImagePtr( false );
	varXString = &varGfxWorld->skyBoxModel;
	Load_XString( false );
	varuint = &varGfxWorld->vertexCount;
	Load_uint( false );
	varuint = &varGfxWorld->vertexLayerDataSize;
	Load_uint( false );
	varuint = &varGfxWorld->vertexLayerDataCount;
	Load_uint( false );
	varSunLightParseParams = &varGfxWorld->sunParse;
	Load_SunLightParseParams( false );
	if ( varGfxWorld->sunLight )
	{
		if ( DB_IsFollowingPtr( varGfxWorld->sunLight ) )
		{
			varGfxWorld->sunLight = AllocLoad_GfxLight();
			DB_RegisterPointerTarget( varGfxWorld->sunLight, "GfxLight" );
			varGfxLight = varGfxWorld->sunLight;
			Load_GfxLight( true );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varGfxWorld->sunLight, "GfxLight" );
		}
	}
	varvec3_t = &varGfxWorld->sunColorFromBsp;
	Load_vec3_t( false );
	varuint = &varGfxWorld->sunPrimaryLightIndex;
	Load_uint( false );
	varuint = &varGfxWorld->primaryLightCount;
	Load_uint( false );
	varint = &varGfxWorld->cullGroupCount;
	Load_int( false );
	varuint = &varGfxWorld->reflectionProbeCount;
	Load_uint( false );
	if ( varGfxWorld->reflectionProbes )
	{
		if ( DB_IsFollowingPtr( varGfxWorld->reflectionProbes ) )
		{
			varGfxWorld->reflectionProbes = AllocLoad_GfxReflectionProbe();
			DB_RegisterPointerTarget( varGfxWorld->reflectionProbes, "GfxReflectionProbe" );
			varGfxReflectionProbe = varGfxWorld->reflectionProbes;
			Load_GfxReflectionProbeArray( true, varGfxWorld->reflectionProbeCount );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varGfxWorld->reflectionProbes, "GfxReflectionProbe", varGfxWorld->reflectionProbeCount );
		}
	}
	else if ( varGfxWorld->reflectionProbeCount )
	{
		DB_Fail( "GfxWorld->reflectionProbes is missing" );
	}
	DB_PushStreamPos( XFILE_BLOCK_RUNTIME );
	if ( varGfxWorld->reflectionProbeTextures )
	{
		if ( DB_IsFollowingPtr( varGfxWorld->reflectionProbeTextures ) )
		{
			varGfxWorld->reflectionProbeTextures = AllocLoad_GfxRawTexture();
			DB_RegisterPointerTarget( varGfxWorld->reflectionProbeTextures, "GfxRawTexture" );
			varGfxRawTexture = varGfxWorld->reflectionProbeTextures;
			Load_GfxRawTextureArray( true, varGfxWorld->reflectionProbeCount );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varGfxWorld->reflectionProbeTextures, "GfxRawTexture", varGfxWorld->reflectionProbeCount );
		}
	}
	else if ( varGfxWorld->reflectionProbeCount )
	{
		DB_Fail( "GfxWorld->reflectionProbeTextures is missing" );
	}
	DB_PopStreamPos();
	varuint = &varGfxWorld->coronaCount;
	Load_uint( false );
	if ( varGfxWorld->coronas )
	{
		if ( DB_IsFollowingPtr( varGfxWorld->coronas ) )
		{
			varGfxWorld->coronas = AllocLoad_GfxLightCorona();
			DB_RegisterPointerTarget( varGfxWorld->coronas, "GfxLightCorona" );
			varGfxLightCorona = varGfxWorld->coronas;
			Load_GfxLightCoronaArray( true, varGfxWorld->coronaCount );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varGfxWorld->coronas, "GfxLightCorona", varGfxWorld->coronaCount );
		}
	}
	else if ( varGfxWorld->coronaCount )
	{
		DB_Fail( "GfxWorld->coronas is missing" );
	}
	varGfxWorldDpvsPlanes = &varGfxWorld->dpvsPlanes;
	Load_GfxWorldDpvsPlanes( false );
	varint = &varGfxWorld->cellBitsCount;
	Load_int( false );
	if ( varGfxWorld->cells )
	{
		if ( DB_IsFollowingPtr( varGfxWorld->cells ) )
		{
			varGfxWorld->cells = AllocLoad_GfxCell();
			DB_RegisterPointerTarget( varGfxWorld->cells, "GfxCell" );
			varGfxCell = varGfxWorld->cells;
			Load_GfxCellArray( true, varGfxWorld->dpvsPlanes.cellCount );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varGfxWorld->cells, "GfxCell", varGfxWorld->dpvsPlanes.cellCount );
		}
	}
	else if ( varGfxWorld->dpvsPlanes.cellCount )
	{
		DB_Fail( "GfxWorld->cells is missing" );
	}
	varint = &varGfxWorld->lightmapCount;
	Load_int( false );
	if ( varGfxWorld->lightmaps )
	{
		if ( DB_IsFollowingPtr( varGfxWorld->lightmaps ) )
		{
			varGfxWorld->lightmaps = AllocLoad_GfxLightmapArray();
			DB_RegisterPointerTarget( varGfxWorld->lightmaps, "GfxLightmapArray" );
			varGfxLightmapArray = varGfxWorld->lightmaps;
			Load_GfxLightmapArrayArray( true, varGfxWorld->lightmapCount );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varGfxWorld->lightmaps, "GfxLightmapArray", varGfxWorld->lightmapCount );
		}
	}
	else if ( varGfxWorld->lightmapCount )
	{
		DB_Fail( "GfxWorld->lightmaps is missing" );
	}
	varGfxLightGrid = &varGfxWorld->lightGrid;
	Load_GfxLightGrid( false );
	DB_PushStreamPos( XFILE_BLOCK_RUNTIME );
	if ( varGfxWorld->lightmapPrimaryTextures )
	{
		if ( DB_IsFollowingPtr( varGfxWorld->lightmapPrimaryTextures ) )
		{
			varGfxWorld->lightmapPrimaryTextures = AllocLoad_GfxRawTexture();
			DB_RegisterPointerTarget( varGfxWorld->lightmapPrimaryTextures, "GfxRawTexture" );
			varGfxRawTexture = varGfxWorld->lightmapPrimaryTextures;
			Load_GfxRawTextureArray( true, varGfxWorld->lightmapCount );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varGfxWorld->lightmapPrimaryTextures, "GfxRawTexture", varGfxWorld->lightmapCount );
		}
	}
	else if ( varGfxWorld->lightmapCount )
	{
		DB_Fail( "GfxWorld->lightmapPrimaryTextures is missing" );
	}
	DB_PopStreamPos();
	DB_PushStreamPos( XFILE_BLOCK_RUNTIME );
	if ( varGfxWorld->lightmapSecondaryTextures )
	{
		if ( DB_IsFollowingPtr( varGfxWorld->lightmapSecondaryTextures ) )
		{
			varGfxWorld->lightmapSecondaryTextures = AllocLoad_GfxRawTexture();
			DB_RegisterPointerTarget( varGfxWorld->lightmapSecondaryTextures, "GfxRawTexture" );
			varGfxRawTexture = varGfxWorld->lightmapSecondaryTextures;
			Load_GfxRawTextureArray( true, varGfxWorld->lightmapCount );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varGfxWorld->lightmapSecondaryTextures, "GfxRawTexture", varGfxWorld->lightmapCount );
		}
	}
	else if ( varGfxWorld->lightmapCount )
	{
		DB_Fail( "GfxWorld->lightmapSecondaryTextures is missing" );
	}
	DB_PopStreamPos();
	varint = &varGfxWorld->modelCount;
	Load_int( false );
	if ( varGfxWorld->models )
	{
		if ( DB_IsFollowingPtr( varGfxWorld->models ) )
		{
			varGfxWorld->models = AllocLoad_GfxBrushModel();
			DB_RegisterPointerTarget( varGfxWorld->models, "GfxBrushModel" );
			varGfxBrushModel = varGfxWorld->models;
			Load_GfxBrushModelArray( true, varGfxWorld->modelCount );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varGfxWorld->models, "GfxBrushModel", varGfxWorld->modelCount );
		}
	}
	else if ( varGfxWorld->modelCount )
	{
		DB_Fail( "GfxWorld->models is missing" );
	}
	varvec3_t = &varGfxWorld->mins;
	Load_vec3_t( false );
	varvec3_t = &varGfxWorld->maxs;
	Load_vec3_t( false );
	varint = &varGfxWorld->materialMemoryCount;
	Load_int( false );
	if ( varGfxWorld->materialMemory )
	{
		if ( DB_IsFollowingPtr( varGfxWorld->materialMemory ) )
		{
			varGfxWorld->materialMemory = AllocLoad_MaterialMemory();
			DB_RegisterPointerTarget( varGfxWorld->materialMemory, "MaterialMemory" );
			varMaterialMemory = varGfxWorld->materialMemory;
			Load_MaterialMemoryArray( true, varGfxWorld->materialMemoryCount );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varGfxWorld->materialMemory, "MaterialMemory", varGfxWorld->materialMemoryCount );
		}
	}
	else if ( varGfxWorld->materialMemoryCount )
	{
		DB_Fail( "GfxWorld->materialMemory is missing" );
	}
	varGfxWorldVertexData = &varGfxWorld->vd;
	Load_GfxWorldVertexData( false );
	varGfxWorldVertexLayerData = &varGfxWorld->vld;
	Load_GfxWorldVertexLayerData( false );
	varsunflare_t = &varGfxWorld->sun;
	Load_sunflare_t( false );
	varvec4_t = varGfxWorld->outdoorLookupMatrix;
	Load_vec4_tArray( false, 4 );
	varGfxImagePtr = &varGfxWorld->outdoorImage;
	Load_GfxImagePtr( false );
	DB_PushStreamPos( XFILE_BLOCK_RUNTIME );
	if ( varGfxWorld->cellCasterBits )
	{
		if ( DB_IsFollowingPtr( varGfxWorld->cellCasterBits ) )
		{
			varGfxWorld->cellCasterBits = AllocLoad_raw_uint();
			DB_RegisterPointerTarget( varGfxWorld->cellCasterBits, "u32" );
			varraw_uint = varGfxWorld->cellCasterBits;
			Load_raw_uintArray( true, ((varGfxWorld->dpvsPlanes.cellCount + 31) >> 5) * varGfxWorld->dpvsPlanes.cellCount );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varGfxWorld->cellCasterBits, "u32", ((varGfxWorld->dpvsPlanes.cellCount + 31) >> 5) * varGfxWorld->dpvsPlanes.cellCount );
		}
	}
	else if ( ((varGfxWorld->dpvsPlanes.cellCount + 31) >> 5) * varGfxWorld->dpvsPlanes.cellCount )
	{
		DB_Fail( "GfxWorld->cellCasterBits is missing" );
	}
	DB_PopStreamPos();
	DB_PushStreamPos( XFILE_BLOCK_RUNTIME );
	if ( varGfxWorld->sceneDynModel )
	{
		if ( DB_IsFollowingPtr( varGfxWorld->sceneDynModel ) )
		{
			varGfxWorld->sceneDynModel = AllocLoad_GfxSceneDynModel();
			DB_RegisterPointerTarget( varGfxWorld->sceneDynModel, "GfxSceneDynModel" );
			varGfxSceneDynModel = varGfxWorld->sceneDynModel;
			Load_GfxSceneDynModelArray( true, varGfxWorld->dpvsDyn.dynEntClientCount[DYNENT_DRAW_MODEL] );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varGfxWorld->sceneDynModel, "GfxSceneDynModel", varGfxWorld->dpvsDyn.dynEntClientCount[DYNENT_DRAW_MODEL] );
		}
	}
	else if ( varGfxWorld->dpvsDyn.dynEntClientCount[DYNENT_DRAW_MODEL] )
	{
		DB_Fail( "GfxWorld->sceneDynModel is missing" );
	}
	DB_PopStreamPos();
	DB_PushStreamPos( XFILE_BLOCK_RUNTIME );
	if ( varGfxWorld->sceneDynBrush )
	{
		if ( DB_IsFollowingPtr( varGfxWorld->sceneDynBrush ) )
		{
			varGfxWorld->sceneDynBrush = AllocLoad_GfxSceneDynBrush();
			DB_RegisterPointerTarget( varGfxWorld->sceneDynBrush, "GfxSceneDynBrush" );
			varGfxSceneDynBrush = varGfxWorld->sceneDynBrush;
			Load_GfxSceneDynBrushArray( true, varGfxWorld->dpvsDyn.dynEntClientCount[DYNENT_DRAW_BRUSH] );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varGfxWorld->sceneDynBrush, "GfxSceneDynBrush", varGfxWorld->dpvsDyn.dynEntClientCount[DYNENT_DRAW_BRUSH] );
		}
	}
	else if ( varGfxWorld->dpvsDyn.dynEntClientCount[DYNENT_DRAW_BRUSH] )
	{
		DB_Fail( "GfxWorld->sceneDynBrush is missing" );
	}
	DB_PopStreamPos();
	DB_PushStreamPos( XFILE_BLOCK_RUNTIME );
	if ( varGfxWorld->primaryLightEntityShadowVis )
	{
		if ( DB_IsFollowingPtr( varGfxWorld->primaryLightEntityShadowVis ) )
		{
			varGfxWorld->primaryLightEntityShadowVis = AllocLoad_raw_uint();
			DB_RegisterPointerTarget( varGfxWorld->primaryLightEntityShadowVis, "u32" );
			varraw_uint = varGfxWorld->primaryLightEntityShadowVis;
			Load_raw_uintArray( true, (varGfxWorld->primaryLightCount - varGfxWorld->sunPrimaryLightIndex - 1) * 8192 );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varGfxWorld->primaryLightEntityShadowVis, "u32", (varGfxWorld->primaryLightCount - varGfxWorld->sunPrimaryLightIndex - 1) * 8192 );
		}
	}
	else if ( (varGfxWorld->primaryLightCount - varGfxWorld->sunPrimaryLightIndex - 1) * 8192 )
	{
		DB_Fail( "GfxWorld->primaryLightEntityShadowVis is missing" );
	}
	DB_PopStreamPos();
	DB_PushStreamPos( XFILE_BLOCK_RUNTIME );
	if ( varGfxWorld->primaryLightDynEntShadowVis[DYNENT_DRAW_MODEL] )
	{
		if ( DB_IsFollowingPtr( varGfxWorld->primaryLightDynEntShadowVis[DYNENT_DRAW_MODEL] ) )
		{
			varGfxWorld->primaryLightDynEntShadowVis[DYNENT_DRAW_MODEL] = AllocLoad_raw_uint();
			DB_RegisterPointerTarget( varGfxWorld->primaryLightDynEntShadowVis[DYNENT_DRAW_MODEL], "u32" );
			varraw_uint = varGfxWorld->primaryLightDynEntShadowVis[DYNENT_DRAW_MODEL];
			Load_raw_uintArray( true, (varGfxWorld->primaryLightCount - varGfxWorld->sunPrimaryLightIndex - 1) * varGfxWorld->dpvsDyn.dynEntClientCount[DYNENT_DRAW_MODEL] );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varGfxWorld->primaryLightDynEntShadowVis[DYNENT_DRAW_MODEL], "u32", (varGfxWorld->primaryLightCount - varGfxWorld->sunPrimaryLightIndex - 1) * varGfxWorld->dpvsDyn.dynEntClientCount[DYNENT_DRAW_MODEL] );
		}
	}
	else if ( (varGfxWorld->primaryLightCount - varGfxWorld->sunPrimaryLightIndex - 1) * varGfxWorld->dpvsDyn.dynEntClientCount[DYNENT_DRAW_MODEL] )
	{
		DB_Fail( "GfxWorld->primaryLightDynEntShadowVis[DYNENT_DRAW_MODEL] is missing" );
	}
	DB_PopStreamPos();
	DB_PushStreamPos( XFILE_BLOCK_RUNTIME );
	if ( varGfxWorld->primaryLightDynEntShadowVis[DYNENT_DRAW_BRUSH] )
	{
		if ( DB_IsFollowingPtr( varGfxWorld->primaryLightDynEntShadowVis[DYNENT_DRAW_BRUSH] ) )
		{
			varGfxWorld->primaryLightDynEntShadowVis[DYNENT_DRAW_BRUSH] = AllocLoad_raw_uint();
			DB_RegisterPointerTarget( varGfxWorld->primaryLightDynEntShadowVis[DYNENT_DRAW_BRUSH], "u32" );
			varraw_uint = varGfxWorld->primaryLightDynEntShadowVis[DYNENT_DRAW_BRUSH];
			Load_raw_uintArray( true, (varGfxWorld->primaryLightCount - varGfxWorld->sunPrimaryLightIndex - 1) * varGfxWorld->dpvsDyn.dynEntClientCount[DYNENT_DRAW_BRUSH] );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varGfxWorld->primaryLightDynEntShadowVis[DYNENT_DRAW_BRUSH], "u32", (varGfxWorld->primaryLightCount - varGfxWorld->sunPrimaryLightIndex - 1) * varGfxWorld->dpvsDyn.dynEntClientCount[DYNENT_DRAW_BRUSH] );
		}
	}
	else if ( (varGfxWorld->primaryLightCount - varGfxWorld->sunPrimaryLightIndex - 1) * varGfxWorld->dpvsDyn.dynEntClientCount[DYNENT_DRAW_BRUSH] )
	{
		DB_Fail( "GfxWorld->primaryLightDynEntShadowVis[DYNENT_DRAW_BRUSH] is missing" );
	}
	DB_PopStreamPos();
	DB_PushStreamPos( XFILE_BLOCK_RUNTIME );
	if ( varGfxWorld->nonSunPrimaryLightForModelDynEnt )
	{
		if ( DB_IsFollowingPtr( varGfxWorld->nonSunPrimaryLightForModelDynEnt ) )
		{
			varGfxWorld->nonSunPrimaryLightForModelDynEnt = AllocLoad_raw_byte();
			DB_RegisterPointerTarget( varGfxWorld->nonSunPrimaryLightForModelDynEnt, "u8" );
			varraw_byte = varGfxWorld->nonSunPrimaryLightForModelDynEnt;
			Load_raw_byteArray( true, varGfxWorld->dpvsDyn.dynEntClientCount[DYNENT_DRAW_MODEL] );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varGfxWorld->nonSunPrimaryLightForModelDynEnt, "u8", varGfxWorld->dpvsDyn.dynEntClientCount[DYNENT_DRAW_MODEL] );
		}
	}
	else if ( varGfxWorld->dpvsDyn.dynEntClientCount[DYNENT_DRAW_MODEL] )
	{
		DB_Fail( "GfxWorld->nonSunPrimaryLightForModelDynEnt is missing" );
	}
	DB_PopStreamPos();
	if ( varGfxWorld->shadowGeom )
	{
		if ( DB_IsFollowingPtr( varGfxWorld->shadowGeom ) )
		{
			varGfxWorld->shadowGeom = AllocLoad_GfxShadowGeometry();
			DB_RegisterPointerTarget( varGfxWorld->shadowGeom, "GfxShadowGeometry" );
			varGfxShadowGeometry = varGfxWorld->shadowGeom;
			Load_GfxShadowGeometryArray( true, varGfxWorld->primaryLightCount );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varGfxWorld->shadowGeom, "GfxShadowGeometry", varGfxWorld->primaryLightCount );
		}
	}
	else if ( varGfxWorld->primaryLightCount )
	{
		DB_Fail( "GfxWorld->shadowGeom is missing" );
	}
	if ( varGfxWorld->lightRegion )
	{
		if ( DB_IsFollowingPtr( varGfxWorld->lightRegion ) )
		{
			varGfxWorld->lightRegion = AllocLoad_GfxLightRegion();
			DB_RegisterPointerTarget( varGfxWorld->lightRegion, "GfxLightRegion" );
			varGfxLightRegion = varGfxWorld->lightRegion;
			Load_GfxLightRegionArray( true, varGfxWorld->primaryLightCount );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varGfxWorld->lightRegion, "GfxLightRegion", varGfxWorld->primaryLightCount );
		}
	}
	else if ( varGfxWorld->primaryLightCount )
	{
		DB_Fail( "GfxWorld->lightRegion is missing" );
	}
	varGfxWorldDpvsStatic = &varGfxWorld->dpvs;
	Load_GfxWorldDpvsStatic( false );
	varGfxWorldDpvsDynamic = &varGfxWorld->dpvsDyn;
	Load_GfxWorldDpvsDynamic( false );
	varuint = &varGfxWorld->worldLodChainCount;
	Load_uint( false );
	if ( varGfxWorld->worldLodChains )
	{
		if ( DB_IsFollowingPtr( varGfxWorld->worldLodChains ) )
		{
			varGfxWorld->worldLodChains = AllocLoad_GfxWorldLodChain();
			DB_RegisterPointerTarget( varGfxWorld->worldLodChains, "GfxWorldLodChain" );
			varGfxWorldLodChain = varGfxWorld->worldLodChains;
			Load_GfxWorldLodChainArray( true, varGfxWorld->worldLodChainCount );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varGfxWorld->worldLodChains, "GfxWorldLodChain", varGfxWorld->worldLodChainCount );
		}
	}
	else if ( varGfxWorld->worldLodChainCount )
	{
		DB_Fail( "GfxWorld->worldLodChains is missing" );
	}
	varuint = &varGfxWorld->worldLodInfoCount;
	Load_uint( false );
	if ( varGfxWorld->worldLodInfos )
	{
		if ( DB_IsFollowingPtr( varGfxWorld->worldLodInfos ) )
		{
			varGfxWorld->worldLodInfos = AllocLoad_GfxWorldLodInfo();
			DB_RegisterPointerTarget( varGfxWorld->worldLodInfos, "GfxWorldLodInfo" );
			varGfxWorldLodInfo = varGfxWorld->worldLodInfos;
			Load_GfxWorldLodInfoArray( true, varGfxWorld->worldLodInfoCount );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varGfxWorld->worldLodInfos, "GfxWorldLodInfo", varGfxWorld->worldLodInfoCount );
		}
	}
	else if ( varGfxWorld->worldLodInfoCount )
	{
		DB_Fail( "GfxWorld->worldLodInfos is missing" );
	}
	varuint = &varGfxWorld->worldLodSurfaceCount;
	Load_uint( false );
	if ( varGfxWorld->worldLodSurfaces )
	{
		if ( DB_IsFollowingPtr( varGfxWorld->worldLodSurfaces ) )
		{
			varGfxWorld->worldLodSurfaces = AllocLoad_uint();
			DB_RegisterPointerTarget( varGfxWorld->worldLodSurfaces, "u32" );
			varuint = varGfxWorld->worldLodSurfaces;
			Load_uintArray( true, varGfxWorld->worldLodSurfaceCount );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varGfxWorld->worldLodSurfaces, "u32", varGfxWorld->worldLodSurfaceCount );
		}
	}
	else if ( varGfxWorld->worldLodSurfaceCount )
	{
		DB_Fail( "GfxWorld->worldLodSurfaces is missing" );
	}
	varfloat = &varGfxWorld->waterDirection;
	Load_float( false );
	varGfxWaterBuffer = varGfxWorld->waterBuffers;
	Load_GfxWaterBufferArray( false, 2 );
	varMaterialHandle = &varGfxWorld->waterMaterial;
	Load_MaterialHandle( false );
	DB_PopStreamPos();
}

void Load_GfxWorldPtr( bool atStreamStart )
{
	DB_RecursionGuard recursionGuard;
	Load_Stream( atStreamStart, varGfxWorldPtr, sizeof( GfxWorld * ) );
	DB_PushStreamPos( XFILE_BLOCK_TEMP );
	if ( *varGfxWorldPtr )
	{
		if ( DB_IsFollowingPtr( *varGfxWorldPtr ) || DB_IsInsertedPtr( *varGfxWorldPtr ) )
		{
			const bool isInserted = DB_IsInsertedPtr( *varGfxWorldPtr );
			*varGfxWorldPtr = AllocLoad_GfxWorld();
			varGfxWorld = *varGfxWorldPtr;
			if ( isInserted )
			{
				void **insertSlot = DB_InsertPointer();
				*insertSlot = const_cast< void * >( reinterpret_cast< const void * >( *varGfxWorldPtr ) );
				DB_RegisterAliasSlot( insertSlot, "GfxWorld" );
			}
			else
			{
				DB_RegisterAliasSlot( const_cast< void ** >( reinterpret_cast< const void *const * >( &*varGfxWorldPtr ) ), "GfxWorld" );
			}
			Load_GfxWorld( true );
		}
		else
		{
			DB_ConvertOffsetToAliasT( *varGfxWorldPtr, "GfxWorld" );
		}
	}
	DB_PopStreamPos();
}

void Load_StaticModelIndex( bool atStreamStart )
{
	DB_RegisterPointerTarget( varStaticModelIndex, "u16" );
	Load_Stream( atStreamStart, varStaticModelIndex, sizeof( StaticModelIndex ) );
	varushort = varStaticModelIndex;
	Load_ushort( false );
}

void Load_GfxLightGridEntry( bool atStreamStart )
{
	Load_Stream( atStreamStart, varGfxLightGridEntry, sizeof( GfxLightGridEntry ) );
	varushort = &varGfxLightGridEntry->colorsIndex;
	Load_ushort( false );
}

void Load_srfTriangles_t( bool atStreamStart )
{
	Load_Stream( atStreamStart, varsrfTriangles_t, sizeof( srfTriangles_t ) );
	varint = &varsrfTriangles_t->vertexLayerData;
	Load_int( false );
	varint = &varsrfTriangles_t->firstVertex;
	Load_int( false );
	varUnsignedShort = &varsrfTriangles_t->vertexCount;
	Load_UnsignedShort( false );
	varUnsignedShort = &varsrfTriangles_t->triCount;
	Load_UnsignedShort( false );
	varint = &varsrfTriangles_t->baseIndex;
	Load_int( false );
	varint = &varsrfTriangles_t->minsIndex;
	Load_int( false );
}

void Load_GfxStaticModelInst( bool atStreamStart )
{
	Load_Stream( atStreamStart, varGfxStaticModelInst, sizeof( GfxStaticModelInst ) );
	varvec3_t = &varGfxStaticModelInst->mins;
	Load_vec3_t( false );
	varvec3_t = &varGfxStaticModelInst->maxs;
	Load_vec3_t( false );
}

void Load_GfxStaticModelInstArray( bool atStreamStart, int count )
{
	GfxStaticModelInst *var;
	int i;
	Load_StreamArray( atStreamStart, varGfxStaticModelInst, count, sizeof( GfxStaticModelInst ) );
	var = varGfxStaticModelInst;
	for ( i = 0; i < count; ++i )
	{
		varGfxStaticModelInst = var;
		Load_GfxStaticModelInst( false );
		++var;
	}
}

void Load_DpvsPlane( bool atStreamStart )
{
	DB_RegisterPointerTarget( varDpvsPlane, "DpvsPlane" );
	Load_Stream( atStreamStart, varDpvsPlane, sizeof( DpvsPlane ) );
	varvec4_t = &varDpvsPlane->coeffs;
	Load_vec4_t( false );
}

void Load_StaticModelIndexArray( bool atStreamStart, int count )
{
	StaticModelIndex *var;
	int i;
	Load_StreamArray( atStreamStart, varStaticModelIndex, count, sizeof( StaticModelIndex ) );
	for ( i = 0; i < count; ++i )
	{
		DB_RegisterPointerTarget( &varStaticModelIndex[i], "u16" );
	}
	var = varStaticModelIndex;
	for ( i = 0; i < count; ++i )
	{
		varStaticModelIndex = var;
		Load_StaticModelIndex( false );
		++var;
	}
}

StaticModelIndex * AllocLoad_StaticModelIndex()
{
	return reinterpret_cast< StaticModelIndex * >( DB_AllocStreamPos( 1 ) );
}

void Load_GfxAabbTree( bool atStreamStart )
{
	DB_RecursionGuard recursionGuard;
	Load_Stream( atStreamStart, varGfxAabbTree, sizeof( GfxAabbTree ) );
	varvec3_t = &varGfxAabbTree->mins;
	Load_vec3_t( false );
	varvec3_t = &varGfxAabbTree->maxs;
	Load_vec3_t( false );
	varushort = &varGfxAabbTree->childCount;
	Load_ushort( false );
	varushort = &varGfxAabbTree->surfaceCount;
	Load_ushort( false );
	varushort = &varGfxAabbTree->startSurfIndex;
	Load_ushort( false );
	varushort = &varGfxAabbTree->smodelIndexCount;
	Load_ushort( false );
	if ( varGfxAabbTree->smodelIndexes )
	{
		if ( DB_IsFollowingPtr( varGfxAabbTree->smodelIndexes ) )
		{
			varGfxAabbTree->smodelIndexes = AllocLoad_StaticModelIndex();
			DB_RegisterPointerTarget( varGfxAabbTree->smodelIndexes, "u16" );
			varStaticModelIndex = varGfxAabbTree->smodelIndexes;
			Load_StaticModelIndexArray( true, varGfxAabbTree->smodelIndexCount );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varGfxAabbTree->smodelIndexes, "u16", varGfxAabbTree->smodelIndexCount );
		}
	}
	else if ( varGfxAabbTree->smodelIndexCount )
	{
		DB_Fail( "GfxAabbTree->smodelIndexes is missing" );
	}
	varint = &varGfxAabbTree->childrenOffset;
	Load_int( false );
}

void Load_GfxAabbTreeArray( bool atStreamStart, int count )
{
	GfxAabbTree *var;
	int i;
	Load_StreamArray( atStreamStart, varGfxAabbTree, count, sizeof( GfxAabbTree ) );
	var = varGfxAabbTree;
	for ( i = 0; i < count; ++i )
	{
		varGfxAabbTree = var;
		Load_GfxAabbTree( false );
		++var;
	}
}

GfxCell * AllocLoad_GfxCell()
{
	return reinterpret_cast< GfxCell * >( DB_AllocStreamPos( 3 ) );
}

void Load_GfxPortal( bool atStreamStart )
{
	DB_RecursionGuard recursionGuard;
	Load_Stream( atStreamStart, varGfxPortal, sizeof( GfxPortal ) );
	varDpvsPlane = &varGfxPortal->plane;
	Load_DpvsPlane( false );
	if ( varGfxPortal->cell )
	{
		if ( DB_IsFollowingPtr( varGfxPortal->cell ) )
		{
			varGfxPortal->cell = AllocLoad_GfxCell();
			DB_RegisterPointerTarget( varGfxPortal->cell, "GfxCell" );
			varGfxCell = varGfxPortal->cell;
			Load_GfxCell( true );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varGfxPortal->cell, "GfxCell" );
		}
	}
	if ( varGfxPortal->vertices )
	{
		if ( DB_IsFollowingPtr( varGfxPortal->vertices ) )
		{
			varGfxPortal->vertices = AllocLoad_vec3_t();
			DB_RegisterPointerTarget( varGfxPortal->vertices, "vec3_t" );
			varvec3_t = varGfxPortal->vertices;
			Load_vec3_tArray( true, varGfxPortal->vertexCount );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varGfxPortal->vertices, "vec3_t", varGfxPortal->vertexCount );
		}
	}
	else if ( varGfxPortal->vertexCount )
	{
		DB_Fail( "GfxPortal->vertices is missing" );
	}
	varvec3_t = varGfxPortal->hullAxis;
	Load_vec3_tArray( false, 2 );
}

void Load_GfxPortalArray( bool atStreamStart, int count )
{
	GfxPortal *var;
	int i;
	Load_StreamArray( atStreamStart, varGfxPortal, count, sizeof( GfxPortal ) );
	var = varGfxPortal;
	for ( i = 0; i < count; ++i )
	{
		varGfxPortal = var;
		Load_GfxPortal( false );
		++var;
	}
}

void Load_GfxCullGroup( bool atStreamStart )
{
	DB_RegisterPointerTarget( varGfxCullGroup, "GfxCullGroup" );
	Load_Stream( atStreamStart, varGfxCullGroup, sizeof( GfxCullGroup ) );
	varvec3_t = &varGfxCullGroup->mins;
	Load_vec3_t( false );
	varvec3_t = &varGfxCullGroup->maxs;
	Load_vec3_t( false );
	varint = &varGfxCullGroup->surfaceCount;
	Load_int( false );
	varint = &varGfxCullGroup->startSurfIndex;
	Load_int( false );
}

void Load_GfxCullGroupArray( bool atStreamStart, int count )
{
	GfxCullGroup *var;
	int i;
	Load_StreamArray( atStreamStart, varGfxCullGroup, count, sizeof( GfxCullGroup ) );
	for ( i = 0; i < count; ++i )
	{
		DB_RegisterPointerTarget( &varGfxCullGroup[i], "GfxCullGroup" );
	}
	var = varGfxCullGroup;
	for ( i = 0; i < count; ++i )
	{
		varGfxCullGroup = var;
		Load_GfxCullGroup( false );
		++var;
	}
}

void Load_SunLightParseParams( bool atStreamStart )
{
	Load_Stream( atStreamStart, varSunLightParseParams, sizeof( SunLightParseParams ) );
	varfloat = &varSunLightParseParams->ambientScale;
	Load_float( false );
	varvec3_t = &varSunLightParseParams->ambientColor;
	Load_vec3_t( false );
	varfloat = &varSunLightParseParams->diffuseFraction;
	Load_float( false );
	varfloat = &varSunLightParseParams->sunLight;
	Load_float( false );
	varvec3_t = &varSunLightParseParams->sunColor;
	Load_vec3_t( false );
	varvec3_t = &varSunLightParseParams->diffuseColor;
	Load_vec3_t( false );
	varvec3_t = &varSunLightParseParams->angles;
	Load_vec3_t( false );
	varfloat = &varSunLightParseParams->treeScatterIntensity;
	Load_float( false );
	varfloat = &varSunLightParseParams->treeScatterAmount;
	Load_float( false );
}

void Load_GfxLightGridEntryArray( bool atStreamStart, int count )
{
	GfxLightGridEntry *var;
	int i;
	Load_StreamArray( atStreamStart, varGfxLightGridEntry, count, sizeof( GfxLightGridEntry ) );
	var = varGfxLightGridEntry;
	for ( i = 0; i < count; ++i )
	{
		varGfxLightGridEntry = var;
		Load_GfxLightGridEntry( false );
		++var;
	}
}

void Load_GfxVertexBuffer( bool atStreamStart )
{
	Load_Stream( atStreamStart, varGfxVertexBuffer, sizeof( GfxVertexBuffer ) );
}

void Load_GfxWorldVertexData( bool atStreamStart )
{
	DB_RecursionGuard recursionGuard;
	Load_Stream( atStreamStart, varGfxWorldVertexData, sizeof( GfxWorldVertexData ) );
	if ( varGfxWorldVertexData->vertices )
	{
		if ( DB_IsFollowingPtr( varGfxWorldVertexData->vertices ) )
		{
			varGfxWorldVertexData->vertices = AllocLoad_GfxWorldVertex0();
			DB_RegisterPointerTarget( varGfxWorldVertexData->vertices, "GfxWorldVertex" );
			varGfxWorldVertex0 = varGfxWorldVertexData->vertices;
			Load_GfxWorldVertex0Array( true, varGfxWorld->vertexCount );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varGfxWorldVertexData->vertices, "GfxWorldVertex", varGfxWorld->vertexCount );
		}
	}
	else if ( varGfxWorld->vertexCount )
	{
		DB_Fail( "GfxWorldVertexData->vertices is missing" );
	}
	varGfxVertexBuffer = &varGfxWorldVertexData->worldVb;
	Load_GfxVertexBuffer( false );
}

void Load_GfxWorldVertexLayerData( bool atStreamStart )
{
	DB_RecursionGuard recursionGuard;
	Load_Stream( atStreamStart, varGfxWorldVertexLayerData, sizeof( GfxWorldVertexLayerData ) );
	if ( varGfxWorldVertexLayerData->data )
	{
		if ( DB_IsFollowingPtr( varGfxWorldVertexLayerData->data ) )
		{
			varGfxWorldVertexLayerData->data = AllocLoad_byte();
			DB_RegisterPointerTarget( varGfxWorldVertexLayerData->data, "u8" );
			varbyte = varGfxWorldVertexLayerData->data;
			Load_byteArray( true, varGfxWorld->vertexLayerDataSize );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varGfxWorldVertexLayerData->data, "u8", varGfxWorld->vertexLayerDataSize );
		}
	}
	else if ( varGfxWorld->vertexLayerDataSize )
	{
		DB_Fail( "GfxWorldVertexLayerData->data is missing" );
	}
	varGfxVertexBuffer = &varGfxWorldVertexLayerData->layerVb;
	Load_GfxVertexBuffer( false );
}

GfxLightGridEntry * AllocLoad_GfxLightGridEntry()
{
	return reinterpret_cast< GfxLightGridEntry * >( DB_AllocStreamPos( 3 ) );
}

GfxLightGridColors * AllocLoad_GfxLightGridColors()
{
	return reinterpret_cast< GfxLightGridColors * >( DB_AllocStreamPos( 3 ) );
}

void Load_GfxLightGridColorsArray( bool atStreamStart, int count )
{
	Load_StreamArray( atStreamStart, varGfxLightGridColors, count, sizeof( GfxLightGridColors ) );
}

void Load_GfxLightGrid( bool atStreamStart )
{
	DB_RecursionGuard recursionGuard;
	Load_Stream( atStreamStart, varGfxLightGrid, sizeof( GfxLightGrid ) );
	varuint = &varGfxLightGrid->sunPrimaryLightIndex;
	Load_uint( false );
	varushort = varGfxLightGrid->mins;
	Load_ushortArray( false, 3 );
	varushort = varGfxLightGrid->maxs;
	Load_ushortArray( false, 3 );
	varuint = &varGfxLightGrid->rowAxis;
	Load_uint( false );
	varuint = &varGfxLightGrid->colAxis;
	Load_uint( false );
	DB_CheckIndex( varGfxLightGrid->rowAxis, std::size( varGfxLightGrid->maxs ) );
	DB_CheckIndex( varGfxLightGrid->rowAxis, std::size( varGfxLightGrid->mins ) );
	if ( varGfxLightGrid->rowDataStart )
	{
		if ( DB_IsFollowingPtr( varGfxLightGrid->rowDataStart ) )
		{
			varGfxLightGrid->rowDataStart = AllocLoad_ushort();
			DB_RegisterPointerTarget( varGfxLightGrid->rowDataStart, "u16" );
			varushort = varGfxLightGrid->rowDataStart;
			Load_ushortArray( true, varGfxLightGrid->maxs[varGfxLightGrid->rowAxis] - varGfxLightGrid->mins[varGfxLightGrid->rowAxis] + 1 );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varGfxLightGrid->rowDataStart, "u16", varGfxLightGrid->maxs[varGfxLightGrid->rowAxis] - varGfxLightGrid->mins[varGfxLightGrid->rowAxis] + 1 );
		}
	}
	else if ( varGfxLightGrid->maxs[varGfxLightGrid->rowAxis] - varGfxLightGrid->mins[varGfxLightGrid->rowAxis] + 1 )
	{
		DB_Fail( "GfxLightGrid->rowDataStart is missing" );
	}
	varuint = &varGfxLightGrid->rawRowDataSize;
	Load_uint( false );
	if ( varGfxLightGrid->rawRowData )
	{
		if ( DB_IsFollowingPtr( varGfxLightGrid->rawRowData ) )
		{
			varGfxLightGrid->rawRowData = AllocLoad_byte();
			DB_RegisterPointerTarget( varGfxLightGrid->rawRowData, "u8" );
			varbyte = varGfxLightGrid->rawRowData;
			Load_byteArray( true, varGfxLightGrid->rawRowDataSize );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varGfxLightGrid->rawRowData, "u8", varGfxLightGrid->rawRowDataSize );
		}
	}
	else if ( varGfxLightGrid->rawRowDataSize )
	{
		DB_Fail( "GfxLightGrid->rawRowData is missing" );
	}
	varuint = &varGfxLightGrid->entryCount;
	Load_uint( false );
	if ( varGfxLightGrid->entries )
	{
		if ( DB_IsFollowingPtr( varGfxLightGrid->entries ) )
		{
			varGfxLightGrid->entries = AllocLoad_GfxLightGridEntry();
			DB_RegisterPointerTarget( varGfxLightGrid->entries, "GfxLightGridEntry" );
			varGfxLightGridEntry = varGfxLightGrid->entries;
			Load_GfxLightGridEntryArray( true, varGfxLightGrid->entryCount );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varGfxLightGrid->entries, "GfxLightGridEntry", varGfxLightGrid->entryCount );
		}
	}
	else if ( varGfxLightGrid->entryCount )
	{
		DB_Fail( "GfxLightGrid->entries is missing" );
	}
	varuint = &varGfxLightGrid->colorCount;
	Load_uint( false );
	if ( varGfxLightGrid->colors )
	{
		if ( DB_IsFollowingPtr( varGfxLightGrid->colors ) )
		{
			varGfxLightGrid->colors = AllocLoad_GfxLightGridColors();
			DB_RegisterPointerTarget( varGfxLightGrid->colors, "GfxLightGridColors" );
			varGfxLightGridColors = varGfxLightGrid->colors;
			Load_GfxLightGridColorsArray( true, varGfxLightGrid->colorCount );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varGfxLightGrid->colors, "GfxLightGridColors", varGfxLightGrid->colorCount );
		}
	}
	else if ( varGfxLightGrid->colorCount )
	{
		DB_Fail( "GfxLightGrid->colors is missing" );
	}
}

void Load_GfxShadowGeometry( bool atStreamStart )
{
	DB_RecursionGuard recursionGuard;
	Load_Stream( atStreamStart, varGfxShadowGeometry, sizeof( GfxShadowGeometry ) );
	varushort = &varGfxShadowGeometry->surfaceCount;
	Load_ushort( false );
	varushort = &varGfxShadowGeometry->smodelCount;
	Load_ushort( false );
	if ( varGfxShadowGeometry->sortedSurfIndex )
	{
		if ( DB_IsFollowingPtr( varGfxShadowGeometry->sortedSurfIndex ) )
		{
			varGfxShadowGeometry->sortedSurfIndex = AllocLoad_ushort();
			DB_RegisterPointerTarget( varGfxShadowGeometry->sortedSurfIndex, "u16" );
			varushort = varGfxShadowGeometry->sortedSurfIndex;
			Load_ushortArray( true, varGfxShadowGeometry->surfaceCount );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varGfxShadowGeometry->sortedSurfIndex, "u16", varGfxShadowGeometry->surfaceCount );
		}
	}
	else if ( varGfxShadowGeometry->surfaceCount )
	{
		DB_Fail( "GfxShadowGeometry->sortedSurfIndex is missing" );
	}
	if ( varGfxShadowGeometry->smodelIndex )
	{
		if ( DB_IsFollowingPtr( varGfxShadowGeometry->smodelIndex ) )
		{
			varGfxShadowGeometry->smodelIndex = AllocLoad_ushort();
			DB_RegisterPointerTarget( varGfxShadowGeometry->smodelIndex, "u16" );
			varushort = varGfxShadowGeometry->smodelIndex;
			Load_ushortArray( true, varGfxShadowGeometry->smodelCount );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varGfxShadowGeometry->smodelIndex, "u16", varGfxShadowGeometry->smodelCount );
		}
	}
	else if ( varGfxShadowGeometry->smodelCount )
	{
		DB_Fail( "GfxShadowGeometry->smodelIndex is missing" );
	}
}

void Load_GfxShadowGeometryArray( bool atStreamStart, int count )
{
	GfxShadowGeometry *var;
	int i;
	Load_StreamArray( atStreamStart, varGfxShadowGeometry, count, sizeof( GfxShadowGeometry ) );
	var = varGfxShadowGeometry;
	for ( i = 0; i < count; ++i )
	{
		varGfxShadowGeometry = var;
		Load_GfxShadowGeometry( false );
		++var;
	}
}

void Load_GfxWaterBuffer( bool atStreamStart )
{
	DB_RecursionGuard recursionGuard;
	Load_Stream( atStreamStart, varGfxWaterBuffer, sizeof( GfxWaterBuffer ) );
	varuint = &varGfxWaterBuffer->bufferSize;
	Load_uint( false );
	if ( varGfxWaterBuffer->buffer )
	{
		if ( DB_IsFollowingPtr( varGfxWaterBuffer->buffer ) )
		{
			varGfxWaterBuffer->buffer = AllocLoad_vec4_t();
			DB_RegisterPointerTarget( varGfxWaterBuffer->buffer, "vec4_t" );
			varvec4_t = varGfxWaterBuffer->buffer;
			Load_vec4_tArray( true, varGfxWaterBuffer->bufferSize >> 4 );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varGfxWaterBuffer->buffer, "vec4_t", varGfxWaterBuffer->bufferSize >> 4 );
		}
	}
	else if ( varGfxWaterBuffer->bufferSize >> 4 )
	{
		DB_Fail( "GfxWaterBuffer->buffer is missing" );
	}
}

void Load_GfxWaterBufferArray( bool atStreamStart, int count )
{
	GfxWaterBuffer *var;
	int i;
	Load_StreamArray( atStreamStart, varGfxWaterBuffer, count, sizeof( GfxWaterBuffer ) );
	var = varGfxWaterBuffer;
	for ( i = 0; i < count; ++i )
	{
		varGfxWaterBuffer = var;
		Load_GfxWaterBuffer( false );
		++var;
	}
}

void Load_GfxWorldLodChain( bool atStreamStart )
{
	Load_Stream( atStreamStart, varGfxWorldLodChain, sizeof( GfxWorldLodChain ) );
	varvec3_t = &varGfxWorldLodChain->origin;
	Load_vec3_t( false );
	varfloat = &varGfxWorldLodChain->lastDist;
	Load_float( false );
	varuint = &varGfxWorldLodChain->firstLodInfo;
	Load_uint( false );
	varushort = &varGfxWorldLodChain->lodInfoCount;
	Load_ushort( false );
}

void Load_GfxWorldLodChainArray( bool atStreamStart, int count )
{
	GfxWorldLodChain *var;
	int i;
	Load_StreamArray( atStreamStart, varGfxWorldLodChain, count, sizeof( GfxWorldLodChain ) );
	var = varGfxWorldLodChain;
	for ( i = 0; i < count; ++i )
	{
		varGfxWorldLodChain = var;
		Load_GfxWorldLodChain( false );
		++var;
	}
}

void Load_GfxWorldLodInfo( bool atStreamStart )
{
	Load_Stream( atStreamStart, varGfxWorldLodInfo, sizeof( GfxWorldLodInfo ) );
	varfloat = &varGfxWorldLodInfo->dist;
	Load_float( false );
	varuint = &varGfxWorldLodInfo->firstSurf;
	Load_uint( false );
	varushort = &varGfxWorldLodInfo->surfCount;
	Load_ushort( false );
}

void Load_GfxWorldLodInfoArray( bool atStreamStart, int count )
{
	GfxWorldLodInfo *var;
	int i;
	Load_StreamArray( atStreamStart, varGfxWorldLodInfo, count, sizeof( GfxWorldLodInfo ) );
	var = varGfxWorldLodInfo;
	for ( i = 0; i < count; ++i )
	{
		varGfxWorldLodInfo = var;
		Load_GfxWorldLodInfo( false );
		++var;
	}
}

void Load_GfxLightCorona( bool atStreamStart )
{
	Load_Stream( atStreamStart, varGfxLightCorona, sizeof( GfxCorona ) );
	varvec3_t = &varGfxLightCorona->origin;
	Load_vec3_t( false );
	varfloat = &varGfxLightCorona->size;
	Load_float( false );
	varvec3_t = &varGfxLightCorona->color;
	Load_vec3_t( false );
	varfloat = &varGfxLightCorona->intensity;
	Load_float( false );
}

void Load_GfxLightCoronaArray( bool atStreamStart, int count )
{
	GfxCorona *var;
	int i;
	Load_StreamArray( atStreamStart, varGfxLightCorona, count, sizeof( GfxCorona ) );
	var = varGfxLightCorona;
	for ( i = 0; i < count; ++i )
	{
		varGfxLightCorona = var;
		Load_GfxLightCorona( false );
		++var;
	}
}

void Load_GfxLightRegionAxis( bool atStreamStart )
{
	Load_Stream( atStreamStart, varGfxLightRegionAxis, sizeof( GfxLightRegionAxis ) );
	varvec3_t = &varGfxLightRegionAxis->dir;
	Load_vec3_t( false );
	varfloat = &varGfxLightRegionAxis->midPoint;
	Load_float( false );
	varfloat = &varGfxLightRegionAxis->halfSize;
	Load_float( false );
}

void Load_GfxLightRegionAxisArray( bool atStreamStart, int count )
{
	GfxLightRegionAxis *var;
	int i;
	Load_StreamArray( atStreamStart, varGfxLightRegionAxis, count, sizeof( GfxLightRegionAxis ) );
	var = varGfxLightRegionAxis;
	for ( i = 0; i < count; ++i )
	{
		varGfxLightRegionAxis = var;
		Load_GfxLightRegionAxis( false );
		++var;
	}
}

GfxLightRegionAxis * AllocLoad_GfxLightRegionAxis()
{
	return reinterpret_cast< GfxLightRegionAxis * >( DB_AllocStreamPos( 3 ) );
}

void Load_GfxLightRegionHull( bool atStreamStart )
{
	DB_RecursionGuard recursionGuard;
	Load_Stream( atStreamStart, varGfxLightRegionHull, sizeof( GfxLightRegionHull ) );
	varfloat = varGfxLightRegionHull->kdopMidPoint;
	Load_floatArray( false, 9 );
	varfloat = varGfxLightRegionHull->kdopHalfSize;
	Load_floatArray( false, 9 );
	varuint = &varGfxLightRegionHull->axisCount;
	Load_uint( false );
	if ( varGfxLightRegionHull->axis )
	{
		if ( DB_IsFollowingPtr( varGfxLightRegionHull->axis ) )
		{
			varGfxLightRegionHull->axis = AllocLoad_GfxLightRegionAxis();
			DB_RegisterPointerTarget( varGfxLightRegionHull->axis, "GfxLightRegionAxis" );
			varGfxLightRegionAxis = varGfxLightRegionHull->axis;
			Load_GfxLightRegionAxisArray( true, varGfxLightRegionHull->axisCount );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varGfxLightRegionHull->axis, "GfxLightRegionAxis", varGfxLightRegionHull->axisCount );
		}
	}
	else if ( varGfxLightRegionHull->axisCount )
	{
		DB_Fail( "GfxLightRegionHull->axis is missing" );
	}
}

void Load_GfxLightRegionHullArray( bool atStreamStart, int count )
{
	GfxLightRegionHull *var;
	int i;
	Load_StreamArray( atStreamStart, varGfxLightRegionHull, count, sizeof( GfxLightRegionHull ) );
	var = varGfxLightRegionHull;
	for ( i = 0; i < count; ++i )
	{
		varGfxLightRegionHull = var;
		Load_GfxLightRegionHull( false );
		++var;
	}
}

GfxLightRegionHull * AllocLoad_GfxLightRegionHull()
{
	return reinterpret_cast< GfxLightRegionHull * >( DB_AllocStreamPos( 3 ) );
}

void Load_GfxLightRegion( bool atStreamStart )
{
	DB_RecursionGuard recursionGuard;
	Load_Stream( atStreamStart, varGfxLightRegion, sizeof( GfxLightRegion ) );
	varuint = &varGfxLightRegion->hullCount;
	Load_uint( false );
	if ( varGfxLightRegion->hulls )
	{
		if ( DB_IsFollowingPtr( varGfxLightRegion->hulls ) )
		{
			varGfxLightRegion->hulls = AllocLoad_GfxLightRegionHull();
			DB_RegisterPointerTarget( varGfxLightRegion->hulls, "GfxLightRegionHull" );
			varGfxLightRegionHull = varGfxLightRegion->hulls;
			Load_GfxLightRegionHullArray( true, varGfxLightRegion->hullCount );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varGfxLightRegion->hulls, "GfxLightRegionHull", varGfxLightRegion->hullCount );
		}
	}
	else if ( varGfxLightRegion->hullCount )
	{
		DB_Fail( "GfxLightRegion->hulls is missing" );
	}
}

void Load_GfxLightRegionArray( bool atStreamStart, int count )
{
	GfxLightRegion *var;
	int i;
	Load_StreamArray( atStreamStart, varGfxLightRegion, count, sizeof( GfxLightRegion ) );
	var = varGfxLightRegion;
	for ( i = 0; i < count; ++i )
	{
		varGfxLightRegion = var;
		Load_GfxLightRegion( false );
		++var;
	}
}

void Load_GfxWorldDpvsDynamic( bool atStreamStart )
{
	DB_RecursionGuard recursionGuard;
	Load_Stream( atStreamStart, varGfxWorldDpvsDynamic, sizeof( GfxWorldDpvsDynamic ) );
	varuint = &varGfxWorldDpvsDynamic->dynEntClientWordCount[DYNENT_DRAW_MODEL];
	Load_uint( false );
	varuint = &varGfxWorldDpvsDynamic->dynEntClientWordCount[DYNENT_DRAW_BRUSH];
	Load_uint( false );
	varuint = &varGfxWorldDpvsDynamic->dynEntClientCount[DYNENT_DRAW_MODEL];
	Load_uint( false );
	varuint = &varGfxWorldDpvsDynamic->dynEntClientCount[DYNENT_DRAW_BRUSH];
	Load_uint( false );
	DB_PushStreamPos( XFILE_BLOCK_RUNTIME );
	if ( varGfxWorldDpvsDynamic->dynEntCellBits[DYNENT_DRAW_MODEL] )
	{
		if ( DB_IsFollowingPtr( varGfxWorldDpvsDynamic->dynEntCellBits[DYNENT_DRAW_MODEL] ) )
		{
			varGfxWorldDpvsDynamic->dynEntCellBits[DYNENT_DRAW_MODEL] = AllocLoad_raw_uint();
			DB_RegisterPointerTarget( varGfxWorldDpvsDynamic->dynEntCellBits[DYNENT_DRAW_MODEL], "u32" );
			varraw_uint = varGfxWorldDpvsDynamic->dynEntCellBits[DYNENT_DRAW_MODEL];
			Load_raw_uintArray( true, varGfxWorld->dpvsPlanes.cellCount * varGfxWorldDpvsDynamic->dynEntClientWordCount[DYNENT_DRAW_MODEL] );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varGfxWorldDpvsDynamic->dynEntCellBits[DYNENT_DRAW_MODEL], "u32", varGfxWorld->dpvsPlanes.cellCount * varGfxWorldDpvsDynamic->dynEntClientWordCount[DYNENT_DRAW_MODEL] );
		}
	}
	else if ( varGfxWorld->dpvsPlanes.cellCount * varGfxWorldDpvsDynamic->dynEntClientWordCount[DYNENT_DRAW_MODEL] )
	{
		DB_Fail( "GfxWorldDpvsDynamic->dynEntCellBits[DYNENT_DRAW_MODEL] is missing" );
	}
	DB_PopStreamPos();
	DB_PushStreamPos( XFILE_BLOCK_RUNTIME );
	if ( varGfxWorldDpvsDynamic->dynEntCellBits[DYNENT_DRAW_BRUSH] )
	{
		if ( DB_IsFollowingPtr( varGfxWorldDpvsDynamic->dynEntCellBits[DYNENT_DRAW_BRUSH] ) )
		{
			varGfxWorldDpvsDynamic->dynEntCellBits[DYNENT_DRAW_BRUSH] = AllocLoad_raw_uint();
			DB_RegisterPointerTarget( varGfxWorldDpvsDynamic->dynEntCellBits[DYNENT_DRAW_BRUSH], "u32" );
			varraw_uint = varGfxWorldDpvsDynamic->dynEntCellBits[DYNENT_DRAW_BRUSH];
			Load_raw_uintArray( true, varGfxWorld->dpvsPlanes.cellCount * varGfxWorldDpvsDynamic->dynEntClientWordCount[DYNENT_DRAW_BRUSH] );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varGfxWorldDpvsDynamic->dynEntCellBits[DYNENT_DRAW_BRUSH], "u32", varGfxWorld->dpvsPlanes.cellCount * varGfxWorldDpvsDynamic->dynEntClientWordCount[DYNENT_DRAW_BRUSH] );
		}
	}
	else if ( varGfxWorld->dpvsPlanes.cellCount * varGfxWorldDpvsDynamic->dynEntClientWordCount[DYNENT_DRAW_BRUSH] )
	{
		DB_Fail( "GfxWorldDpvsDynamic->dynEntCellBits[DYNENT_DRAW_BRUSH] is missing" );
	}
	DB_PopStreamPos();
	DB_PushStreamPos( XFILE_BLOCK_RUNTIME );
	if ( varGfxWorldDpvsDynamic->dynEntVisData[DYNENT_DRAW_MODEL][SCENE_VIEW_CAMERA] )
	{
		if ( DB_IsFollowingPtr( varGfxWorldDpvsDynamic->dynEntVisData[DYNENT_DRAW_MODEL][SCENE_VIEW_CAMERA] ) )
		{
			varGfxWorldDpvsDynamic->dynEntVisData[DYNENT_DRAW_MODEL][SCENE_VIEW_CAMERA] = AllocLoad_raw_byte16();
			DB_RegisterPointerTarget( varGfxWorldDpvsDynamic->dynEntVisData[DYNENT_DRAW_MODEL][SCENE_VIEW_CAMERA], "u8" );
			varraw_byte16 = varGfxWorldDpvsDynamic->dynEntVisData[DYNENT_DRAW_MODEL][SCENE_VIEW_CAMERA];
			Load_raw_byte16Array( true, varGfxWorldDpvsDynamic->dynEntClientWordCount[DYNENT_DRAW_MODEL] * 32 );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varGfxWorldDpvsDynamic->dynEntVisData[DYNENT_DRAW_MODEL][SCENE_VIEW_CAMERA], "u8", varGfxWorldDpvsDynamic->dynEntClientWordCount[DYNENT_DRAW_MODEL] * 32 );
		}
	}
	else if ( varGfxWorldDpvsDynamic->dynEntClientWordCount[DYNENT_DRAW_MODEL] * 32 )
	{
		DB_Fail( "GfxWorldDpvsDynamic->dynEntVisData[DYNENT_DRAW_MODEL][SCENE_VIEW_CAMERA] is missing" );
	}
	DB_PopStreamPos();
	DB_PushStreamPos( XFILE_BLOCK_RUNTIME );
	if ( varGfxWorldDpvsDynamic->dynEntVisData[DYNENT_DRAW_BRUSH][SCENE_VIEW_CAMERA] )
	{
		if ( DB_IsFollowingPtr( varGfxWorldDpvsDynamic->dynEntVisData[DYNENT_DRAW_BRUSH][SCENE_VIEW_CAMERA] ) )
		{
			varGfxWorldDpvsDynamic->dynEntVisData[DYNENT_DRAW_BRUSH][SCENE_VIEW_CAMERA] = AllocLoad_raw_byte16();
			DB_RegisterPointerTarget( varGfxWorldDpvsDynamic->dynEntVisData[DYNENT_DRAW_BRUSH][SCENE_VIEW_CAMERA], "u8" );
			varraw_byte16 = varGfxWorldDpvsDynamic->dynEntVisData[DYNENT_DRAW_BRUSH][SCENE_VIEW_CAMERA];
			Load_raw_byte16Array( true, varGfxWorldDpvsDynamic->dynEntClientWordCount[DYNENT_DRAW_BRUSH] * 32 );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varGfxWorldDpvsDynamic->dynEntVisData[DYNENT_DRAW_BRUSH][SCENE_VIEW_CAMERA], "u8", varGfxWorldDpvsDynamic->dynEntClientWordCount[DYNENT_DRAW_BRUSH] * 32 );
		}
	}
	else if ( varGfxWorldDpvsDynamic->dynEntClientWordCount[DYNENT_DRAW_BRUSH] * 32 )
	{
		DB_Fail( "GfxWorldDpvsDynamic->dynEntVisData[DYNENT_DRAW_BRUSH][SCENE_VIEW_CAMERA] is missing" );
	}
	DB_PopStreamPos();
	DB_PushStreamPos( XFILE_BLOCK_RUNTIME );
	if ( varGfxWorldDpvsDynamic->dynEntVisData[DYNENT_DRAW_MODEL][SCENE_VIEW_SUNSHADOW_0] )
	{
		if ( DB_IsFollowingPtr( varGfxWorldDpvsDynamic->dynEntVisData[DYNENT_DRAW_MODEL][SCENE_VIEW_SUNSHADOW_0] ) )
		{
			varGfxWorldDpvsDynamic->dynEntVisData[DYNENT_DRAW_MODEL][SCENE_VIEW_SUNSHADOW_0] = AllocLoad_raw_byte16();
			DB_RegisterPointerTarget( varGfxWorldDpvsDynamic->dynEntVisData[DYNENT_DRAW_MODEL][SCENE_VIEW_SUNSHADOW_0], "u8" );
			varraw_byte16 = varGfxWorldDpvsDynamic->dynEntVisData[DYNENT_DRAW_MODEL][SCENE_VIEW_SUNSHADOW_0];
			Load_raw_byte16Array( true, varGfxWorldDpvsDynamic->dynEntClientWordCount[DYNENT_DRAW_MODEL] * 32 );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varGfxWorldDpvsDynamic->dynEntVisData[DYNENT_DRAW_MODEL][SCENE_VIEW_SUNSHADOW_0], "u8", varGfxWorldDpvsDynamic->dynEntClientWordCount[DYNENT_DRAW_MODEL] * 32 );
		}
	}
	else if ( varGfxWorldDpvsDynamic->dynEntClientWordCount[DYNENT_DRAW_MODEL] * 32 )
	{
		DB_Fail( "GfxWorldDpvsDynamic->dynEntVisData[DYNENT_DRAW_MODEL][SCENE_VIEW_SUNSHADOW_0] is missing" );
	}
	DB_PopStreamPos();
	DB_PushStreamPos( XFILE_BLOCK_RUNTIME );
	if ( varGfxWorldDpvsDynamic->dynEntVisData[DYNENT_DRAW_BRUSH][SCENE_VIEW_SUNSHADOW_0] )
	{
		if ( DB_IsFollowingPtr( varGfxWorldDpvsDynamic->dynEntVisData[DYNENT_DRAW_BRUSH][SCENE_VIEW_SUNSHADOW_0] ) )
		{
			varGfxWorldDpvsDynamic->dynEntVisData[DYNENT_DRAW_BRUSH][SCENE_VIEW_SUNSHADOW_0] = AllocLoad_raw_byte16();
			DB_RegisterPointerTarget( varGfxWorldDpvsDynamic->dynEntVisData[DYNENT_DRAW_BRUSH][SCENE_VIEW_SUNSHADOW_0], "u8" );
			varraw_byte16 = varGfxWorldDpvsDynamic->dynEntVisData[DYNENT_DRAW_BRUSH][SCENE_VIEW_SUNSHADOW_0];
			Load_raw_byte16Array( true, varGfxWorldDpvsDynamic->dynEntClientWordCount[DYNENT_DRAW_BRUSH] * 32 );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varGfxWorldDpvsDynamic->dynEntVisData[DYNENT_DRAW_BRUSH][SCENE_VIEW_SUNSHADOW_0], "u8", varGfxWorldDpvsDynamic->dynEntClientWordCount[DYNENT_DRAW_BRUSH] * 32 );
		}
	}
	else if ( varGfxWorldDpvsDynamic->dynEntClientWordCount[DYNENT_DRAW_BRUSH] * 32 )
	{
		DB_Fail( "GfxWorldDpvsDynamic->dynEntVisData[DYNENT_DRAW_BRUSH][SCENE_VIEW_SUNSHADOW_0] is missing" );
	}
	DB_PopStreamPos();
	DB_PushStreamPos( XFILE_BLOCK_RUNTIME );
	if ( varGfxWorldDpvsDynamic->dynEntVisData[DYNENT_DRAW_MODEL][SCENE_VIEW_SUNSHADOW_1] )
	{
		if ( DB_IsFollowingPtr( varGfxWorldDpvsDynamic->dynEntVisData[DYNENT_DRAW_MODEL][SCENE_VIEW_SUNSHADOW_1] ) )
		{
			varGfxWorldDpvsDynamic->dynEntVisData[DYNENT_DRAW_MODEL][SCENE_VIEW_SUNSHADOW_1] = AllocLoad_raw_byte16();
			DB_RegisterPointerTarget( varGfxWorldDpvsDynamic->dynEntVisData[DYNENT_DRAW_MODEL][SCENE_VIEW_SUNSHADOW_1], "u8" );
			varraw_byte16 = varGfxWorldDpvsDynamic->dynEntVisData[DYNENT_DRAW_MODEL][SCENE_VIEW_SUNSHADOW_1];
			Load_raw_byte16Array( true, varGfxWorldDpvsDynamic->dynEntClientWordCount[DYNENT_DRAW_MODEL] * 32 );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varGfxWorldDpvsDynamic->dynEntVisData[DYNENT_DRAW_MODEL][SCENE_VIEW_SUNSHADOW_1], "u8", varGfxWorldDpvsDynamic->dynEntClientWordCount[DYNENT_DRAW_MODEL] * 32 );
		}
	}
	else if ( varGfxWorldDpvsDynamic->dynEntClientWordCount[DYNENT_DRAW_MODEL] * 32 )
	{
		DB_Fail( "GfxWorldDpvsDynamic->dynEntVisData[DYNENT_DRAW_MODEL][SCENE_VIEW_SUNSHADOW_1] is missing" );
	}
	DB_PopStreamPos();
	DB_PushStreamPos( XFILE_BLOCK_RUNTIME );
	if ( varGfxWorldDpvsDynamic->dynEntVisData[DYNENT_DRAW_BRUSH][SCENE_VIEW_SUNSHADOW_1] )
	{
		if ( DB_IsFollowingPtr( varGfxWorldDpvsDynamic->dynEntVisData[DYNENT_DRAW_BRUSH][SCENE_VIEW_SUNSHADOW_1] ) )
		{
			varGfxWorldDpvsDynamic->dynEntVisData[DYNENT_DRAW_BRUSH][SCENE_VIEW_SUNSHADOW_1] = AllocLoad_raw_byte16();
			DB_RegisterPointerTarget( varGfxWorldDpvsDynamic->dynEntVisData[DYNENT_DRAW_BRUSH][SCENE_VIEW_SUNSHADOW_1], "u8" );
			varraw_byte16 = varGfxWorldDpvsDynamic->dynEntVisData[DYNENT_DRAW_BRUSH][SCENE_VIEW_SUNSHADOW_1];
			Load_raw_byte16Array( true, varGfxWorldDpvsDynamic->dynEntClientWordCount[DYNENT_DRAW_BRUSH] * 32 );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varGfxWorldDpvsDynamic->dynEntVisData[DYNENT_DRAW_BRUSH][SCENE_VIEW_SUNSHADOW_1], "u8", varGfxWorldDpvsDynamic->dynEntClientWordCount[DYNENT_DRAW_BRUSH] * 32 );
		}
	}
	else if ( varGfxWorldDpvsDynamic->dynEntClientWordCount[DYNENT_DRAW_BRUSH] * 32 )
	{
		DB_Fail( "GfxWorldDpvsDynamic->dynEntVisData[DYNENT_DRAW_BRUSH][SCENE_VIEW_SUNSHADOW_1] is missing" );
	}
	DB_PopStreamPos();
}

void Load_GfxWorldDpvsPlanes( bool atStreamStart )
{
	DB_RecursionGuard recursionGuard;
	Load_Stream( atStreamStart, varGfxWorldDpvsPlanes, sizeof( GfxWorldDpvsPlanes ) );
	varint = &varGfxWorldDpvsPlanes->cellCount;
	Load_int( false );
	if ( varGfxWorldDpvsPlanes->planes )
	{
		if ( DB_IsFollowingPtr( varGfxWorldDpvsPlanes->planes ) )
		{
			varGfxWorldDpvsPlanes->planes = AllocLoad_cplane_t();
			DB_RegisterPointerTarget( varGfxWorldDpvsPlanes->planes, "cplane_t" );
			varcplane_t = varGfxWorldDpvsPlanes->planes;
			Load_cplane_tArray( true, varGfxWorld->planeCount );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varGfxWorldDpvsPlanes->planes, "cplane_t", varGfxWorld->planeCount );
		}
	}
	else if ( varGfxWorld->planeCount )
	{
		DB_Fail( "GfxWorldDpvsPlanes->planes is missing" );
	}
	if ( varGfxWorldDpvsPlanes->nodes )
	{
		if ( DB_IsFollowingPtr( varGfxWorldDpvsPlanes->nodes ) )
		{
			varGfxWorldDpvsPlanes->nodes = AllocLoad_ushort();
			DB_RegisterPointerTarget( varGfxWorldDpvsPlanes->nodes, "u16" );
			varushort = varGfxWorldDpvsPlanes->nodes;
			Load_ushortArray( true, varGfxWorld->nodeCount );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varGfxWorldDpvsPlanes->nodes, "u16", varGfxWorld->nodeCount );
		}
	}
	else if ( varGfxWorld->nodeCount )
	{
		DB_Fail( "GfxWorldDpvsPlanes->nodes is missing" );
	}
	DB_PushStreamPos( XFILE_BLOCK_RUNTIME );
	if ( varGfxWorldDpvsPlanes->sceneEntCellBits )
	{
		if ( DB_IsFollowingPtr( varGfxWorldDpvsPlanes->sceneEntCellBits ) )
		{
			varGfxWorldDpvsPlanes->sceneEntCellBits = AllocLoad_raw_uint();
			DB_RegisterPointerTarget( varGfxWorldDpvsPlanes->sceneEntCellBits, "u32" );
			varraw_uint = varGfxWorldDpvsPlanes->sceneEntCellBits;
			Load_raw_uintArray( true, varGfxWorldDpvsPlanes->cellCount * 512 );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varGfxWorldDpvsPlanes->sceneEntCellBits, "u32", varGfxWorldDpvsPlanes->cellCount * 512 );
		}
	}
	else if ( varGfxWorldDpvsPlanes->cellCount * 512 )
	{
		DB_Fail( "GfxWorldDpvsPlanes->sceneEntCellBits is missing" );
	}
	DB_PopStreamPos();
}

GfxTexture * AllocLoad_GfxRawTexture()
{
	return reinterpret_cast< GfxTexture * >( DB_AllocStreamPos( 3 ) );
}

void Load_GfxRawTextureArray( bool atStreamStart, int count )
{
	Load_StreamArray( atStreamStart, varGfxRawTexture, count, sizeof( GfxTexture ) );
}

GfxDrawSurf * AllocLoad_GfxDrawSurf()
{
	return reinterpret_cast< GfxDrawSurf * >( DB_AllocStreamPos( 3 ) );
}

void Load_GfxDrawSurfArray( bool atStreamStart, int count )
{
	Load_StreamArray( atStreamStart, varGfxDrawSurf, count, sizeof( GfxDrawSurf ) );
}

GfxSceneDynModel * AllocLoad_GfxSceneDynModel()
{
	return reinterpret_cast< GfxSceneDynModel * >( DB_AllocStreamPos( 3 ) );
}

void Load_GfxSceneDynModelArray( bool atStreamStart, int count )
{
	Load_StreamArray( atStreamStart, varGfxSceneDynModel, count, sizeof( GfxSceneDynModel ) );
}

GfxSceneDynBrush * AllocLoad_GfxSceneDynBrush()
{
	return reinterpret_cast< GfxSceneDynBrush * >( DB_AllocStreamPos( 3 ) );
}

void Load_GfxSceneDynBrushArray( bool atStreamStart, int count )
{
	Load_StreamArray( atStreamStart, varGfxSceneDynBrush, count, sizeof( GfxSceneDynBrush ) );
}

srfTriangles_t * AllocLoad_srfTriangles_t()
{
	return reinterpret_cast< srfTriangles_t * >( DB_AllocStreamPos( 3 ) );
}

GfxSurface * AllocLoad_GfxSurface()
{
	return reinterpret_cast< GfxSurface * >( DB_AllocStreamPos( 3 ) );
}

GfxStaticModelInst * AllocLoad_GfxStaticModelInst()
{
	return reinterpret_cast< GfxStaticModelInst * >( DB_AllocStreamPos( 3 ) );
}

GfxStaticModelDrawInst * AllocLoad_GfxStaticModelDrawInst()
{
	return reinterpret_cast< GfxStaticModelDrawInst * >( DB_AllocStreamPos( 3 ) );
}

DpvsPlane * AllocLoad_DpvsPlane()
{
	return reinterpret_cast< DpvsPlane * >( DB_AllocStreamPos( 3 ) );
}

GfxAabbTree * AllocLoad_GfxAabbTree()
{
	return reinterpret_cast< GfxAabbTree * >( DB_AllocStreamPos( 3 ) );
}

GfxPortal * AllocLoad_GfxPortal()
{
	return reinterpret_cast< GfxPortal * >( DB_AllocStreamPos( 3 ) );
}

GfxCullGroup * AllocLoad_GfxCullGroup()
{
	return reinterpret_cast< GfxCullGroup * >( DB_AllocStreamPos( 3 ) );
}

SunLightParseParams * AllocLoad_SunLightParseParams()
{
	return reinterpret_cast< SunLightParseParams * >( DB_AllocStreamPos( 3 ) );
}

void Load_GfxLightGridColors( bool atStreamStart )
{
	Load_Stream( atStreamStart, varGfxLightGridColors, sizeof( GfxLightGridColors ) );
}

GfxLightGrid * AllocLoad_GfxLightGrid()
{
	return reinterpret_cast< GfxLightGrid * >( DB_AllocStreamPos( 3 ) );
}

GfxWorldVertexData * AllocLoad_GfxWorldVertexData()
{
	return reinterpret_cast< GfxWorldVertexData * >( DB_AllocStreamPos( 3 ) );
}

GfxWorldVertexLayerData * AllocLoad_GfxWorldVertexLayerData()
{
	return reinterpret_cast< GfxWorldVertexLayerData * >( DB_AllocStreamPos( 3 ) );
}

GfxReflectionProbe * AllocLoad_GfxReflectionProbe()
{
	return reinterpret_cast< GfxReflectionProbe * >( DB_AllocStreamPos( 3 ) );
}

GfxLightmapArray * AllocLoad_GfxLightmapArray()
{
	return reinterpret_cast< GfxLightmapArray * >( DB_AllocStreamPos( 3 ) );
}

sunflare_t * AllocLoad_sunflare_t()
{
	return reinterpret_cast< sunflare_t * >( DB_AllocStreamPos( 3 ) );
}

MaterialMemory * AllocLoad_MaterialMemory()
{
	return reinterpret_cast< MaterialMemory * >( DB_AllocStreamPos( 3 ) );
}

GfxShadowGeometry * AllocLoad_GfxShadowGeometry()
{
	return reinterpret_cast< GfxShadowGeometry * >( DB_AllocStreamPos( 3 ) );
}

GfxWaterBuffer * AllocLoad_GfxWaterBuffer()
{
	return reinterpret_cast< GfxWaterBuffer * >( DB_AllocStreamPos( 3 ) );
}

GfxWorldLodChain * AllocLoad_GfxWorldLodChain()
{
	return reinterpret_cast< GfxWorldLodChain * >( DB_AllocStreamPos( 3 ) );
}

GfxWorldLodInfo * AllocLoad_GfxWorldLodInfo()
{
	return reinterpret_cast< GfxWorldLodInfo * >( DB_AllocStreamPos( 3 ) );
}

GfxCorona * AllocLoad_GfxLightCorona()
{
	return reinterpret_cast< GfxCorona * >( DB_AllocStreamPos( 3 ) );
}

GfxLightRegion * AllocLoad_GfxLightRegion()
{
	return reinterpret_cast< GfxLightRegion * >( DB_AllocStreamPos( 3 ) );
}

GfxWorldDpvsPlanes * AllocLoad_GfxWorldDpvsPlanes()
{
	return reinterpret_cast< GfxWorldDpvsPlanes * >( DB_AllocStreamPos( 3 ) );
}

GfxWorldDpvsStatic * AllocLoad_GfxWorldDpvsStatic()
{
	return reinterpret_cast< GfxWorldDpvsStatic * >( DB_AllocStreamPos( 3 ) );
}

GfxWorldDpvsDynamic * AllocLoad_GfxWorldDpvsDynamic()
{
	return reinterpret_cast< GfxWorldDpvsDynamic * >( DB_AllocStreamPos( 3 ) );
}

GfxWorld * AllocLoad_GfxWorld()
{
	return reinterpret_cast< GfxWorld * >( DB_AllocStreamPos( 3 ) );
}

GfxWorld * * AllocLoad_GfxWorldPtr()
{
	return reinterpret_cast< GfxWorld * * >( DB_AllocStreamPos( 3 ) );
}
