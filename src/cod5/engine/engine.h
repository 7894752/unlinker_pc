/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#ifndef ENGINE_H
#define ENGINE_H

#include "database/db_file.h"
#include "database/db_assettypes.h"
#include "database/db_assetlist.h"
#include "universal/surfaceflags.h"

static constexpr unsigned int DB_FASTFILE_VERSION = 387;
static constexpr unsigned int DB_OFFSET_SHIFT = 29;
static constexpr const char *DB_GAME_NAME = "cod5";
static constexpr const char *DB_GAME_TITLE = "Call of Duty: World at War";

extern const char *const g_assetNames[ASSET_TYPE_COUNT];

const char *DB_GetXAssetHeaderName( int type, const XAssetHeader *header );
const char *DB_GetXAssetName( const XAsset *asset );
int DB_FindAssetTypeByName( const char *name );

#include "engine_sizes.h"

#endif
