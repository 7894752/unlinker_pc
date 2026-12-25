/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#include "engine.h"
#include <cstring>

const char *const g_assetNames[ASSET_TYPE_COUNT] =
{
	"xmodelpieces",
	"physpreset",
	"physconstraints",
	"destructibledef",
	"xanim",
	"xmodel",
	"material",
	"techset",
	"image",
	"sound",
	"loaded_sound",
	"col_map_sp",
	"col_map_mp",
	"com_map",
	"game_map_sp",
	"game_map_mp",
	"map_ents",
	"gfx_map",
	"lightdef",
	"ui_map",
	"font",
	"menufile",
	"menu",
	"localize",
	"weapon",
	"snddriverglobals",
	"fx",
	"impactfx",
	"aitype",
	"mptype",
	"character",
	"xmodelalias",
	"rawfile",
	"stringtable",
	"packindex",
};

const char *DB_GetXAssetHeaderName( int type, const XAssetHeader *header )
{
	if ( !header || !header->data )
		return "";

	switch ( type )
	{
	case ASSET_TYPE_XMODELPIECES:		return header->xmodelPieces->name ? header->xmodelPieces->name : "";
	case ASSET_TYPE_PHYSPRESET:			return header->physPreset->name ? header->physPreset->name : "";
	case ASSET_TYPE_PHYSCONSTRAINTS:	return header->physConstraints->name ? header->physConstraints->name : "";
	case ASSET_TYPE_DESTRUCTIBLEDEF:	return header->destructibleDef->name ? header->destructibleDef->name : "";
	case ASSET_TYPE_XANIMPARTS:			return header->parts->name ? header->parts->name : "";
	case ASSET_TYPE_XMODEL:				return header->model->name ? header->model->name : "";
	case ASSET_TYPE_MATERIAL:			return header->material->info.name ? header->material->info.name : "";
	case ASSET_TYPE_TECHNIQUE_SET:		return header->techniqueSet->name ? header->techniqueSet->name : "";
	case ASSET_TYPE_IMAGE:				return header->image->name ? header->image->name : "";
	case ASSET_TYPE_SOUND:				return header->sound->aliasName ? header->sound->aliasName : "";
	case ASSET_TYPE_LOADED_SOUND:		return header->loadSnd->name ? header->loadSnd->name : "";
	case ASSET_TYPE_CLIPMAP:
	case ASSET_TYPE_CLIPMAP_PVS:		return header->clipMap->name ? header->clipMap->name : "";
	case ASSET_TYPE_COMWORLD:			return header->comWorld->name ? header->comWorld->name : "";
	case ASSET_TYPE_GAMEWORLD_SP:		return header->gameWorldSp->name ? header->gameWorldSp->name : "";
	case ASSET_TYPE_GAMEWORLD_MP:		return header->gameWorldMp->name ? header->gameWorldMp->name : "";
	case ASSET_TYPE_MAP_ENTS:			return header->mapEnts->name ? header->mapEnts->name : "";
	case ASSET_TYPE_GFXWORLD:			return header->world->name ? header->world->name : "";
	case ASSET_TYPE_LIGHT_DEF:			return header->lightDef->name ? header->lightDef->name : "";
	case ASSET_TYPE_FONT:				return header->font->fontName ? header->font->fontName : "";
	case ASSET_TYPE_MENULIST:			return header->menuList->name ? header->menuList->name : "";
	case ASSET_TYPE_MENU:				return header->menu->window.name ? header->menu->window.name : "";
	case ASSET_TYPE_LOCALIZE_ENTRY:		return header->localize->name ? header->localize->name : "";
	case ASSET_TYPE_WEAPON:				return header->weapon->szInternalName ? header->weapon->szInternalName : "";
	case ASSET_TYPE_SNDDRIVER_GLOBALS:	return header->sndDriverGlobals->name ? header->sndDriverGlobals->name : "";
	case ASSET_TYPE_FX:					return header->fx->name ? header->fx->name : "";
	case ASSET_TYPE_IMPACT_FX:			return header->impactFx->name ? header->impactFx->name : "";
	case ASSET_TYPE_RAWFILE:			return header->rawfile->name ? header->rawfile->name : "";
	case ASSET_TYPE_STRINGTABLE:		return header->stringTable->name ? header->stringTable->name : "";
	case ASSET_TYPE_PACK_INDEX:			return header->packIndex->name ? header->packIndex->name : "";
	default:							return "";
	}
}

const char *DB_GetXAssetName( const XAsset *asset )
{
	if ( !asset )
		return "";
	return DB_GetXAssetHeaderName( asset->type, &asset->header );
}

int DB_FindAssetTypeByName( const char *name )
{
	if ( !name )
		return -1;
	for ( int i = 0; i < ASSET_TYPE_COUNT; ++i )
	{
		if ( _stricmp( g_assetNames[i], name ) == 0 )
			return i;
	}
	return -1;
}
