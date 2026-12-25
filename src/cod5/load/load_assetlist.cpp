/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#include "load_common.h"

void Load_XAssetHeader( bool atStreamStart )
{
	DB_RecursionGuard recursionGuard;
	if ( varXAsset->type == ASSET_TYPE_PHYSPRESET )
	{
		varPhysPresetPtr = &varXAssetHeader->physPreset;
		Load_PhysPresetPtr( atStreamStart );
	}
	else if ( varXAsset->type == ASSET_TYPE_PHYSCONSTRAINTS )
	{
		varPhysConstraintsPtr = &varXAssetHeader->physConstraints;
		Load_PhysConstraintsPtr( atStreamStart );
	}
	else if ( varXAsset->type == ASSET_TYPE_DESTRUCTIBLEDEF )
	{
		varDestructibleDefPtr = &varXAssetHeader->destructibleDef;
		Load_DestructibleDefPtr( atStreamStart );
	}
	else if ( varXAsset->type == ASSET_TYPE_XANIMPARTS )
	{
		varXAnimPartsPtr = &varXAssetHeader->parts;
		Load_XAnimPartsPtr( atStreamStart );
	}
	else if ( varXAsset->type == ASSET_TYPE_XMODEL )
	{
		varXModelPtr = &varXAssetHeader->model;
		Load_XModelPtr( atStreamStart );
	}
	else if ( varXAsset->type == ASSET_TYPE_MATERIAL )
	{
		varMaterialHandle = &varXAssetHeader->material;
		Load_MaterialHandle( atStreamStart );
	}
	else if ( varXAsset->type == ASSET_TYPE_TECHNIQUE_SET )
	{
		varMaterialTechniqueSetPtr = &varXAssetHeader->techniqueSet;
		Load_MaterialTechniqueSetPtr( atStreamStart );
	}
	else if ( varXAsset->type == ASSET_TYPE_IMAGE )
	{
		varGfxImagePtr = &varXAssetHeader->image;
		Load_GfxImagePtr( atStreamStart );
	}
	else if ( varXAsset->type == ASSET_TYPE_SOUND )
	{
		varsnd_alias_list_ptr = &varXAssetHeader->sound;
		Load_snd_alias_list_ptr( atStreamStart );
	}
	else if ( varXAsset->type == ASSET_TYPE_LOADED_SOUND )
	{
		varLoadedSoundPtr = &varXAssetHeader->loadSnd;
		Load_LoadedSoundPtr( atStreamStart );
	}
	else if ( varXAsset->type == ASSET_TYPE_CLIPMAP || varXAsset->type == ASSET_TYPE_CLIPMAP_PVS )
	{
		varclipMap_ptr = &varXAssetHeader->clipMap;
		Load_clipMap_ptr( atStreamStart );
	}
	else if ( varXAsset->type == ASSET_TYPE_COMWORLD )
	{
		varComWorldPtr = &varXAssetHeader->comWorld;
		Load_ComWorldPtr( atStreamStart );
	}
	else if ( varXAsset->type == ASSET_TYPE_GAMEWORLD_SP )
	{
		varGameWorldSpPtr = &varXAssetHeader->gameWorldSp;
		Load_GameWorldSpPtr( atStreamStart );
	}
	else if ( varXAsset->type == ASSET_TYPE_GAMEWORLD_MP )
	{
		varGameWorldMpPtr = &varXAssetHeader->gameWorldMp;
		Load_GameWorldMpPtr( atStreamStart );
	}
	else if ( varXAsset->type == ASSET_TYPE_MAP_ENTS )
	{
		varMapEntsPtr = &varXAssetHeader->mapEnts;
		Load_MapEntsPtr( atStreamStart );
	}
	else if ( varXAsset->type == ASSET_TYPE_GFXWORLD )
	{
		varGfxWorldPtr = &varXAssetHeader->world;
		Load_GfxWorldPtr( atStreamStart );
	}
	else if ( varXAsset->type == ASSET_TYPE_LIGHT_DEF )
	{
		varGfxLightDefPtr = &varXAssetHeader->lightDef;
		Load_GfxLightDefPtr( atStreamStart );
	}
	else if ( varXAsset->type == ASSET_TYPE_FONT )
	{
		varFontHandle = &varXAssetHeader->font;
		Load_FontHandle( atStreamStart );
	}
	else if ( varXAsset->type == ASSET_TYPE_MENULIST )
	{
		varMenuListPtr = &varXAssetHeader->menuList;
		Load_MenuListPtr( atStreamStart );
	}
	else if ( varXAsset->type == ASSET_TYPE_MENU )
	{
		varmenuDef_ptr = &varXAssetHeader->menu;
		Load_menuDef_ptr( atStreamStart );
	}
	else if ( varXAsset->type == ASSET_TYPE_LOCALIZE_ENTRY )
	{
		varLocalizeEntryPtr = &varXAssetHeader->localize;
		Load_LocalizeEntryPtr( atStreamStart );
	}
	else if ( varXAsset->type == ASSET_TYPE_WEAPON )
	{
		varWeaponDefPtr = &varXAssetHeader->weapon;
		Load_WeaponDefPtr( atStreamStart );
	}
	else if ( varXAsset->type == ASSET_TYPE_SNDDRIVER_GLOBALS )
	{
		varSndDriverGlobalsPtr = &varXAssetHeader->sndDriverGlobals;
		Load_SndDriverGlobalsPtr( atStreamStart );
	}
	else if ( varXAsset->type == ASSET_TYPE_FX )
	{
		varFxEffectDefHandle = &varXAssetHeader->fx;
		Load_FxEffectDefHandle( atStreamStart );
	}
	else if ( varXAsset->type == ASSET_TYPE_IMPACT_FX )
	{
		varFxImpactTablePtr = &varXAssetHeader->impactFx;
		Load_FxImpactTablePtr( atStreamStart );
	}
	else if ( varXAsset->type == ASSET_TYPE_RAWFILE )
	{
		varRawFilePtr = &varXAssetHeader->rawfile;
		Load_RawFilePtr( atStreamStart );
	}
	else if ( varXAsset->type == ASSET_TYPE_STRINGTABLE )
	{
		varStringTablePtr = &varXAssetHeader->stringTable;
		Load_StringTablePtr( atStreamStart );
	}
	else if ( varXAsset->type == ASSET_TYPE_PACK_INDEX )
	{
		varPackIndexPtr = &varXAssetHeader->packIndex;
		Load_PackIndexPtr( atStreamStart );
	}
	else if ( !DB_LoadUnsavedAsset( varXAsset ) )
	{
		DB_Fail( "unknown asset type %d", static_cast< int >( varXAsset->type ) );
	}
}

