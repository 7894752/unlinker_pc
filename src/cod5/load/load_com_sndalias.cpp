/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#include "load_common.h"

void Load_StreamFileName( bool atStreamStart )
{
	Load_Stream( atStreamStart, varStreamFileName, sizeof( StreamFileName ) );
	varuint = &varStreamFileName->fileIndex;
	Load_uint( false );
	varXString = &varStreamFileName->dir;
	Load_XString( false );
	varXString = &varStreamFileName->name;
	Load_XString( false );
}

void Load_LoadedSound( bool atStreamStart )
{
	DB_AssetScope assetScope( ASSET_TYPE_LOADED_SOUND, varLoadedSound );
	Load_Stream( atStreamStart, varLoadedSound, sizeof( LoadedSound ) );
	DB_PushStreamPos( XFILE_BLOCK_VIRTUAL );
	varXString = &varLoadedSound->name;
	Load_XString( false );
	varXA2Sound = &varLoadedSound->sound;
	Load_XA2Sound( false );
	DB_PopStreamPos();
}

byte * AllocLoad_char_align_2048()
{
	return reinterpret_cast< byte * >( DB_AllocStreamPos( 2047 ) );
}

void Load_char_align_2048Array( bool atStreamStart, int count )
{
	Load_StreamArray( atStreamStart, varchar_align_2048, count, sizeof( byte ) );
}

void Load_PrimedSound( bool atStreamStart )
{
	DB_RecursionGuard recursionGuard;
	Load_Stream( atStreamStart, varPrimedSound, sizeof( PrimedSound ) );
	varXString = &varPrimedSound->name;
	Load_XString( false );
	DB_PushStreamPos( XFILE_BLOCK_LARGE );
	if ( varPrimedSound->buffer )
	{
		if ( DB_IsFollowingPtr( varPrimedSound->buffer ) )
		{
			varPrimedSound->buffer = AllocLoad_char_align_2048();
			DB_RegisterPointerTarget( varPrimedSound->buffer, "u8" );
			varchar_align_2048 = varPrimedSound->buffer;
			Load_char_align_2048Array( true, varPrimedSound->size );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varPrimedSound->buffer, "u8", varPrimedSound->size );
		}
	}
	else if ( varPrimedSound->size )
	{
		DB_Fail( "PrimedSound->buffer is missing" );
	}
	DB_PopStreamPos();
	varuint = &varPrimedSound->size;
	Load_uint( false );
}

PrimedSound * AllocLoad_PrimedSound()
{
	return reinterpret_cast< PrimedSound * >( DB_AllocStreamPos( 3 ) );
}

void Load_PrimedSoundPtr( bool atStreamStart )
{
	DB_RecursionGuard recursionGuard;
	Load_Stream( atStreamStart, varPrimedSoundPtr, sizeof( PrimedSound * ) );
	if ( *varPrimedSoundPtr )
	{
		if ( DB_IsFollowingPtr( *varPrimedSoundPtr ) )
		{
			*varPrimedSoundPtr = AllocLoad_PrimedSound();
			DB_RegisterPointerTarget( *varPrimedSoundPtr, "PrimedSound" );
			varPrimedSound = *varPrimedSoundPtr;
			Load_PrimedSound( true );
		}
		else
		{
			DB_ConvertOffsetToPointerT( *varPrimedSoundPtr, "PrimedSound" );
		}
	}
}

LoadedSound * AllocLoad_LoadedSound()
{
	return reinterpret_cast< LoadedSound * >( DB_AllocStreamPos( 3 ) );
}

