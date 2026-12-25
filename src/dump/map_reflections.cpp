/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#include "map_reflections.h"
#include "color_correction.h"
#include "core/text.h"
#include "map_numbers.h"

#include <algorithm>
#include <cstring>
#include <set>
#include <string>
#include <unordered_map>

namespace map_dump
{

namespace
{
	constexpr size_t FACE_COUNT = 6;
	constexpr size_t LARGEST_MIP_PIXELS = 64 * 64;
	constexpr size_t FACE_PIXELS = LARGEST_MIP_PIXELS + 32 * 32 + 16 * 16 + 8 * 8 + 4 * 4 + 2 * 2 + 1;
	constexpr size_t PROBE_PIXELS = FACE_COUNT * FACE_PIXELS;
	static_assert( sizeof( DiskReflectionProbe::pixels ) == PROBE_PIXELS * sizeof( uint32_t ) );

	// The linker colors a probe without a picture in red.
	constexpr uint32_t RED = 0xFFFF0000;

	using Pixels = std::vector< uint32_t >;

	// A .d3dbsp file has the largest mip levels of all faces first, a texture has all mip levels of a face together.
	Pixels PixelsInFileOrder( const GfxImage *image )
	{
		const GfxImageLoadDef *loadDef = image ? image->texture.loadDef : nullptr;
		if ( !loadDef || loadDef->resourceSize != sizeof( DiskReflectionProbe::pixels ) )
			return {};
		Pixels texture( PROBE_PIXELS );
		std::memcpy( texture.data(), loadDef->data, sizeof( DiskReflectionProbe::pixels ) );
		Pixels pixels;
		for ( auto face = texture.begin(); face != texture.end(); face += FACE_PIXELS )
			pixels.insert( pixels.end(), face, face + LARGEST_MIP_PIXELS );
		for ( auto face = texture.begin(); face != texture.end(); face += FACE_PIXELS )
			pixels.insert( pixels.end(), face + LARGEST_MIP_PIXELS, face + FACE_PIXELS );
		return pixels;
	}

	// The line that was used for a picture. The linker rounds its results, so that a wrong line cannot give all of the pixels.
	const ColorCorrection *FindCorrection( const Pixels &pixels )
	{
		const std::set< uint32_t > differentPixels( pixels.begin(), pixels.end() );
		for ( const ColorCorrection &correction : KnownColorCorrections() )
		{
			const ColorCorrector corrector( correction );
			const auto isPossible = [&]( uint32_t pixel )
			{
				Color color;
				return corrector.Invert( pixel, color );
			};
			if ( correction.whiteLevel > correction.blackLevel && std::all_of( differentPixels.begin(), differentPixels.end(), isPossible ) )
				return &correction;
		}
		return nullptr;
	}

	// A line that hardly changes the colors, with a white level that leaves the brightest pixel as it is
	ColorCorrection MakeCorrection( std::string_view name, const Pixels &pixels )
	{
		constexpr float BRIGHTNESS_STEPS = 255.0f / 4.0f;
		const uint32_t brightness = *std::max_element( pixels.begin(), pixels.end() ) >> 24;
		return { name, 0.0f, BRIGHTNESS_STEPS / ( brightness + 1 ), 1.0f, 1.0f };
	}

	// The linker reads only three of the four bytes of a pixel. The last one makes the difference to a probe without a picture.
	void RestorePixels( const Pixels &pixels, const ColorCorrection &correction, DiskReflectionProbe &outProbe )
	{
		const ColorCorrector corrector( correction );
		std::unordered_map< uint32_t, Color > colors;
		byte *out = outProbe.pixels;
		for ( const uint32_t pixel : pixels )
		{
			const auto [entry, isNew] = colors.try_emplace( pixel );
			if ( isNew )
				corrector.Invert( pixel, entry->second );
			out = std::copy( entry->second.begin(), entry->second.end(), out );
			*out++ = 0xFF;
		}
	}

	bool IsKnownCorrection( std::string_view name )
	{
		return std::ranges::any_of( KnownColorCorrections(), [&]( const ColorCorrection &correction ) { return EqualsNoCase( correction.name, name ); } );
	}

