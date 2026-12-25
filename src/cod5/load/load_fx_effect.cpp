/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#include "load_common.h"

void Load_FxEffectDefHandle( bool atStreamStart )
{
	DB_RecursionGuard recursionGuard;
	Load_Stream( atStreamStart, varFxEffectDefHandle, sizeof( FxEffectDef * ) );
	DB_PushStreamPos( XFILE_BLOCK_TEMP );
	if ( *varFxEffectDefHandle )
	{
		if ( DB_IsFollowingPtr( *varFxEffectDefHandle ) || DB_IsInsertedPtr( *varFxEffectDefHandle ) )
		{
			const bool isInserted = DB_IsInsertedPtr( *varFxEffectDefHandle );
			*varFxEffectDefHandle = AllocLoad_FxEffectDef();
			varFxEffectDef = *varFxEffectDefHandle;
			if ( isInserted )
			{
				void **insertSlot = DB_InsertPointer();
				*insertSlot = const_cast< void * >( reinterpret_cast< const void * >( *varFxEffectDefHandle ) );
				DB_RegisterAliasSlot( insertSlot, "FxEffectDef" );
			}
			else
			{
				DB_RegisterAliasSlot( const_cast< void ** >( reinterpret_cast< const void *const * >( &*varFxEffectDefHandle ) ), "FxEffectDef" );
			}
			Load_FxEffectDef( true );
		}
		else
		{
			DB_ConvertOffsetToAliasT( *varFxEffectDefHandle, "FxEffectDef" );
		}
	}
	DB_PopStreamPos();
}

void Load_FxEffectDefHandleArray( bool atStreamStart, int count )
{
	FxEffectDef * *var;
	int i;
	Load_StreamArray( atStreamStart, varFxEffectDefHandle, count, sizeof( FxEffectDef * ) );
	var = varFxEffectDefHandle;
	for ( i = 0; i < count; ++i )
	{
		varFxEffectDefHandle = var;
		Load_FxEffectDefHandle( false );
		++var;
	}
}

void Load_FxElemMarkVisuals( bool atStreamStart )
{
	Load_Stream( atStreamStart, varFxElemMarkVisuals, sizeof( FxElemMarkVisuals ) );
	varMaterialHandle = varFxElemMarkVisuals->materials;
	Load_MaterialHandleArray( false, 2 );
}

void Load_FxElemMarkVisualsArray( bool atStreamStart, int count )
{
	FxElemMarkVisuals *var;
	int i;
	Load_StreamArray( atStreamStart, varFxElemMarkVisuals, count, sizeof( FxElemMarkVisuals ) );
	var = varFxElemMarkVisuals;
	for ( i = 0; i < count; ++i )
	{
		varFxElemMarkVisuals = var;
		Load_FxElemMarkVisuals( false );
		++var;
	}
}

void Load_FxElemVisuals( bool atStreamStart )
{
	if ( varFxElemDef->elemType == 6 )
	{
		varXModelPtr = &varFxElemVisuals->model;
		Load_XModelPtr( atStreamStart );
	}
	else if ( varFxElemDef->elemType == 11 )
	{
		varFxEffectDefRef = &varFxElemVisuals->effectDef;
		Load_FxEffectDefRef( atStreamStart );
	}
	else if ( varFxElemDef->elemType == 9 )
	{
		varXString = &varFxElemVisuals->soundName;
		Load_XString( atStreamStart );
	}
	else if ( varFxElemDef->elemType != 7 && varFxElemDef->elemType != 8 )
	{
		varMaterialHandle = &varFxElemVisuals->material;
		Load_MaterialHandle( atStreamStart );
	}
}

void Load_FxElemVisualsArray( bool atStreamStart, int count )
{
	FxElemVisuals *var;
	int i;
	Load_StreamArray( atStreamStart, varFxElemVisuals, count, sizeof( FxElemVisuals ) );
	var = varFxElemVisuals;
	for ( i = 0; i < count; ++i )
	{
		varFxElemVisuals = var;
		Load_FxElemVisuals( false );
		++var;
	}
}

