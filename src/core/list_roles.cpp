/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#include "list_roles.h"
#include "asset_uses.h"
#include "character_list.h"
#include "effect_order.h"
#include "text.h"

#include <algorithm>
#include <climits>
#include <string>
#include <unordered_map>
#include <unordered_set>

namespace
{
	// assets that the linker adds to the asset list when another asset uses them; all others are only stored inside their user
	bool IsListedWhenUsed( const ZoneAsset &asset )
	{
		switch ( asset.type )
		{
		case ASSET_TYPE_TECHNIQUE_SET:
		case ASSET_TYPE_FX:
		case ASSET_TYPE_XMODEL:
		case ASSET_TYPE_XMODELPIECES:
		case ASSET_TYPE_LIGHT_DEF:
		case ASSET_TYPE_XANIMPARTS:
		case ASSET_TYPE_RAWFILE:
		case ASSET_TYPE_WEAPON:
		case ASSET_TYPE_COMWORLD:
		case ASSET_TYPE_GFXWORLD:
		case ASSET_TYPE_MAP_ENTS:
		case ASSET_TYPE_GAMEWORLD_SP:
		case ASSET_TYPE_GAMEWORLD_MP:
#ifdef GAME_COD5
		case ASSET_TYPE_DESTRUCTIBLEDEF:
#endif
			return true;
		default:
			return false;
		}
	}

	// the asset list stands in front of the assets that are only stored inside others
	int ListLength( const LoadedZone &zone )
	{
		int length = 0;
		while ( length < static_cast< int >( zone.allAssets.size() ) && zone.allAssets[length].topLevel )
			++length;
		return length;
	}

	class RootFinder
	{
	public:
		RootFinder( const LoadedZone &zone, const AssetIndex &index, const std::vector< int > &earlyAssets )
			: m_zone( zone )
			, m_isEarly( zone.allAssets.size() )
			, m_uses( zone.allAssets.size() )
			, m_pass( zone.allAssets.size(), 0 )
		{
			for ( int asset : earlyAssets )
				m_isEarly[asset] = true;
			for ( size_t i = 0; i < zone.allAssets.size(); ++i )
			{
				m_uses[i] = zone.allAssets[i].uses;
				if ( IsStub( zone.allAssets[i] ) )
					continue;
				for ( const AssetName &used : AssetsUsedByName( zone, index, zone.allAssets[i] ) )
				{
					const int asset = index.Find( used.type, used.name );
					if ( asset >= 0 )
						m_uses[i].push_back( asset );
				}
				if ( IsMap( zone.allAssets[i] ) )
				{
					for ( int used : zone.allAssets[i].uses )
					{
						if ( zone.allAssets[used].type == ASSET_TYPE_PHYSPRESET )
							m_mapPresets.push_back( used );
					}
				}
			}
		}

		// Marks everything that is loaded together with an asset
		void Load( int root )
		{
			++m_curPass;
			m_hasMap = false;
			m_hasForeignMaterial = false;
			m_hasEffect = false;
			std::vector< int > open{ root };
			m_pass[root] = m_curPass;
			while ( !open.empty() )
			{
				const int asset = open.back();
				open.pop_back();
				m_hasMap |= m_zone.allAssets[asset].type == ASSET_TYPE_GFXWORLD;
				m_hasForeignMaterial |= m_zone.allAssets[asset].type == ASSET_TYPE_MATERIAL && IsStub( m_zone.allAssets[asset] );
				m_hasEffect |= m_zone.allAssets[asset].type == ASSET_TYPE_FX;
				for ( int used : m_uses[asset] )
				{
					if ( m_pass[used] == m_curPass )
						continue;
					m_pass[used] = m_curPass;
					open.push_back( used );
				}
			}
		}

		// true when the marked assets explain why this one is in the asset list
		bool IsExplained( int asset ) const
		{
			const ZoneAsset &entry = m_zone.allAssets[asset];
			if ( IsStub( entry ) && !NeedsReason( asset ) )
				return true;
			// The linker also loads the materials that belong to other fastfiles and, for a map, materials that nothing uses in the end.
			// They are not stored, but their technique sets are
			if ( entry.type == ASSET_TYPE_TECHNIQUE_SET && ( m_hasMap || m_hasForeignMaterial ) )
				return true;
			if ( m_pass[asset] != m_curPass )
				return false;
			// the physics of a model are not listed, unless a dynamic entity or an effect asked for them first
			if ( entry.type == ASSET_TYPE_PHYSPRESET )
				return ( m_hasEffect && EqualsNoCase( View( entry.header.physPreset->name ), "default" ) )
					|| std::find( m_mapPresets.begin(), m_mapPresets.end(), asset ) != m_mapPresets.end();
			return IsListedWhenUsed( entry );
		}

