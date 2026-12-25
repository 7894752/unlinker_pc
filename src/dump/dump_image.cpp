/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#include "engine.h"
#include "binary_util.h"
#include "core/dump.h"
#include "core/text.h"

#include <algorithm>
#include <bit>
#include <climits>
#include <cstring>
#include <string>

namespace
{
	constexpr uint8_t IWI_VERSION = 6;
	constexpr size_t MAX_SMALL_IMAGE = 65536;

	struct ImageFormat
	{
		int d3dFormat;
		uint8_t fileFormat;
		uint8_t blockSize;		// edge in pixels
		uint8_t blockBytes;
	};

	constexpr ImageFormat IMAGE_FORMATS[] =
	{
		{ D3DFMT_A8R8G8B8, IMG_FORMAT_BITMAP_RGBA, 1, 4 },
		{ D3DFMT_X8R8G8B8, IMG_FORMAT_BITMAP_RGB, 1, 3 },
		{ D3DFMT_A8L8, IMG_FORMAT_BITMAP_LUMINANCE_ALPHA, 1, 2 },
		{ D3DFMT_L8, IMG_FORMAT_BITMAP_LUMINANCE, 1, 1 },
		{ D3DFMT_A8, IMG_FORMAT_BITMAP_ALPHA, 1, 1 },
		{ D3DFMT_DXT1, IMG_FORMAT_DXT1, 4, 8 },
		{ D3DFMT_DXT3, IMG_FORMAT_DXT3, 4, 16 },
		{ D3DFMT_DXT5, IMG_FORMAT_DXT5, 4, 16 },
	};

	// all pixels from this mip level to the smallest one
	uint64_t PixelBytes( const GfxImageLoadDef &image, const ImageFormat &format, unsigned int firstLevel )
	{
		const unsigned int largestDimension = std::max( { image.dimensions[0], image.dimensions[1], image.dimensions[2], static_cast< unsigned short >( 1 ) } );
		const unsigned int levelCount = image.flags & IMG_FLAG_NOMIPMAPS ? 1 : std::bit_width( largestDimension );
		const auto dimension = [&]( int axis, unsigned int level ) -> uint64_t { return std::max( image.dimensions[axis] >> level, 1 ); };
		const auto blocks = [&]( uint64_t pixels ) { return ( pixels + format.blockSize - 1 ) / format.blockSize; };
		uint64_t bytes = 0;
		for ( unsigned int level = std::min( firstLevel, levelCount - 1 ); level < levelCount; ++level )
			bytes += blocks( dimension( 0, level ) ) * blocks( dimension( 1, level ) ) * dimension( 2, level ) * format.blockBytes;
		return image.flags & IMG_FLAG_CUBEMAP ? bytes * 6 : bytes;
	}

	// The header of the image file and black pixels if they are few: linker_pc itself reads the pixels of small images for the falloff of lights.
	std::string EmptyImageFile( const GfxImage &image, const GfxImageLoadDef &loadDef, const ImageFormat &format )
	{
		GfxImageFileHeader header = {};
		std::memcpy( header.tag, "IWi", sizeof( header.tag ) );
		header.version = IWI_VERSION;
		header.format = format.fileFormat;
		header.flags = loadDef.flags | ( image.noPicmip ? IMG_FLAG_NOPICMIP : 0 );
		std::copy( std::begin( loadDef.dimensions ), std::end( loadDef.dimensions ), header.dimensions );
		for ( unsigned int level = 0; level < std::size( header.fileSizeForPicmip ); ++level )
			header.fileSizeForPicmip[level] = static_cast< int >( std::min< uint64_t >( sizeof( header ) + PixelBytes( loadDef, format, level ), INT_MAX ) );

		std::string file( reinterpret_cast< const char * >( &header ), sizeof( header ) );
		const uint64_t pixelBytes = PixelBytes( loadDef, format, 0 );
		if ( pixelBytes <= MAX_SMALL_IMAGE )
			file.append( static_cast< size_t >( pixelBytes ), '\0' );
		return file;
	}
}

DUMP_ASSET( ASSET_TYPE_IMAGE, GfxImage )
{
	const std::string_view name = WithoutStubMark( asset->name );
	// the linker makes this one itself, for example "$white"
	if ( name.starts_with( '$' ) )
		return true;
	// this one belongs to a map ("*lightmap0_primary") or to a water material
	if ( name.starts_with( '*' ) || asset->category == IMG_CATEGORY_WATER )
	{
		context.SuppressDefaultCsv();
		return true;
	}

	const GfxImageLoadDef *loadDef = asset->texture.loadDef;
	const auto format = std::find_if( std::begin( IMAGE_FORMATS ), std::end( IMAGE_FORMATS ),
		[&]( const ImageFormat &entry ) { return loadDef && entry.d3dFormat == loadDef->format; } );
	if ( format == std::end( IMAGE_FORMATS ) )
	{
		context.Loss( "format", "the fastfile does not say in which format the pixels of the image are" );
		return true;
	}
	// The linker never puts the pixels of an image file into a fastfile
	const std::string file = EmptyImageFile( *asset, *loadDef, *format );
	return context.AddArchiveFile( "images/" + std::string( name ) + ".iwi", file.data(), file.size() );
}