void Load_FxElemDefVisuals( bool atStreamStart )
{
	DB_RecursionGuard recursionGuard;
	if ( varFxElemDef->elemType == 10 )
	{
		if ( varFxElemDefVisuals->markArray )
		{
			if ( DB_IsFollowingPtr( varFxElemDefVisuals->markArray ) )
			{
				varFxElemDefVisuals->markArray = AllocLoad_FxElemMarkVisuals();
				DB_RegisterPointerTarget( varFxElemDefVisuals->markArray, "FxElemMarkVisuals" );
				varFxElemMarkVisuals = varFxElemDefVisuals->markArray;
				Load_FxElemMarkVisualsArray( true, varFxElemDef->visualCount );
			}
			else
			{
				DB_ConvertOffsetToPointerT( varFxElemDefVisuals->markArray, "FxElemMarkVisuals", varFxElemDef->visualCount );
			}
		}
		else if ( varFxElemDef->visualCount )
		{
			DB_Fail( "FxElemDefVisuals->markArray is missing" );
		}
	}
	else if ( varFxElemDef->visualCount <= 1 )
	{
		varFxElemVisuals = &varFxElemDefVisuals->instance;
		Load_FxElemVisuals( atStreamStart );
	}
	else
	{
		if ( varFxElemDefVisuals->array )
		{
			if ( DB_IsFollowingPtr( varFxElemDefVisuals->array ) )
			{
				varFxElemDefVisuals->array = AllocLoad_FxElemVisuals();
				DB_RegisterPointerTarget( varFxElemDefVisuals->array, "FxElemVisuals" );
				varFxElemVisuals = varFxElemDefVisuals->array;
				Load_FxElemVisualsArray( true, varFxElemDef->visualCount );
			}
			else
			{
				DB_ConvertOffsetToPointerT( varFxElemDefVisuals->array, "FxElemVisuals", varFxElemDef->visualCount );
			}
		}
		else if ( varFxElemDef->visualCount )
		{
			DB_Fail( "FxElemDefVisuals->array is missing" );
		}
	}
}

