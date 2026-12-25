/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#include "map_static_models.h"
#include "map_angles.h"
#include "map_assets.h"
#include "map_numbers.h"
#include "map_string_order.h"

#include <algorithm>
#include <cfloat>
#include <cmath>
#include <compare>
#include <cstdio>
#include <set>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

namespace map_dump
{

namespace
{
	constexpr int NO_MODEL = -1;
	// The linker turns this spawnflag of a misc_model into this flag of the static model.
	constexpr int NO_SHADOW_SPAWNFLAG = 2;
	constexpr int NO_SHADOW_FLAG = 1;
	// The number of floats tried on both sides of a computed scale.
	constexpr int SCALE_STEPS = 8;
	// The linker removes an entity of this class from the entity text and does nothing else with it.
	constexpr const char *UNUSED_CLASS = "func_group";

	// The linker keeps the inverse of the scaled rotation for the collision of a static model.
	void InverseScaledAxis( const float axis[3][3], float scale, float outAxis[3][3] )
	{
		const float inverseScale = 1.0f / scale;
		for ( int i = 0; i < 3; ++i )
		{
			for ( int k = 0; k < 3; ++k )
				outAxis[i][k] = axis[k][i] * inverseScale;
		}
	}

	bool HasScale( const cStaticModel_s &collision, const float axis[3][3], float scale )
	{
		float inverse[3][3];
		InverseScaledAxis( axis, scale, inverse );
		return std::equal( inverse[0], inverse[0] + 9, collision.invScaledAxis[0] );
	}

	// Finds the scale that the collision has together with a known rotation, the one with the shortest text. Returns 0 if the rotation is
	// another one.
	float ScaleOfCollision( const cStaticModel_s &collision, const float axis[3][3] )
	{
		int row = 0;
		for ( int i = 1; i < 3; ++i )
		{
			if ( std::fabs( axis[i][0] ) > std::fabs( axis[row][0] ) )
				row = i;
		}
		float scale = axis[row][0] / collision.invScaledAxis[0][row];
		if ( !std::isfinite( scale ) || scale <= 0.0f )
			return 0.0f;

		float best = 0.0f;
		for ( int i = 0; i < SCALE_STEPS; ++i )
			scale = std::nextafter( scale, 0.0f );
		for ( int i = -SCALE_STEPS; i <= SCALE_STEPS; ++i, scale = std::nextafter( scale, FLT_MAX ) )
		{
			if ( HasScale( collision, axis, scale ) && ( best == 0.0f || FormatNumber( scale ).size() < FormatNumber( best ).size() ) )
				best = scale;
		}
		return best;
	}

	struct StaticModels
	{
		std::span< const cStaticModel_s > collision;			// in the order of the map file
		std::span< const GfxStaticModelDrawInst > drawn;		// sorted
		std::span< const GfxStaticModelInst > lighting;			// of the drawn models
	};

	StaticModels ListStaticModels( const clipMap_t &collision, const GfxWorld &world )
	{
		StaticModels models;
		models.collision = Elements( collision.staticModelList, collision.numStaticModels );
		if ( world.dpvs.smodelInsts )
			models.drawn = Elements( world.dpvs.smodelDrawInsts, world.dpvs.smodelCount );
		models.lighting = { world.dpvs.smodelInsts, models.drawn.size() };
		return models;
	}

	// Finds the drawn model that belongs to the collision of a static model.
	class ModelPairs
	{
	public:
		explicit ModelPairs( const StaticModels &models )
			: m_models( models ), m_isPaired( models.drawn.size() ), m_drawn( models.collision.size(), NO_MODEL ), m_scales( models.collision.size() )
		{
			for ( size_t i = 0; i < models.drawn.size(); ++i )
				m_modelsAt[Place( models.drawn[i].model, models.drawn[i].placement.origin )].push_back( i );

			for ( size_t i = 0; i < models.collision.size(); ++i )
				PairIf( i, []( const cStaticModel_s &model, const GfxScaledPlacement &placement )
				{
					return HasScale( model, placement.axis, placement.scale ) ? placement.scale : 0.0f;
				} );
			for ( size_t i = 0; i < models.collision.size(); ++i )
				PairIf( i, []( const cStaticModel_s &model, const GfxScaledPlacement &placement )
				{
					return ScaleOfCollision( model, placement.axis );
				} );
		}

