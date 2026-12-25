/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#include "color_correction.h"

#include <algorithm>
#include <climits>
#include <cmath>
#include <cstdlib>

namespace map_dump
{

namespace
{
	constexpr float LUMINANCE[3] = { 0.114f, 0.587f, 0.299f };
	constexpr float LEAST_BRIGHTNESS = 0.1f;
	constexpr float GREATEST_BRIGHTNESS = 4.0f;
	constexpr double BRIGHTNESS_STEPS = 255.0 / GREATEST_BRIGHTNESS;
	constexpr double COLOR_STEPS = 255.0;

	constexpr ColorCorrection KNOWN_CORRECTIONS[] =
	{
#ifdef GAME_COD5
		{ "default", 0.0f, 0.75f, 1.0f, 1.0f },
#else
		{ "default", 0.3f, 0.7f, 1.2f, 0.5f },
#endif
		{ "aftermath", 0.0f, 1.0f, 1.0f, 1.0f },
		{ "airlift_air", 0.05f, 1.0f, 0.9f, 0.5f },
		{ "airlift_cobrastreets", 0.0f, 0.6f, 1.3f, 0.5f },
		{ "airlift_smoketown", 0.0f, 0.6f, 1.3f, 0.5f },
		{ "airplane", 0.1f, 0.8f, 1.0f, 1.0f },
		{ "ambush", 0.0f, 1.0f, 1.0f, 1.0f },
		{ "armada_tv_room", 0.1f, 0.7f, 1.0f, 1.2f },
		{ "ber1_exterior", 0.0f, 0.75f, 1.0f, 1.0f },
		{ "ber1_interior", 0.0f, 0.75f, 1.0f, 1.0f },
		{ "ber1_interior_dark", 0.0f, 0.75f, 1.0f, 1.0f },
		{ "ber1_train", 0.2f, 0.8f, 1.5f, 0.6f },
		{ "ber2_exterior", 0.2f, 0.8f, 1.2f, 0.6f },
		{ "ber2_exterior_dark", 0.0f, 0.75f, 1.0f, 1.0f },
		{ "ber2_interior", 0.0f, 0.75f, 1.0f, 1.0f },
		{ "ber2_metro_light", 0.15f, 0.35f, 1.0f, 0.8f },
		{ "ber3_exterior", 0.0f, 0.75f, 1.0f, 1.0f },
		{ "ber3_interior", 0.0f, 0.75f, 1.0f, 1.0f },
		{ "black", 0.75f, 0.75f, 1.0f, 1.0f },
		{ "blackout", 0.16f, 0.5f, 0.3f, 0.5f },
		{ "blackout_end", 0.04f, 0.5f, 0.7f, 1.0f },
		{ "blackout_interior", 0.1f, 0.7f, 0.3f, 0.4f },
		{ "bog_a_bog", 0.1f, 0.45f, 1.0f, 0.8f },
		{ "bog_a_bridge", 0.1f, 0.45f, 1.0f, 1.5f },
		{ "bog_a_shanty", 0.07f, 0.4f, 1.0f, 0.8f },
		{ "bog_b_int", 0.1f, 0.7f, 1.0f, 1.0f },
		{ "bog_b_tanknode", 0.15f, 0.5f, 0.8f, 0.6f },
		{ "brightrim", 0.15f, 0.35f, 1.0f, 0.8f },
		{ "cargoship", 0.1f, 0.9f, 1.0f, 1.0f },
		{ "coup", 0.4f, 0.8f, 0.5f, 0.7f },
		{ "dark", 0.0f, 2.0f, 1.0f, 1.0f },
		{ "dark_corner", 0.1f, 0.35f, 1.0f, 1.0f },
		{ "dark_hallway", 0.05f, 0.4f, 1.0f, 0.8f },
		{ "daylight", 0.2f, 1.0f, 1.2f, 0.6f },
		{ "hunted", 0.14f, 0.5f, 0.6f, 0.5f },
		{ "icbm_start", 0.1f, 0.75f, 1.0f, 0.4f },
		{ "jeepride", 0.0f, 1.0f, 1.0f, 1.0f },
		{ "killhouse_interior", 0.2f, 0.8f, 1.5f, 0.6f },
		{ "launchfacility_a", 0.2f, 1.0f, 1.2f, 0.6f },
		{ "launchfacility_b", 0.0f, 1.0f, 1.0f, 1.0f },
		{ "mak_hut", 0.05f, 0.55f, 1.2f, 0.5f },
		{ "makin", 0.1f, 0.5f, 0.6f, 0.5f },
		{ "mp_farm", 0.0f, 1.0f, 1.0f, 1.0f },
		{ "mp_weapontest", 1.0f, 1.0f, 1.0f, 1.0f },
		{ "mp_kneedeep_01", 0.0f, 1.4f, 3.0f, 0.5f },
		{ "oki2", 0.0f, 1.7f, 1.0f, 1.0f },
		{ "parabolic_exterior", 0.1f, 0.45f, 1.0f, 1.5f },
		{ "parabolic_interior", 0.0f, 1.0f, 1.0f, 1.0f },
		{ "pel1", 0.0f, 2.0f, 0.5f, 2.0f },
		{ "rimtest", 0.1f, 0.35f, 1.0f, 0.4f },
		{ "scout_sniper", 0.1f, 0.7f, 1.2f, 0.5f },
		{ "scoutsniper_int", 0.1f, 0.7f, 1.2f, 0.5f },
		{ "see2_train", 0.2f, 0.8f, 1.5f, 0.6f },
		{ "sniper", 0.1f, 0.7f, 1.2f, 0.5f },
		{ "tv_atrium", 0.3f, 0.7f, 1.2f, 0.5f },
		{ "village_daylight", 0.2f, 0.8f, 1.2f, 0.6f },
		{ "village_night", 0.092f, 0.35f, 1.0f, 0.7f },
		{ "zipline_exterior", 0.13f, 0.35f, 0.4f, 0.6f },
		{ "zipline_interior", 0.0f, 1.0f, 1.0f, 1.0f },
		{ "zombie", 0.0f, 0.6f, 1.0f, 1.0f },
		{ "zombie_asylum", 0.0f, 0.3f, 2.0f, 0.5f },
		{ "zombie_asylum_electric_room", 0.0f, 1.5f, 3.0f, 0.5f },
		{ "zombie_asylum_electric_room2", 0.0f, 1.5f, 3.0f, 0.5f },
		{ "zombie_factory", 0.0f, 0.5f, 1.0f, 0.5f },
		{ "zombie_teleporter", 0.0f, 0.75f, 1.0f, 1.0f },
		{ "zombie_teleporter_metal", 0.0f, 0.375f, 2.0f, 1.0f },
	};

