/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#include "map_dyn_entities.h"
#include "map_angles.h"
#include "map_assets.h"
#include "map_constraints.h"

#include <algorithm>
#include <array>
#include <climits>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <iterator>
#include <map>
#include <set>
#include <span>
#include <string>

namespace map_dump
{

namespace
{
	// The linker loads the model, the effects, the pieces and the preset of one entity after the other. The asset list shows the order.
	struct LastAssets
	{
		int last;			// places in the asset list, -1 for none
		int lastButOne;

		// Several entities can need the same last asset. The first one of them also needs the assets directly before it.
		bool operator<( const LastAssets &other ) const
		{
			return last != other.last ? last < other.last : lastButOne > other.lastButOne;
		}
	};

	LastAssets LastAssetsOf( const DynEntityDef &definition, const DumpContext &context )
	{
		std::set< int > places = { -1 };
		places.insert( context.ListPlace( ASSET_TYPE_XMODEL, definition.xModel ) );
		places.insert( context.ListPlace( ASSET_TYPE_FX, definition.destroyFx ) );
		places.insert( context.ListPlace( ASSET_TYPE_XMODELPIECES, definition.destroyPieces ) );
		places.insert( context.ListPlace( ASSET_TYPE_PHYSPRESET, definition.physPreset ) );
		return { *places.rbegin(), places.size() > 1 ? *std::next( places.rbegin() ) : -1 };
	}

	struct SortedEntity
	{
		const DynEntityDef *definition;
		int key;				// the number of the brush model or, for a model, the number of different models before it
		LastAssets assets;
		size_t position;		// in the list before the sort
	};

	// Brush models come first. For the linker two entities with the same model are never equal.
	int CompareEntities( const void *left, const void *right )
	{
		const SortedEntity &a = *static_cast< const SortedEntity * >( left );
		const SortedEntity &b = *static_cast< const SortedEntity * >( right );
		const bool isModelA = a.definition->xModel != nullptr;
		const bool isModelB = b.definition->xModel != nullptr;
		if ( isModelA != isModelB )
			return isModelA ? 1 : -1;
		if ( isModelA )
			return a.key < b.key ? -1 : 1;
		return a.key - b.key;
	}

	/*
	A model of another fastfile is not in the asset list. But the stored entities are sorted by the addresses of their models, and a model that
	the linker loads later has a higher one. So the entities with such a model stood behind the first entity with the model before it, except when
	something else had loaded that model earlier. Then a model that is stored behind it has a lower place in the asset list than its entity.
	*/
	void PlaceForeignModels( std::span< SortedEntity > models, const DumpContext &context )
	{
		std::vector< int > nextPlaces( models.size() + 1, INT_MAX );		// the lowest place of the models that are stored behind
		for ( size_t i = models.size(); i-- > 0; )
		{
			const int place = context.ListPlace( ASSET_TYPE_XMODEL, models[i].definition->xModel );
			nextPlaces[i] = place < 0 ? nextPlaces[i + 1] : std::min( place, nextPlaces[i + 1] );
		}

		int lastLoaded = -1;		// the last asset in the list when the linker had loaded the model before
		for ( size_t first = 0, end; first < models.size(); first = end )
		{
			end = first + 1;
			while ( end < models.size() && models[end].key == models[first].key )
				++end;
			const std::span< SortedEntity > sameModel = models.subspan( first, end - first );
			const int modelPlace = context.ListPlace( ASSET_TYPE_XMODEL, models[first].definition->xModel );
			if ( modelPlace < 0 )
			{
				for ( SortedEntity &entity : sameModel )
				{
					if ( entity.assets.last < lastLoaded )
						entity.assets = { lastLoaded, -1 };
				}
			}
			const int firstEntity = std::ranges::min( sameModel, {}, []( const SortedEntity &entity ) { return entity.assets.last; } ).assets.last;
			lastLoaded = std::max( lastLoaded, firstEntity < nextPlaces[end] ? firstEntity : modelPlace );
		}
	}

	std::vector< SortedEntity > StoredEntities( const clipMap_t &collision, const DumpContext &context )
	{
#ifdef GAME_COD5
		// The linker reserves places for models that the game makes itself.
		const int modelCount = std::min< int >( collision.originalDynEntCount, collision.dynEntCount[DYNENT_DRAW_MODEL] );
#else
		const int modelCount = collision.dynEntCount[DYNENT_DRAW_MODEL];
#endif
		std::vector< SortedEntity > entities;
		if ( const DynEntityDef *brushes = collision.dynEntDefList[DYNENT_DRAW_BRUSH] )
		{
			for ( int i = 0; i < collision.dynEntCount[DYNENT_DRAW_BRUSH]; ++i )
				entities.push_back( { &brushes[i], brushes[i].brushModel, LastAssetsOf( brushes[i], context ) } );
		}
		if ( const DynEntityDef *models = collision.dynEntDefList[DYNENT_DRAW_MODEL] )
		{
			const size_t firstModel = entities.size();
			int differentModels = 0;
			for ( int i = 0; i < modelCount; ++i )
			{
				if ( i > 0 && models[i].xModel != models[i - 1].xModel )
					++differentModels;
				entities.push_back( { &models[i], differentModels, LastAssetsOf( models[i], context ) } );
			}
			PlaceForeignModels( std::span( entities ).subspan( firstModel ), context );
		}
		return entities;
	}

#ifdef GAME_COD5
	constexpr int GENERATE_PRESET_SPAWNFLAG = 16;