void Load_FxElemDef( bool atStreamStart )
{
	DB_RecursionGuard recursionGuard;
	Load_Stream( atStreamStart, varFxElemDef, sizeof( FxElemDef ) );
	varFxElemDefFlags = &varFxElemDef->flags;
	Load_FxElemDefFlags( false );
	varFxSpawnDef = &varFxElemDef->spawn;
	Load_FxSpawnDef( false );
	varFxFloatRange = &varFxElemDef->spawnRange;
	Load_FxFloatRange( false );
	varFxFloatRange = &varFxElemDef->fadeInRange;
	Load_FxFloatRange( false );
	varFxFloatRange = &varFxElemDef->fadeOutRange;
	Load_FxFloatRange( false );
	varfloat = &varFxElemDef->spawnFrustumCullRadius;
	Load_float( false );
	varFxIntRange = &varFxElemDef->spawnDelayMsec;
	Load_FxIntRange( false );
	varFxIntRange = &varFxElemDef->lifeSpanMsec;
	Load_FxIntRange( false );
	varFxFloatRange = varFxElemDef->spawnOrigin;
	Load_FxFloatRangeArray( false, 3 );
	varFxFloatRange = &varFxElemDef->spawnOffsetRadius;
	Load_FxFloatRange( false );
	varFxFloatRange = &varFxElemDef->spawnOffsetHeight;
	Load_FxFloatRange( false );
	varFxFloatRange = varFxElemDef->spawnAngles;
	Load_FxFloatRangeArray( false, 3 );
	varFxFloatRange = varFxElemDef->angularVelocity;
	Load_FxFloatRangeArray( false, 3 );
	varFxFloatRange = &varFxElemDef->initialRotation;
	Load_FxFloatRange( false );
	varFxFloatRange = &varFxElemDef->gravity;
	Load_FxFloatRange( false );
	varFxFloatRange = &varFxElemDef->reflectionFactor;
	Load_FxFloatRange( false );
	varFxElemAtlas = &varFxElemDef->atlas;
	Load_FxElemAtlas( false );
	varfloat = &varFxElemDef->windInfluence;
	Load_float( false );
	if ( varFxElemDef->velSamples )
	{
		if ( DB_IsFollowingPtr( varFxElemDef->velSamples ) )
		{
			varFxElemDef->velSamples = AllocLoad_FxElemVelStateSample();
			DB_RegisterPointerTarget( varFxElemDef->velSamples, "FxElemVelStateSample" );
			varFxElemVelStateSample = varFxElemDef->velSamples;
			Load_FxElemVelStateSampleArray( true, varFxElemDef->velIntervalCount + 1 );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varFxElemDef->velSamples, "FxElemVelStateSample", varFxElemDef->velIntervalCount + 1 );
		}
	}
	else if ( varFxElemDef->velIntervalCount )
	{
		DB_Fail( "FxElemDef->velSamples is missing" );
	}
	if ( varFxElemDef->visSamples )
	{
		if ( DB_IsFollowingPtr( varFxElemDef->visSamples ) )
		{
			varFxElemDef->visSamples = AllocLoad_FxElemVisStateSample();
			DB_RegisterPointerTarget( varFxElemDef->visSamples, "FxElemVisStateSample" );
			varFxElemVisStateSample = varFxElemDef->visSamples;
			Load_FxElemVisStateSampleArray( true, varFxElemDef->visStateIntervalCount + 1 );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varFxElemDef->visSamples, "FxElemVisStateSample", varFxElemDef->visStateIntervalCount + 1 );
		}
	}
	else if ( varFxElemDef->visStateIntervalCount )
	{
		DB_Fail( "FxElemDef->visSamples is missing" );
	}
	varFxElemDefVisuals = &varFxElemDef->visuals;
	Load_FxElemDefVisuals( false );
	varvec3_t = &varFxElemDef->collMins;
	Load_vec3_t( false );
	varvec3_t = &varFxElemDef->collMaxs;
	Load_vec3_t( false );
	varFxEffectDefRef = &varFxElemDef->effectOnImpact;
	Load_FxEffectDefRef( false );
	varFxEffectDefRef = &varFxElemDef->effectOnDeath;
	Load_FxEffectDefRef( false );
	varFxEffectDefRef = &varFxElemDef->effectEmitted;
	Load_FxEffectDefRef( false );
	varFxFloatRange = &varFxElemDef->emitDist;
	Load_FxFloatRange( false );
	varFxFloatRange = &varFxElemDef->emitDistVariance;
	Load_FxFloatRange( false );
	if ( varFxElemDef->trailDef )
	{
		if ( DB_IsFollowingPtr( varFxElemDef->trailDef ) )
		{
			varFxElemDef->trailDef = AllocLoad_FxTrailDef();
			DB_RegisterPointerTarget( varFxElemDef->trailDef, "FxTrailDef" );
			varFxTrailDef = varFxElemDef->trailDef;
			Load_FxTrailDef( true );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varFxElemDef->trailDef, "FxTrailDef" );
		}
	}
}

void Load_FxElemDefArray( bool atStreamStart, int count )
{
	FxElemDef *var;
	int i;
	Load_StreamArray( atStreamStart, varFxElemDef, count, sizeof( FxElemDef ) );
	var = varFxElemDef;
	for ( i = 0; i < count; ++i )
	{
		varFxElemDef = var;
		Load_FxElemDef( false );
		++var;
	}
}

void Load_FxEffectDef( bool atStreamStart )
{
	DB_RecursionGuard recursionGuard;
	DB_AssetScope assetScope( ASSET_TYPE_FX, varFxEffectDef );
	Load_Stream( atStreamStart, varFxEffectDef, sizeof( FxEffectDef ) );
	DB_PushStreamPos( XFILE_BLOCK_VIRTUAL );
	varXString = &varFxEffectDef->name;
	Load_XString( false );
	varint = &varFxEffectDef->flags;
	Load_int( false );
	varint = &varFxEffectDef->totalSize;
	Load_int( false );
	varint = &varFxEffectDef->msecLoopingLife;
	Load_int( false );
	varint = &varFxEffectDef->elemDefCountLooping;
	Load_int( false );
	varint = &varFxEffectDef->elemDefCountOneShot;
	Load_int( false );
	varint = &varFxEffectDef->elemDefCountEmission;
	Load_int( false );
	if ( varFxEffectDef->elemDefs )
	{
		if ( DB_IsFollowingPtr( varFxEffectDef->elemDefs ) )
		{
			varFxEffectDef->elemDefs = AllocLoad_FxElemDef();
			DB_RegisterPointerTarget( varFxEffectDef->elemDefs, "FxElemDef" );
			varFxElemDef = varFxEffectDef->elemDefs;
			Load_FxElemDefArray( true, varFxEffectDef->elemDefCountLooping + varFxEffectDef->elemDefCountOneShot + varFxEffectDef->elemDefCountEmission );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varFxEffectDef->elemDefs, "FxElemDef", varFxEffectDef->elemDefCountLooping + varFxEffectDef->elemDefCountOneShot + varFxEffectDef->elemDefCountEmission );
		}
	}
	else if ( varFxEffectDef->elemDefCountLooping + varFxEffectDef->elemDefCountOneShot + varFxEffectDef->elemDefCountEmission )
	{
		DB_Fail( "FxEffectDef->elemDefs is missing" );
	}
	DB_PopStreamPos();
}

