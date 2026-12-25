/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#include "map_entities.h"
#include "map_constraints.h"
#include "map_dyn_entities.h"
#include "map_entity_text.h"
#include "map_lights.h"
#include "map_static_models.h"
#include "map_string_order.h"

#include <algorithm>

namespace map_dump
{

namespace
{
	// The entities that the linker did not remove, letter by letter as in the .d3dbsp file
	std::string_view KeptText( const MapEnts &entities )
	{
		if ( !entities.entityString || entities.numEntityChars <= 0 )
			return {};
		const std::string_view text( entities.entityString, entities.numEntityChars );
		return text.substr( 0, text.find( '\0' ) );
	}

	void AddAtEnd( std::vector< PlacedEntity > &placed, const std::vector< RemovedEntity > &entities )
	{
		for ( const RemovedEntity &entity : entities )
			placed.push_back( { END_OF_TEXT, entity } );
	}

#ifdef GAME_COD5
	// The linker numbers ropes and other constraints in the order of the text. Each constraint has to stand before the same rope as in the original.
	void AddBetweenRopes( std::vector< PlacedEntity > &placed, const std::vector< MapEntity > &kept, const std::vector< ConstraintEntities::Constraint > &constraints )
	{
		std::vector< size_t > ropes;
		for ( size_t i = 0; i < kept.size(); ++i )
		{
			if ( IsClass( kept[i], "rope" ) )
				ropes.push_back( i );
		}
		for ( const auto &[ropesBefore, entity] : constraints )
			placed.push_back( { ropesBefore < std::ssize( ropes ) ? ropes[ropesBefore] : END_OF_TEXT, entity } );
	}

	// The names show where some of the dynamic entities stood. The others follow without changing the order.
	void AddBetweenNames( std::vector< PlacedEntity > &placed, const std::vector< MapEntity > &kept, const std::vector< RemovedEntity > &entities, const DumpContext &context )
	{
		std::vector< size_t > places = PlacesOfNames( kept, entities, context );
		for ( size_t i = places.size(); i > 1; --i )
			places[i - 2] = std::min( places[i - 2], places[i - 1] );
		for ( size_t i = 0; i < entities.size(); ++i )
			placed.push_back( { places[i], entities[i] } );
	}
#endif
}

std::string EntityText( const MapAssets &map, DumpContext &context )
{
	const std::string_view keptText = KeptText( *map.entities );
	const std::vector< MapEntity > kept = ParseMapEntities( keptText );
	const std::vector< RemovedEntity > staticModels = StaticModelEntities( *map.collision, *map.world, context );
	const std::vector< RemovedEntity > dynamicEntities = DynamicEntities( *map.collision, context );

	std::vector< PlacedEntity > placed;
#ifdef GAME_COD5
	std::vector< MapEntity > named = kept;
	named.insert( named.end(), dynamicEntities.begin(), dynamicEntities.end() );
	const ConstraintEntities constraints = FindConstraintEntities( *map.collision, named, context );
	AddBetweenRopes( placed, kept, constraints.constraints );
	AddAtEnd( placed, constraints.ends );
#endif
	AddAtEnd( placed, LightTargets( *map.lights, kept ) );
	AddAtEnd( placed, staticModels );
#ifdef GAME_COD5
	if ( context.IsExact() )
	{
		AddAtEnd( placed, dynamicEntities );
		return WithMissingNames( InsertEntities( keptText, std::move( placed ) ), context ) + '\n';
	}
	AddBetweenNames( placed, kept, dynamicEntities, context );
#else
	AddAtEnd( placed, dynamicEntities );
#endif
	return InsertEntities( keptText, std::move( placed ) ) + '\n';
}

}
