/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#include "collision_cylinder.h"

#include <algorithm>
#include <cmath>
#include <cstring>

// The linker turns the direction of the cylinder into angles and the angles into a matrix: vectoangles and AnglesToAxis.
void GetCylinderOrientation( const float direction[3], float orientation[3][3] )
{
	// the linker has both constants as floats
	constexpr double PI = 3.14159265f;
	constexpr double RADIANS_PER_DEGREE = 0.0174532924f;

	const auto toDegrees = []( double radians, double factor ) {
		const float degrees = static_cast< float >( static_cast< float >( radians ) * factor / PI );
		return static_cast< float >( static_cast< double >( degrees ) + ( degrees >= 0.0f ? 0.0 : 360.0 ) );
	};

	const double x = direction[0];
	const double y = direction[1];
	const double z = direction[2];
	float yaw = 0.0f;
	float pitch = z > 0.0 ? 270.0f : 90.0f;
	if ( x != 0.0 || y != 0.0 )
	{
		yaw = toDegrees( std::atan2( y, x ), 180.0 );
		const float forward = static_cast< float >( std::sqrt( static_cast< double >( static_cast< float >( x * x + y * y ) ) ) );
		pitch = toDegrees( std::atan2( z, static_cast< double >( forward ) ), -180.0 );
	}

	const double yawAngle = static_cast< float >( yaw * RADIANS_PER_DEGREE );
	const double pitchAngle = static_cast< float >( pitch * RADIANS_PER_DEGREE );
	const double sy = static_cast< float >( std::sin( yawAngle ) );
	const double cy = static_cast< float >( std::cos( yawAngle ) );
	const double sp = static_cast< float >( std::sin( pitchAngle ) );
	const double cp = static_cast< float >( std::cos( pitchAngle ) );
	const double sr = 0.0;
	const double cr = 1.0;
	const double matrix[9] = {
		cp * cy, cp * sy, -sp,
		sr * sp * cy - sy * cr, sr * sp * sy + cr * cy, sr * cp,
		cr * sp * cy - -sy * sr, cr * sp * sy - cy * sr, cr * cp,
	};
	for ( int i = 0; i < 9; ++i )
		orientation[i / 3][i % 3] = static_cast< float >( matrix[i] );
}

/*
The exporter of the original files writes the direction with six decimals. The matrix contains it with rounding errors, so the rounded
numbers usually are the ones of the original file; the matrix decides whether they are right.
*/
bool FindCylinderDirection( const float orientation[3][3], float direction[3] )
{
	constexpr int STEPS[3] = { 0, 1, -1 };
	constexpr double DECIMALS = 1000000.0;

	const auto isRight = [&]( const float candidate[3] ) {
		float result[3][3];
		GetCylinderOrientation( candidate, result );
		return std::memcmp( result, orientation, sizeof( result ) ) == 0;
	};
	for ( int x : STEPS )
	{
		for ( int y : STEPS )
		{
			for ( int z : STEPS )
			{
				const int steps[3] = { x, y, z };
				for ( int i = 0; i < 3; ++i )
					direction[i] = static_cast< float >( ( std::nearbyint( orientation[0][i] * DECIMALS ) + steps[i] ) / DECIMALS );
				if ( isRight( direction ) )
					return true;
			}
		}
	}
	std::copy_n( orientation[0], 3, direction );
	return isRight( direction );
}
