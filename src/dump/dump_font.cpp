/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#include "engine.h"
#include "binary_util.h"
#include "core/dump.h"
#include "core/text.h"

#include <span>

static_assert( sizeof( Glyph ) == 24 );

/*
A font file has the offset of the font name, the height, the number of glyphs, the offset of the material name, then the glyphs and the two
names. The linker finds the glow material by the name of the other one with "_glow" behind it.
*/
DUMP_ASSET( ASSET_TYPE_FONT, Font_s )
{
	const std::string_view name = WithoutStubMark( asset->fontName );
	const std::string_view material = asset->material ? WithoutStubMark( asset->material->info.name ) : std::string_view();
	const std::span< const Glyph > glyphs( asset->glyphs, asset->glyphCount );
	const uint32_t nameOffset = static_cast< uint32_t >( 4 * sizeof( uint32_t ) + glyphs.size_bytes() );

	BinaryWriter file;
	file.WriteU32( nameOffset );
	file.WriteI32( asset->pixelHeight );
	file.WriteU32( static_cast< uint32_t >( glyphs.size() ) );
	file.WriteU32( static_cast< uint32_t >( nameOffset + name.size() + 1 ) );
	file.WriteBytes( glyphs.data(), glyphs.size_bytes() );
	file.WriteCString( name );
	file.WriteCString( material );
	return context.WriteData( name, file.Data(), file.Size() );
}
