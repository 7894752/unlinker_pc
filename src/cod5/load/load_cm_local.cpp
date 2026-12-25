/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#include "load_common.h"

void Load_DynEntityDef( bool atStreamStart )
{
	Load_Stream( atStreamStart, varDynEntityDef, sizeof( DynEntityDef ) );
	varDynEntityType = &varDynEntityDef->type;
	Load_DynEntityType( false );
	varGfxPlacement = &varDynEntityDef->pose;
	Load_GfxPlacement( false );
	varXModelPtr = &varDynEntityDef->xModel;
	Load_XModelPtr( false );
	varUnsignedShort = &varDynEntityDef->brushModel;
	Load_UnsignedShort( false );
	varUnsignedShort = &varDynEntityDef->physicsBrushModel;
	Load_UnsignedShort( false );
	varFxEffectDefHandle = &varDynEntityDef->destroyFx;
	Load_FxEffectDefHandle( false );
	varXModelPiecesPtr = &varDynEntityDef->destroyPieces;
	Load_XModelPiecesPtr( false );
	varPhysPresetPtr = &varDynEntityDef->physPreset;
	Load_PhysPresetPtr( false );
	varint = &varDynEntityDef->health;
	Load_int( false );
	varPhysMass = &varDynEntityDef->mass;
	Load_PhysMass( false );
	varint = &varDynEntityDef->flags;
	Load_int( false );
	varint = &varDynEntityDef->contents;
	Load_int( false );
	varScriptString = &varDynEntityDef->targetname;
	Load_ScriptString( false );
}

void Load_DynEntityDefArray( bool atStreamStart, int count )
{
	DynEntityDef *var;
	int i;
	Load_StreamArray( atStreamStart, varDynEntityDef, count, sizeof( DynEntityDef ) );
	var = varDynEntityDef;
	for ( i = 0; i < count; ++i )
	{
		varDynEntityDef = var;
		Load_DynEntityDef( false );
		++var;
	}
}