void Load_FxEffectDefRef( bool atStreamStart )
{
	varXString = &varFxEffectDefRef->name;
	Load_XString( atStreamStart );
}

void Load_FxFloatRange( bool atStreamStart )
{
	Load_Stream( atStreamStart, varFxFloatRange, sizeof( FxFloatRange ) );
	varfloat = &varFxFloatRange->base;
	Load_float( false );
	varfloat = &varFxFloatRange->amplitude;
	Load_float( false );
}

void Load_FxFloatRangeArray( bool atStreamStart, int count )
{
	FxFloatRange *var;
	int i;
	Load_StreamArray( atStreamStart, varFxFloatRange, count, sizeof( FxFloatRange ) );
	var = varFxFloatRange;
	for ( i = 0; i < count; ++i )
	{
		varFxFloatRange = var;
		Load_FxFloatRange( false );
		++var;
	}
}

void Load_FxIntRange( bool atStreamStart )
{
	Load_Stream( atStreamStart, varFxIntRange, sizeof( FxIntRange ) );
	varint = &varFxIntRange->base;
	Load_int( false );
	varint = &varFxIntRange->amplitude;
	Load_int( false );
}

void Load_FxElemDefFlags( bool atStreamStart )
{
	Load_Stream( atStreamStart, varFxElemDefFlags, sizeof( FxElemDefFlags ) );
	varint = reinterpret_cast< int * >( varFxElemDefFlags );
	Load_int( false );
}

void Load_FxElemVisualState( bool atStreamStart )
{
	Load_Stream( atStreamStart, varFxElemVisualState, sizeof( FxElemVisualState ) );
	varfloat = &varFxElemVisualState->rotationDelta;
	Load_float( false );
	varfloat = &varFxElemVisualState->rotationTotal;
	Load_float( false );
	varfloat = varFxElemVisualState->size;
	Load_floatArray( false, 2 );
	varfloat = &varFxElemVisualState->scale;
	Load_float( false );
}

void Load_FxElemVisStateSample( bool atStreamStart )
{
	Load_Stream( atStreamStart, varFxElemVisStateSample, sizeof( FxElemVisStateSample ) );
	varFxElemVisualState = &varFxElemVisStateSample->base;
	Load_FxElemVisualState( false );
	varFxElemVisualState = &varFxElemVisStateSample->amplitude;
	Load_FxElemVisualState( false );
}

void Load_FxElemVisStateSampleArray( bool atStreamStart, int count )
{
	FxElemVisStateSample *var;
	int i;
	Load_StreamArray( atStreamStart, varFxElemVisStateSample, count, sizeof( FxElemVisStateSample ) );
	var = varFxElemVisStateSample;
	for ( i = 0; i < count; ++i )
	{
		varFxElemVisStateSample = var;
		Load_FxElemVisStateSample( false );
		++var;
	}
}

void Load_FxElemVec3Range( bool atStreamStart )
{
	Load_Stream( atStreamStart, varFxElemVec3Range, sizeof( FxElemVec3Range ) );
	varvec3_t = &varFxElemVec3Range->base;
	Load_vec3_t( false );
	varvec3_t = &varFxElemVec3Range->amplitude;
	Load_vec3_t( false );
}