		// The linker loads the static models of a map in their order before everything else that belongs to it. So what stands between them
		// or in another order was loaded before the map, and what stands behind them was loaded by the map, even when nothing explains it.
		// Returns the first asset that the map itself has loaded.
		int FirstOfMap( int first, int map ) const
		{
			const std::unordered_map< int, int > places = StaticModelPlaces( map );
			int next = NO_PLACE;	// the place of the model behind the current asset
			bool isBeforeModels = false;
			int unexplained = -1;	// the last one
			for ( int asset = map - 1; asset >= first; --asset )
			{
				const ZoneAsset &entry = m_zone.allAssets[asset];
				const auto model = places.find( asset );
				if ( model != places.end() )
				{
					if ( model->second != NO_PLACE && model->second > next )
						return asset + 1;
					if ( model->second != NO_PLACE )
						next = model->second;
					isBeforeModels = true;
				}
				else if ( isBeforeModels && entry.type != ASSET_TYPE_TECHNIQUE_SET && entry.type != ASSET_TYPE_MATERIAL )
					return asset + 1;
				else if ( unexplained < 0 && !IsExplained( asset ) )
					unexplained = asset;
			}
			return isBeforeModels || unexplained < 0 ? first : unexplained + 1;
		}

		// The linker loads the models of a weapon in the order of its members. One that stands in front of an earlier member was loaded before
		// the weapon. Returns the first asset that the weapon itself has loaded.
		int FirstOfWeapon( int first, int weapon ) const
		{
			int lastModel = -1;
			int start = first;
			for ( int used : m_uses[weapon] )
			{
				if ( m_zone.allAssets[used].type != ASSET_TYPE_XMODEL || used < first || used >= weapon )
					continue;
				if ( used < lastModel && !IsStub( m_zone.allAssets[used] ) )
					start = std::max( start, used + 1 );
				lastModel = std::max( lastModel, used );
			}
			return start;
		}

		// true for an asset of another fastfile that is only there because something loaded it before the "ignore" lines
		bool NeedsReason( int asset ) const
		{
			return m_isEarly[asset];
		}

	private:
		static constexpr int NO_PLACE = INT_MAX;

		// The static models of a map with the place of their first use. A model without collision is only in the graphics of the map, which are
		// sorted, so its place is not known.
		std::unordered_map< int, int > StaticModelPlaces( int map ) const
		{
			std::unordered_map< const XModel *, int > models;
			const clipMap_t *collision = m_zone.allAssets[map].header.clipMap;
			for ( unsigned int i = 0; collision->staticModelList && i < collision->numStaticModels; ++i )
				models.emplace( collision->staticModelList[i].xmodel, static_cast< int >( i ) );
			for ( int used : m_uses[map] )
			{
				if ( m_zone.allAssets[used].type != ASSET_TYPE_GFXWORLD )
					continue;
				const GfxWorld *world = m_zone.allAssets[used].header.world;
				for ( unsigned int i = 0; world->dpvs.smodelDrawInsts && i < world->dpvs.smodelCount; ++i )
					models.emplace( world->dpvs.smodelDrawInsts[i].model, NO_PLACE );
			}

			std::unordered_map< int, int > places;
			for ( int asset = 0; asset < map; ++asset )
			{
				const ZoneAsset &entry = m_zone.allAssets[asset];
				const auto found = entry.type == ASSET_TYPE_XMODEL ? models.find( entry.header.model ) : models.end();
				if ( found != models.end() )
					places.emplace( asset, found->second );
			}
			return places;
		}

		const LoadedZone &m_zone;
		std::vector< bool > m_isEarly;
		std::vector< std::vector< int > > m_uses;
		std::vector< int > m_pass;
		std::vector< int > m_mapPresets;
		int m_curPass = 0;
		bool m_hasMap = false;
		bool m_hasForeignMaterial = false;
		bool m_hasEffect = false;
	};
}