	// The linker makes an empty preset for an entity with this spawnflag. The presets from files always have a mass.
	bool HasGeneratedPreset( const DynEntityDef &definition )
	{
		const PhysPreset *preset = definition.physPreset;
		return preset && !IsStandIn( preset ) && preset->mass == 0.0f && preset->gravityScale == 0.0f;
	}

	// A generated preset has the name of the model or, for a brush model, a number that counts the generated presets.
	int GeneratedNumber( const SortedEntity &entity )
	{
		const DynEntityDef &definition = *entity.definition;
		return !definition.xModel && HasGeneratedPreset( definition ) ? std::atoi( std::string( AssetName( definition.physPreset ) ).c_str() ) : 0;
	}

	// Moves the brush models with a numbered preset behind as many models as their number tells.
	std::vector< SortedEntity > InOrderOfGeneratedPresets( const std::vector< SortedEntity > &entities )
	{
		std::vector< SortedEntity > numbered;
		std::vector< SortedEntity > others;
		for ( const SortedEntity &entity : entities )
			( GeneratedNumber( entity ) ? numbered : others ).push_back( entity );
		std::ranges::stable_sort( numbered, {}, GeneratedNumber );

		std::vector< SortedEntity > order;
		std::set< const XModel * > modelsWithPreset;
		size_t next = 0;
		for ( const SortedEntity &entity : others )
		{
			while ( next < numbered.size() && numbered[next].assets < entity.assets
				&& GeneratedNumber( numbered[next] ) <= static_cast< int >( modelsWithPreset.size() + next + 1 ) )
				order.push_back( numbered[next++] );
			order.push_back( entity );
			if ( HasGeneratedPreset( *entity.definition ) )
				modelsWithPreset.insert( entity.definition->xModel );
		}
		order.insert( order.end(), numbered.begin() + next, numbered.end() );
		return order;
	}
#endif

	/*
	The linker sorts the entities with the quicksort of the C library, which mixes the entities of the same model. Sorting a list
	with the same models the same way shows from which position the entity of each place comes. An entity that is written at that
	position ends at its old place again.
	*/
	std::vector< size_t > PositionsBeforeSort( std::vector< SortedEntity > entities )
	{
		for ( size_t i = 0; i < entities.size(); ++i )
			entities[i].position = i;
		std::qsort( entities.data(), entities.size(), sizeof( SortedEntity ), CompareEntities );
		std::vector< size_t > positions;
		for ( const SortedEntity &entity : entities )
			positions.push_back( entity.position );
		return positions;
	}

	// The linker has to load the assets of the entities in the order of the asset list.
	std::vector< const DynEntityDef * > OrderBeforeSort( const clipMap_t &collision, const DumpContext &context )
	{
		// The quicksort needs up to the square of the count for equal entities, and a damaged file can have very many.
		constexpr uint64_t MAX_COMPARISONS = 500'000'000;

		const std::vector< SortedEntity > stored = StoredEntities( collision, context );
		std::vector< SortedEntity > sorted = stored;
		std::vector< const DynEntityDef * > order( stored.size() );
		const uint64_t comparisonsOfRound = uint64_t{ stored.size() } * stored.size();
		bool isComplete = false;
		for ( uint64_t comparisons = 0; !isComplete && comparisons < MAX_COMPARISONS; comparisons += comparisonsOfRound )
		{
			std::ranges::stable_sort( sorted, []( const SortedEntity &a, const SortedEntity &b ) { return a.assets < b.assets; } );
#ifdef GAME_COD5
			sorted = InOrderOfGeneratedPresets( sorted );
#endif
			const std::vector< size_t > positions = PositionsBeforeSort( sorted );
			isComplete = true;
			for ( size_t i = 0; i < stored.size(); ++i )
			{
				order[positions[i]] = stored[i].definition;
				// Of the entities with the same model one that needs a later asset can get the position of another one. It must move back.
				LastAssets &assets = sorted[positions[i]].assets;
				if ( assets < stored[i].assets )
				{
					assets = stored[i].assets;
					isComplete = false;
				}
			}
		}
		return order;
	}