void Load_LoadedSoundPtr( bool atStreamStart )
{
	DB_RecursionGuard recursionGuard;
	Load_Stream( atStreamStart, varLoadedSoundPtr, sizeof( LoadedSound * ) );
	DB_PushStreamPos( XFILE_BLOCK_TEMP );
	if ( *varLoadedSoundPtr )
	{
		if ( DB_IsFollowingPtr( *varLoadedSoundPtr ) || DB_IsInsertedPtr( *varLoadedSoundPtr ) )
		{
			const bool isInserted = DB_IsInsertedPtr( *varLoadedSoundPtr );
			*varLoadedSoundPtr = AllocLoad_LoadedSound();
			varLoadedSound = *varLoadedSoundPtr;
			if ( isInserted )
			{
				void **insertSlot = DB_InsertPointer();
				*insertSlot = const_cast< void * >( reinterpret_cast< const void * >( *varLoadedSoundPtr ) );
				DB_RegisterAliasSlot( insertSlot, "LoadedSound" );
			}
			else
			{
				DB_RegisterAliasSlot( const_cast< void ** >( reinterpret_cast< const void *const * >( &*varLoadedSoundPtr ) ), "LoadedSound" );
			}
			Load_LoadedSound( true );
		}
		else
		{
			DB_ConvertOffsetToAliasT( *varLoadedSoundPtr, "LoadedSound" );
		}
	}
	DB_PopStreamPos();
}

void Load_StreamedSound( bool atStreamStart )
{
	Load_Stream( atStreamStart, varStreamedSound, sizeof( StreamedSound ) );
	varStreamFileName = &varStreamedSound->filename;
	Load_StreamFileName( false );
	varPrimedSoundPtr = &varStreamedSound->primed;
	Load_PrimedSoundPtr( false );
}

void Load_SoundFileRef( bool atStreamStart )
{
	if ( varSoundFile->type == 1 )
	{
		varLoadedSoundPtr = &varSoundFileRef->loadSnd;
		Load_LoadedSoundPtr( atStreamStart );
	}
	else
	{
		varStreamedSound = &varSoundFileRef->streamSnd;
		Load_StreamedSound( atStreamStart );
	}
}

void Load_SoundFile( bool atStreamStart )
{
	Load_Stream( atStreamStart, varSoundFile, sizeof( SoundFile ) );
	varSoundFileRef = &varSoundFile->u;
	Load_SoundFileRef( false );
}

SoundFile * AllocLoad_SoundFile()
{
	return reinterpret_cast< SoundFile * >( DB_AllocStreamPos( 3 ) );
}

