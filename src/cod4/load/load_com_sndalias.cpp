/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#include "load_common.h"

void Load_StreamFileNameRaw( bool atStreamStart )
{
	Load_Stream( atStreamStart, varStreamFileNameRaw, sizeof( StreamFileNameRaw ) );
	varXString = &varStreamFileNameRaw->dir;
	Load_XString( false );
	varXString = &varStreamFileNameRaw->name;
	Load_XString( false );
}

void Load_StreamFileInfo( bool atStreamStart )
{
	varStreamFileNameRaw = &varStreamFileInfo->raw;
	Load_StreamFileNameRaw( atStreamStart );
}

void Load_StreamFileName( bool atStreamStart )
{
	Load_Stream( atStreamStart, varStreamFileName, sizeof( StreamFileName ) );
	varStreamFileInfo = &varStreamFileName->info;
	Load_StreamFileInfo( false );
}

void Load_LoadedSound( bool atStreamStart )
{
	DB_AssetScope assetScope( ASSET_TYPE_LOADED_SOUND, varLoadedSound );
	Load_Stream( atStreamStart, varLoadedSound, sizeof( LoadedSound ) );
	DB_PushStreamPos( XFILE_BLOCK_VIRTUAL );
	varXString = &varLoadedSound->name;
	Load_XString( false );
	varMssSound = &varLoadedSound->sound;
	Load_MssSound( false );
	DB_PopStreamPos();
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

void Load_SndCurve( bool atStreamStart )
{
	DB_AssetScope assetScope( ASSET_TYPE_SOUND_CURVE, varSndCurve );
	Load_Stream( atStreamStart, varSndCurve, sizeof( SndCurve ) );
	DB_PushStreamPos( XFILE_BLOCK_VIRTUAL );
	varXString = &varSndCurve->filename;
	Load_XString( false );
	varint = &varSndCurve->knotCount;
	Load_int( false );
	varvec2_t = varSndCurve->knots;
	Load_vec2_tArray( false, 8 );
	DB_PopStreamPos();
}

SndCurve * AllocLoad_SndCurve()
{
	return reinterpret_cast< SndCurve * >( DB_AllocStreamPos( 3 ) );
}

void Load_SndCurvePtr( bool atStreamStart )
{
	DB_RecursionGuard recursionGuard;
	Load_Stream( atStreamStart, varSndCurvePtr, sizeof( SndCurve * ) );
	DB_PushStreamPos( XFILE_BLOCK_TEMP );
	if ( *varSndCurvePtr )
	{
		if ( DB_IsFollowingPtr( *varSndCurvePtr ) || DB_IsInsertedPtr( *varSndCurvePtr ) )
		{
			const bool isInserted = DB_IsInsertedPtr( *varSndCurvePtr );
			*varSndCurvePtr = AllocLoad_SndCurve();
			varSndCurve = *varSndCurvePtr;
			if ( isInserted )
			{
				void **insertSlot = DB_InsertPointer();
				*insertSlot = const_cast< void * >( reinterpret_cast< const void * >( *varSndCurvePtr ) );
				DB_RegisterAliasSlot( insertSlot, "SndCurve" );
			}
			else
			{
				DB_RegisterAliasSlot( const_cast< void ** >( reinterpret_cast< const void *const * >( &*varSndCurvePtr ) ), "SndCurve" );
			}
			Load_SndCurve( true );
		}
		else
		{
			DB_ConvertOffsetToAliasT( *varSndCurvePtr, "SndCurve" );
		}
	}
	DB_PopStreamPos();
}

void Load_MSSSpeakerLevels( bool atStreamStart )
{
	Load_Stream( atStreamStart, varMSSSpeakerLevels, sizeof( SpeakerLevels ) );
	varint = &varMSSSpeakerLevels->speaker;
	Load_int( false );
	varint = &varMSSSpeakerLevels->numLevels;
	Load_int( false );
	varfloat = varMSSSpeakerLevels->levels;
	Load_floatArray( false, 2 );
}

void Load_MSSSpeakerLevelsArray( bool atStreamStart, int count )
{
	SpeakerLevels *var;
	int i;
	Load_StreamArray( atStreamStart, varMSSSpeakerLevels, count, sizeof( SpeakerLevels ) );
	var = varMSSSpeakerLevels;
	for ( i = 0; i < count; ++i )
	{
		varMSSSpeakerLevels = var;
		Load_MSSSpeakerLevels( false );
		++var;
	}
}

void Load_MSSChannelMap( bool atStreamStart )
{
	Load_Stream( atStreamStart, varMSSChannelMap, sizeof( ChannelMap ) );
	varint = &varMSSChannelMap->entryCount;
	Load_int( false );
	varMSSSpeakerLevels = varMSSChannelMap->speakers;
	Load_MSSSpeakerLevelsArray( false, varMSSChannelMap->entryCount );
}

void Load_MSSChannelMapArray( bool atStreamStart, int count )
{
	ChannelMap *var;
	int i;
	Load_StreamArray( atStreamStart, varMSSChannelMap, count, sizeof( ChannelMap ) );
	var = varMSSChannelMap;
	for ( i = 0; i < count; ++i )
	{
		varMSSChannelMap = var;
		Load_MSSChannelMap( false );
		++var;
	}
}

void Load_SpeakerMapChannel( bool atStreamStart )
{
	Load_Stream( atStreamStart, varSpeakerMapChannel, sizeof( ChannelMapPair ) );
	varMSSChannelMap = *varSpeakerMapChannel;
	Load_MSSChannelMapArray( false, 2 );
}

void Load_SpeakerMapChannelArray( bool atStreamStart, int count )
{
	ChannelMapPair *var;
	int i;
	Load_StreamArray( atStreamStart, varSpeakerMapChannel, count, sizeof( ChannelMapPair ) );
	var = varSpeakerMapChannel;
	for ( i = 0; i < count; ++i )
	{
		varSpeakerMapChannel = var;
		Load_SpeakerMapChannel( false );
		++var;
	}
}

void Load_SpeakerMap( bool atStreamStart )
{
	Load_Stream( atStreamStart, varSpeakerMap, sizeof( SpeakerMap ) );
	varXString = &varSpeakerMap->name;
	Load_XString( false );
	varSpeakerMapChannel = varSpeakerMap->channelMaps;
	Load_SpeakerMapChannelArray( false, 2 );
}

SoundFile * AllocLoad_SoundFile()
{
	return reinterpret_cast< SoundFile * >( DB_AllocStreamPos( 3 ) );
}

SpeakerMap * AllocLoad_SpeakerMap()
{
	return reinterpret_cast< SpeakerMap * >( DB_AllocStreamPos( 3 ) );
}

void Load_snd_alias_t( bool atStreamStart )
{
	DB_RecursionGuard recursionGuard;
	Load_Stream( atStreamStart, varsnd_alias_t, sizeof( snd_alias_t ) );
	varXString = &varsnd_alias_t->aliasName;
	Load_XString( false );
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
	varSndCurvePtr = &varsnd_alias_t->volumeFalloffCurve;
	Load_SndCurvePtr( false );
	varfloat = &varsnd_alias_t->envelopMin;
	Load_float( false );
	varfloat = &varsnd_alias_t->envelopMax;
	Load_float( false );
	varfloat = &varsnd_alias_t->envelopPercentage;
	Load_float( false );
	if ( varsnd_alias_t->speakerMap )
	{
		if ( DB_IsFollowingPtr( varsnd_alias_t->speakerMap ) )
		{
			varsnd_alias_t->speakerMap = AllocLoad_SpeakerMap();
			DB_RegisterPointerTarget( varsnd_alias_t->speakerMap, "SpeakerMap" );
			varSpeakerMap = varsnd_alias_t->speakerMap;
			Load_SpeakerMap( true );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varsnd_alias_t->speakerMap, "SpeakerMap" );
		}
	}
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

StreamFileNameRaw * AllocLoad_StreamFileNameRaw()
{
	return reinterpret_cast< StreamFileNameRaw * >( DB_AllocStreamPos( 3 ) );
}

StreamFileName * AllocLoad_StreamFileName()
{
	return reinterpret_cast< StreamFileName * >( DB_AllocStreamPos( 3 ) );
}

LoadedSound * * AllocLoad_LoadedSoundPtr()
{
	return reinterpret_cast< LoadedSound * * >( DB_AllocStreamPos( 3 ) );
}

StreamedSound * AllocLoad_StreamedSound()
{
	return reinterpret_cast< StreamedSound * >( DB_AllocStreamPos( 3 ) );
}

SndCurve * * AllocLoad_SndCurvePtr()
{
	return reinterpret_cast< SndCurve * * >( DB_AllocStreamPos( 3 ) );
}

SpeakerLevels * AllocLoad_MSSSpeakerLevels()
{
	return reinterpret_cast< SpeakerLevels * >( DB_AllocStreamPos( 3 ) );
}

ChannelMap * AllocLoad_MSSChannelMap()
{
	return reinterpret_cast< ChannelMap * >( DB_AllocStreamPos( 3 ) );
}

ChannelMapPair * AllocLoad_SpeakerMapChannel()
{
	return reinterpret_cast< ChannelMapPair * >( DB_AllocStreamPos( 3 ) );
}

snd_alias_list_t * * AllocLoad_snd_alias_list_ptr()
{
	return reinterpret_cast< snd_alias_list_t * * >( DB_AllocStreamPos( 3 ) );
}

snd_alias_list_name * AllocLoad_snd_alias_list_name()
{
	return reinterpret_cast< snd_alias_list_name * >( DB_AllocStreamPos( 3 ) );
}
