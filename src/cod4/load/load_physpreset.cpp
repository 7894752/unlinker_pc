/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#include "load_common.h"

void Load_PhysPreset( bool atStreamStart )
{
	DB_AssetScope assetScope( ASSET_TYPE_PHYSPRESET, varPhysPreset );
	Load_Stream( atStreamStart, varPhysPreset, sizeof( PhysPreset ) );
	DB_PushStreamPos( XFILE_BLOCK_VIRTUAL );
	varXString = &varPhysPreset->name;
	Load_XString( false );
	varint = &varPhysPreset->type;
	Load_int( false );
	varfloat = &varPhysPreset->mass;
	Load_float( false );
	varfloat = &varPhysPreset->bounce;
	Load_float( false );
	varfloat = &varPhysPreset->friction;
	Load_float( false );
	varfloat = &varPhysPreset->bulletForceScale;
	Load_float( false );
	varfloat = &varPhysPreset->explosiveForceScale;
	Load_float( false );
	varXString = &varPhysPreset->sndAliasPrefix;
	Load_XString( false );
	varfloat = &varPhysPreset->piecesSpreadFraction;
	Load_float( false );
	varfloat = &varPhysPreset->piecesUpwardVelocity;
	Load_float( false );
	DB_PopStreamPos();
}

PhysPreset * AllocLoad_PhysPreset()
{
	return reinterpret_cast< PhysPreset * >( DB_AllocStreamPos( 3 ) );
}

void Load_PhysPresetPtr( bool atStreamStart )
{
	DB_RecursionGuard recursionGuard;
	Load_Stream( atStreamStart, varPhysPresetPtr, sizeof( PhysPreset * ) );
	DB_PushStreamPos( XFILE_BLOCK_TEMP );
	if ( *varPhysPresetPtr )
	{
		if ( DB_IsFollowingPtr( *varPhysPresetPtr ) || DB_IsInsertedPtr( *varPhysPresetPtr ) )
		{
			const bool isInserted = DB_IsInsertedPtr( *varPhysPresetPtr );
			*varPhysPresetPtr = AllocLoad_PhysPreset();
			varPhysPreset = *varPhysPresetPtr;
			if ( isInserted )
			{
				void **insertSlot = DB_InsertPointer();
				*insertSlot = const_cast< void * >( reinterpret_cast< const void * >( *varPhysPresetPtr ) );
				DB_RegisterAliasSlot( insertSlot, "PhysPreset" );
			}
			else
			{
				DB_RegisterAliasSlot( const_cast< void ** >( reinterpret_cast< const void *const * >( &*varPhysPresetPtr ) ), "PhysPreset" );
			}
			Load_PhysPreset( true );
		}
		else
		{
			DB_ConvertOffsetToAliasT( *varPhysPresetPtr, "PhysPreset" );
		}
	}
	DB_PopStreamPos();
}

void Load_PhysMass( bool atStreamStart )
{
	Load_Stream( atStreamStart, varPhysMass, sizeof( PhysMass ) );
	varvec3_t = &varPhysMass->centerOfMass;
	Load_vec3_t( false );
	varvec3_t = &varPhysMass->momentsOfInertia;
	Load_vec3_t( false );
	varvec3_t = &varPhysMass->productsOfInertia;
	Load_vec3_t( false );
}

PhysPreset * * AllocLoad_PhysPresetPtr()
{
	return reinterpret_cast< PhysPreset * * >( DB_AllocStreamPos( 3 ) );
}

PhysMass * AllocLoad_PhysMass()
{
	return reinterpret_cast< PhysMass * >( DB_AllocStreamPos( 3 ) );
}
