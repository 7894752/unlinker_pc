/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#include "map_constraints.h"

#ifdef GAME_COD5

#include "map_angles.h"
#include "map_numbers.h"

#include <algorithm>
#include <cmath>
#include <string>
#include <unordered_map>
#include <unordered_set>

namespace map_dump
{

namespace
{
	constexpr int POSITION_STEPS = 12;

	struct Placement
	{
		float origin[3];
		float axis[3][3];
	};

	// One of the two points of a constraint. Its position is relative to the entity it hangs on.
	struct Point
	{
		AttachPointType type;
		std::string entity;
		const float *position;
	};

	Point FirstPoint( const PhysConstraint &constraint, const DumpContext &context )
	{
		return { constraint.attach_point_type1, context.ScriptString( constraint.target_ent1 ), constraint.pos };
	}

	Point SecondPoint( const PhysConstraint &constraint, const DumpContext &context )
	{
		return { constraint.attach_point_type2, context.ScriptString( constraint.target_ent2 ), constraint.pos2 };
	}

	// Rounded in the same places as in the linker.
	void ToEntitySpace( const float world[3], const Placement &placement, float outLocal[3] )
	{
		float offset[3];
		for ( int i = 0; i < 3; ++i )
			offset[i] = static_cast< float >( static_cast< double >( world[i] ) - placement.origin[i] );
		for ( int i = 0; i < 3; ++i )
		{
			const float *axis = placement.axis[i];
			const double sum = static_cast< double >( axis[0] ) * offset[0] + static_cast< double >( axis[1] ) * offset[1] + static_cast< double >( axis[2] ) * offset[2];
			outLocal[i] = static_cast< float >( sum );
		}
	}

	// Finds the coordinates of the map file that the linker turned into the position relative to an entity. false when they are only close.
	bool ToWorldSpace( const float local[3], const Placement &placement, float outWorld[3] )
	{
		constexpr double FLOAT_ERROR = 1.0 / ( 1 << 22 );
		const double localSize = std::hypot( static_cast< double >( local[0] ), static_cast< double >( local[1] ), static_cast< double >( local[2] ) );
		std::vector< float > coordinates[3];
		for ( int i = 0; i < 3; ++i )
		{
			const double approximate = static_cast< double >( placement.origin[i] ) + static_cast< double >( local[0] ) * placement.axis[0][i] +
				static_cast< double >( local[1] ) * placement.axis[1][i] + static_cast< double >( local[2] ) * placement.axis[2][i];
			const double error = ( localSize + std::fabs( approximate ) + std::fabs( placement.origin[i] ) ) * FLOAT_ERROR;
			coordinates[i] = DecimalsNear( approximate, error, POSITION_STEPS );
			outWorld[i] = static_cast< float >( approximate );
		}

		int64_t bestDistance = INT64_MAX;
		for ( const float x : coordinates[0] )
		{
			for ( const float y : coordinates[1] )
			{
				for ( const float z : coordinates[2] )
				{
					const float world[3] = { x, y, z };
					float moved[3];
					ToEntitySpace( world, placement, moved );
					const int64_t distance = VectorDistance( moved, local );
					if ( distance >= bestDistance )
						continue;
					bestDistance = distance;
					std::copy( world, world + 3, outWorld );
					if ( distance == 0 )
						return true;
				}
			}
		}
		return false;
	}

	class ConstraintFinder
	{
	public:
		ConstraintFinder( const std::vector< MapEntity > &entities, const DumpContext &context ) : m_context( context )
		{
			// The linker takes the last entity when several have the same name.
			for ( const MapEntity &entity : entities )
			{
				const std::string name = ToLower( entity.Value( "targetname" ) );
				if ( name.empty() )
					continue;
				if ( IsClass( entity, "dyn_model" ) || IsClass( entity, "dyn_brushmodel" ) )
					m_dynamicEntities[name] = &entity;
				else if ( IsClass( entity, "script_model" ) || IsClass( entity, "script_brushmodel" ) )
					m_scriptEntities[name] = &entity;
			}
		}

		// The rope itself is still in the entity text. The info_null entities at its ends are gone.
		void AddRope( const PhysConstraint &constraint, const MapEntity &rope )
		{
			float origin[3];
			ReadVector( rope, "origin", origin );
			AddRopeEnd( FirstPoint( constraint, m_context ), rope.Value( "target" ), origin );
			AddRopeEnd( SecondPoint( constraint, m_context ), rope.Value( "target2" ), origin );
			++m_ropeCount;
		}

		void AddConstraint( const PhysConstraint &constraint )
		{
			const Point first = FirstPoint( constraint, m_context );
			const Point second = SecondPoint( constraint, m_context );
			float origin[3];
			WorldPosition( first.type == ATTACH_POINT_WORLD ? first : second, origin );

			const bool isHinge = constraint.type == CONSTRAINT_HINGE;
			RemovedEntity entity( isHinge ? "dyn_hingeconstraint" : "dyn_pointconstraint" );
			entity.AddIfSet( "targetname", m_context.ScriptString( constraint.targetname ) );
			entity.AddVector( "origin", origin );
			entity.AddVectorIfSet( "angles", constraint.dir );
			AddTarget( entity, "target", first, origin );
			AddTarget( entity, "target2", second, origin );
			entity.AddIntIfSet( "health", constraint.min_health );
			entity.AddFloatIfSet( "damp", constraint.damp );
			entity.AddFloatIfSet( "length", constraint.distance );
			entity.AddFloatIfSet( "force_scale", constraint.scale[0] );
			entity.AddFloatIfSet( "length_scale", constraint.scale[1] );
			if ( isHinge )
			{
				entity.AddFloatIfSet( "min_angle", constraint.minAngle );
				entity.AddFloatIfSet( "max_angle", constraint.maxAngle );
			}
			m_found.constraints.push_back( { m_ropeCount, std::move( entity ) } );
		}