void Load_clipMap_t( bool atStreamStart )
{
	DB_RecursionGuard recursionGuard;
	DB_AssetScope assetScope( ASSET_TYPE_CLIPMAP, varclipMap_t );
	Load_Stream( atStreamStart, varclipMap_t, sizeof( clipMap_t ) );
	DB_PushStreamPos( XFILE_BLOCK_VIRTUAL );
	varXString = &varclipMap_t->name;
	Load_XString( false );
	varqboolean = reinterpret_cast< qboolean * >( &varclipMap_t->isInUse );
	Load_qboolean( false );
	varint = &varclipMap_t->planeCount;
	Load_int( false );
	if ( varclipMap_t->planes )
	{
		if ( DB_IsFollowingPtr( varclipMap_t->planes ) )
		{
			varclipMap_t->planes = AllocLoad_cplane_t();
			DB_RegisterPointerTarget( varclipMap_t->planes, "cplane_t" );
			varcplane_t = varclipMap_t->planes;
			Load_cplane_tArray( true, varclipMap_t->planeCount );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varclipMap_t->planes, "cplane_t", varclipMap_t->planeCount );
		}
	}
	else if ( varclipMap_t->planeCount )
	{
		DB_Fail( "clipMap_t->planes is missing" );
	}
	varuint = &varclipMap_t->numStaticModels;
	Load_uint( false );
	if ( varclipMap_t->staticModelList )
	{
		if ( DB_IsFollowingPtr( varclipMap_t->staticModelList ) )
		{
			varclipMap_t->staticModelList = AllocLoad_cStaticModel_t();
			DB_RegisterPointerTarget( varclipMap_t->staticModelList, "cStaticModel_t" );
			varcStaticModel_t = varclipMap_t->staticModelList;
			Load_cStaticModel_tArray( true, varclipMap_t->numStaticModels );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varclipMap_t->staticModelList, "cStaticModel_t", varclipMap_t->numStaticModels );
		}
	}
	else if ( varclipMap_t->numStaticModels )
	{
		DB_Fail( "clipMap_t->staticModelList is missing" );
	}
	varuint = &varclipMap_t->numMaterials;
	Load_uint( false );
	if ( varclipMap_t->materials )
	{
		if ( DB_IsFollowingPtr( varclipMap_t->materials ) )
		{
			varclipMap_t->materials = AllocLoad_dmaterial_t();
			DB_RegisterPointerTarget( varclipMap_t->materials, "dmaterial_t" );
			vardmaterial_t = varclipMap_t->materials;
			Load_dmaterial_tArray( true, varclipMap_t->numMaterials );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varclipMap_t->materials, "dmaterial_t", varclipMap_t->numMaterials );
		}
	}
	else if ( varclipMap_t->numMaterials )
	{
		DB_Fail( "clipMap_t->materials is missing" );
	}
	varuint = &varclipMap_t->numBrushSides;
	Load_uint( false );
	if ( varclipMap_t->brushsides )
	{
		if ( DB_IsFollowingPtr( varclipMap_t->brushsides ) )
		{
			varclipMap_t->brushsides = AllocLoad_cbrushside_t();
			DB_RegisterPointerTarget( varclipMap_t->brushsides, "cbrushside_t" );
			varcbrushside_t = varclipMap_t->brushsides;
			Load_cbrushside_tArray( true, varclipMap_t->numBrushSides );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varclipMap_t->brushsides, "cbrushside_t", varclipMap_t->numBrushSides );
		}
	}
	else if ( varclipMap_t->numBrushSides )
	{
		DB_Fail( "clipMap_t->brushsides is missing" );
	}
	varuint = &varclipMap_t->numBrushEdges;
	Load_uint( false );
	if ( varclipMap_t->brushEdges )
	{
		if ( DB_IsFollowingPtr( varclipMap_t->brushEdges ) )
		{
			varclipMap_t->brushEdges = AllocLoad_cbrushedge_t();
			DB_RegisterPointerTarget( varclipMap_t->brushEdges, "u8" );
			varcbrushedge_t = varclipMap_t->brushEdges;
			Load_cbrushedge_tArray( true, varclipMap_t->numBrushEdges );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varclipMap_t->brushEdges, "u8", varclipMap_t->numBrushEdges );
		}
	}
	else if ( varclipMap_t->numBrushEdges )
	{
		DB_Fail( "clipMap_t->brushEdges is missing" );
	}
	varuint = &varclipMap_t->numNodes;
	Load_uint( false );
	if ( varclipMap_t->nodes )
	{
		if ( DB_IsFollowingPtr( varclipMap_t->nodes ) )
		{
			varclipMap_t->nodes = AllocLoad_cNode_t();
			DB_RegisterPointerTarget( varclipMap_t->nodes, "cNode_t" );
			varcNode_t = varclipMap_t->nodes;
			Load_cNode_tArray( true, varclipMap_t->numNodes );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varclipMap_t->nodes, "cNode_t", varclipMap_t->numNodes );
		}
	}
	else if ( varclipMap_t->numNodes )
	{
		DB_Fail( "clipMap_t->nodes is missing" );
	}
	varuint = &varclipMap_t->numLeafs;
	Load_uint( false );
	if ( varclipMap_t->leafs )
	{
		if ( DB_IsFollowingPtr( varclipMap_t->leafs ) )
		{
			varclipMap_t->leafs = AllocLoad_cLeaf_t();
			DB_RegisterPointerTarget( varclipMap_t->leafs, "cLeaf_t" );
			varcLeaf_t = varclipMap_t->leafs;
			Load_cLeaf_tArray( true, varclipMap_t->numLeafs );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varclipMap_t->leafs, "cLeaf_t", varclipMap_t->numLeafs );
		}
	}
	else if ( varclipMap_t->numLeafs )
	{
		DB_Fail( "clipMap_t->leafs is missing" );
	}
	varuint = &varclipMap_t->numLeafBrushes;
	Load_uint( false );
	if ( varclipMap_t->leafbrushes )
	{
		if ( DB_IsFollowingPtr( varclipMap_t->leafbrushes ) )
		{
			varclipMap_t->leafbrushes = AllocLoad_LeafBrush();
			DB_RegisterPointerTarget( varclipMap_t->leafbrushes, "u16" );
			varLeafBrush = varclipMap_t->leafbrushes;
			Load_LeafBrushArray( true, varclipMap_t->numLeafBrushes );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varclipMap_t->leafbrushes, "u16", varclipMap_t->numLeafBrushes );
		}
	}
	else if ( varclipMap_t->numLeafBrushes )
	{
		DB_Fail( "clipMap_t->leafbrushes is missing" );
	}
	varuint = &varclipMap_t->leafbrushNodesCount;
	Load_uint( false );
	if ( varclipMap_t->leafbrushNodes )
	{
		if ( DB_IsFollowingPtr( varclipMap_t->leafbrushNodes ) )
		{
			varclipMap_t->leafbrushNodes = AllocLoad_cLeafBrushNode_t();
			DB_RegisterPointerTarget( varclipMap_t->leafbrushNodes, "cLeafBrushNode_t" );
			varcLeafBrushNode_t = varclipMap_t->leafbrushNodes;
			Load_cLeafBrushNode_tArray( true, varclipMap_t->leafbrushNodesCount );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varclipMap_t->leafbrushNodes, "cLeafBrushNode_t", varclipMap_t->leafbrushNodesCount );
		}
	}
	else if ( varclipMap_t->leafbrushNodesCount )
	{
		DB_Fail( "clipMap_t->leafbrushNodes is missing" );
	}
	varuint = &varclipMap_t->numLeafSurfaces;
	Load_uint( false );
	if ( varclipMap_t->leafsurfaces )
	{
		if ( DB_IsFollowingPtr( varclipMap_t->leafsurfaces ) )
		{
			varclipMap_t->leafsurfaces = AllocLoad_uint();
			DB_RegisterPointerTarget( varclipMap_t->leafsurfaces, "u32" );
			varuint = varclipMap_t->leafsurfaces;
			Load_uintArray( true, varclipMap_t->numLeafSurfaces );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varclipMap_t->leafsurfaces, "u32", varclipMap_t->numLeafSurfaces );
		}
	}
	else if ( varclipMap_t->numLeafSurfaces )
	{
		DB_Fail( "clipMap_t->leafsurfaces is missing" );
	}
	varuint = &varclipMap_t->vertCount;
	Load_uint( false );
	if ( varclipMap_t->verts )
	{
		if ( DB_IsFollowingPtr( varclipMap_t->verts ) )
		{
			varclipMap_t->verts = AllocLoad_vec3_t();
			DB_RegisterPointerTarget( varclipMap_t->verts, "vec3_t" );
			varvec3_t = varclipMap_t->verts;
			Load_vec3_tArray( true, varclipMap_t->vertCount );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varclipMap_t->verts, "vec3_t", varclipMap_t->vertCount );
		}
	}
	else if ( varclipMap_t->vertCount )
	{
		DB_Fail( "clipMap_t->verts is missing" );
	}
	varuint = &varclipMap_t->numBrushVerts;
	Load_uint( false );
	if ( varclipMap_t->brushVerts )
	{
		if ( DB_IsFollowingPtr( varclipMap_t->brushVerts ) )
		{
			varclipMap_t->brushVerts = AllocLoad_shared_vec3_t();
			DB_RegisterPointerTarget( varclipMap_t->brushVerts, "vec3_t" );
			varshared_vec3_t = varclipMap_t->brushVerts;
			Load_shared_vec3_tArray( true, varclipMap_t->numBrushVerts );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varclipMap_t->brushVerts, "vec3_t", varclipMap_t->numBrushVerts );
		}
	}
	else if ( varclipMap_t->numBrushVerts )
	{
		DB_Fail( "clipMap_t->brushVerts is missing" );
	}
	varuint = &varclipMap_t->nuinds;
	Load_uint( false );
	if ( varclipMap_t->uinds )
	{
		if ( DB_IsFollowingPtr( varclipMap_t->uinds ) )
		{
			varclipMap_t->uinds = AllocLoad_UnsignedShort();
			DB_RegisterPointerTarget( varclipMap_t->uinds, "u16" );
			varUnsignedShort = varclipMap_t->uinds;
			Load_UnsignedShortArray( true, varclipMap_t->nuinds );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varclipMap_t->uinds, "u16", varclipMap_t->nuinds );
		}
	}
	else if ( varclipMap_t->nuinds )
	{
		DB_Fail( "clipMap_t->uinds is missing" );
	}
	varint = &varclipMap_t->triCount;
	Load_int( false );
	if ( varclipMap_t->triIndices )
	{
		if ( DB_IsFollowingPtr( varclipMap_t->triIndices ) )
		{
			varclipMap_t->triIndices = AllocLoad_UnsignedShort();
			DB_RegisterPointerTarget( varclipMap_t->triIndices, "u16" );
			varUnsignedShort = varclipMap_t->triIndices;
			Load_UnsignedShortArray( true, varclipMap_t->triCount * 3 );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varclipMap_t->triIndices, "u16", varclipMap_t->triCount * 3 );
		}
	}
	else if ( varclipMap_t->triCount * 3 )
	{
		DB_Fail( "clipMap_t->triIndices is missing" );
	}
	if ( varclipMap_t->triEdgeIsWalkable )
	{
		if ( DB_IsFollowingPtr( varclipMap_t->triEdgeIsWalkable ) )
		{
			varclipMap_t->triEdgeIsWalkable = AllocLoad_byte();
			DB_RegisterPointerTarget( varclipMap_t->triEdgeIsWalkable, "u8" );
			varbyte = varclipMap_t->triEdgeIsWalkable;
			Load_byteArray( true, ((varclipMap_t->triCount * 3 + 31) >> 3) & ~3 );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varclipMap_t->triEdgeIsWalkable, "u8", ((varclipMap_t->triCount * 3 + 31) >> 3) & ~3 );
		}
	}
	else if ( ((varclipMap_t->triCount * 3 + 31) >> 3) & ~3 )
	{
		DB_Fail( "clipMap_t->triEdgeIsWalkable is missing" );
	}
	varint = &varclipMap_t->borderCount;
	Load_int( false );
	if ( varclipMap_t->borders )
	{
		if ( DB_IsFollowingPtr( varclipMap_t->borders ) )
		{
			varclipMap_t->borders = AllocLoad_CollisionBorder();
			DB_RegisterPointerTarget( varclipMap_t->borders, "CollisionBorder" );
			varCollisionBorder = varclipMap_t->borders;
			Load_CollisionBorderArray( true, varclipMap_t->borderCount );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varclipMap_t->borders, "CollisionBorder", varclipMap_t->borderCount );
		}
	}
	else if ( varclipMap_t->borderCount )
	{
		DB_Fail( "clipMap_t->borders is missing" );
	}
	varint = &varclipMap_t->partitionCount;
	Load_int( false );
	if ( varclipMap_t->partitions )
	{
		if ( DB_IsFollowingPtr( varclipMap_t->partitions ) )
		{
			varclipMap_t->partitions = AllocLoad_CollisionPartition();
			DB_RegisterPointerTarget( varclipMap_t->partitions, "CollisionPartition" );
			varCollisionPartition = varclipMap_t->partitions;
			Load_CollisionPartitionArray( true, varclipMap_t->partitionCount );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varclipMap_t->partitions, "CollisionPartition", varclipMap_t->partitionCount );
		}
	}
	else if ( varclipMap_t->partitionCount )
	{
		DB_Fail( "clipMap_t->partitions is missing" );
	}
	varint = &varclipMap_t->aabbTreeCount;
	Load_int( false );
	if ( varclipMap_t->aabbTrees )
	{
		if ( DB_IsFollowingPtr( varclipMap_t->aabbTrees ) )
		{
			varclipMap_t->aabbTrees = AllocLoad_CollisionAabbTree();
			DB_RegisterPointerTarget( varclipMap_t->aabbTrees, "CollisionAabbTree" );
			varCollisionAabbTree = varclipMap_t->aabbTrees;
			Load_CollisionAabbTreeArray( true, varclipMap_t->aabbTreeCount );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varclipMap_t->aabbTrees, "CollisionAabbTree", varclipMap_t->aabbTreeCount );
		}
	}
	else if ( varclipMap_t->aabbTreeCount )
	{
		DB_Fail( "clipMap_t->aabbTrees is missing" );
	}
	varuint = &varclipMap_t->numSubModels;
	Load_uint( false );
	if ( varclipMap_t->cmodels )
	{
		if ( DB_IsFollowingPtr( varclipMap_t->cmodels ) )
		{
			varclipMap_t->cmodels = AllocLoad_cmodel_t();
			DB_RegisterPointerTarget( varclipMap_t->cmodels, "cmodel_t" );
			varcmodel_t = varclipMap_t->cmodels;
			Load_cmodel_tArray( true, varclipMap_t->numSubModels );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varclipMap_t->cmodels, "cmodel_t", varclipMap_t->numSubModels );
		}
	}
	else if ( varclipMap_t->numSubModels )
	{
		DB_Fail( "clipMap_t->cmodels is missing" );
	}
	varUnsignedShort = &varclipMap_t->numBrushes;
	Load_UnsignedShort( false );
	if ( varclipMap_t->brushes )
	{
		if ( DB_IsFollowingPtr( varclipMap_t->brushes ) )
		{
			varclipMap_t->brushes = AllocLoad_cbrush_t();
			DB_RegisterPointerTarget( varclipMap_t->brushes, "cbrush_t" );
			varcbrush_t = varclipMap_t->brushes;
			Load_cbrush_tArray( true, varclipMap_t->numBrushes );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varclipMap_t->brushes, "cbrush_t", varclipMap_t->numBrushes );
		}
	}
	else if ( varclipMap_t->numBrushes )
	{
		DB_Fail( "clipMap_t->brushes is missing" );
	}
	varint = &varclipMap_t->numClusters;
	Load_int( false );
	varint = &varclipMap_t->clusterBytes;
	Load_int( false );
	if ( varclipMap_t->visibility )
	{
		if ( DB_IsFollowingPtr( varclipMap_t->visibility ) )
		{
			varclipMap_t->visibility = AllocLoad_byte();
			DB_RegisterPointerTarget( varclipMap_t->visibility, "u8" );
			varbyte = varclipMap_t->visibility;
			Load_byteArray( true, varclipMap_t->numClusters * varclipMap_t->clusterBytes );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varclipMap_t->visibility, "u8", varclipMap_t->numClusters * varclipMap_t->clusterBytes );
		}
	}
	else if ( varclipMap_t->numClusters * varclipMap_t->clusterBytes )
	{
		DB_Fail( "clipMap_t->visibility is missing" );
	}
	varqboolean = reinterpret_cast< qboolean * >( &varclipMap_t->vised );
	Load_qboolean( false );
	varMapEntsPtr = &varclipMap_t->mapEnts;
	Load_MapEntsPtr( false );
	if ( varclipMap_t->box_brush )
	{
		if ( DB_IsFollowingPtr( varclipMap_t->box_brush ) )
		{
			varclipMap_t->box_brush = AllocLoad_cbrush_t();
			DB_RegisterPointerTarget( varclipMap_t->box_brush, "cbrush_t" );
			varcbrush_t = varclipMap_t->box_brush;
			Load_cbrush_t( true );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varclipMap_t->box_brush, "cbrush_t" );
		}
	}
	varcmodel_t = &varclipMap_t->box_model;
	Load_cmodel_t( false );
	varDynEntityId = &varclipMap_t->originalDynEntCount;
	Load_DynEntityId( false );
	varDynEntityId = &varclipMap_t->dynEntCount[0];
	Load_DynEntityId( false );
	varDynEntityId = &varclipMap_t->dynEntCount[1];
	Load_DynEntityId( false );
	varDynEntityId = &varclipMap_t->dynEntCount[2];
	Load_DynEntityId( false );
	varDynEntityId = &varclipMap_t->dynEntCount[3];
	Load_DynEntityId( false );
	if ( varclipMap_t->dynEntDefList[DYNENT_DRAW_MODEL] )
	{
		if ( DB_IsFollowingPtr( varclipMap_t->dynEntDefList[DYNENT_DRAW_MODEL] ) )
		{
			varclipMap_t->dynEntDefList[DYNENT_DRAW_MODEL] = AllocLoad_DynEntityDef();
			DB_RegisterPointerTarget( varclipMap_t->dynEntDefList[DYNENT_DRAW_MODEL], "DynEntityDef" );
			varDynEntityDef = varclipMap_t->dynEntDefList[DYNENT_DRAW_MODEL];
			Load_DynEntityDefArray( true, varclipMap_t->dynEntCount[0] );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varclipMap_t->dynEntDefList[DYNENT_DRAW_MODEL], "DynEntityDef", varclipMap_t->dynEntCount[0] );
		}
	}
	else if ( varclipMap_t->dynEntCount[0] )
	{
		DB_Fail( "clipMap_t->dynEntDefList[DYNENT_DRAW_MODEL] is missing" );
	}
	if ( varclipMap_t->dynEntDefList[DYNENT_DRAW_BRUSH] )
	{
		if ( DB_IsFollowingPtr( varclipMap_t->dynEntDefList[DYNENT_DRAW_BRUSH] ) )
		{
			varclipMap_t->dynEntDefList[DYNENT_DRAW_BRUSH] = AllocLoad_DynEntityDef();
			DB_RegisterPointerTarget( varclipMap_t->dynEntDefList[DYNENT_DRAW_BRUSH], "DynEntityDef" );
			varDynEntityDef = varclipMap_t->dynEntDefList[DYNENT_DRAW_BRUSH];
			Load_DynEntityDefArray( true, varclipMap_t->dynEntCount[1] );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varclipMap_t->dynEntDefList[DYNENT_DRAW_BRUSH], "DynEntityDef", varclipMap_t->dynEntCount[1] );
		}
	}
	else if ( varclipMap_t->dynEntCount[1] )
	{
		DB_Fail( "clipMap_t->dynEntDefList[DYNENT_DRAW_BRUSH] is missing" );
	}
	DB_PushStreamPos( XFILE_BLOCK_RUNTIME );
	if ( varclipMap_t->dynEntPoseList[DYNENT_DRAW_MODEL] )
	{
		if ( DB_IsFollowingPtr( varclipMap_t->dynEntPoseList[DYNENT_DRAW_MODEL] ) )
		{
			varclipMap_t->dynEntPoseList[DYNENT_DRAW_MODEL] = AllocLoad_DynEntityPose();
			DB_RegisterPointerTarget( varclipMap_t->dynEntPoseList[DYNENT_DRAW_MODEL], "DynEntityPose" );
			varDynEntityPose = varclipMap_t->dynEntPoseList[DYNENT_DRAW_MODEL];
			Load_DynEntityPoseArray( true, varclipMap_t->dynEntCount[0] );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varclipMap_t->dynEntPoseList[DYNENT_DRAW_MODEL], "DynEntityPose", varclipMap_t->dynEntCount[0] );
		}
	}
	else if ( varclipMap_t->dynEntCount[0] )
	{
		DB_Fail( "clipMap_t->dynEntPoseList[DYNENT_DRAW_MODEL] is missing" );
	}
	DB_PopStreamPos();
	DB_PushStreamPos( XFILE_BLOCK_RUNTIME );
	if ( varclipMap_t->dynEntPoseList[DYNENT_DRAW_BRUSH] )
	{
		if ( DB_IsFollowingPtr( varclipMap_t->dynEntPoseList[DYNENT_DRAW_BRUSH] ) )
		{
			varclipMap_t->dynEntPoseList[DYNENT_DRAW_BRUSH] = AllocLoad_DynEntityPose();
			DB_RegisterPointerTarget( varclipMap_t->dynEntPoseList[DYNENT_DRAW_BRUSH], "DynEntityPose" );
			varDynEntityPose = varclipMap_t->dynEntPoseList[DYNENT_DRAW_BRUSH];
			Load_DynEntityPoseArray( true, varclipMap_t->dynEntCount[1] );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varclipMap_t->dynEntPoseList[DYNENT_DRAW_BRUSH], "DynEntityPose", varclipMap_t->dynEntCount[1] );
		}
	}
	else if ( varclipMap_t->dynEntCount[1] )
	{
		DB_Fail( "clipMap_t->dynEntPoseList[DYNENT_DRAW_BRUSH] is missing" );
	}
	DB_PopStreamPos();
	DB_PushStreamPos( XFILE_BLOCK_RUNTIME );
	if ( varclipMap_t->dynEntClientList[DYNENT_DRAW_MODEL] )
	{
		if ( DB_IsFollowingPtr( varclipMap_t->dynEntClientList[DYNENT_DRAW_MODEL] ) )
		{
			varclipMap_t->dynEntClientList[DYNENT_DRAW_MODEL] = AllocLoad_DynEntityClient();
			DB_RegisterPointerTarget( varclipMap_t->dynEntClientList[DYNENT_DRAW_MODEL], "DynEntityClient" );
			varDynEntityClient = varclipMap_t->dynEntClientList[DYNENT_DRAW_MODEL];
			Load_DynEntityClientArray( true, varclipMap_t->dynEntCount[0] );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varclipMap_t->dynEntClientList[DYNENT_DRAW_MODEL], "DynEntityClient", varclipMap_t->dynEntCount[0] );
		}
	}
	else if ( varclipMap_t->dynEntCount[0] )
	{
		DB_Fail( "clipMap_t->dynEntClientList[DYNENT_DRAW_MODEL] is missing" );
	}
	DB_PopStreamPos();
	DB_PushStreamPos( XFILE_BLOCK_RUNTIME );
	if ( varclipMap_t->dynEntClientList[DYNENT_DRAW_BRUSH] )
	{
		if ( DB_IsFollowingPtr( varclipMap_t->dynEntClientList[DYNENT_DRAW_BRUSH] ) )
		{
			varclipMap_t->dynEntClientList[DYNENT_DRAW_BRUSH] = AllocLoad_DynEntityClient();
			DB_RegisterPointerTarget( varclipMap_t->dynEntClientList[DYNENT_DRAW_BRUSH], "DynEntityClient" );
			varDynEntityClient = varclipMap_t->dynEntClientList[DYNENT_DRAW_BRUSH];
			Load_DynEntityClientArray( true, varclipMap_t->dynEntCount[1] );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varclipMap_t->dynEntClientList[DYNENT_DRAW_BRUSH], "DynEntityClient", varclipMap_t->dynEntCount[1] );
		}
	}
	else if ( varclipMap_t->dynEntCount[1] )
	{
		DB_Fail( "clipMap_t->dynEntClientList[DYNENT_DRAW_BRUSH] is missing" );
	}
	DB_PopStreamPos();
	DB_PushStreamPos( XFILE_BLOCK_RUNTIME );
	if ( varclipMap_t->dynEntServerList[DYNENT_DRAW_MODEL] )
	{
		if ( DB_IsFollowingPtr( varclipMap_t->dynEntServerList[DYNENT_DRAW_MODEL] ) )
		{
			varclipMap_t->dynEntServerList[DYNENT_DRAW_MODEL] = AllocLoad_DynEntityServer();
			DB_RegisterPointerTarget( varclipMap_t->dynEntServerList[DYNENT_DRAW_MODEL], "DynEntityServer" );
			varDynEntityServer = varclipMap_t->dynEntServerList[DYNENT_DRAW_MODEL];
			Load_DynEntityServerArray( true, varclipMap_t->dynEntCount[2] );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varclipMap_t->dynEntServerList[DYNENT_DRAW_MODEL], "DynEntityServer", varclipMap_t->dynEntCount[2] );
		}
	}
	else if ( varclipMap_t->dynEntCount[2] )
	{
		DB_Fail( "clipMap_t->dynEntServerList[DYNENT_DRAW_MODEL] is missing" );
	}
	DB_PopStreamPos();
	DB_PushStreamPos( XFILE_BLOCK_RUNTIME );
	if ( varclipMap_t->dynEntServerList[DYNENT_DRAW_BRUSH] )
	{
		if ( DB_IsFollowingPtr( varclipMap_t->dynEntServerList[DYNENT_DRAW_BRUSH] ) )
		{
			varclipMap_t->dynEntServerList[DYNENT_DRAW_BRUSH] = AllocLoad_DynEntityServer();
			DB_RegisterPointerTarget( varclipMap_t->dynEntServerList[DYNENT_DRAW_BRUSH], "DynEntityServer" );
			varDynEntityServer = varclipMap_t->dynEntServerList[DYNENT_DRAW_BRUSH];
			Load_DynEntityServerArray( true, varclipMap_t->dynEntCount[3] );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varclipMap_t->dynEntServerList[DYNENT_DRAW_BRUSH], "DynEntityServer", varclipMap_t->dynEntCount[3] );
		}
	}
	else if ( varclipMap_t->dynEntCount[3] )
	{
		DB_Fail( "clipMap_t->dynEntServerList[DYNENT_DRAW_BRUSH] is missing" );
	}
	DB_PopStreamPos();
	DB_PushStreamPos( XFILE_BLOCK_RUNTIME );
	if ( varclipMap_t->dynEntCollList[DYNENT_COLL_CLIENT_MODEL] )
	{
		if ( DB_IsFollowingPtr( varclipMap_t->dynEntCollList[DYNENT_COLL_CLIENT_MODEL] ) )
		{
			varclipMap_t->dynEntCollList[DYNENT_COLL_CLIENT_MODEL] = AllocLoad_DynEntityColl();
			DB_RegisterPointerTarget( varclipMap_t->dynEntCollList[DYNENT_COLL_CLIENT_MODEL], "DynEntityColl" );
			varDynEntityColl = varclipMap_t->dynEntCollList[DYNENT_COLL_CLIENT_MODEL];
			Load_DynEntityCollArray( true, varclipMap_t->dynEntCount[0] );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varclipMap_t->dynEntCollList[DYNENT_COLL_CLIENT_MODEL], "DynEntityColl", varclipMap_t->dynEntCount[0] );
		}
	}
	else if ( varclipMap_t->dynEntCount[0] )
	{
		DB_Fail( "clipMap_t->dynEntCollList[DYNENT_COLL_CLIENT_MODEL] is missing" );
	}
	DB_PopStreamPos();
	DB_PushStreamPos( XFILE_BLOCK_RUNTIME );
	if ( varclipMap_t->dynEntCollList[DYNENT_COLL_CLIENT_BRUSH] )
	{
		if ( DB_IsFollowingPtr( varclipMap_t->dynEntCollList[DYNENT_COLL_CLIENT_BRUSH] ) )
		{
			varclipMap_t->dynEntCollList[DYNENT_COLL_CLIENT_BRUSH] = AllocLoad_DynEntityColl();
			DB_RegisterPointerTarget( varclipMap_t->dynEntCollList[DYNENT_COLL_CLIENT_BRUSH], "DynEntityColl" );
			varDynEntityColl = varclipMap_t->dynEntCollList[DYNENT_COLL_CLIENT_BRUSH];
			Load_DynEntityCollArray( true, varclipMap_t->dynEntCount[1] );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varclipMap_t->dynEntCollList[DYNENT_COLL_CLIENT_BRUSH], "DynEntityColl", varclipMap_t->dynEntCount[1] );
		}
	}
	else if ( varclipMap_t->dynEntCount[1] )
	{
		DB_Fail( "clipMap_t->dynEntCollList[DYNENT_COLL_CLIENT_BRUSH] is missing" );
	}
	DB_PopStreamPos();
	DB_PushStreamPos( XFILE_BLOCK_RUNTIME );
	if ( varclipMap_t->dynEntCollList[DYNENT_COLL_SERVER_MODEL] )
	{
		if ( DB_IsFollowingPtr( varclipMap_t->dynEntCollList[DYNENT_COLL_SERVER_MODEL] ) )
		{
			varclipMap_t->dynEntCollList[DYNENT_COLL_SERVER_MODEL] = AllocLoad_DynEntityColl();
			DB_RegisterPointerTarget( varclipMap_t->dynEntCollList[DYNENT_COLL_SERVER_MODEL], "DynEntityColl" );
			varDynEntityColl = varclipMap_t->dynEntCollList[DYNENT_COLL_SERVER_MODEL];
			Load_DynEntityCollArray( true, varclipMap_t->dynEntCount[2] );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varclipMap_t->dynEntCollList[DYNENT_COLL_SERVER_MODEL], "DynEntityColl", varclipMap_t->dynEntCount[2] );
		}
	}
	else if ( varclipMap_t->dynEntCount[2] )
	{
		DB_Fail( "clipMap_t->dynEntCollList[DYNENT_COLL_SERVER_MODEL] is missing" );
	}
	DB_PopStreamPos();
	DB_PushStreamPos( XFILE_BLOCK_RUNTIME );
	if ( varclipMap_t->dynEntCollList[DYNENT_COLL_SERVER_BRUSH] )
	{
		if ( DB_IsFollowingPtr( varclipMap_t->dynEntCollList[DYNENT_COLL_SERVER_BRUSH] ) )
		{
			varclipMap_t->dynEntCollList[DYNENT_COLL_SERVER_BRUSH] = AllocLoad_DynEntityColl();
			DB_RegisterPointerTarget( varclipMap_t->dynEntCollList[DYNENT_COLL_SERVER_BRUSH], "DynEntityColl" );
			varDynEntityColl = varclipMap_t->dynEntCollList[DYNENT_COLL_SERVER_BRUSH];
			Load_DynEntityCollArray( true, varclipMap_t->dynEntCount[3] );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varclipMap_t->dynEntCollList[DYNENT_COLL_SERVER_BRUSH], "DynEntityColl", varclipMap_t->dynEntCount[3] );
		}
	}
	else if ( varclipMap_t->dynEntCount[3] )
	{
		DB_Fail( "clipMap_t->dynEntCollList[DYNENT_COLL_SERVER_BRUSH] is missing" );
	}
	DB_PopStreamPos();
	varint = &varclipMap_t->num_constraints;
	Load_int( false );
	if ( varclipMap_t->constraints )
	{
		if ( DB_IsFollowingPtr( varclipMap_t->constraints ) )
		{
			varclipMap_t->constraints = AllocLoad_PhysConstraint();
			DB_RegisterPointerTarget( varclipMap_t->constraints, "PhysConstraint" );
			varPhysConstraint = varclipMap_t->constraints;
			Load_PhysConstraintArray( true, varclipMap_t->num_constraints );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varclipMap_t->constraints, "PhysConstraint", varclipMap_t->num_constraints );
		}
	}
	else if ( varclipMap_t->num_constraints )
	{
		DB_Fail( "clipMap_t->constraints is missing" );
	}
	DB_PopStreamPos();
}

