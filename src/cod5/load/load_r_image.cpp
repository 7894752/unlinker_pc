/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#include "load_common.h"

void Load_GfxTextureLoad( bool atStreamStart )
{
	DB_RecursionGuard recursionGuard;
	Load_Stream( atStreamStart, varGfxTextureLoad, sizeof( GfxTextureLoad ) );
	DB_PushStreamPos( XFILE_BLOCK_TEMP );
	if ( varGfxTextureLoad->loadDef )
	{
		if ( DB_IsFollowingPtr( varGfxTextureLoad->loadDef ) || DB_IsInsertedPtr( varGfxTextureLoad->loadDef ) )
		{
			const bool isInserted = DB_IsInsertedPtr( varGfxTextureLoad->loadDef );
			varGfxTextureLoad->loadDef = AllocLoad_GfxImageLoadDef();
			varGfxImageLoadDef = varGfxTextureLoad->loadDef;
			if ( isInserted )
			{
				void **insertSlot = DB_InsertPointer();
				*insertSlot = const_cast< void * >( reinterpret_cast< const void * >( varGfxTextureLoad->loadDef ) );
				DB_RegisterAliasSlot( insertSlot, "GfxImageLoadDef" );
			}
			else
			{
				DB_RegisterAliasSlot( const_cast< void ** >( reinterpret_cast< const void *const * >( &varGfxTextureLoad->loadDef ) ), "GfxImageLoadDef" );
			}
			Load_GfxImageLoadDef( true );
		}
		else
		{
			DB_ConvertOffsetToAliasT( varGfxTextureLoad->loadDef, "GfxImageLoadDef" );
		}
	}
	DB_PopStreamPos();
}

void Load_GfxImage( bool atStreamStart )
{
	DB_AssetScope assetScope( ASSET_TYPE_IMAGE, varGfxImage );
	Load_Stream( atStreamStart, varGfxImage, sizeof( GfxImage ) );
	DB_PushStreamPos( XFILE_BLOCK_VIRTUAL );
	varXString = &varGfxImage->name;
	Load_XString( false );
	varMapType = &varGfxImage->mapType;
	Load_MapType( false );
	varCardMemory = &varGfxImage->cardMemory;
	Load_CardMemory( false );
	varUnsignedShort = &varGfxImage->width;
	Load_UnsignedShort( false );
	varUnsignedShort = &varGfxImage->height;
	Load_UnsignedShort( false );
	varUnsignedShort = &varGfxImage->depth;
	Load_UnsignedShort( false );
	varGfxTextureLoad = &varGfxImage->texture;
	Load_GfxTextureLoad( false );
	DB_PopStreamPos();
}

void Load_GfxImagePtr( bool atStreamStart )
{
	DB_RecursionGuard recursionGuard;
	Load_Stream( atStreamStart, varGfxImagePtr, sizeof( GfxImage * ) );
	DB_PushStreamPos( XFILE_BLOCK_TEMP );
	if ( *varGfxImagePtr )
	{
		if ( DB_IsFollowingPtr( *varGfxImagePtr ) || DB_IsInsertedPtr( *varGfxImagePtr ) )
		{
			const bool isInserted = DB_IsInsertedPtr( *varGfxImagePtr );
			*varGfxImagePtr = AllocLoad_GfxImage();
			varGfxImage = *varGfxImagePtr;
			if ( isInserted )
			{
				void **insertSlot = DB_InsertPointer();
				*insertSlot = const_cast< void * >( reinterpret_cast< const void * >( *varGfxImagePtr ) );
				DB_RegisterAliasSlot( insertSlot, "GfxImage" );
			}
			else
			{
				DB_RegisterAliasSlot( const_cast< void ** >( reinterpret_cast< const void *const * >( &*varGfxImagePtr ) ), "GfxImage" );
			}
			Load_GfxImage( true );
		}
		else
		{
			DB_ConvertOffsetToAliasT( *varGfxImagePtr, "GfxImage" );
		}
	}
	DB_PopStreamPos();
}

void Load_MapType( bool atStreamStart )
{
	Load_Stream( atStreamStart, varMapType, sizeof( MapType ) );
}

void Load_MapTypeArray( bool atStreamStart, int count )
{
	MapType *var;
	int i;
	Load_StreamArray( atStreamStart, varMapType, count, sizeof( MapType ) );
	var = varMapType;
	for ( i = 0; i < count; ++i )
	{
		varMapType = var;
		Load_MapType( false );
		++var;
	}
}

void Load_CardMemory( bool atStreamStart )
{
	Load_Stream( atStreamStart, varCardMemory, sizeof( CardMemory ) );
	varint = varCardMemory->platform;
	Load_intArray( false, 2 );
}

void Load_GfxImageLoadDef( bool atStreamStart )
{
	if ( !atStreamStart )
		DB_Fail( "expected atStreamStart in Load_GfxImageLoadDef" );
	Load_Stream( true, varGfxImageLoadDef, 16 );
	varbyte = varGfxImageLoadDef->data;
	Load_byteArray( true, varGfxImageLoadDef->resourceSize );
	varshort = reinterpret_cast< short * >( varGfxImageLoadDef->dimensions );
	Load_shortArray( false, 3 );
	varint = &varGfxImageLoadDef->format;
	Load_int( false );
	varint = &varGfxImageLoadDef->resourceSize;
	Load_int( false );
}

MapType * AllocLoad_MapType()
{
	return reinterpret_cast< MapType * >( DB_AllocStreamPos( 3 ) );
}

CardMemory * AllocLoad_CardMemory()
{
	return reinterpret_cast< CardMemory * >( DB_AllocStreamPos( 3 ) );
}

GfxImageLoadDef * AllocLoad_GfxImageLoadDef()
{
	return reinterpret_cast< GfxImageLoadDef * >( DB_AllocStreamPos( 3 ) );
}

GfxTextureLoad * AllocLoad_GfxTextureLoad()
{
	return reinterpret_cast< GfxTextureLoad * >( DB_AllocStreamPos( 3 ) );
}

GfxImage * AllocLoad_GfxImage()
{
	return reinterpret_cast< GfxImage * >( DB_AllocStreamPos( 3 ) );
}

GfxImage * * AllocLoad_GfxImagePtr()
{
	return reinterpret_cast< GfxImage * * >( DB_AllocStreamPos( 3 ) );
}
