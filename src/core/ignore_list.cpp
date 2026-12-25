/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#include "ignore_list.h"
#include "asset_uses.h"
#include "lost_names.h"
#include "text.h"
#include "zone_list.h"

#include <algorithm>
#include <set>
#include <unordered_set>
#include <utility>

namespace
{
	const std::string TECHNIQUE_SET_LINE = "techset,";

	/*
	A weapon names its rumble file, which names two graph files. When the rumble file is part of another fastfile, the names of its
	graphs are not known here. They are "<name>_h.rmb" and "<name>_l.rmb", except for these files of the games.
	*/
	std::string RumbleGraphStem( const std::string &rumble )
	{
		static const std::pair< std::string_view, const char * > exceptions[] =
		{
			{ "ac130_105mm_fire", "damage_heavy" },
			{ "ac130_25mm_fire", "damage_light" },
			{ "ac130_40mm_fire", "defaultweapon_melee" },
			{ "crash_heli_rumble", "tank_rumble" },
			{ "crash_heli_rumble_rest", "tank_rumble" },
			{ "explosion_generic_no_broadcast", "explosion_generic" },
			{ "mig_rumble", "tank_rumble" },
			{ "minigun_rumble", "tank_rumble" },
			{ "sniper_fire", "shotgun_fire" },
			{ "tank_damage_heavy_mp", "tank_damage_heavy" },
			{ "tank_damage_light_mp", "tank_damage_light" },
			{ "tank_damaged_rumble_mp", "tank_damaged_rumble" },
			{ "tank_fire", "tank_fire_sp" },
			{ "tank_fire_mp", "tank_fire" },
			{ "tank_rumble_mp", "tank_rumble" },
		};
		for ( const auto &[name, stem] : exceptions )
		{
			if ( rumble == name )
				return stem;
		}
		return rumble;
	}

	// types that the linker looks up in the raw folder because another asset gives their name
	bool IsLoadedByName( int type )
	{
		return type == ASSET_TYPE_XANIMPARTS || type == ASSET_TYPE_XMODEL || type == ASSET_TYPE_WEAPON || type == ASSET_TYPE_RAWFILE
#ifdef GAME_COD5
			|| type == ASSET_TYPE_DESTRUCTIBLEDEF
#endif
			;
	}

	// The lines for all assets that the zone uses but does not contain
	std::vector< std::string > ForeignAssets( const LoadedZone &zone, const AssetIndex &index )
	{
		std::vector< std::string > lines;
		std::unordered_set< std::string > seen;
		auto add = [&]( int type, const std::string &name )
		{
			std::string line = AssetLine( type, AssetKey( name ) );
			if ( seen.insert( line ).second )
				lines.push_back( std::move( line ) );
		};

		for ( const ZoneAsset &asset : zone.allAssets )
		{
			if ( IsStub( asset ) )
			{
				add( asset.type, DB_GetXAssetHeaderName( asset.type, &asset.header ) + 1 );
				continue;
			}
			for ( const AssetName &used : AssetsUsedByName( zone, index, asset ) )
			{
				if ( !IsLoadedByName( used.type ) || index.Find( used.type, used.name ) >= 0 )
					continue;
				add( used.type, used.name );
				if ( asset.type == ASSET_TYPE_WEAPON && used.type == ASSET_TYPE_RAWFILE )
				{
					const std::string graph = "rumble/" + RumbleGraphStem( AssetKey( used.name ).substr( 7 ) );
					for ( const std::string &file : { graph + "_h.rmb", graph + "_l.rmb" } )
					{
						if ( index.Find( ASSET_TYPE_RAWFILE, file ) < 0 )
							add( ASSET_TYPE_RAWFILE, file );
					}
				}
			}
		}
		for ( const LoadScreenPicture &picture : FindLoadScreenPictures( zone ) )
		{
			if ( IsStub( zone.allAssets[picture.asset] ) )
				add( ASSET_TYPE_MATERIAL, picture.material );
		}
		return lines;
	}

	// the asset list of a fastfile that the games load before this one
	struct BaseList
	{
		std::string zone;
		std::set< std::string > lines;
		bool isUsable = true;	// false when this zone contains assets of the list itself
	};