void Load_FxElemVelStateInFrame( bool atStreamStart )
{
	Load_Stream( atStreamStart, varFxElemVelStateInFrame, sizeof( FxElemVelStateInFrame ) );
	varFxElemVec3Range = &varFxElemVelStateInFrame->velocity;
	Load_FxElemVec3Range( false );
	varFxElemVec3Range = &varFxElemVelStateInFrame->totalDelta;
	Load_FxElemVec3Range( false );
}

void Load_FxElemVelStateSample( bool atStreamStart )
{
	Load_Stream( atStreamStart, varFxElemVelStateSample, sizeof( FxElemVelStateSample ) );
	varFxElemVelStateInFrame = &varFxElemVelStateSample->local;
	Load_FxElemVelStateInFrame( false );
	varFxElemVelStateInFrame = &varFxElemVelStateSample->world;
	Load_FxElemVelStateInFrame( false );
}

void Load_FxElemVelStateSampleArray( bool atStreamStart, int count )
{
	FxElemVelStateSample *var;
	int i;
	Load_StreamArray( atStreamStart, varFxElemVelStateSample, count, sizeof( FxElemVelStateSample ) );
	var = varFxElemVelStateSample;
	for ( i = 0; i < count; ++i )
	{
		varFxElemVelStateSample = var;
		Load_FxElemVelStateSample( false );
		++var;
	}
}

void Load_FxElemAtlas( bool atStreamStart )
{
	Load_Stream( atStreamStart, varFxElemAtlas, sizeof( FxElemAtlas ) );
	varshort = &varFxElemAtlas->entryCount;
	Load_short( false );
}

void Load_FxSpawnDefLooping( bool atStreamStart )
{
	Load_Stream( atStreamStart, varFxSpawnDefLooping, sizeof( FxSpawnDefLooping ) );
	varint = &varFxSpawnDefLooping->intervalMsec;
	Load_int( false );
	varint = &varFxSpawnDefLooping->count;
	Load_int( false );
}

void Load_FxSpawnDefOneShot( bool atStreamStart )
{
	Load_Stream( atStreamStart, varFxSpawnDefOneShot, sizeof( FxSpawnDefOneShot ) );
	varFxIntRange = &varFxSpawnDefOneShot->count;
	Load_FxIntRange( false );
}

void Load_FxSpawnDef( bool atStreamStart )
{
	if ( varFxElemDef - varFxEffectDef->elemDefs < varFxEffectDef->elemDefCountLooping )
	{
		varFxSpawnDefLooping = &varFxSpawnDef->looping;
		Load_FxSpawnDefLooping( atStreamStart );
	}
	else
	{
		varFxSpawnDefOneShot = &varFxSpawnDef->oneShot;
		Load_FxSpawnDefOneShot( atStreamStart );
	}
}

void Load_FxTrailVertex( bool atStreamStart )
{
	Load_Stream( atStreamStart, varFxTrailVertex, sizeof( FxTrailVertex ) );
	varvec2_t = &varFxTrailVertex->pos;
	Load_vec2_t( false );
	varvec2_t = &varFxTrailVertex->normal;
	Load_vec2_t( false );
	varvec_t = &varFxTrailVertex->texCoord;
	Load_vec_t( false );
}

void Load_FxTrailVertexArray( bool atStreamStart, int count )
{
	FxTrailVertex *var;
	int i;
	Load_StreamArray( atStreamStart, varFxTrailVertex, count, sizeof( FxTrailVertex ) );
	var = varFxTrailVertex;
	for ( i = 0; i < count; ++i )
	{
		varFxTrailVertex = var;
		Load_FxTrailVertex( false );
		++var;
	}
}

FxTrailVertex * AllocLoad_FxTrailVertex()
{
	return reinterpret_cast< FxTrailVertex * >( DB_AllocStreamPos( 3 ) );
}