void Load_clipMap_ptr( bool atStreamStart )
{
	DB_RecursionGuard recursionGuard;
	Load_Stream( atStreamStart, varclipMap_ptr, sizeof( clipMap_t * ) );
	DB_PushStreamPos( XFILE_BLOCK_TEMP );
	if ( *varclipMap_ptr )
	{
		if ( DB_IsFollowingPtr( *varclipMap_ptr ) || DB_IsInsertedPtr( *varclipMap_ptr ) )
		{
			const bool isInserted = DB_IsInsertedPtr( *varclipMap_ptr );
			*varclipMap_ptr = AllocLoad_clipMap_t();
			varclipMap_t = *varclipMap_ptr;
			if ( isInserted )
			{
				void **insertSlot = DB_InsertPointer();
				*insertSlot = const_cast< void * >( reinterpret_cast< const void * >( *varclipMap_ptr ) );
				DB_RegisterAliasSlot( insertSlot, "clipMap_t" );
			}
			else
			{
				DB_RegisterAliasSlot( const_cast< void ** >( reinterpret_cast< const void *const * >( &*varclipMap_ptr ) ), "clipMap_t" );
			}
			Load_clipMap_t( true );
		}
		else
		{
			DB_ConvertOffsetToAliasT( *varclipMap_ptr, "clipMap_t" );
		}
	}
	DB_PopStreamPos();
}

