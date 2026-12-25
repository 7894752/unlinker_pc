/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#include "map_string_order.h"

#ifdef GAME_COD5

#include "asset_fields.h"
#include "script_string_nodes.h"

#include <algorithm>
#include <climits>
#include <cstdint>
#include <map>
#include <string_view>
#include <unordered_map>
#include <unordered_set>

namespace map_dump
{

namespace
{
	/*
	A long string needs two nodes and starts at an even number. When this leaves a node free in front of it, the next short string gets that
	one.
	*/
	bool IsLongString( std::string_view string )
	{
		return CountStringNodes( string ) > 1;
	}

	struct ScriptString
	{
		int number;		// in the string table, 0 when no asset of the fastfile uses the string
		bool isLong;
	};

	class StringTable
	{
	public:
		explicit StringTable( const DumpContext &context ) : m_context( context )
		{
			for ( int number = 1; number < context.ScriptStringCount(); ++number )
				m_numbers.emplace( context.ScriptString( number ), number );
		}

		ScriptString FindName( std::string_view targetname ) const
		{
			const auto found = m_numbers.find( ToLower( targetname ) );
			return { found != m_numbers.end() ? found->second : 0, IsLongString( targetname ) };
		}

		ScriptString Get( int number ) const
		{
			return { number, IsLongString( m_context.ScriptString( number ) ) };
		}

	private:
		const DumpContext &m_context;
		std::unordered_map< std::string, int > m_numbers;
	};

	bool IsDynamic( const MapEntity &entity )
	{
		return IsClass( entity, "dyn_model" ) || IsClass( entity, "dyn_brushmodel" );
	}

	// Finds places for the names of dynamic entities between the other entities, which have their original order.
	class NameOrder
	{
	public:
		NameOrder( const std::vector< MapEntity > &entities, const StringTable &table )
		{
			int highest[2] = {};
			for ( const MapEntity &entity : entities )
			{
				const std::string_view name = entity.Value( "targetname" );
				if ( !name.empty() && !IsDynamic( entity ) )
				{
					const ScriptString string = table.FindName( name );
					highest[string.isLong] = std::max( highest[string.isLong], string.number );
				}
				m_highest[false].push_back( highest[false] );
				m_highest[true].push_back( highest[true] );
			}
		}

		size_t PlaceOf( const ScriptString &string ) const
		{
			const std::vector< int > &highest = m_highest[string.isLong];
			const auto later = std::ranges::upper_bound( highest, string.number );
			return string.number != 0 && later != highest.end() ? later - highest.begin() : END_OF_TEXT;
		}

	private:
		std::vector< int > m_highest[2];	// of the short and the long names up to each entity
	};

	RemovedEntity EntityWithName( std::string_view name )
	{
		RemovedEntity entity( "info_null" );
		entity.Add( "targetname", name );
		return entity;
	}

	/*
	The linker sorts the dynamic entities and mixes them. An order that leads to the stored one can have the names in another order than the original.
	So other entities get the same names in front of the dynamic ones, which stand at the end of the text.
	*/
	std::vector< PlacedEntity > NamesOfDynamicEntities( const std::vector< MapEntity > &entities, const StringTable &table )
	{
		std::map< int, std::string_view > names;
		for ( const MapEntity &entity : entities )
		{
			const std::string_view name = entity.Value( "targetname" );
			if ( !name.empty() && IsDynamic( entity ) )
				names.emplace( table.FindName( name ).number, name );
		}
		names.erase( 0 );

		const NameOrder order( entities, table );
		const size_t firstDynamic = std::ranges::find_if( entities, IsDynamic ) - entities.begin();
		std::vector< PlacedEntity > placed;
		for ( const auto &[number, name] : names )
			placed.push_back( { std::min( firstDynamic, order.PlaceOf( { number, IsLongString( name ) } ) ), EntityWithName( name ) } );
		return placed;
	}

	std::map< int, const XModel * > ModelsInLoadingOrder( const DumpContext &context )
	{
		std::map< int, const XModel * > models;
		for ( size_t i = 0; i < context.AssetCount( ASSET_TYPE_XMODEL ); ++i )
		{
			const XModel *model = static_cast< const XModel * >( context.AssetAt( ASSET_TYPE_XMODEL, i ) );
			models.emplace( context.ListPlace( ASSET_TYPE_XMODEL, model ), model );
		}
		models.erase( -1 );
		return models;
	}

	int LastStaticModel( const std::vector< MapEntity > &entities, const DumpContext &context )
	{
		int last = -1;
		for ( const MapEntity &entity : entities )
		{
			if ( IsClass( entity, "misc_model" ) )
				last = std::max( last, context.ListPlace( ASSET_TYPE_XMODEL, context.FindAsset( ASSET_TYPE_XMODEL, entity.Value( "model" ) ) ) );
		}
		return last;
	}

	// The first asset behind the map that brings strings of other fastfiles or strings that are no bones of a model.
	int FirstWeaponOrAnimation( int behind, const DumpContext &context )
	{
		int first = INT_MAX;
		const auto add = [&]( int assetType, const void *asset )
		{
			const int place = context.ListPlace( assetType, asset );
			if ( place > behind )
				first = std::min( first, place );
		};
		for ( size_t i = 0; i < context.AssetCount( ASSET_TYPE_WEAPON ); ++i )
		{
			const WeaponDef *weapon = static_cast< const WeaponDef * >( context.AssetAt( ASSET_TYPE_WEAPON, i ) );
			add( ASSET_TYPE_WEAPON, weapon );
			add( ASSET_TYPE_XMODEL, weapon->handXModel );
			for ( const XModel *model : weapon->gunXModel )
				add( ASSET_TYPE_XMODEL, model );
		}
		for ( size_t i = 0; i < context.AssetCount( ASSET_TYPE_XANIMPARTS ); ++i )
			add( ASSET_TYPE_XANIMPARTS, context.AssetAt( ASSET_TYPE_XANIMPARTS, i ) );
		return first;
	}

