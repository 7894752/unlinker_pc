/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#include "load_common.h"

void Load_PhysConstraint( bool atStreamStart )
{
	Load_Stream( atStreamStart, varPhysConstraint, sizeof( PhysConstraint ) );
	varScriptString = &varPhysConstraint->targetname;
	Load_ScriptString( false );
	varConstraintType = &varPhysConstraint->type;
	Load_ConstraintType( false );
	varAttachPointType = &varPhysConstraint->attach_point_type1;
	Load_AttachPointType( false );
	varint = &varPhysConstraint->target_index1;
	Load_int( false );
	varScriptString = &varPhysConstraint->target_ent1;
	Load_ScriptString( false );
	varXString = const_cast< XString * >( &varPhysConstraint->target_bone1 );
	Load_XString( false );
	varAttachPointType = &varPhysConstraint->attach_point_type2;
	Load_AttachPointType( false );
	varint = &varPhysConstraint->target_index2;
	Load_int( false );
	varScriptString = &varPhysConstraint->target_ent2;
	Load_ScriptString( false );
	varXString = const_cast< XString * >( &varPhysConstraint->target_bone2 );
	Load_XString( false );
	varvec3_t = &varPhysConstraint->offset;
	Load_vec3_t( false );
	varvec3_t = &varPhysConstraint->pos;
	Load_vec3_t( false );
	varvec3_t = &varPhysConstraint->pos2;
	Load_vec3_t( false );
	varvec3_t = &varPhysConstraint->dir;
	Load_vec3_t( false );
	varint = &varPhysConstraint->flags;
	Load_int( false );
	varint = &varPhysConstraint->timeout;
	Load_int( false );
	varint = &varPhysConstraint->min_health;
	Load_int( false );
	varint = &varPhysConstraint->max_health;
	Load_int( false );
	varfloat = &varPhysConstraint->distance;
	Load_float( false );
	varfloat = &varPhysConstraint->damp;
	Load_float( false );
	varfloat = &varPhysConstraint->power;
	Load_float( false );
	varvec3_t = &varPhysConstraint->scale;
	Load_vec3_t( false );
	varfloat = &varPhysConstraint->spin_scale;
	Load_float( false );
	varfloat = &varPhysConstraint->minAngle;
	Load_float( false );
	varfloat = &varPhysConstraint->maxAngle;
	Load_float( false );
	varMaterialHandle = &varPhysConstraint->material;
	Load_MaterialHandle( false );
	varint = &varPhysConstraint->constraintHandle;
	Load_int( false );
	varint = &varPhysConstraint->rope_index;
	Load_int( false );
}

void Load_PhysConstraintArray( bool atStreamStart, int count )
{
	PhysConstraint *var;
	int i;
	Load_StreamArray( atStreamStart, varPhysConstraint, count, sizeof( PhysConstraint ) );
	var = varPhysConstraint;
	for ( i = 0; i < count; ++i )
	{
		varPhysConstraint = var;
		Load_PhysConstraint( false );
		++var;
	}
}

void Load_PhysConstraints( bool atStreamStart )
{
	DB_AssetScope assetScope( ASSET_TYPE_PHYSCONSTRAINTS, varPhysConstraints );
	Load_Stream( atStreamStart, varPhysConstraints, sizeof( PhysConstraints ) );
	DB_PushStreamPos( XFILE_BLOCK_VIRTUAL );
	varXString = const_cast< XString * >( &varPhysConstraints->name );
	Load_XString( false );
	varuint = &varPhysConstraints->count;
	Load_uint( false );
	varPhysConstraint = varPhysConstraints->data;
	Load_PhysConstraintArray( false, 16 );
	DB_PopStreamPos();
}

void Load_PhysConstraintsPtr( bool atStreamStart )
{
	DB_RecursionGuard recursionGuard;
	Load_Stream( atStreamStart, varPhysConstraintsPtr, sizeof( PhysConstraints * ) );
	DB_PushStreamPos( XFILE_BLOCK_TEMP );
	if ( *varPhysConstraintsPtr )
	{
		if ( DB_IsFollowingPtr( *varPhysConstraintsPtr ) || DB_IsInsertedPtr( *varPhysConstraintsPtr ) )
		{
			const bool isInserted = DB_IsInsertedPtr( *varPhysConstraintsPtr );
			*varPhysConstraintsPtr = AllocLoad_PhysConstraints();
			varPhysConstraints = *varPhysConstraintsPtr;
			if ( isInserted )
			{
				void **insertSlot = DB_InsertPointer();
				*insertSlot = const_cast< void * >( reinterpret_cast< const void * >( *varPhysConstraintsPtr ) );
				DB_RegisterAliasSlot( insertSlot, "PhysConstraints" );
			}
			else
			{
				DB_RegisterAliasSlot( const_cast< void ** >( reinterpret_cast< const void *const * >( &*varPhysConstraintsPtr ) ), "PhysConstraints" );
			}
			Load_PhysConstraints( true );
		}
		else
		{
			DB_ConvertOffsetToAliasT( *varPhysConstraintsPtr, "PhysConstraints" );
		}
	}
	DB_PopStreamPos();
}

void Load_ConstraintType( bool atStreamStart )
{
	Load_Stream( atStreamStart, varConstraintType, sizeof( ConstraintType ) );
}

void Load_AttachPointType( bool atStreamStart )
{
	Load_Stream( atStreamStart, varAttachPointType, sizeof( AttachPointType ) );
}

void Load_ConstraintTypeArray( bool atStreamStart, int count )
{
	ConstraintType *var;
	int i;
	Load_StreamArray( atStreamStart, varConstraintType, count, sizeof( ConstraintType ) );
	var = varConstraintType;
	for ( i = 0; i < count; ++i )
	{
		varConstraintType = var;
		Load_ConstraintType( false );
		++var;
	}
}

void Load_AttachPointTypeArray( bool atStreamStart, int count )
{
	AttachPointType *var;
	int i;
	Load_StreamArray( atStreamStart, varAttachPointType, count, sizeof( AttachPointType ) );
	var = varAttachPointType;
	for ( i = 0; i < count; ++i )
	{
		varAttachPointType = var;
		Load_AttachPointType( false );
		++var;
	}
}

ConstraintType * AllocLoad_ConstraintType()
{
	return reinterpret_cast< ConstraintType * >( DB_AllocStreamPos( 3 ) );
}

AttachPointType * AllocLoad_AttachPointType()
{
	return reinterpret_cast< AttachPointType * >( DB_AllocStreamPos( 3 ) );
}

PhysConstraint * AllocLoad_PhysConstraint()
{
	return reinterpret_cast< PhysConstraint * >( DB_AllocStreamPos( 3 ) );
}

PhysConstraints * AllocLoad_PhysConstraints()
{
	return reinterpret_cast< PhysConstraints * >( DB_AllocStreamPos( 3 ) );
}

PhysConstraints * * AllocLoad_PhysConstraintsPtr()
{
	return reinterpret_cast< PhysConstraints * * >( DB_AllocStreamPos( 3 ) );
}