void Load_cStaticModel_t( bool atStreamStart )
{
	Load_Stream( atStreamStart, varcStaticModel_t, sizeof( cStaticModel_s ) );
	varXModelPtr = &varcStaticModel_t->xmodel;
	Load_XModelPtr( false );
	varvec3_t = &varcStaticModel_t->origin;
	Load_vec3_t( false );
	varvec3_t = varcStaticModel_t->invScaledAxis;
	Load_vec3_tArray( false, 3 );
	varvec3_t = &varcStaticModel_t->absmin;
	Load_vec3_t( false );
	varvec3_t = &varcStaticModel_t->absmax;
	Load_vec3_t( false );
}

void Load_cStaticModel_tArray( bool atStreamStart, int count )
{
	cStaticModel_s *var;
	int i;
	Load_StreamArray( atStreamStart, varcStaticModel_t, count, sizeof( cStaticModel_s ) );
	var = varcStaticModel_t;
	for ( i = 0; i < count; ++i )
	{
		varcStaticModel_t = var;
		Load_cStaticModel_t( false );
		++var;
	}
}

void Load_cLeafBrushNodeLeaf_t( bool atStreamStart )
{
	DB_RecursionGuard recursionGuard;
	Load_Stream( atStreamStart, varcLeafBrushNodeLeaf_t, sizeof( cLeafBrushNodeLeaf_t ) );
	if ( varcLeafBrushNodeLeaf_t->brushes )
	{
		if ( DB_IsFollowingPtr( varcLeafBrushNodeLeaf_t->brushes ) )
		{
			varcLeafBrushNodeLeaf_t->brushes = AllocLoad_LeafBrush();
			DB_RegisterPointerTarget( varcLeafBrushNodeLeaf_t->brushes, "u16" );
			varLeafBrush = varcLeafBrushNodeLeaf_t->brushes;
			Load_LeafBrushArray( true, varcLeafBrushNode_t->leafBrushCount );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varcLeafBrushNodeLeaf_t->brushes, "u16", varcLeafBrushNode_t->leafBrushCount );
		}
	}
	else if ( varcLeafBrushNode_t->leafBrushCount )
	{
		DB_Fail( "cLeafBrushNodeLeaf_t->brushes is missing" );
	}
}