void Load_XAsset( bool atStreamStart )
{
	Load_Stream( atStreamStart, varXAsset, sizeof( XAsset ) );
	varXAssetType = &varXAsset->type;
	Load_XAssetType( false );
	varXAssetHeader = &varXAsset->header;
	Load_XAssetHeader( false );
}

void Load_XAssetArray( bool atStreamStart, int count )
{
	XAsset *var;
	int i;
	Load_StreamArray( atStreamStart, varXAsset, count, sizeof( XAsset ) );
	var = varXAsset;
	for ( i = 0; i < count; ++i )
	{
		varXAsset = var;
		Load_XAsset( false );
		++var;
	}
}

void Load_XAssetList( bool atStreamStart )
{
	DB_RecursionGuard recursionGuard;
	Load_Stream( atStreamStart, varXAssetList, sizeof( XAssetList ) );
	DB_PushStreamPos( XFILE_BLOCK_VIRTUAL );
	DB_PushStreamPos( XFILE_BLOCK_TEMP );
	varScriptStringList = &varXAssetList->stringList;
	Load_ScriptStringList( false );
	DB_PopStreamPos();
	varint = &varXAssetList->assetCount;
	Load_int( false );
	if ( varXAssetList->assets )
	{
		if ( DB_IsFollowingPtr( varXAssetList->assets ) )
		{
			varXAssetList->assets = AllocLoad_XAsset();
			DB_RegisterPointerTarget( varXAssetList->assets, "XAsset" );
			varXAsset = varXAssetList->assets;
			Load_XAssetArray( true, varXAssetList->assetCount );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varXAssetList->assets, "XAsset", varXAssetList->assetCount );
		}
	}
	else if ( varXAssetList->assetCount )
	{
		DB_Fail( "XAssetList->assets is missing" );
	}
	DB_PopStreamPos();
}

void Load_XAssetType( bool atStreamStart )
{
	Load_Stream( atStreamStart, varXAssetType, sizeof( XAssetType ) );
}

void Load_XAssetTypeArray( bool atStreamStart, int count )
{
	XAssetType *var;
	int i;
	Load_StreamArray( atStreamStart, varXAssetType, count, sizeof( XAssetType ) );
	var = varXAssetType;
	for ( i = 0; i < count; ++i )
	{
		varXAssetType = var;
		Load_XAssetType( false );
		++var;
	}
}

XAssetList * AllocLoad_XAssetList()
{
	return reinterpret_cast< XAssetList * >( DB_AllocStreamPos( 3 ) );
}

XAssetType * AllocLoad_XAssetType()
{
	return reinterpret_cast< XAssetType * >( DB_AllocStreamPos( 3 ) );
}

XAsset * AllocLoad_XAsset()
{
	return reinterpret_cast< XAsset * >( DB_AllocStreamPos( 3 ) );
}