	// Probes whose line the linker did not know have the default one. They get the name back when every probe with that line had one. A line that
	// exists by now would change the colors.
	void AddUnknownNames( const std::vector< std::string > &names, std::vector< DiskReflectionProbe > &outProbes )
	{
		const auto hasNoName = []( const DiskReflectionProbe &probe ) { return !probe.name[0]; };
		if ( names.size() != static_cast< size_t >( std::ranges::count_if( outProbes, hasNoName ) ) || std::ranges::any_of( names, IsKnownCorrection ) )
			return;
		auto name = names.begin();
		for ( DiskReflectionProbe &probe : outProbes )
		{
			if ( hasNoName( probe ) )
				name++->copy( probe.name, sizeof( probe.name ) - 1 );
		}
	}

	std::string Line( const ColorCorrection &correction )
	{
		std::string line( correction.name );
		for ( const float value : { correction.blackLevel, correction.whiteLevel, correction.gamma, correction.saturation } )
			line += "," + FormatNumber( value );
		return line + "\r\n";
	}

	// Adds the lines that the file does not have yet. All maps share it.
	std::string AddLines( std::string_view present, const std::vector< std::string > &newLines )
	{
		std::string text = present.empty() ? "name,black_level,white_level,gamma,saturation\r\n" : std::string( present );
		if ( text.back() != '\n' )
			text += "\r\n";
		std::set< std::string > names;
		const auto nameOf = []( std::string_view line ) { return ToLower( line.substr( 0, line.find( ',' ) ) ); };
		ForEachLine( text, [&]( std::string_view line ) { names.insert( nameOf( line ) ); } );
		for ( const std::string &line : newLines )
		{
			if ( names.insert( nameOf( line ) ).second )
				text += line;
		}
		return text;
	}
}

bool EmitReflectionProbes( const GfxWorld &world, BspWriter &bsp, DumpContext &context )
{
	std::vector< std::string > lines;
	for ( const ColorCorrection &correction : KnownColorCorrections() )
		lines.push_back( Line( correction ) );

	// The linker makes the first probe itself.
	const auto probes = Elements( world.reflectionProbes, world.reflectionProbeCount );
	std::vector< DiskReflectionProbe > diskProbes( probes.empty() ? 0 : probes.size() - 1 );
	size_t withoutPicture = 0;
	size_t withUnknownLine = 0;
	for ( size_t i = 0; i < diskProbes.size(); ++i )
	{
		const GfxReflectionProbe &probe = probes[i + 1];
		std::copy_n( probe.origin, 3, diskProbes[i].origin );
		const Pixels pixels = PixelsInFileOrder( probe.reflectionImage );
		if ( pixels.empty() )
			++withoutPicture;
		if ( std::all_of( pixels.begin(), pixels.end(), []( uint32_t pixel ) { return pixel == RED; } ) )
			continue;

		const std::string ownName = std::string( world.baseName ? world.baseName : "map" ) + "_" + std::to_string( i + 1 );
		const ColorCorrection *known = FindCorrection( pixels );
		const ColorCorrection correction = known ? *known : MakeCorrection( ownName, pixels );
		if ( !known )
		{
			lines.push_back( Line( correction ) );
			++withUnknownLine;
		}
		if ( correction.name != DEFAULT_CORRECTION_NAME )
			correction.name.copy( diskProbes[i].name, sizeof( diskProbes[i].name ) - 1 );
		RestorePixels( pixels, correction, diskProbes[i] );
	}
	AddUnknownNames( context.UnknownColorCorrections(), diskProbes );
	bsp.SetLump( LUMP_REFLECTION_PROBES, diskProbes );

	if ( withoutPicture )
		context.Loss( "reflectionProbes", "the pictures of " + std::to_string( withoutPicture ) + " reflection probes are not in the fastfile" );
	if ( withUnknownLine )
	{
		context.Loss( "reflectionProbes", std::to_string( withUnknownLine ) +
			" reflection probes were made with unknown lines of reflections/reflections.csv; their colors can be slightly different" );
	}
	return context.UpdateData( "reflections/reflections.csv", [&]( std::string_view present ) { return AddLines( present, lines ); } );
}

}