void Load_cLeafBrushNodeData_t( bool atStreamStart )
{
	if ( varcLeafBrushNode_t->leafBrushCount > 0 )
	{
		varcLeafBrushNodeLeaf_t = &varcLeafBrushNodeData_t->leaf;
		Load_cLeafBrushNodeLeaf_t( atStreamStart );
	}
	else
	{
		varcLeafBrushNodeChildren_t = &varcLeafBrushNodeData_t->children;
		Load_cLeafBrushNodeChildren_t( atStreamStart );
	}
}

void Load_cLeafBrushNode_t( bool atStreamStart )
{
	Load_Stream( atStreamStart, varcLeafBrushNode_t, sizeof( cLeafBrushNode_s ) );
	varshort = &varcLeafBrushNode_t->leafBrushCount;
	Load_short( false );
	varint = &varcLeafBrushNode_t->contents;
	Load_int( false );
	varcLeafBrushNodeData_t = &varcLeafBrushNode_t->data;
	Load_cLeafBrushNodeData_t( false );
}

void Load_cLeafBrushNode_tArray( bool atStreamStart, int count )
{
	cLeafBrushNode_s *var;
	int i;
	Load_StreamArray( atStreamStart, varcLeafBrushNode_t, count, sizeof( cLeafBrushNode_s ) );
	var = varcLeafBrushNode_t;
	for ( i = 0; i < count; ++i )
	{
		varcLeafBrushNode_t = var;
		Load_cLeafBrushNode_t( false );
		++var;
	}
}

