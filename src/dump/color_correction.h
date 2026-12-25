/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#ifndef COLOR_CORRECTION_H
#define COLOR_CORRECTION_H

#include <array>
#include <cstdint>
#include <span>
#include <string_view>

/*
The pictures of the reflection probes in a .d3dbsp file are screenshots. The linker changes their colors by one of the lines in
raw/reflections/reflections.csv, which the mapper chose for the probe, and stores only the result.
*/
namespace map_dump
{

// a line of the file
struct ColorCorrection
{
	std::string_view name;
	float blackLevel;
	float whiteLevel;
	float gamma;
	float saturation;
};

constexpr std::string_view DEFAULT_CORRECTION_NAME = "default";

// The lines of the file that came with the mod tools, "default" first
std::span< const ColorCorrection > KnownColorCorrections();

using Color = std::array< uint8_t, 3 >;

// Pixels are 32 bit numbers as in the textures: the red, green and blue parts relative to the brightest one, which is in the alpha part.
class ColorCorrector
{
public:
	explicit ColorCorrector( const ColorCorrection &correction );

	// The pixel that the linker makes of a color, equal to the last bit
	uint32_t Apply( const Color &color ) const;

	// Finds a color that gives this pixel. False if there is none, outColor is a similar one then.
	bool Invert( uint32_t pixel, Color &outColor ) const;

private:
	struct Range
	{
		int first;
		int last;
	};
	std::array< Range, 3 > PossibleColors( uint32_t pixel ) const;

	std::array< float, 256 > m_levels;		// a color part after black level, white level and gamma
	double m_saturation;
};

}

#endif