		// The drawn model of a collision model or NO_MODEL
		int DrawnModel( size_t collisionIndex ) const { return m_drawn[collisionIndex]; }
		float CollisionScale( size_t collisionIndex ) const { return m_scales[collisionIndex]; }
		bool HasCollision( size_t drawnIndex ) const { return m_isPaired[drawnIndex]; }

	private:
		static std::string Place( const XModel *model, const float origin[3] )
		{
			std::string place( AssetName( model ) );
			place.append( reinterpret_cast< const char * >( origin ), 3 * sizeof( float ) );
			return place;
		}

		// `scaleOf` returns the scale of the collision or 0 if it does not belong to the drawn model.
		template< typename ScaleOf >
		void PairIf( size_t collisionIndex, ScaleOf &&scaleOf )
		{
			const cStaticModel_s &collision = m_models.collision[collisionIndex];
			if ( m_drawn[collisionIndex] != NO_MODEL )
				return;
			const auto models = m_modelsAt.find( Place( collision.xmodel, collision.origin ) );
			if ( models == m_modelsAt.end() )
				return;
			for ( const size_t drawnIndex : models->second )
			{
				if ( m_isPaired[drawnIndex] )
					continue;
				const float scale = scaleOf( collision, m_models.drawn[drawnIndex].placement );
				if ( scale == 0.0f )
					continue;
				m_isPaired[drawnIndex] = true;
				m_drawn[collisionIndex] = static_cast< int >( drawnIndex );
				m_scales[collisionIndex] = scale;
				return;
			}
		}

		const StaticModels &m_models;
		std::unordered_map< std::string, std::vector< size_t > > m_modelsAt;
		std::vector< bool > m_isPaired;
		std::vector< int > m_drawn;
		std::vector< float > m_scales;
	};

	void AddAngles( RemovedEntity &entity, const float axis[3][3] )
	{
		float angles[3];
		AnglesFromAxis( axis, angles );
		entity.AddVectorIfSet( "angles", angles );
	}

	// The color of the light at the model and the primary light that shines on it. Without it the linker chooses the light itself.
	void AddGroundLighting( RemovedEntity &entity, const GfxStaticModelInst &lighting, unsigned int primaryLight )
	{
		if ( !lighting.groundLighting.packed )
			return;
		const unsigned char *color = lighting.groundLighting.array;
		char text[16];
		std::snprintf( text, sizeof( text ), "%02x%02x%02x%02x%02x", color[2], color[1], color[0], color[3], primaryLight );
		entity.Add( "gndLt", text );
	}

	// Some entities have this key twice. The linker takes the first value for the drawn model and the last one for its collision.
	void AddScale( RemovedEntity &entity, float drawnScale, float collisionScale )
	{
		if ( drawnScale != 1.0f || collisionScale != 1.0f )
			entity.Add( "modelscale", FormatNumber( drawnScale ) );
		if ( collisionScale != drawnScale )
			entity.Add( "modelscale", FormatNumber( collisionScale ) );
	}

	RemovedEntity DrawnModelEntity( const StaticModels &models, size_t index, float collisionScale )
	{
		const GfxStaticModelDrawInst &drawn = models.drawn[index];
		RemovedEntity entity( "misc_model" );
		entity.Add( "model", AssetName( drawn.model ) );
		entity.AddVector( "origin", drawn.placement.origin );
		AddAngles( entity, drawn.placement.axis );
		AddScale( entity, drawn.placement.scale, collisionScale );
		if ( drawn.flags & NO_SHADOW_FLAG )
			entity.Add( "spawnflags", std::to_string( NO_SHADOW_SPAWNFLAG ) );
		AddGroundLighting( entity, models.lighting[index], drawn.primaryLightIndex );
		return entity;
	}

	/*
	Tells which of two models the linker loaded first. The asset list shows it for the models of this fastfile. A model of another fastfile is
	not in the list. But the drawn models with the same light are sorted by the addresses of their models, and a later model has a higher one.
	*/
	class LoadingOrder
	{
	public:
		LoadingOrder( const StaticModels &models, const DumpContext &context )
		{
			for ( size_t i = 0; i < context.AssetCount( ASSET_TYPE_XMODEL ); ++i )
				m_places.emplace( context.AssetAt( ASSET_TYPE_XMODEL, i ), Place{ static_cast< int >( i ), 0 } );

			std::set< ModelAndLaterOne > pairs = PairsOfNeighbors( models );
#ifdef GAME_COD5
			AddPairFromBones( pairs, models, context );
#endif
			PlaceForeignModels( pairs );
		}