void Load_DynEntityType( bool atStreamStart )
{
	Load_Stream( atStreamStart, varDynEntityType, sizeof( DynEntityType ) );
}

void Load_DynEntityTypeArray( bool atStreamStart, int count )
{
	DynEntityType *var;
	int i;
	Load_StreamArray( atStreamStart, varDynEntityType, count, sizeof( DynEntityType ) );
	var = varDynEntityType;
	for ( i = 0; i < count; ++i )
	{
		varDynEntityType = var;
		Load_DynEntityType( false );
		++var;
	}
}

void Load_CollisionAabbTreeIndex( bool atStreamStart )
{
	varint = &varCollisionAabbTreeIndex->firstChildIndex;
	Load_int( atStreamStart );
}

void Load_AxialMaterialNum( bool atStreamStart )
{
	Load_Stream( atStreamStart, varAxialMaterialNum, sizeof( short3 ) );
	varshort = *varAxialMaterialNum;
	Load_shortArray( false, 3 );
}

void Load_LeafBrush( bool atStreamStart )
{
	DB_RegisterPointerTarget( varLeafBrush, "u16" );
	Load_Stream( atStreamStart, varLeafBrush, sizeof( LeafBrush ) );
	varUnsignedShort = varLeafBrush;
	Load_UnsignedShort( false );
}

void Load_cNode_t( bool atStreamStart )
{
	DB_RecursionGuard recursionGuard;
	Load_Stream( atStreamStart, varcNode_t, sizeof( cNode_t ) );
	if ( varcNode_t->plane )
	{
		if ( DB_IsFollowingPtr( varcNode_t->plane ) )
		{
			varcNode_t->plane = AllocLoad_cplane_t();
			DB_RegisterPointerTarget( varcNode_t->plane, "cplane_t" );
			varcplane_t = varcNode_t->plane;
			Load_cplane_t( true );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varcNode_t->plane, "cplane_t" );
		}
	}
	varshort = varcNode_t->children;
	Load_shortArray( false, 2 );
}

void Load_cNode_tArray( bool atStreamStart, int count )
{
	cNode_t *var;
	int i;
	Load_StreamArray( atStreamStart, varcNode_t, count, sizeof( cNode_t ) );
	var = varcNode_t;
	for ( i = 0; i < count; ++i )
	{
		varcNode_t = var;
		Load_cNode_t( false );
		++var;
	}
}

void Load_cLeaf_t( bool atStreamStart )
{
	Load_Stream( atStreamStart, varcLeaf_t, sizeof( cLeaf_t ) );
	varUnsignedShort = &varcLeaf_t->firstCollAabbIndex;
	Load_UnsignedShort( false );
	varUnsignedShort = &varcLeaf_t->collAabbCount;
	Load_UnsignedShort( false );
	varint = &varcLeaf_t->brushContents;
	Load_int( false );
	varint = &varcLeaf_t->terrainContents;
	Load_int( false );
	varvec3_t = &varcLeaf_t->mins;
	Load_vec3_t( false );
	varvec3_t = &varcLeaf_t->maxs;
	Load_vec3_t( false );
	varint = &varcLeaf_t->leafBrushNode;
	Load_int( false );
	varshort = &varcLeaf_t->cluster;
	Load_short( false );
}