	// the fastfiles that the games load before this one, in their order
	std::vector< std::string > BaseZones( const LoadedZone &zone )
	{
		std::vector< std::string > bases{ "code_post_gfx", "common" };
		if ( zone.isMultiplayer )
			bases = { "code_post_gfx_mp", "localized_code_post_gfx_mp", "common_mp", "localized_common_mp" };
		const auto self = std::find_if( bases.begin(), bases.end(), [&]( const std::string &base ) { return EqualsNoCase( base, zone.zoneName ); } );
		bases.erase( self, bases.end() );
		return bases;
	}
}

bool WriteIgnoreLists( OutputFolder &out, const LoadedZone &zone, const AssetIndex &index, const std::vector< std::string > &assetList, IgnoreLists &outLists )
{
	const std::vector< std::string > foreignAssets = ForeignAssets( zone, index );
	outLists.foreignAssets = foreignAssets.size();
	if ( foreignAssets.empty() )
		return true;

	std::unordered_set< std::string > contained( assetList.begin(), assetList.end() );
	for ( const LoadScreenPicture &picture : FindLoadScreenPictures( zone ) )
	{
		if ( !IsStub( zone.allAssets[picture.asset] ) )
			contained.insert( AssetLine( ASSET_TYPE_MATERIAL, AssetKey( picture.material ) ) );
	}

	std::vector< BaseList > baseLists;
	for ( const std::string &base : BaseZones( zone ) )
	{
		BaseList list;
		list.zone = base;
		ForEachLine( out.Read( ASSET_LIST_FOLDER + base + ".csv" ), [&]( std::string_view line )
		{
			std::string key = AssetKey( line );
			// the linker skips the technique sets in most asset lists
			if ( key.empty() || ( key.starts_with( TECHNIQUE_SET_LINE ) && base.starts_with( "localized" ) ) )
				return;
			// This zone would lose what it has in common with an asset list of another version. A light definition is never ignored
			if ( contained.contains( key ) && !key.starts_with( "lightdef," ) )
				list.isUsable = false;
			else
				list.lines.insert( std::move( key ) );
		} );
		if ( list.lines.empty() )
			outLists.missingZones.push_back( base );
		else
			baseLists.push_back( std::move( list ) );
	}

	// The linker loads an ignored asset with everything that belongs to it. All that is part of the same fastfile or of one before it
	size_t basesNeeded = 0;
	std::vector< std::string > ownList;
	for ( const std::string &line : foreignAssets )
	{
		const auto base = std::find_if( baseLists.begin(), baseLists.end(), [&]( const BaseList &list ) { return list.lines.contains( line ); } );
		if ( base == baseLists.end() )
			ownList.push_back( line );
		else
			basesNeeded = std::max( basesNeeded, static_cast< size_t >( base - baseLists.begin() ) + 1 );
	}
	for ( size_t i = 0; i < baseLists.size(); ++i )
	{
		if ( baseLists[i].isUsable )
			outLists.lines.push_back( "ignore," + baseLists[i].zone );
		else if ( i < basesNeeded )
			ownList.insert( ownList.end(), baseLists[i].lines.begin(), baseLists[i].lines.end() );
	}
	if ( ownList.empty() )
	{
		outLists.missingZones.clear();
		return true;
	}

	const std::string name = zone.zoneName + "_external";
	outLists.lines.push_back( "ignore," + name );

	// technique sets count in a list that the ignore list includes
	const auto techniqueSets = std::stable_partition( ownList.begin(), ownList.end(), []( const std::string &line ) { return !line.starts_with( TECHNIQUE_SET_LINE ); } );
	if ( techniqueSets != ownList.end() )
	{
		if ( !out.WriteText( "zone_source/" + name + "_techsets.csv", JoinLines( std::vector< std::string >( techniqueSets, ownList.end() ) ) ) )
			return false;
		ownList.erase( techniqueSets, ownList.end() );
		ownList.push_back( "include," + name + "_techsets" );
	}
	return out.WriteText( ASSET_LIST_FOLDER + name + ".csv", JoinLines( ownList ) );
}