		bool IsBefore( const XModel *left, const XModel *right ) const { return PlaceOf( left ) < PlaceOf( right ); }

	private:
		using ModelAndLaterOne = std::pair< const XModel *, const XModel * >;		// The later one is from another fastfile.

		struct Place
		{
			int asset;				// the last model of the asset list before it, or the model itself
			int behindAsset;		// 0 for a model of the asset list

			auto operator<=>( const Place & ) const = default;
		};

		Place PlaceOf( const XModel *model ) const
		{
			const auto place = m_places.find( model );
			return place != m_places.end() ? place->second : Place{ -1, 0 };
		}

		std::set< ModelAndLaterOne > PairsOfNeighbors( const StaticModels &models ) const
		{
			std::set< ModelAndLaterOne > pairs;
			for ( size_t i = 1; i < models.drawn.size(); ++i )
			{
				const GfxStaticModelDrawInst &left = models.drawn[i - 1];
				const GfxStaticModelDrawInst &right = models.drawn[i];
				if ( left.primaryLightIndex == right.primaryLightIndex && left.model != right.model && !m_places.contains( right.model ) )
					pairs.emplace( left.model, right.model );
			}
			return pairs;
		}

#ifdef GAME_COD5
		// When there is only one model of another fastfile, its bones can show the place better.
		void AddPairFromBones( std::set< ModelAndLaterOne > &pairs, const StaticModels &models, const DumpContext &context ) const
		{
			const XModel *lastListed = nullptr;
			std::set< const XModel * > foreignModels;
			for ( const GfxStaticModelDrawInst &drawn : models.drawn )
			{
				if ( !m_places.contains( drawn.model ) )
					foreignModels.insert( drawn.model );
				else if ( IsBefore( lastListed, drawn.model ) )
					lastListed = drawn.model;
			}
			if ( foreignModels.size() == 1 )
				pairs.emplace( LastModelBeforeForeignBones( lastListed, context ), *foreignModels.begin() );
		}
#endif

		// The first model of a pair can be from another fastfile too, so a new place can move others. In a damaged file that may never end.
		void PlaceForeignModels( const std::set< ModelAndLaterOne > &pairs )
		{
			constexpr int MAX_ROUNDS = 10;
			bool isMoved = true;
			for ( int round = 0; isMoved && round < MAX_ROUNDS; ++round )
			{
				isMoved = false;
				for ( const auto &[model, foreignModel] : pairs )
				{
					Place place = PlaceOf( model );
					++place.behindAsset;
					if ( PlaceOf( foreignModel ) < place )
					{
						m_places[foreignModel] = place;
						isMoved = true;
					}
				}
			}
		}

		std::unordered_map< const void *, Place > m_places;
	};

	std::vector< size_t > ModelsWithoutCollision( const StaticModels &models, const ModelPairs &pairs, const LoadingOrder &order )
	{
		std::vector< size_t > indexes;
		for ( size_t i = 0; i < models.drawn.size(); ++i )
		{
			if ( !pairs.HasCollision( i ) )
				indexes.push_back( i );
		}
		std::stable_sort( indexes.begin(), indexes.end(), [&]( size_t left, size_t right )
			{ return order.IsBefore( models.drawn[left].model, models.drawn[right].model ); } );
		return indexes;
	}

	// A model of the map file
	struct PlacedModel
	{
		size_t drawnIndex;
		int collisionIndex;		// NO_MODEL when it has no collision

		bool HasCollision() const { return collisionIndex != NO_MODEL; }
	};