	int Part( uint32_t pixel, int index )
	{
		return static_cast< int >( pixel >> ( 8 * index ) & 0xFF );
	}

	int Difference( uint32_t a, uint32_t b )
	{
		int sum = 0;
		for ( int i = 0; i < 4; ++i )
			sum += std::abs( Part( a, i ) - Part( b, i ) );
		return sum;
	}
}

std::span< const ColorCorrection > KnownColorCorrections()
{
	return KNOWN_CORRECTIONS;
}

ColorCorrector::ColorCorrector( const ColorCorrection &correction )
	: m_saturation( correction.saturation )
{
	const float range = correction.whiteLevel - correction.blackLevel;
	for ( size_t i = 0; i < m_levels.size(); ++i )
	{
		const float part = static_cast< float >( static_cast< double >( i ) / 255.0 );
		const float level = static_cast< float >( ( static_cast< double >( part ) - correction.blackLevel ) / range );
		m_levels[i] = static_cast< float >( std::pow( static_cast< double >( std::max( level, 0.0f ) ), static_cast< double >( correction.gamma ) ) );
	}
}

// The linker calculates with double precision and rounds what it stores.
uint32_t ColorCorrector::Apply( const Color &color ) const
{
	const double levels[3] = { m_levels[color[0]], m_levels[color[1]], m_levels[color[2]] };
	const float luminance = static_cast< float >( levels[1] * LUMINANCE[1] + levels[0] * LUMINANCE[0] + levels[2] * LUMINANCE[2] );
	float saturated[3];
	float brightness = LEAST_BRIGHTNESS;
	for ( int i = 0; i < 3; ++i )
	{
		saturated[i] = std::min( static_cast< float >( ( 1.0 - m_saturation ) * luminance + m_saturation * levels[i] ), GREATEST_BRIGHTNESS );
		brightness = std::max( brightness, saturated[i] );
	}
	uint32_t pixel = static_cast< uint32_t >( static_cast< double >( brightness ) * 0.25 * 255.0 ) << 24;
	for ( int i = 0; i < 3; ++i )
	{
		const float relative = std::clamp( static_cast< float >( static_cast< double >( saturated[i] ) / brightness ), 0.0f, 1.0f );
		pixel |= static_cast< uint32_t >( static_cast< double >( relative ) * 255.0 ) << ( 8 * i );
	}
	return pixel;
}

/*
The luminance of a color is the same before and after the saturation, so that the saturation can be taken back:
level = ( saturated - ( 1 - saturation ) * luminance ) / saturation. The parts of a pixel are rounded down and cut off at both ends,
therefore this gives the least and the greatest possible level.
*/
std::array< ColorCorrector::Range, 3 > ColorCorrector::PossibleColors( uint32_t pixel ) const
{
	const int brightness = Part( pixel, 3 );
	const double least = std::max< double >( brightness / BRIGHTNESS_STEPS, LEAST_BRIGHTNESS );
	const double greatest = std::max( ( brightness + 1 ) / BRIGHTNESS_STEPS, least );
	const double leastOfAll = std::min( ( 1.0 - m_saturation ) * greatest, 0.0 );
	const double greatestOfAll = std::max( m_levels.back() * std::max( m_saturation, 1.0 ), greatest );
	double low[3];
	double high[3];
	for ( int i = 0; i < 3; ++i )
	{
		const int part = Part( pixel, i );
		low[i] = part == 0 ? leastOfAll : part / COLOR_STEPS * least;
		high[i] = part == 255 && brightness == 255 ? greatestOfAll : std::min( part + 1, 255 ) / COLOR_STEPS * greatest;
	}

	std::array< Range, 3 > ranges;
	for ( int i = 0; i < 3; ++i )
	{
		double leastLevel = 0.0;
		double greatestLevel = 0.0;
		for ( int j = 0; j < 3; ++j )
		{
			const double factor = ( ( i == j ? 1.0 : 0.0 ) - ( 1.0 - m_saturation ) * LUMINANCE[j] ) / m_saturation;
			leastLevel += factor * ( factor > 0.0 ? low[j] : high[j] );
			greatestLevel += factor * ( factor > 0.0 ? high[j] : low[j] );
		}
		// All colors up to the black level give 0. The brightest of them is taken.
		const auto black = std::upper_bound( m_levels.begin(), m_levels.end(), 0.0f );
		const auto first = std::lower_bound( black, m_levels.end(), static_cast< float >( leastLevel ) );
		const auto last = std::upper_bound( first, m_levels.end(), static_cast< float >( greatestLevel ) );
		ranges[i].first = std::max( static_cast< int >( first - m_levels.begin() ) - 1, 0 );
		ranges[i].last = std::min( static_cast< int >( last - m_levels.begin() ), 255 );
	}
	return ranges;
}

bool ColorCorrector::Invert( uint32_t pixel, Color &outColor ) const
{
	std::array< Range, 3 > ranges = PossibleColors( pixel );
	int leastDifference = INT_MAX;
	for ( int blue = ranges[0].first; blue <= ranges[0].last; ++blue )
	{
		for ( int green = ranges[1].first; green <= ranges[1].last; ++green )
		{
			for ( int red = ranges[2].first; red <= ranges[2].last; ++red )
			{
				const Color color = { static_cast< uint8_t >( blue ), static_cast< uint8_t >( green ), static_cast< uint8_t >( red ) };
				const int difference = Difference( Apply( color ), pixel );
				if ( difference < leastDifference )
				{
					leastDifference = difference;
					outColor = color;
				}
				if ( difference == 0 )
					return true;
			}
		}
	}
	return false;
}

}