void Load_snd_alias_t( bool atStreamStart )
{
	DB_RecursionGuard recursionGuard;
	Load_Stream( atStreamStart, varsnd_alias_t, sizeof( snd_alias_t ) );
	varXString = &varsnd_alias_t->aliasName;
	Load_XString( false );
	varint = &varsnd_alias_t->id;
	Load_int( false );
	varXString = &varsnd_alias_t->subtitle;
	Load_XString( false );
	varXString = &varsnd_alias_t->secondaryAliasName;
	Load_XString( false );
	varXString = &varsnd_alias_t->chainAliasName;
	Load_XString( false );
	if ( varsnd_alias_t->soundFile )
	{
		if ( DB_IsFollowingPtr( varsnd_alias_t->soundFile ) )
		{
			varsnd_alias_t->soundFile = AllocLoad_SoundFile();
			DB_RegisterPointerTarget( varsnd_alias_t->soundFile, "SoundFile" );
			varSoundFile = varsnd_alias_t->soundFile;
			Load_SoundFile( true );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varsnd_alias_t->soundFile, "SoundFile" );
		}
	}
	varint = &varsnd_alias_t->sequence;
	Load_int( false );
	varfloat = &varsnd_alias_t->volMin;
	Load_float( false );
	varfloat = &varsnd_alias_t->volMax;
	Load_float( false );
	varfloat = &varsnd_alias_t->pitchMin;
	Load_float( false );
	varfloat = &varsnd_alias_t->pitchMax;
	Load_float( false );
	varfloat = &varsnd_alias_t->distMin;
	Load_float( false );
	varfloat = &varsnd_alias_t->distMax;
	Load_float( false );
	varfloat = &varsnd_alias_t->distReverbMax;
	Load_float( false );
	varint = &varsnd_alias_t->flags;
	Load_int( false );
	varfloat = &varsnd_alias_t->slavePercentage;
	Load_float( false );
	varfloat = &varsnd_alias_t->probability;
	Load_float( false );
	varfloat = &varsnd_alias_t->lfePercentage;
	Load_float( false );
	varfloat = &varsnd_alias_t->centerPercentage;
	Load_float( false );
	varint = &varsnd_alias_t->startDelay;
	Load_int( false );
	varint = &varsnd_alias_t->volumeFalloffCurve;
	Load_int( false );
	varint = &varsnd_alias_t->reverbFalloffCurve;
	Load_int( false );
	varint = &varsnd_alias_t->volumeMinFalloffCurve;
	Load_int( false );
	varint = &varsnd_alias_t->reverbMinFalloffCurve;
	Load_int( false );
	varfloat = &varsnd_alias_t->envelopMin;
	Load_float( false );
	varfloat = &varsnd_alias_t->envelopMax;
	Load_float( false );
	varfloat = &varsnd_alias_t->envelopPercentage;
	Load_float( false );
	varfloat = &varsnd_alias_t->minPriority;
	Load_float( false );
	varfloat = &varsnd_alias_t->maxPriority;
	Load_float( false );
	varfloat = &varsnd_alias_t->minPriorityThreshold;
	Load_float( false );
	varfloat = &varsnd_alias_t->maxPriorityThreshold;
	Load_float( false );
	varint = &varsnd_alias_t->speakerMap;
	Load_int( false );
	varfloat = &varsnd_alias_t->cylInnerRadius;
	Load_float( false );
	varfloat = &varsnd_alias_t->cylOuterRadius;
	Load_float( false );
	varfloat = &varsnd_alias_t->cylOuterLevel;
	Load_float( false );
	varfloat = &varsnd_alias_t->reverbSend;
	Load_float( false );
	varint = &varsnd_alias_t->limitCount;
	Load_int( false );
	varsnd_limit_type_t = reinterpret_cast< SndCurveType * >( &varsnd_alias_t->limitType );
	Load_snd_limit_type_t( false );
	varint = &varsnd_alias_t->entityLimitCount;
	Load_int( false );
	varsnd_limit_type_t = reinterpret_cast< SndCurveType * >( &varsnd_alias_t->entityLimitType );
	Load_snd_limit_type_t( false );
	varfloat = &varsnd_alias_t->teamVolMod;
	Load_float( false );
	varfloat = &varsnd_alias_t->teamPitchMod;
	Load_float( false );
	varsnd_randomize_type_t = reinterpret_cast< SndPanType * >( &varsnd_alias_t->randomizeType );
	Load_snd_randomize_type_t( false );
	varfloat = &varsnd_alias_t->occlusionLevel;
	Load_float( false );
	varfloat = &varsnd_alias_t->occlusionWetDry;
	Load_float( false );
	varfloat = &varsnd_alias_t->moveTime;
	Load_float( false );
}

void Load_snd_alias_tArray( bool atStreamStart, int count )
{
	snd_alias_t *var;
	int i;
	Load_StreamArray( atStreamStart, varsnd_alias_t, count, sizeof( snd_alias_t ) );
	var = varsnd_alias_t;
	for ( i = 0; i < count; ++i )
	{
		varsnd_alias_t = var;
		Load_snd_alias_t( false );
		++var;
	}
}

snd_alias_t * AllocLoad_snd_alias_t()
{
	return reinterpret_cast< snd_alias_t * >( DB_AllocStreamPos( 3 ) );
}

void Load_snd_alias_list_t( bool atStreamStart )
{
	DB_RecursionGuard recursionGuard;
	DB_AssetScope assetScope( ASSET_TYPE_SOUND, varsnd_alias_list_t );
	Load_Stream( atStreamStart, varsnd_alias_list_t, sizeof( snd_alias_list_t ) );
	DB_PushStreamPos( XFILE_BLOCK_VIRTUAL );
	varXString = &varsnd_alias_list_t->aliasName;
	Load_XString( false );
	if ( varsnd_alias_list_t->head )
	{
		if ( DB_IsFollowingPtr( varsnd_alias_list_t->head ) )
		{
			varsnd_alias_list_t->head = AllocLoad_snd_alias_t();
			DB_RegisterPointerTarget( varsnd_alias_list_t->head, "snd_alias_t" );
			varsnd_alias_t = varsnd_alias_list_t->head;
			Load_snd_alias_tArray( true, varsnd_alias_list_t->count );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varsnd_alias_list_t->head, "snd_alias_t", varsnd_alias_list_t->count );
		}
	}
	else if ( varsnd_alias_list_t->count )
	{
		DB_Fail( "snd_alias_list_t->head is missing" );
	}
	varint = &varsnd_alias_list_t->count;
	Load_int( false );
	DB_PopStreamPos();
}

