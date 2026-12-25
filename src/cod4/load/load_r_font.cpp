/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#include "load_common.h"

Glyph * AllocLoad_Glyph()
{
	return reinterpret_cast< Glyph * >( DB_AllocStreamPos( 3 ) );
}

void Load_GlyphArray( bool atStreamStart, int count )
{
	Load_StreamArray( atStreamStart, varGlyph, count, sizeof( Glyph ) );
}

void Load_Font( bool atStreamStart )
{
	DB_RecursionGuard recursionGuard;
	DB_AssetScope assetScope( ASSET_TYPE_FONT, varFont );
	Load_Stream( atStreamStart, varFont, sizeof( Font ) );
	DB_PushStreamPos( XFILE_BLOCK_VIRTUAL );
	varXString = &varFont->fontName;
	Load_XString( false );
	varint = &varFont->pixelHeight;
	Load_int( false );
	varint = &varFont->glyphCount;
	Load_int( false );
	varMaterialHandle = &varFont->material;
	Load_MaterialHandle( false );
	varMaterialHandle = &varFont->glowMaterial;
	Load_MaterialHandle( false );
	if ( varFont->glyphs )
	{
		if ( DB_IsFollowingPtr( varFont->glyphs ) )
		{
			varFont->glyphs = AllocLoad_Glyph();
			DB_RegisterPointerTarget( varFont->glyphs, "Glyph" );
			varGlyph = varFont->glyphs;
			Load_GlyphArray( true, varFont->glyphCount );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varFont->glyphs, "Glyph", varFont->glyphCount );
		}
	}
	else if ( varFont->glyphCount )
	{
		DB_Fail( "Font->glyphs is missing" );
	}
	DB_PopStreamPos();
}

Font * AllocLoad_Font()
{
	return reinterpret_cast< Font * >( DB_AllocStreamPos( 3 ) );
}

void Load_FontHandle( bool atStreamStart )
{
	DB_RecursionGuard recursionGuard;
	Load_Stream( atStreamStart, varFontHandle, sizeof( Font * ) );
	DB_PushStreamPos( XFILE_BLOCK_TEMP );
	if ( *varFontHandle )
	{
		if ( DB_IsFollowingPtr( *varFontHandle ) || DB_IsInsertedPtr( *varFontHandle ) )
		{
			const bool isInserted = DB_IsInsertedPtr( *varFontHandle );
			*varFontHandle = AllocLoad_Font();
			varFont = *varFontHandle;
			if ( isInserted )
			{
				void **insertSlot = DB_InsertPointer();
				*insertSlot = const_cast< void * >( reinterpret_cast< const void * >( *varFontHandle ) );
				DB_RegisterAliasSlot( insertSlot, "Font" );
			}
			else
			{
				DB_RegisterAliasSlot( const_cast< void ** >( reinterpret_cast< const void *const * >( &*varFontHandle ) ), "Font" );
			}
			Load_Font( true );
		}
		else
		{
			DB_ConvertOffsetToAliasT( *varFontHandle, "Font" );
		}
	}
	DB_PopStreamPos();
}

void Load_Glyph( bool atStreamStart )
{
	Load_Stream( atStreamStart, varGlyph, sizeof( Glyph ) );
}

Font * * AllocLoad_FontHandle()
{
	return reinterpret_cast< Font * * >( DB_AllocStreamPos( 3 ) );
}
