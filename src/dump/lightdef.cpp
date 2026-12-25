/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#include "asset_fields.h"
#include "binary_util.h"
#include "core/dump.h"

#include <algorithm>
#include <array>
#include <bitset>
#include <cstdlib>
#include <cstring>
#include <string>
#include <string_view>
#include <vector>

/*
A light names a picture with one row, which says how bright it is at which distance. The picture itself is in an .iwd file, but the linker copies
its pixels into the first row of the lightmaps, where a map has the ones of all its lights. So a stand-in for the picture can have the right
pixels: with black ones the lights of the map would be dark after linking.
*/

namespace
{
	constexpr int LIGHTMAP_WIDTH = 512;
	constexpr size_t BYTES_PER_PIXEL = 4;		// blue, green, red and alpha in the lightmap
	constexpr int NO_VALUE = -1;

	using ByteRow = std::vector< uint8_t >;		// one channel of a row of pixels

	// how often the first and the last pixel are repeated; zoom: number of lightmaps side by side, the row is stretched to their width
	size_t BorderLength( int zoom )
	{
		return zoom + zoom / 2;
	}

	// one of the pixels between two others of a stretched row, step: 1, 3, 5 ... 2 * zoom - 1
	uint8_t Blend( int left, int right, int step, int zoom )
	{
		return static_cast< uint8_t >( ( zoom + ( 2 * zoom - step ) * left + step * right ) / ( 2 * zoom ) );
	}

	// what the linker makes of the pixels, R_FillLightDefLookup
	ByteRow Stretch( const ByteRow &pixels, int zoom )
	{
		ByteRow row( BorderLength( zoom ), pixels.front() );
		if ( zoom == 1 )
			row.insert( row.end(), pixels.begin(), pixels.end() );
		for ( size_t i = 1; i < pixels.size() && zoom > 1; ++i )
		{
			for ( int step = 1; step < 2 * zoom; step += 2 )
				row.push_back( Blend( pixels[i - 1], pixels[i], step, zoom ) );
		}
		row.insert( row.end(), BorderLength( zoom ), pixels.back() );
		return row;
	}

	/*
	Finds pixels that give this row. A stretched row only has mixed values, so it goes from the first pixel, which is known, to the right and notes
	for every value that is possible there one that can stand to the left of it. Empty when there are no such pixels.
	*/
	ByteRow FindPixels( const ByteRow &row, size_t count, int zoom )
	{
		if ( zoom == 1 )
			return { row.begin() + 1, row.end() - 1 };

		std::bitset< 256 > possible;
		possible.set( row.front() );
		std::vector< std::array< int, 256 > > leftValues( count );
		for ( size_t i = 1; i < count; ++i )
		{
			const uint8_t *blended = &row[BorderLength( zoom ) + ( i - 1 ) * zoom];
			const auto fits = [&]( int left, int right )
			{
				for ( int step = 1; step < 2 * zoom; step += 2 )
				{
					if ( Blend( left, right, step, zoom ) != blended[step / 2] )
						return false;
				}
				return true;
			};
			std::bitset< 256 > next;
			for ( int right = 0; right < 256; ++right )
			{
				leftValues[i][right] = NO_VALUE;
				for ( int left = 0; left < 256 && leftValues[i][right] == NO_VALUE; ++left )
				{
					if ( possible[left] && fits( left, right ) )
						leftValues[i][right] = left;
				}
				next[right] = leftValues[i][right] != NO_VALUE;
			}
			possible = next;
		}
		if ( !possible[row.back()] )
			return {};

		ByteRow pixels( count );
		pixels.back() = row.back();
		for ( size_t i = count - 1; i > 0; --i )
			pixels[i - 1] = static_cast< uint8_t >( leftValues[i][pixels[i]] );
		return pixels;
	}

	// The channel of the lightmap for every byte of a pixel in an image file. Lights have uncompressed pictures
	std::vector< size_t > ChannelsOfFile( uint8_t format )
	{
		switch ( format )
		{
		case IMG_FORMAT_BITMAP_RGBA:
			return { 0, 1, 2, 3 };
		case IMG_FORMAT_BITMAP_RGB:
			return { 0, 1, 2 };
		case IMG_FORMAT_BITMAP_LUMINANCE_ALPHA:
			return { 0, 3 };
		case IMG_FORMAT_BITMAP_LUMINANCE:
			return { 0 };
		default:
			return {};
		}
	}