void Load_cLeaf_tArray( bool atStreamStart, int count )
{
	cLeaf_t *var;
	int i;
	Load_StreamArray( atStreamStart, varcLeaf_t, count, sizeof( cLeaf_t ) );
	var = varcLeaf_t;
	for ( i = 0; i < count; ++i )
	{
		varcLeaf_t = var;
		Load_cLeaf_t( false );
		++var;
	}
}

void Load_cLeafBrushNodeChildren_t( bool atStreamStart )
{
	Load_Stream( atStreamStart, varcLeafBrushNodeChildren_t, sizeof( cLeafBrushNodeChildren_t ) );
	varfloat = &varcLeafBrushNodeChildren_t->dist;
	Load_float( false );
	varfloat = &varcLeafBrushNodeChildren_t->range;
	Load_float( false );
	varUnsignedShort = varcLeafBrushNodeChildren_t->childOffset;
	Load_UnsignedShortArray( false, 2 );
}

void Load_CollisionBorder( bool atStreamStart )
{
	DB_RegisterPointerTarget( varCollisionBorder, "CollisionBorder" );
	Load_Stream( atStreamStart, varCollisionBorder, sizeof( CollisionBorder ) );
	varvec3_t = &varCollisionBorder->distEq;
	Load_vec3_t( false );
	varvec_t = &varCollisionBorder->zBase;
	Load_vec_t( false );
	varvec_t = &varCollisionBorder->zSlope;
	Load_vec_t( false );
	varvec_t = &varCollisionBorder->start;
	Load_vec_t( false );
	varvec_t = &varCollisionBorder->length;
	Load_vec_t( false );
}

void Load_CollisionBorderArray( bool atStreamStart, int count )
{
	CollisionBorder *var;
	int i;
	Load_StreamArray( atStreamStart, varCollisionBorder, count, sizeof( CollisionBorder ) );
	for ( i = 0; i < count; ++i )
	{
		DB_RegisterPointerTarget( &varCollisionBorder[i], "CollisionBorder" );
	}
	var = varCollisionBorder;
	for ( i = 0; i < count; ++i )
	{
		varCollisionBorder = var;
		Load_CollisionBorder( false );
		++var;
	}
}

CollisionBorder * AllocLoad_CollisionBorder()
{
	return reinterpret_cast< CollisionBorder * >( DB_AllocStreamPos( 3 ) );
}

void Load_CollisionPartition( bool atStreamStart )
{
	DB_RecursionGuard recursionGuard;
	Load_Stream( atStreamStart, varCollisionPartition, sizeof( CollisionPartition ) );
	varint = &varCollisionPartition->firstTri;
	Load_int( false );
	varint = &varCollisionPartition->firstVertSegment;
	Load_int( false );
	varint = &varCollisionPartition->firstTriSegment;
	Load_int( false );
	if ( varCollisionPartition->borders )
	{
		if ( DB_IsFollowingPtr( varCollisionPartition->borders ) )
		{
			varCollisionPartition->borders = AllocLoad_CollisionBorder();
			DB_RegisterPointerTarget( varCollisionPartition->borders, "CollisionBorder" );
			varCollisionBorder = varCollisionPartition->borders;
			Load_CollisionBorder( true );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varCollisionPartition->borders, "CollisionBorder", varCollisionPartition->borderCount );
		}
	}
}

void Load_CollisionPartitionArray( bool atStreamStart, int count )
{
	CollisionPartition *var;
	int i;
	Load_StreamArray( atStreamStart, varCollisionPartition, count, sizeof( CollisionPartition ) );
	var = varCollisionPartition;
	for ( i = 0; i < count; ++i )
	{
		varCollisionPartition = var;
		Load_CollisionPartition( false );
		++var;
	}
}

void Load_CollisionAabbTree( bool atStreamStart )
{
	Load_Stream( atStreamStart, varCollisionAabbTree, sizeof( CollisionAabbTree ) );
	varvec3_t = &varCollisionAabbTree->origin;
	Load_vec3_t( false );
	varUnsignedShort = &varCollisionAabbTree->materialIndex;
	Load_UnsignedShort( false );
	varUnsignedShort = &varCollisionAabbTree->childCount;
	Load_UnsignedShort( false );
	varvec3_t = &varCollisionAabbTree->halfSize;
	Load_vec3_t( false );
	varCollisionAabbTreeIndex = &varCollisionAabbTree->u;
	Load_CollisionAabbTreeIndex( false );
}

void Load_CollisionAabbTreeArray( bool atStreamStart, int count )
{
	CollisionAabbTree *var;
	int i;
	Load_StreamArray( atStreamStart, varCollisionAabbTree, count, sizeof( CollisionAabbTree ) );
	var = varCollisionAabbTree;
	for ( i = 0; i < count; ++i )
	{
		varCollisionAabbTree = var;
		Load_CollisionAabbTree( false );
		++var;
	}
}

void Load_cmodel_t( bool atStreamStart )
{
	Load_Stream( atStreamStart, varcmodel_t, sizeof( cmodel_t ) );
	varvec3_t = &varcmodel_t->mins;
	Load_vec3_t( false );
	varvec3_t = &varcmodel_t->maxs;
	Load_vec3_t( false );
	varfloat = &varcmodel_t->radius;
	Load_float( false );
	varcLeaf_t = &varcmodel_t->leaf;
	Load_cLeaf_t( false );
}

void Load_cmodel_tArray( bool atStreamStart, int count )
{
	cmodel_t *var;
	int i;
	Load_StreamArray( atStreamStart, varcmodel_t, count, sizeof( cmodel_t ) );
	var = varcmodel_t;
	for ( i = 0; i < count; ++i )
	{
		varcmodel_t = var;
		Load_cmodel_t( false );
		++var;
	}
}

void Load_AxialMaterialNumArray( bool atStreamStart, int count )
{
	short3 *var;
	int i;
	Load_StreamArray( atStreamStart, varAxialMaterialNum, count, sizeof( short3 ) );
	var = varAxialMaterialNum;
	for ( i = 0; i < count; ++i )
	{
		varAxialMaterialNum = var;
		Load_AxialMaterialNum( false );
		++var;
	}
}