	/*
	The collision models are in the order of the map file, the drawn ones are sorted. The linker loads a model when it finds the first entity
	with it. That tells before which collision model the first entity of a model without collision stood; all entities with it go there.
	*/
	std::vector< PlacedModel > PlaceModels( const StaticModels &models, const ModelPairs &pairs, const LoadingOrder &order )
	{
		const std::vector< size_t > withoutCollision = ModelsWithoutCollision( models, pairs, order );
		std::vector< PlacedModel > placed;
		auto next = withoutCollision.begin();
		for ( size_t i = 0; i < models.collision.size(); ++i )
		{
			for ( ; next != withoutCollision.end() && order.IsBefore( models.drawn[*next].model, models.collision[i].xmodel ); ++next )
				placed.push_back( { *next, NO_MODEL } );
			if ( pairs.DrawnModel( i ) != NO_MODEL )
				placed.push_back( { static_cast< size_t >( pairs.DrawnModel( i ) ), static_cast< int >( i ) } );
		}
		for ( ; next != withoutCollision.end(); ++next )
			placed.push_back( { *next, NO_MODEL } );
		return placed;
	}

	// an entity that the linker only uses for the collision
	RemovedEntity CollisionEntity( const GfxStaticModelDrawInst &drawn, float scale )
	{
		RemovedEntity entity( "misc_model" );
		entity.Add( "model", AssetName( drawn.model ) );
		entity.AddVector( "origin", drawn.placement.origin );
		AddAngles( entity, drawn.placement.axis );
		AddScale( entity, scale, scale );
		entity.Add( "classname", UNUSED_CLASS );
		return entity;
	}

	// an entity that only makes the linker load the model
	RemovedEntity LoadingEntity( const XModel *model )
	{
		RemovedEntity entity( "misc_model" );
		entity.Add( "model", AssetName( model ) );
		entity.Add( "classname", UNUSED_CLASS );
		return entity;
	}

	/*
	The linker makes the collision of an entity that is a misc_model by any of its classes, from the last model in it. It draws the entity
	that is one by its last class, with the first model in it. So both can have entities of their own: the first ones make the collision and
	load all models in their order, the other ones are drawn. These are sorted already, and sorting them again does not move any.
	*/
	std::vector< RemovedEntity > SeparateEntities( const StaticModels &models, const ModelPairs &pairs, const std::vector< PlacedModel > &placed )
	{
		std::vector< RemovedEntity > entities;
		const XModel *withoutCollision = nullptr;
		for ( const PlacedModel &model : placed )
		{
			const GfxStaticModelDrawInst &drawn = models.drawn[model.drawnIndex];
			if ( model.HasCollision() )
				entities.push_back( CollisionEntity( drawn, pairs.CollisionScale( model.collisionIndex ) ) );
			else if ( drawn.model != withoutCollision )
			{
				withoutCollision = drawn.model;
				entities.push_back( LoadingEntity( drawn.model ) );
			}
		}
		for ( size_t i = 0; i < models.drawn.size(); ++i )
		{
			RemovedEntity entity = DrawnModelEntity( models, i, models.drawn[i].placement.scale );
			if ( pairs.HasCollision( i ) )
				entity.Add( "model", AssetName( withoutCollision ) );
			entities.push_back( std::move( entity ) );
		}
		return entities;
	}
}

std::vector< RemovedEntity > StaticModelEntities( const clipMap_t &collision, const GfxWorld &world, DumpContext &context )
{
	const StaticModels models = ListStaticModels( collision, world );
	const ModelPairs pairs( models );
	const std::vector< PlacedModel > placed = PlaceModels( models, pairs, LoadingOrder( models, context ) );
	const size_t withCollision = std::ranges::count_if( placed, &PlacedModel::HasCollision );
	if ( withCollision < models.collision.size() )
	{
		context.Loss( "misc_model", std::to_string( models.collision.size() - withCollision ) +
			" models have collision but are not drawn; they are missing in the map" );
	}
	if ( withCollision < placed.size() )
	{
		if ( context.IsExact() )
			return SeparateEntities( models, pairs, placed );
		context.Loss( "misc_model", "the places of " + std::to_string( placed.size() - withCollision ) + " models without collision in the "
			"entity list are not in the fastfile; after linking, equal models can stand in another order (no effect in the game, --exact keeps it)" );
	}

	std::vector< RemovedEntity > entities;
	for ( const PlacedModel &model : placed )
	{
		const float scale = model.HasCollision() ? pairs.CollisionScale( model.collisionIndex ) : models.drawn[model.drawnIndex].placement.scale;
		entities.push_back( DrawnModelEntity( models, model.drawnIndex, scale ) );
	}
	return entities;
}

}
