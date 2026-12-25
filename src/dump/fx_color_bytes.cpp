/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#include "dump/fx_color_bytes.h"

#include <algorithm>
#include <array>
#include <cmath>

namespace fx_curve
{

/*
Rounding of the linker for color components.
*/
int ColorByte( float value )
{
	constexpr double ROUND_UP = 1.0 / ( 1 << 30 );
	const int rounded = static_cast< int >( std::nearbyint( static_cast< double >( static_cast< float >( value * 255.0 ) ) + ROUND_UP ) );
	return std::clamp( rounded, 0, 255 );
}

ValueRange ColorRange( unsigned char byteValue )
{
	static const std::array< ValueRange, 256 > ranges = []
	{
		std::array< ValueRange, 256 > result;
		float low = 0.0f;
		for ( int i = 0; i < 256; ++i )
		{
			float high = 1.0f;
			if ( i < 255 )
			{
				high = static_cast< float >( ( i + 0.5 ) / 255.0 );
				while ( ColorByte( high ) > i )
					high = std::nextafter( high, 0.0f );
				while ( ColorByte( std::nextafter( high, 1.0f ) ) == i )
					high = std::nextafter( high, 1.0f );
			}
			result[i] = { low, high };
			low = std::nextafter( high, 2.0f );
		}
		return result;
	}();
	return ranges[byteValue];
}

}