void Load_cbrush_t( bool atStreamStart )
{
	DB_RecursionGuard recursionGuard;
	DB_RegisterPointerTarget( varcbrush_t, "cbrush_t" );
	Load_Stream( atStreamStart, varcbrush_t, sizeof( cbrush_t ) );
	varvec3_t = &varcbrush_t->mins;
	Load_vec3_t( false );
	varint = &varcbrush_t->contents;
	Load_int( false );
	varvec3_t = &varcbrush_t->maxs;
	Load_vec3_t( false );
	varuint = &varcbrush_t->numsides;
	Load_uint( false );
	if ( varcbrush_t->sides )
	{
		if ( DB_IsFollowingPtr( varcbrush_t->sides ) )
		{
			varcbrush_t->sides = AllocLoad_cbrushside_t();
			DB_RegisterPointerTarget( varcbrush_t->sides, "cbrushside_t" );
			varcbrushside_t = varcbrush_t->sides;
			Load_cbrushside_t( true );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varcbrush_t->sides, "cbrushside_t" );
		}
	}
	varAxialMaterialNum = varcbrush_t->axialMaterialNum;
	Load_AxialMaterialNumArray( false, 2 );
	if ( varcbrush_t->baseAdjacentSide )
	{
		if ( DB_IsFollowingPtr( varcbrush_t->baseAdjacentSide ) )
		{
			varcbrush_t->baseAdjacentSide = AllocLoad_cbrushedge_t();
			DB_RegisterPointerTarget( varcbrush_t->baseAdjacentSide, "u8" );
			varcbrushedge_t = varcbrush_t->baseAdjacentSide;
			Load_cbrushedge_t( true );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varcbrush_t->baseAdjacentSide, "u8", DB_CountBrushEdges( varcbrush_t ) );
		}
	}
	varAxialMaterialNum = varcbrush_t->firstAdjacentSideOffsets;
	Load_AxialMaterialNumArray( false, 2 );
	varuint = &varcbrush_t->numverts;
	Load_uint( false );
	if ( varcbrush_t->verts )
	{
		if ( DB_IsFollowingPtr( varcbrush_t->verts ) )
		{
			varcbrush_t->verts = AllocLoad_shared_vec3_t();
			DB_RegisterPointerTarget( varcbrush_t->verts, "vec3_t" );
			varshared_vec3_t = varcbrush_t->verts;
			Load_shared_vec3_t( true );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varcbrush_t->verts, "vec3_t" );
		}
	}
}

void Load_cbrush_tArray( bool atStreamStart, int count )
{
	cbrush_t *var;
	int i;
	Load_StreamArray( atStreamStart, varcbrush_t, count, sizeof( cbrush_t ) );
	for ( i = 0; i < count; ++i )
	{
		DB_RegisterPointerTarget( &varcbrush_t[i], "cbrush_t" );
	}
	var = varcbrush_t;
	for ( i = 0; i < count; ++i )
	{
		varcbrush_t = var;
		Load_cbrush_t( false );
		++var;
	}
}

void Load_LeafBrushArray( bool atStreamStart, int count )
{
	LeafBrush *var;
	int i;
	Load_StreamArray( atStreamStart, varLeafBrush, count, sizeof( LeafBrush ) );
	for ( i = 0; i < count; ++i )
	{
		DB_RegisterPointerTarget( &varLeafBrush[i], "u16" );
	}
	var = varLeafBrush;
	for ( i = 0; i < count; ++i )
	{
		varLeafBrush = var;
		Load_LeafBrush( false );
		++var;
	}
}

void Load_DynEntityId( bool atStreamStart )
{
	Load_Stream( atStreamStart, varDynEntityId, sizeof( unsigned short ) );
}

DynEntityPose * AllocLoad_DynEntityPose()
{
	return reinterpret_cast< DynEntityPose * >( DB_AllocStreamPos( 3 ) );
}

void Load_DynEntityPoseArray( bool atStreamStart, int count )
{
	Load_StreamArray( atStreamStart, varDynEntityPose, count, sizeof( DynEntityPose ) );
}

DynEntityClient * AllocLoad_DynEntityClient()
{
	return reinterpret_cast< DynEntityClient * >( DB_AllocStreamPos( 3 ) );
}

void Load_DynEntityClientArray( bool atStreamStart, int count )
{
	Load_StreamArray( atStreamStart, varDynEntityClient, count, sizeof( DynEntityClient ) );
}

DynEntityServer * AllocLoad_DynEntityServer()
{
	return reinterpret_cast< DynEntityServer * >( DB_AllocStreamPos( 3 ) );
}

void Load_DynEntityServerArray( bool atStreamStart, int count )
{
	Load_StreamArray( atStreamStart, varDynEntityServer, count, sizeof( DynEntityServer ) );
}

DynEntityColl * AllocLoad_DynEntityColl()
{
	return reinterpret_cast< DynEntityColl * >( DB_AllocStreamPos( 3 ) );
}

void Load_DynEntityCollArray( bool atStreamStart, int count )
{
	Load_StreamArray( atStreamStart, varDynEntityColl, count, sizeof( DynEntityColl ) );
}

cNode_t * AllocLoad_cNode_t()
{
	return reinterpret_cast< cNode_t * >( DB_AllocStreamPos( 3 ) );
}

cLeaf_t * AllocLoad_cLeaf_t()
{
	return reinterpret_cast< cLeaf_t * >( DB_AllocStreamPos( 3 ) );
}

LeafBrush * AllocLoad_LeafBrush()
{
	return reinterpret_cast< LeafBrush * >( DB_AllocStreamPos( 1 ) );
}

cLeafBrushNodeLeaf_t * AllocLoad_cLeafBrushNodeLeaf_t()
{
	return reinterpret_cast< cLeafBrushNodeLeaf_t * >( DB_AllocStreamPos( 3 ) );
}

cLeafBrushNodeChildren_t * AllocLoad_cLeafBrushNodeChildren_t()
{
	return reinterpret_cast< cLeafBrushNodeChildren_t * >( DB_AllocStreamPos( 3 ) );
}

cLeafBrushNode_s * AllocLoad_cLeafBrushNode_t()
{
	return reinterpret_cast< cLeafBrushNode_s * >( DB_AllocStreamPos( 3 ) );
}

CollisionPartition * AllocLoad_CollisionPartition()
{
	return reinterpret_cast< CollisionPartition * >( DB_AllocStreamPos( 3 ) );
}

CollisionAabbTree * AllocLoad_CollisionAabbTree()
{
	return reinterpret_cast< CollisionAabbTree * >( DB_AllocStreamPos( 15 ) );
}

cmodel_t * AllocLoad_cmodel_t()
{
	return reinterpret_cast< cmodel_t * >( DB_AllocStreamPos( 3 ) );
}

short3 * AllocLoad_AxialMaterialNum()
{
	return reinterpret_cast< short3 * >( DB_AllocStreamPos( 1 ) );
}

cbrush_t * AllocLoad_cbrush_t()
{
	return reinterpret_cast< cbrush_t * >( DB_AllocStreamPos( 15 ) );
}

cStaticModel_s * AllocLoad_cStaticModel_t()
{
	return reinterpret_cast< cStaticModel_s * >( DB_AllocStreamPos( 3 ) );
}

DynEntityType * AllocLoad_DynEntityType()
{
	return reinterpret_cast< DynEntityType * >( DB_AllocStreamPos( 3 ) );
}

DynEntityDef * AllocLoad_DynEntityDef()
{
	return reinterpret_cast< DynEntityDef * >( DB_AllocStreamPos( 3 ) );
}

clipMap_t * AllocLoad_clipMap_t()
{
	return reinterpret_cast< clipMap_t * >( DB_AllocStreamPos( 3 ) );
}

clipMap_t * * AllocLoad_clipMap_ptr()
{
	return reinterpret_cast< clipMap_t * * >( DB_AllocStreamPos( 3 ) );
}