std::vector< int > FindEarlyAssets( const LoadedZone &zone, const AssetIndex &index )
{
	std::unordered_set< int > used;
	std::unordered_set< std::string > namedEffects;	// an effect has only the names of the effects that it uses
	for ( const ZoneAsset &asset : zone.allAssets )
	{
		used.insert( asset.uses.begin(), asset.uses.end() );
		if ( asset.type != ASSET_TYPE_FX || IsStub( asset ) )
			continue;
		for ( const AssetName &effect : AssetsUsedByName( zone, index, asset ) )
			namedEffects.insert( AssetKey( effect.name ) );
	}

	std::vector< int > earlyAssets;
	bool hasUserBehind = false;	// an effect or a weapon that can have loaded the effects before it without telling
	for ( int place = ListLength( zone ) - 1; place >= 0; --place )
	{
		const ZoneAsset &asset = zone.allAssets[place];
		const bool isStub = IsStub( asset );
		switch ( asset.type )
		{
		case ASSET_TYPE_MATERIAL:
		case ASSET_TYPE_TECHNIQUE_SET:
			break;
		case ASSET_TYPE_FX:
			if ( !isStub || used.contains( place ) || namedEffects.contains( AssetKey( WithoutStubMark( View( asset.header.fx->name ) ) ) ) )
				hasUserBehind = true;
			else if ( !hasUserBehind )
				earlyAssets.push_back( place );
			break;
		default:
			if ( isStub )
				earlyAssets.push_back( place );
			if ( asset.type != ASSET_TYPE_XMODEL && asset.type != ASSET_TYPE_PHYSPRESET )
				hasUserBehind = isStub && asset.type == ASSET_TYPE_WEAPON;
			break;
		}
	}
	std::reverse( earlyAssets.begin(), earlyAssets.end() );
	return earlyAssets;
}

std::vector< ListRole > FindListRoles( const LoadedZone &zone, const AssetIndex &index, EffectOrder &effectOrder, const std::vector< int > &earlyAssets )
{
	std::vector< ListRole > roles( zone.allAssets.size() );
	const int listed = ListLength( zone );
	if ( listed == 0 )
		return roles;

	const int last = zone.errorLog >= 0 ? zone.errorLog - 1 : listed - 1;

	// An asset stands directly behind the assets that were loaded for it
	RootFinder finder( zone, index, earlyAssets );
	for ( int asset = last; asset >= 0; )
	{
		if ( IsStub( zone.allAssets[asset] ) && !finder.NeedsReason( asset ) )
		{
			--asset;
			continue;
		}
		roles[asset].needsLine = true;
		finder.Load( asset );
		int first = asset;
		for ( int entry = asset - 1; entry >= 0; --entry )
		{
			if ( finder.IsExplained( entry ) )
				first = entry;
			else if ( !IsMap( zone.allAssets[asset] ) || !effectOrder.IsHidden( entry, asset ) )
				break;
		}
		if ( IsMap( zone.allAssets[asset] ) )
			first = finder.FirstOfMap( first, asset );
		else if ( zone.allAssets[asset].type == ASSET_TYPE_WEAPON )
			first = finder.FirstOfWeapon( first, asset );
		asset = effectOrder.Resolve( first, asset ) - 1;
	}

	// The list of a character script begins with the script itself. A script that brings nothing along was loaded as a raw file
	CharacterList list;
	std::vector< int > lists;
	for ( int script = 0; script <= last; ++script )
	{
		if ( !roles[script].needsLine || !ReadCharacterList( zone.allAssets[script], list ) )
			continue;
		finder.Load( script );
		for ( int asset = script + 1; asset <= last && finder.IsExplained( asset ); ++asset )
		{
			roles[asset].needsLine = false;
			roles[script].isCharacterList = true;
		}
		if ( roles[script].isCharacterList )
			lists.push_back( script );
	}

	// Lists and the actors of a map load other lists
	auto addLists = [&]( int user )
	{
		for ( const AssetName &used : AssetsUsedByName( zone, index, zone.allAssets[user] ) )
		{
			const int script = used.type == ASSET_TYPE_RAWFILE ? index.Find( used.type, used.name ) : -1;
			if ( script >= 0 && !roles[script].isCharacterList && ReadCharacterList( zone.allAssets[script], list ) )
			{
				roles[script].isCharacterList = true;
				lists.push_back( script );
			}
		}
	};
	for ( size_t i = 0; i < zone.allAssets.size(); ++i )
	{
		if ( zone.allAssets[i].type == ASSET_TYPE_MAP_ENTS && !IsStub( zone.allAssets[i] ) )
			addLists( static_cast< int >( i ) );
	}
	for ( size_t i = 0; i < lists.size(); ++i )
		addLists( lists[i] );
	return roles;
}