	struct EnteredString
	{
		ScriptString string;
		size_t entity;		// END_OF_TEXT for a bone
	};

	// The new strings of the map in the order in which the linker finds them: bones of the static models, names of the entities, bones of the models behind them.
	std::vector< EnteredString > EnteredStrings( const std::vector< MapEntity > &entities, const StringTable &table, const DumpContext &context )
	{
		std::vector< EnteredString > strings;
		int highest[2] = {};
		const auto enter = [&]( const ScriptString &string, size_t entity )
		{
			// The numbers rise. A string with a lower one was there before.
			int &last = highest[string.isLong];
			if ( string.number != 0 && string.number <= last )
				return;
			last = std::max( last, string.number );
			strings.push_back( { string, entity } );
		};
		const auto enterBones = [&]( const XModel &model )
		{
			for ( const uint16_t bone : Elements( model.boneNames, model.numBones ) )
			{
				if ( bone != 0 )
					enter( table.Get( bone ), END_OF_TEXT );
			}
		};

		const std::map< int, const XModel * > models = ModelsInLoadingOrder( context );
		const int lastStaticModel = LastStaticModel( entities, context );
		const auto firstBehind = models.upper_bound( lastStaticModel );
		for ( auto model = models.begin(); model != firstBehind; ++model )
			enterBones( *model->second );
		std::unordered_set< std::string > names;
		for ( size_t i = 0; i < entities.size(); ++i )
		{
			const std::string_view name = entities[i].Value( "targetname" );
			if ( !name.empty() && names.insert( ToLower( name ) ).second )
				enter( table.FindName( name ), i );
		}
		const auto end = models.lower_bound( FirstWeaponOrAnimation( lastStaticModel, context ) );
		for ( auto model = firstBehind; model != end; ++model )
			enterBones( *model->second );

		// Then come unknown strings. The next one in the table only tells something when it got a free place in front of a long one.
		const ScriptString next = table.Get( highest[false] + 1 );
		if ( !next.isLong && next.number < highest[true] )
			enter( next, END_OF_TEXT );
		return strings;
	}

	/*
	A short string behind a long one shows how many short strings were entered before the long one: with an odd count it has the higher number, with an even one it
	got the free place in front of the long one. When the names in the entity text give the other result, one is missing.
	*/
	std::vector< size_t > PlacesOfMissingNames( const std::vector< EnteredString > &strings )
	{
		std::vector< size_t > places;
		const EnteredString *longString = nullptr;		// behind the last short one
		bool isOdd = false;
		bool isCountKnown = false;
		bool hasNames = false;
		for ( const EnteredString &entered : strings )
		{
			const auto &[string, entity] = entered;
			if ( !string.isLong )
			{
				if ( longString && string.number != 0 )
				{
					const bool wasOdd = string.number > longString->string.number;
					if ( isCountKnown && hasNames && wasOdd != isOdd )
						places.push_back( longString->entity );
					isOdd = wasOdd;
					isCountKnown = true;
					hasNames = false;
				}
				longString = nullptr;
				isOdd = !isOdd;
			}
			else if ( string.number != 0 && !longString )
				longString = &entered;
			hasNames |= entity != END_OF_TEXT;
		}
		return places;
	}
}

const XModel *LastModelBeforeForeignBones( const XModel *lastStaticModel, const DumpContext &context )
{
	const std::map< int, const XModel * > models = ModelsInLoadingOrder( context );
	std::map< int, int > firstPlaces;		// for the string of each bone the place of the first model with it
	for ( const auto &[place, model] : models )
	{
		for ( const uint16_t bone : Elements( model->boneNames, model->numBones ) )
			firstPlaces.emplace( bone, place );
		if ( model == lastStaticModel )
			break;
	}
	firstPlaces.erase( 0 );

	const StringTable table( context );
	int number = 0;
	int last = -1;
	int lastBeforeForeign = -1;
	for ( const auto &[bone, place] : firstPlaces )
	{
		// A long string says nothing, because the short one in front of it can be a later one in a free place.
		if ( bone > number + 1 && !table.Get( number + 1 ).isLong )
			lastBeforeForeign = last;
		number = bone;
		last = std::max( last, place );
	}
	const auto found = models.find( lastBeforeForeign );
	return found != models.end() ? found->second : nullptr;
}

std::vector< size_t > PlacesOfNames( const std::vector< MapEntity > &kept, const std::vector< RemovedEntity > &removed, const DumpContext &context )
{
	const StringTable table( context );
	const NameOrder order( kept, table );
	std::vector< size_t > places;
	for ( const RemovedEntity &entity : removed )
	{
		const std::string_view name = entity.Value( "targetname" );
		places.push_back( name.empty() ? END_OF_TEXT : order.PlaceOf( table.FindName( name ) ) );
	}
	return places;
}

std::string WithMissingNames( std::string_view text, const DumpContext &context )
{
	const StringTable table( context );
	const std::string inOrder = InsertEntities( text, NamesOfDynamicEntities( ParseMapEntities( text ), table ) );

	std::vector< PlacedEntity > missing;
	for ( const size_t place : PlacesOfMissingNames( EnteredStrings( ParseMapEntities( inOrder ), table, context ) ) )
		missing.push_back( { place, EntityWithName( "unlinker_" + std::to_string( missing.size() + 1 ) ) } );
	return InsertEntities( inOrder, std::move( missing ) );
}

}

#endif