	std::string BrushModelName( unsigned int number )
	{
		return "*" + std::to_string( number );
	}

	// The preset of the model is the default.
	void AddPhysPreset( RemovedEntity &entity, const DynEntityDef &definition, const DumpContext &context )
	{
		const PhysPreset *modelPreset = definition.xModel ? definition.xModel->physPreset : nullptr;
		if ( definition.physPreset != modelPreset && !context.HadNoPhysicsPreset( definition ) )
			entity.AddIfSet( "physPreset", AssetName( definition.physPreset ) );
	}

#ifdef GAME_COD5
	// The linker copies these spawnflags: start in physics, activate, no bullet damage, no explosive damage, always floats.
	constexpr int COPIED_SPAWNFLAGS = 1 | 2 | 4 | 8 | 32;

	void AddGameKeys( RemovedEntity &entity, const DynEntityDef &definition, const DumpContext &context )
	{
		int spawnflags = definition.flags & COPIED_SPAWNFLAGS;
		if ( HasGeneratedPreset( definition ) )
			spawnflags |= GENERATE_PRESET_SPAWNFLAG;
		else
			AddPhysPreset( entity, definition, context );
		entity.AddIntIfSet( "spawnflags", spawnflags );
		entity.AddIfSet( "targetname", context.ScriptString( definition.targetname ) );
	}
#else
	void AddGameKeys( RemovedEntity &entity, const DynEntityDef &definition, const DumpContext &context )
	{
		AddPhysPreset( entity, definition, context );
		entity.AddVectorIfSet( "momofinertia", definition.mass.momentsOfInertia );
		entity.AddVectorIfSet( "prodofinertia", definition.mass.productsOfInertia );
	}
#endif

	// The search for the angles of a vertical object can take a second, and copies of a prefab have the same rotation. So each one is searched once.
	class KnownRotations
	{
	public:
		const std::array< float, 3 > &AnglesOf( const float quat[4] )
		{
			std::array< uint32_t, 4 > bits;
			std::memcpy( bits.data(), quat, sizeof( bits ) );
			const auto [rotation, isNew] = m_angles.try_emplace( bits );
			if ( isNew )
				AnglesFromQuat( quat, rotation->second.data() );
			return rotation->second;
		}

	private:
		std::map< std::array< uint32_t, 4 >, std::array< float, 3 > > m_angles;		// by the bits of the quaternion
	};

	// Many angles give the rotation of a vertical object. The ropes and constraints that hang on it need the right ones.
	void FitAnglesToConstraints( const DynEntityDef &definition, const clipMap_t &collision, const DumpContext &context, std::array< float, 3 > &angles )
	{
#ifdef GAME_COD5
		const ConstraintEnds ends( collision, context.ScriptString( definition.targetname ), context );
		const auto areRight = [&]( const float tested[3] ) { return ends.Fit( definition.pose.origin, tested ); };
		std::array< float, 3 > others;
		if ( !areRight( angles.data() ) && AnglesFromQuat( definition.pose.quat, areRight, others.data() ) )
			angles = others;
#else
		(void)definition, (void)collision, (void)context, (void)angles;
#endif
	}

	RemovedEntity DynamicEntity( const DynEntityDef &definition, KnownRotations &rotations, const clipMap_t &collision, const DumpContext &context )
	{
		std::array< float, 3 > angles = rotations.AnglesOf( definition.pose.quat );
		FitAnglesToConstraints( definition, collision, context, angles );

		RemovedEntity entity( definition.xModel ? "dyn_model" : "dyn_brushmodel" );
		if ( definition.xModel )
			entity.Add( "model", AssetName( definition.xModel ) );
		else
			entity.Add( "model", BrushModelName( definition.brushModel ) );

		entity.AddVector( "origin", definition.pose.origin );
		entity.AddVectorIfSet( "angles", angles.data() );

		entity.Add( "type", definition.type == DYNENT_TYPE_DESTRUCT ? "destruct" : "clutter" );
		if ( definition.physicsBrushModel )
			entity.Add( "physicsmodel", BrushModelName( definition.physicsBrushModel ) );
		entity.AddIfSet( "destroyEfx", AssetName( definition.destroyFx ) );
		entity.AddIfSet( "destroyPieces", AssetName( definition.destroyPieces ) );
		entity.AddIntIfSet( "health", definition.health );
		entity.AddVectorIfSet( "centerofmass", definition.mass.centerOfMass );
		AddGameKeys( entity, definition, context );
		return entity;
	}
}

std::vector< RemovedEntity > DynamicEntities( const clipMap_t &collision, const DumpContext &context )
{
	std::vector< RemovedEntity > entities;
	KnownRotations rotations;
	for ( const DynEntityDef *definition : OrderBeforeSort( collision, context ) )
		entities.push_back( DynamicEntity( *definition, rotations, collision, context ) );
	return entities;
}

}
