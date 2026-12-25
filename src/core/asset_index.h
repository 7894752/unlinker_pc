/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#ifndef ASSET_INDEX_H
#define ASSET_INDEX_H

#include "loaded_zone.h"

#include <array>
#include <string>
#include <string_view>
#include <unordered_map>

// an asset the way a zone list names it; weapons have their folder in front ("mp/ak47")
struct AssetName
{
	XAssetType type;
	std::string name;
};

// finds the assets of a zone by type and name; assets that the zone only refers to (name starts with ',') are not in it
class AssetIndex
{
public:
	explicit AssetIndex( const LoadedZone &zone );

	// index into LoadedZone::allAssets, -1 when the zone does not contain the asset
	int Find( int type, std::string_view name ) const;

private:
	std::array< std::unordered_map< std::string, int >, ASSET_TYPE_COUNT > m_byName;
};

bool IsStub( const ZoneAsset &asset );

// true for the collision of a map, which brings all other parts of the map along
bool IsMap( const ZoneAsset &asset );

// "m/x", "mc/x", "w/x" and "wc/x" are materials for different geometry, all made from the file x. The folder is always in small letters.
struct MaterialName
{
	std::string_view folder;	// with the slash, empty for other materials
	std::string_view file;
};

MaterialName SplitMaterialName( std::string_view name );

std::string_view TextOfRawFile( const RawFile &file );

#endif