void Load_FxTrailDef( bool atStreamStart )
{
	DB_RecursionGuard recursionGuard;
	Load_Stream( atStreamStart, varFxTrailDef, sizeof( FxTrailDef ) );
	varint = &varFxTrailDef->scrollTimeMsec;
	Load_int( false );
	varint = &varFxTrailDef->repeatDist;
	Load_int( false );
	varint = &varFxTrailDef->splitDist;
	Load_int( false );
	varint = &varFxTrailDef->vertCount;
	Load_int( false );
	if ( varFxTrailDef->verts )
	{
		if ( DB_IsFollowingPtr( varFxTrailDef->verts ) )
		{
			varFxTrailDef->verts = AllocLoad_FxTrailVertex();
			DB_RegisterPointerTarget( varFxTrailDef->verts, "FxTrailVertex" );
			varFxTrailVertex = varFxTrailDef->verts;
			Load_FxTrailVertexArray( true, varFxTrailDef->vertCount );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varFxTrailDef->verts, "FxTrailVertex", varFxTrailDef->vertCount );
		}
	}
	else if ( varFxTrailDef->vertCount )
	{
		DB_Fail( "FxTrailDef->verts is missing" );
	}
	varint = &varFxTrailDef->indCount;
	Load_int( false );
	if ( varFxTrailDef->inds )
	{
		if ( DB_IsFollowingPtr( varFxTrailDef->inds ) )
		{
			varFxTrailDef->inds = AllocLoad_ushort();
			DB_RegisterPointerTarget( varFxTrailDef->inds, "u16" );
			varushort = varFxTrailDef->inds;
			Load_ushortArray( true, varFxTrailDef->indCount );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varFxTrailDef->inds, "u16", varFxTrailDef->indCount );
		}
	}
	else if ( varFxTrailDef->indCount )
	{
		DB_Fail( "FxTrailDef->inds is missing" );
	}
}

FxFloatRange * AllocLoad_FxFloatRange()
{
	return reinterpret_cast< FxFloatRange * >( DB_AllocStreamPos( 3 ) );
}

FxIntRange * AllocLoad_FxIntRange()
{
	return reinterpret_cast< FxIntRange * >( DB_AllocStreamPos( 3 ) );
}

FxElemVisualState * AllocLoad_FxElemVisualState()
{
	return reinterpret_cast< FxElemVisualState * >( DB_AllocStreamPos( 3 ) );
}

FxElemVisStateSample * AllocLoad_FxElemVisStateSample()
{
	return reinterpret_cast< FxElemVisStateSample * >( DB_AllocStreamPos( 3 ) );
}

FxElemVec3Range * AllocLoad_FxElemVec3Range()
{
	return reinterpret_cast< FxElemVec3Range * >( DB_AllocStreamPos( 3 ) );
}

FxElemVelStateInFrame * AllocLoad_FxElemVelStateInFrame()
{
	return reinterpret_cast< FxElemVelStateInFrame * >( DB_AllocStreamPos( 3 ) );
}

FxElemVelStateSample * AllocLoad_FxElemVelStateSample()
{
	return reinterpret_cast< FxElemVelStateSample * >( DB_AllocStreamPos( 3 ) );
}

FxElemAtlas * AllocLoad_FxElemAtlas()
{
	return reinterpret_cast< FxElemAtlas * >( DB_AllocStreamPos( 3 ) );
}

FxSpawnDefLooping * AllocLoad_FxSpawnDefLooping()
{
	return reinterpret_cast< FxSpawnDefLooping * >( DB_AllocStreamPos( 3 ) );
}

FxSpawnDefOneShot * AllocLoad_FxSpawnDefOneShot()
{
	return reinterpret_cast< FxSpawnDefOneShot * >( DB_AllocStreamPos( 3 ) );
}

FxTrailDef * AllocLoad_FxTrailDef()
{
	return reinterpret_cast< FxTrailDef * >( DB_AllocStreamPos( 3 ) );
}

FxElemMarkVisuals * AllocLoad_FxElemMarkVisuals()
{
	return reinterpret_cast< FxElemMarkVisuals * >( DB_AllocStreamPos( 3 ) );
}

FxElemVisuals * AllocLoad_FxElemVisuals()
{
	return reinterpret_cast< FxElemVisuals * >( DB_AllocStreamPos( 3 ) );
}

FxElemDef * AllocLoad_FxElemDef()
{
	return reinterpret_cast< FxElemDef * >( DB_AllocStreamPos( 3 ) );
}

FxEffectDef * AllocLoad_FxEffectDef()
{
	return reinterpret_cast< FxEffectDef * >( DB_AllocStreamPos( 3 ) );
}

FxEffectDef * * AllocLoad_FxEffectDefHandle()
{
	return reinterpret_cast< FxEffectDef * * >( DB_AllocStreamPos( 3 ) );
}