	// Gives the picture in an image file the pixels that the light has in the lightmap. A file whose pixels give the same lightmap stays as it is
	std::string PictureWithPixels( std::string file, const GfxLightDef &light, const GfxImage &lightmap )
	{
		GfxImageFileHeader header;
		if ( file.size() < sizeof( header ) )
			return file;
		std::memcpy( &header, file.data(), sizeof( header ) );
		const std::vector< size_t > channels = ChannelsOfFile( header.format );
		const size_t width = header.dimensions[0] > 0 ? header.dimensions[0] : 0;
		const size_t pictureBytes = width * channels.size();
		const size_t end = file.size();			// the largest level comes last
		if ( width < 2 || header.dimensions[1] != 1 || channels.empty() || end < sizeof( header ) + pictureBytes )
			return file;

		const int zoom = lightmap.width / LIGHTMAP_WIDTH;
		const size_t start = static_cast< size_t >( light.lmapLookupStart - 1 ) * zoom;
		const size_t length = ( width + 2 ) * zoom;
		const GfxImageLoadDef &loadDef = *lightmap.texture.loadDef;
		if ( light.lmapLookupStart < 1 || zoom < 1 || start + length > lightmap.width || loadDef.resourceSize < static_cast< int >( lightmap.width * BYTES_PER_PIXEL ) )
			return file;

		std::string changed = file;
		for ( size_t i = 0; i < channels.size(); ++i )
		{
			ByteRow present;
			for ( size_t x = 0; x < width; ++x )
				present.push_back( static_cast< uint8_t >( file[end - pictureBytes + x * channels.size() + i] ) );
			ByteRow row;
			for ( size_t x = 0; x < length; ++x )
				row.push_back( loadDef.data[( start + x ) * BYTES_PER_PIXEL + channels[i]] );
			if ( Stretch( present, zoom ) == row )
				continue;
			const ByteRow pixels = FindPixels( row, width, zoom );
			if ( pixels.empty() )
				return file;
			for ( size_t x = 0; x < width; ++x )
				changed[end - pictureBytes + x * channels.size() + i] = static_cast< char >( pixels[x] );
		}
		return changed;
	}

	// All lightmaps have the row. It is stretched in the joined ones, so the narrowest lightmap has the most exact pixels.
	const GfxImage *NarrowestLightmap( const GfxWorld &world )
	{
		const GfxImage *narrowest = nullptr;
		for ( const GfxLightmapArray &lightmap : Elements( world.lightmaps, world.lightmapCount ) )
		{
			const GfxImage *image = lightmap.secondary;
			if ( image && image->texture.loadDef && ( !narrowest || image->width < narrowest->width ) )
				narrowest = image;
		}
		return narrowest;
	}

	// A stand-in is black, or it has the pixels that another map showed, and those can be off by one
	bool IsStandIn( std::string_view present, std::string_view wanted )
	{
		return std::ranges::equal( present, wanted, []( uint8_t a, uint8_t b ) { return a == 0 || std::abs( a - b ) <= 1; } );
	}
}

DUMP_ASSET( ASSET_TYPE_LIGHT_DEF, GfxLightDef )
{
	BinaryWriter file;
	file.WriteU8( asset->attenuation.samplerState );
	file.WriteCString( AssetName( asset->attenuation.image ) );
	return context.WriteData( std::string( "lights/" ) + asset->name, file.Data(), file.Size() );
}

DUMP_FLUSH( ASSET_TYPE_LIGHT_DEF, LightPictures )
{
	const GfxWorld *world = static_cast< const GfxWorld * >( context.FindFirstAsset( ASSET_TYPE_GFXWORLD ) );
	const GfxImage *lightmap = world ? NarrowestLightmap( *world ) : nullptr;
	if ( !lightmap )
		return true;
	for ( size_t i = 0; i < context.AssetCount( ASSET_TYPE_LIGHT_DEF ); ++i )
	{
		const GfxLightDef &light = *static_cast< const GfxLightDef * >( context.AssetAt( ASSET_TYPE_LIGHT_DEF, i ) );
		const std::string path = "images/" + std::string( AssetName( light.attenuation.image ) ) + ".iwi";
		const std::string present = context.ReadRawFile( path );
		const std::string wanted = PictureWithPixels( present, light, *lightmap );
		if ( wanted == present )
			continue;
		const bool isWritten = IsStandIn( present, wanted ) ? context.UpdateData( path, [&]( std::string_view ) { return wanted; } ) :
			context.WriteData( path, wanted.data(), wanted.size() );
		if ( !isWritten )
			return false;
	}
	return true;
}
