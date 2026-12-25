/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#ifdef GAME_COD5

#include "asset_fields.h"
#include "core/dump.h"
#include "text_format.h"

#include <algorithm>
#include <string>

namespace
{
	constexpr size_t CONSTRAINTS_IN_FILE = 4;

	const char *const CONSTRAINT_TYPE_NAMES[NUM_CONSTRAINT_TYPES] = { "none", "point", "distance", "hinge", "joint", "actuator", "fake_shake", "launch", "rope" };

	const char *ConstraintTypeName( int type )
	{
		return type >= 0 && type < NUM_CONSTRAINT_TYPES ? CONSTRAINT_TYPE_NAMES[type] : CONSTRAINT_TYPE_NAMES[CONSTRAINT_NONE];
	}

	void AddConstraint( dump_text::InfoStringWriter &file, size_t number, const PhysConstraint &constraint, bool isUsed )
	{
		const std::string prefix = "c" + std::to_string( number ) + "_";
		file.AddText( prefix + "type", ConstraintTypeName( isUsed ? constraint.type : CONSTRAINT_NONE ) );
		file.AddText( prefix + "bone1_name", TextOrEmpty( constraint.target_bone1 ) );
		file.AddText( prefix + "bone2_name", TextOrEmpty( constraint.target_bone2 ) );
		file.AddInteger( prefix + "timeout", constraint.timeout );
		file.AddFloat( prefix + "offsetX", constraint.offset[0] );
		file.AddFloat( prefix + "offsetY", constraint.offset[1] );
		file.AddFloat( prefix + "offsetZ", constraint.offset[2] );
		file.AddInteger( prefix + "min_health", constraint.min_health );
		file.AddInteger( prefix + "max_health", constraint.max_health );
		file.AddFloat( prefix + "damp", constraint.damp );
		file.AddFloat( prefix + "power", constraint.power );
		if ( number == 1 )
		{
			file.AddFloat( prefix + "shakescalex", constraint.scale[0] );
			file.AddFloat( prefix + "shakescaley", constraint.scale[1] );
			file.AddFloat( prefix + "shakescalez", constraint.scale[2] );
		}
		file.AddFloat( prefix + "min_angle", constraint.minAngle );
		file.AddFloat( prefix + "max_angle", constraint.maxAngle );
		if ( number == 1 )
		{
			// The same two fields as above. The linker reads both keys and keeps the values of these ones
			file.AddFloat( prefix + "yaw", constraint.scale[1] );
			file.AddFloat( prefix + "pitch", constraint.scale[0] );
			file.AddFloat( prefix + "spin_scale", constraint.spin_scale );
		}
	}
}

DUMP_ASSET( ASSET_TYPE_PHYSCONSTRAINTS, PhysConstraints )
{
	// For every actuator the linker adds a constraint of the type "point" behind the ones of the file, with the same settings
	const std::span< const PhysConstraint > constraints = UsedElements( asset->data, asset->count );
	const size_t added = std::count_if( constraints.begin(), constraints.end(), []( const PhysConstraint &c ) { return c.type == CONSTRAINT_ACTUATOR; } );
	const size_t used = constraints.size() - added;

	dump_text::InfoStringWriter file( "PHYSCONSTRAINTS" );
	for ( size_t i = 0; i < CONSTRAINTS_IN_FILE; ++i )
	{
		const bool isAdded = i >= used && i < constraints.size();
		AddConstraint( file, i + 1, isAdded ? PhysConstraint{} : asset->data[i], i < used );
	}
	return context.WriteData( std::string( "physconstraints/" ) + asset->name, file.Text().data(), file.Text().size() );
}

#endif
