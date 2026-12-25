/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#include "lost_names.h"
#include "character_list.h"
#include "text.h"

#include <string_view>
#include <utility>

static std::string UsualWeaponFolder( const LoadedZone &zone, std::string_view weaponName )
{
	if ( EndsWithNoCase( weaponName, "_mp" ) )
		return "mp";
	if ( !zone.isMultiplayer )
		return "sp";
	// an actor on a multiplayer map (a dog) brings singleplayer weapons along
	CharacterList list;
	for ( const ZoneAsset &asset : zone.allAssets )
	{
		if ( !ReadCharacterList( asset, list ) )
			continue;
		for ( const AssetName &used : list.assets )
		{
			if ( used.type == ASSET_TYPE_WEAPON && EqualsNoCase( used.name.substr( 3 ), weaponName ) )
				return used.name.substr( 0, 2 );
		}
	}
	return "mp";
}

std::string WeaponFolder( const LoadedZone &zone, const WeaponDef &weapon )
{
	const std::string_view name = WithoutStubMark( weapon.szInternalName );
	const std::string folder = UsualWeaponFolder( zone, name );
	for ( const ZoneAsset &asset : zone.allAssets )
	{
		if ( asset.type != ASSET_TYPE_WEAPON )
			continue;
		if ( asset.header.weapon == &weapon )
			break;
		if ( EqualsNoCase( WithoutStubMark( asset.header.weapon->szInternalName ), name ) )
			return folder == "mp" ? "sp" : "mp";	// two weapons with one name come from both folders
	}
	return folder;
}

std::vector< LoadScreenPicture > FindLoadScreenPictures( const LoadedZone &zone )
{
	std::vector< LoadScreenPicture > pictures;
	bool hasCopy = false;
	for ( size_t i = 0; i < zone.allAssets.size() && zone.allAssets[i].topLevel; ++i )
	{
		const ZoneAsset &asset = zone.allAssets[i];
		if ( asset.type != ASSET_TYPE_MATERIAL )
			continue;
		const std::string_view name = WithoutStubMark( DB_GetXAssetHeaderName( asset.type, &asset.header ) );
		for ( const char *key : { "victoryBackdrop", "defeatBackdrop", "levelBriefing" } )
		{
			if ( !name.starts_with( '$' ) || !EqualsNoCase( name.substr( 1 ), key ) )
				continue;
			// a copy of a material that belongs to another fastfile keeps nothing of it
			const Material *material = asset.header.material;
			std::string source = "$default";
			if ( !IsStub( asset ) )
				source = material->textureCount > 0 && material->textureTable[0].semantic != TS_WATER_MAP && material->textureTable[0].u.image
					? std::string( View( material->textureTable[0].u.image->name ) ) : zone.zoneName + "_" + key;
			hasCopy |= !IsStub( asset );
			pictures.push_back( LoadScreenPicture{ static_cast< int >( i ), key, std::move( source ) } );
		}
	}
	// a menu that shows such a picture only brings a stub with its name along
	if ( !hasCopy )
		pictures.clear();
	return pictures;
}
