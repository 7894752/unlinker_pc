/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#include "packed_quat.h"

#include <cmath>

int16_t GetQuatW( int x, int y, int z )
{
	constexpr int64_t ONE = 32767;
	const int64_t square = ONE * ONE - int64_t( x ) * x - int64_t( y ) * y - int64_t( z ) * z;
	if ( square <= 0 )
		return 0;

	// the linker rounds the root to a float before and after it adds the half
	const float root = static_cast< float >( std::sqrt( static_cast< double >( square ) ) );
	return static_cast< int16_t >( std::floor( static_cast< float >( root + 0.5 ) ) );
}