snd_alias_list_t * AllocLoad_snd_alias_list_t()
{
	return reinterpret_cast< snd_alias_list_t * >( DB_AllocStreamPos( 3 ) );
}

void Load_snd_alias_list_ptr( bool atStreamStart )
{
	DB_RecursionGuard recursionGuard;
	Load_Stream( atStreamStart, varsnd_alias_list_ptr, sizeof( snd_alias_list_t * ) );
	DB_PushStreamPos( XFILE_BLOCK_TEMP );
	if ( *varsnd_alias_list_ptr )
	{
		if ( DB_IsFollowingPtr( *varsnd_alias_list_ptr ) || DB_IsInsertedPtr( *varsnd_alias_list_ptr ) )
		{
			const bool isInserted = DB_IsInsertedPtr( *varsnd_alias_list_ptr );
			*varsnd_alias_list_ptr = AllocLoad_snd_alias_list_t();
			varsnd_alias_list_t = *varsnd_alias_list_ptr;
			if ( isInserted )
			{
				void **insertSlot = DB_InsertPointer();
				*insertSlot = const_cast< void * >( reinterpret_cast< const void * >( *varsnd_alias_list_ptr ) );
				DB_RegisterAliasSlot( insertSlot, "snd_alias_list_t" );
			}
			else
			{
				DB_RegisterAliasSlot( const_cast< void ** >( reinterpret_cast< const void *const * >( &*varsnd_alias_list_ptr ) ), "snd_alias_list_t" );
			}
			Load_snd_alias_list_t( true );
		}
		else
		{
			DB_ConvertOffsetToAliasT( *varsnd_alias_list_ptr, "snd_alias_list_t" );
		}
	}
	DB_PopStreamPos();
}

void Load_snd_alias_list_name( bool atStreamStart )
{
	Load_Stream( atStreamStart, varsnd_alias_list_name, sizeof( snd_alias_list_name ) );
	Load_snd_alias_list_nameCustom( varsnd_alias_list_name );
}

void Load_snd_alias_list_nameArray( bool atStreamStart, int count )
{
	snd_alias_list_name *var;
	int i;
	Load_StreamArray( atStreamStart, varsnd_alias_list_name, count, sizeof( snd_alias_list_name ) );
	var = varsnd_alias_list_name;
	for ( i = 0; i < count; ++i )
	{
		varsnd_alias_list_name = var;
		Load_snd_alias_list_name( false );
		++var;
	}
}

StreamFileName * AllocLoad_StreamFileName()
{
	return reinterpret_cast< StreamFileName * >( DB_AllocStreamPos( 3 ) );
}

LoadedSound * * AllocLoad_LoadedSoundPtr()
{
	return reinterpret_cast< LoadedSound * * >( DB_AllocStreamPos( 3 ) );
}

PrimedSound * * AllocLoad_PrimedSoundPtr()
{
	return reinterpret_cast< PrimedSound * * >( DB_AllocStreamPos( 3 ) );
}

StreamedSound * AllocLoad_StreamedSound()
{
	return reinterpret_cast< StreamedSound * >( DB_AllocStreamPos( 3 ) );
}

snd_alias_list_t * * AllocLoad_snd_alias_list_ptr()
{
	return reinterpret_cast< snd_alias_list_t * * >( DB_AllocStreamPos( 3 ) );
}

snd_alias_list_name * AllocLoad_snd_alias_list_name()
{
	return reinterpret_cast< snd_alias_list_name * >( DB_AllocStreamPos( 3 ) );
}