		ConstraintEntities TakeResult() { return std::move( m_found ); }

	private:
		bool FindPlacement( const Point &point, Placement &outPlacement ) const
		{
			const auto &entities = point.type == ATTACH_POINT_DYNENT ? m_dynamicEntities : m_scriptEntities;
			const auto found = entities.find( ToLower( point.entity ) );
			if ( point.type == ATTACH_POINT_WORLD || found == entities.end() )
				return false;
			float angles[3];
			ReadVector( *found->second, "origin", outPlacement.origin );
			ReadVector( *found->second, "angles", angles );
			AnglesToAxis( angles, outPlacement.axis );
			return true;
		}

		void WorldPosition( const Point &point, float outWorld[3] ) const
		{
			Placement placement;
			if ( FindPlacement( point, placement ) )
				ToWorldSpace( point.position, placement, outWorld );
			else
				std::copy( point.position, point.position + 3, outWorld );
		}

		void AddRopeEnd( const Point &point, std::string_view name, const float ropeOrigin[3] )
		{
			// A rope can also hang on an entity directly, and without a target it ends at its own origin.
			const bool needsNoEntity = point.type == ATTACH_POINT_WORLD
				? std::equal( ropeOrigin, ropeOrigin + 3, point.position )
				: EqualsNoCase( name, point.entity );
			if ( name.empty() || needsNoEntity )
				return;
			float origin[3];
			WorldPosition( point, origin );
			AddInfoNull( name, origin, point );
		}

		// The other constraints hang on an entity at their origin. Every other place needs an info_null, whose name is lost.
		void AddTarget( RemovedEntity &constraint, std::string_view key, const Point &point, const float constraintOrigin[3] )
		{
			Placement placement;
			if ( !FindPlacement( point, placement ) )
				return;
			float position[3];
			ToEntitySpace( constraintOrigin, placement, position );
			if ( std::equal( position, position + 3, point.position ) )
			{
				constraint.Add( key, point.entity );
				return;
			}
			const std::string name = "constraint" + std::to_string( m_found.constraints.size() + 1 ) + '_' + std::string( key );
			float origin[3];
			WorldPosition( point, origin );
			AddInfoNull( name, origin, point );
			constraint.Add( key, name );
		}

		void AddInfoNull( std::string_view name, const float origin[3], const Point &point )
		{
			// Several ropes can end at the same info_null.
			if ( !m_infoNullNames.insert( ToLower( name ) ).second )
				return;
			RemovedEntity entity( "info_null" );
			entity.Add( "targetname", name );
			entity.AddVector( "origin", origin );
			if ( point.type != ATTACH_POINT_WORLD )
				entity.AddIfSet( "target", point.entity );
			m_found.ends.push_back( std::move( entity ) );
		}

		const DumpContext &m_context;
		std::unordered_map< std::string, const MapEntity * > m_dynamicEntities;
		std::unordered_map< std::string, const MapEntity * > m_scriptEntities;
		std::unordered_set< std::string > m_infoNullNames;
		int m_ropeCount = 0;
		ConstraintEntities m_found;
	};
}

ConstraintEnds::ConstraintEnds( const clipMap_t &collision, std::string_view dynamicEntity, const DumpContext &context )
{
	const int count = collision.constraints && !dynamicEntity.empty() ? collision.num_constraints : 0;
	for ( int i = 0; i < count; ++i )
	{
		for ( const Point &point : { FirstPoint( collision.constraints[i], context ), SecondPoint( collision.constraints[i], context ) } )
		{
			if ( point.type == ATTACH_POINT_DYNENT && EqualsNoCase( point.entity, dynamicEntity ) )
				m_positions.push_back( point.position );
		}
	}
}

bool ConstraintEnds::Fit( const float origin[3], const float angles[3] ) const
{
	Placement placement;
	std::copy( origin, origin + 3, placement.origin );
	AnglesToAxis( angles, placement.axis );
	float world[3];
	return std::ranges::all_of( m_positions, [&]( const float *position ) { return ToWorldSpace( position, placement, world ); } );
}

ConstraintEntities FindConstraintEntities( const clipMap_t &collision, const std::vector< MapEntity > &entities, const DumpContext &context )
{
	std::vector< const MapEntity * > ropes;
	for ( const MapEntity &entity : entities )
	{
		if ( IsClass( entity, "rope" ) )
			ropes.push_back( &entity );
	}

	ConstraintFinder finder( entities, context );
	size_t ropeIndex = 0;
	const int count = collision.constraints ? collision.num_constraints : 0;
	for ( int i = 0; i < count; ++i )
	{
		const PhysConstraint &constraint = collision.constraints[i];
		if ( constraint.type != CONSTRAINT_ROPE )
			finder.AddConstraint( constraint );
		else if ( ropeIndex < ropes.size() )
			finder.AddRope( constraint, *ropes[ropeIndex++] );
	}
	return finder.TakeResult();
}

}

#endif
