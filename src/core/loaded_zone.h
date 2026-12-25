/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#ifndef LOADED_ZONE_H
#define LOADED_ZONE_H

#include "zone_stream.h"

#include <cstdint>
#include <string>
#include <vector>

struct ZoneAsset
{
	XAssetType type;
	XAssetHeader header;
	bool topLevel;				// it has an entry in the asset list
	std::vector< int > uses;	// the assets it points to, as places in LoadedZone::allAssets
};

// A fastfile in memory, with the same structures as in the game
struct LoadedZone
{
	std::filesystem::path filePath;
	std::string zoneName;
	uint64_t fileSize = 0;
	uint32_t version = 0;
	XFile header = {};
	uint32_t runtimeArrays = 0;
	bool isMultiplayer = false;

	XAssetList *assetList = nullptr;
	std::vector< ZoneAsset > allAssets;			// the asset list, then the assets that are only inside others
	std::vector< UnsavedAsset > unsavedAssets;
	int errorLog = -1;							// place of the raw file with the errors of linker_pc, -1 without one

	uint64_t hash = 0;							// of the contents, only for a comparison
	uint64_t hashOfDefinedBytes = 0;			// the same without the bytes that the linker leaves undefined

	ZoneBlocks blocks;

	const char *GetScriptString( unsigned int index ) const;
	bool LocatePointer( const void *ptr, int &outBlock, uint32_t &outOffset ) const;
};

// Fails with a DB_LoadError
void DB_LoadFastFile( const std::filesystem::path &path, LoadedZone &outZone, bool forComparison = false );

#endif
