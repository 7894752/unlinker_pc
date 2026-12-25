/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#include "map_angles.h"
#include "map_numbers.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

namespace map_dump
{

namespace
{
	constexpr double RADIANS_TO_DEGREES = 180.0 / 3.14159265358979323846;
	constexpr float DEGREES_TO_RADIANS = 3.14159265358979323846f * 2.0f / 360.0f;

	// Relative rounding error of a float.
	constexpr double FLOAT_ERROR = 1.0 / ( 1 << 23 );
	// Angles computed from a rotation are off by a few rounding errors.
	constexpr double ANGLE_ERROR = 360.0 * FLOAT_ERROR;
	// The number of angles tried on both sides of a computed angle.
	constexpr int STEPS = 12;
	constexpr int ROLL_STEPS = 5000;
	constexpr int REFINEMENT_STEPS = 2000;
	constexpr int YAW_STEPS = 200;
	constexpr double EDITOR_ERROR = 3e-4;
	constexpr int EDITOR_ERROR_STEPS = 3;

	struct SinCos
	{
		float sine;
		float cosine;
	};

	// Keeps the angles whose rotation is closest to the wanted one.
	class ClosestAngles
	{
	public:
		void Offer( int64_t distance, float pitch, float yaw, float roll )
		{
			if ( distance >= m_distance )
				return;
			m_distance = distance;
			m_angles[0] = pitch;
			m_angles[1] = yaw;
			m_angles[2] = roll;
		}

		int64_t Distance() const { return m_distance; }
		bool IsExact() const { return m_distance == 0; }
		void Get( float outAngles[3] ) const { std::copy_n( m_angles, 3, outAngles ); }

	private:
		int64_t m_distance = INT64_MAX;
		float m_angles[3] = {};
	};

	float Radians( float degrees )
	{
		return degrees * DEGREES_TO_RADIANS;
	}

	// The linker uses the same instruction. The functions of the C library differ from it in the last bit.
	SinCos SinCosOfDegrees( float degrees )
	{
		const float radians = Radians( degrees );
		SinCos result;
		__asm
		{
			fld radians
			fsincos
			fstp result.cosine
			fstp result.sine
		}
		return result;
	}

	double NormalizedDegrees( double degrees )
	{
		return degrees < 0.0 ? degrees + 360.0 : degrees;
	}

	// The angles within `error` of `degrees` that a map file can contain, the nearest first. A full turn more or less is possible. The
	// linker adds an error when it rounds the radians.
	std::vector< float > PrintedAngles( double degrees, double error, int maxSteps = STEPS )
	{
		std::vector< float > angles;
		for ( const double turn : { 0.0, 360.0, -360.0 } )
		{
			const double value = degrees + turn;
			if ( std::fabs( value ) <= ANGLE_ERROR )
			{
				angles.push_back( 0.0f );
				angles.push_back( -0.0f );
			}
			for ( const float angle : DecimalsNear( value, error + std::fabs( value ) * FLOAT_ERROR, maxSteps ) )
			{
				if ( std::fabs( angle ) <= 360.0f )
					angles.push_back( angle );
			}
		}
		return angles;
	}

	// The two lower rows of the matrix. Intermediate results have double precision as in the linker.
	void LeftAndUpFromAngles( const SinCos &pitch, const SinCos &yaw, const SinCos &roll, float outLeft[3], float outUp[3] )
	{
		const double sp = pitch.sine, cp = pitch.cosine;
		const double sy = yaw.sine, cy = yaw.cosine;
		const double sr = roll.sine, cr = roll.cosine;
		outLeft[0] = static_cast< float >( sr * sp * cy - sy * cr );
		outLeft[1] = static_cast< float >( sr * sp * sy + cr * cy );
		outLeft[2] = static_cast< float >( sr * cp );
		outUp[0] = static_cast< float >( cr * sp * cy - -sr * sy );
		outUp[1] = static_cast< float >( cr * sp * sy - sr * cy );
		outUp[2] = static_cast< float >( cr * cp );
	}

	double PitchOfForward( const float forward[3] )
	{
		const double horizontal = std::hypot( static_cast< double >( forward[0] ), static_cast< double >( forward[1] ) );
		return NormalizedDegrees( std::atan2( -static_cast< double >( forward[2] ), horizontal ) * RADIANS_TO_DEGREES );
	}

	// `direction` is -1 for a pitch over the top, which turns the horizontal part of the vector around.
	double YawOfForward( const float forward[3], double direction )
	{
		return NormalizedDegrees( std::atan2( forward[1] * direction, forward[0] * direction ) * RADIANS_TO_DEGREES );
	}

	double RollOfAxis( const float axis[3][3], double direction )
	{
		return std::atan2( axis[1][2] * direction, axis[2][2] * direction ) * RADIANS_TO_DEGREES;
	}

	int64_t ForwardDistance( const SinCos &pitch, const SinCos &yaw, const float forward[3] )
	{
		return FloatDistance( pitch.cosine * yaw.cosine, forward[0] ) + FloatDistance( pitch.cosine * yaw.sine, forward[1] ) +
			FloatDistance( -pitch.sine, forward[2] );
	}

	// Visits the printed pitches and yaws near a pitch whose forward vector is closer to the wanted one than the closest rotation so far.
	template< typename Visit >
	void SearchForwardAngles( const float forward[3], double pitchDegrees, const ClosestAngles &closest, Visit &&visit )
	{
		for ( const float pitch : PrintedAngles( pitchDegrees, ANGLE_ERROR ) )
		{
			const SinCos p = SinCosOfDegrees( pitch );
			if ( FloatDistance( -p.sine, forward[2] ) >= closest.Distance() )
				continue;
			for ( const float yaw : PrintedAngles( YawOfForward( forward, p.cosine < 0.0f ? -1.0 : 1.0 ), ANGLE_ERROR ) )
			{
				const int64_t distance = ForwardDistance( p, SinCosOfDegrees( yaw ), forward );
				if ( distance < closest.Distance() )
					visit( pitch, yaw, distance );
			}
		}
	}

	// Follows the linker step by step because every number it stores is rounded.
	void AxisToQuat( const float axis[3][3], float outQuat[4] )
	{
		const auto sum = []( double a, double b, double c, double d ) { return static_cast< float >( a + b + c + d ); };
		const auto lengthSquared = []( const float v[4] )
		{
			const double x = v[0], y = v[1], z = v[2], w = v[3];
			return static_cast< float >( x * x + y * y + z * z + w * w );
		};

		const float xw = axis[1][2] - axis[2][1];
		const float yw = axis[2][0] - axis[0][2];
		const float zw = axis[0][1] - axis[1][0];
		const float xy = axis[1][0] + axis[0][1];
		const float xz = axis[2][0] + axis[0][2];
		const float yz = axis[2][1] + axis[1][2];
		const float scaled[4][4] =
		{
			{ xw, yw, zw, sum( axis[0][0], axis[1][1], axis[2][2], 1.0 ) },
			{ xz, yz, sum( axis[2][2], -axis[1][1], -axis[0][0], 1.0 ), zw },
			{ sum( axis[0][0], -axis[1][1], -axis[2][2], 1.0 ), xy, xz, xw },
			{ xy, sum( axis[1][1], -axis[0][0], -axis[2][2], 1.0 ), yz, yw },
		};

		int best = 0;
		while ( best < 3 && lengthSquared( scaled[best] ) < 1.0f )
			++best;
		const float length = std::sqrt( lengthSquared( scaled[best] ) );
		const float scale = 1.0f / length;
		for ( int i = 0; i < 4; ++i )
			outQuat[i] = scaled[best][i] * scale;
	}

	struct Quat
	{
		double x, y, z, w;
	};

	double PitchOfQuat( const Quat &q )
	{
		const double forwardX = q.w * q.w + q.x * q.x - q.y * q.y - q.z * q.z;
		const double forwardY = 2.0 * ( q.x * q.y + q.z * q.w );
		const double down = 2.0 * ( q.y * q.w - q.x * q.z );
		return NormalizedDegrees( std::atan2( down, std::hypot( forwardX, forwardY ) ) * RADIANS_TO_DEGREES );
	}

	double RollOfQuat( const Quat &q )
	{
		const double leftZ = 2.0 * ( q.y * q.z + q.x * q.w );
		const double upZ = q.w * q.w + q.z * q.z - q.x * q.x - q.y * q.y;
		return std::atan2( leftZ, upZ ) * RADIANS_TO_DEGREES;
	}

	// The yaw that fits a given pitch and roll best, as they are after the conversion to radians. It is well defined for vertical objects too.
	double YawOfQuat( const Quat &q, float pitchDegrees, float rollDegrees )
	{
		const double sr = std::sin( 0.5 * Radians( rollDegrees ) );
		const double cr = std::cos( 0.5 * Radians( rollDegrees ) );
		const double sp = std::sin( 0.5 * Radians( pitchDegrees ) );
		const double cp = std::cos( 0.5 * Radians( pitchDegrees ) );
		const Quat withoutRoll = { q.x * cr - q.w * sr, q.y * cr - q.z * sr, q.z * cr + q.y * sr, q.w * cr + q.x * sr };
		const double sine = withoutRoll.z * cp - withoutRoll.x * sp;
		const double cosine = withoutRoll.w * cp + withoutRoll.y * sp;
		const double degrees = 2.0 * std::atan2( sine, cosine ) * RADIANS_TO_DEGREES;
		return NormalizedDegrees( degrees );
	}

	// How far the rounding errors of the linker can have moved an angle that `angleOf` computes from the quaternion.
	template< typename AngleOf >
	double AngleErrorOfQuat( const Quat &q, AngleOf &&angleOf )
	{
		const double *in = &q.x;
		const int best = static_cast< int >( std::max_element( in, in + 4, []( double a, double b ) { return std::fabs( a ) < std::fabs( b ); } ) - in );
		double error = 0.0;
		for ( int i = 0; i < 4; ++i )
		{
			double others = 1.0;
			for ( int k = 0; k < 4; ++k )
				others *= ( k == i || k == best ) ? 1.0 : std::fabs( in[k] );
			Quat moved = q;
			( &moved.x )[i] += ( std::fabs( in[i] ) + others / std::fabs( in[best] ) ) * FLOAT_ERROR;
			const double change = std::fabs( angleOf( moved ) - angleOf( q ) );
			error += std::min( change, 360.0 - change );
		}
		return std::min( error, 180.0 );
	}

	/*
	Any roll is possible for a vertical object as long as the yaw balances it. The roll or the yaw is often a quarter turn, sometimes with a
	rounding error of the map editor. `rollWithoutYaw` is the roll that belongs to a yaw of zero.
	*/
	std::vector< float > RollsWithQuarterTurn( double rollWithoutYaw )
	{
		std::vector< float > rolls;
		for ( const double quarter : { 0.0, 90.0, 180.0, 270.0 } )
		{
			for ( const double degrees : { quarter, std::remainder( rollWithoutYaw + quarter, 360.0 ) } )
			{
				const std::vector< float > angles = PrintedAngles( degrees, EDITOR_ERROR, EDITOR_ERROR_STEPS );
				rolls.insert( rolls.end(), angles.begin(), angles.end() );
			}
		}
		return rolls;
	}

	/*
	Rolls on both sides of `center`. Angles from 100 degrees on are printed with three decimals, small ones with more. Such a pair can come
	close to every sum. So one half of the rolls has few decimals, the other half goes with yaws that have few decimals. `unit` is 1000 for
	three decimals.
	*/
	std::vector< float > RollsNear( double center, double step, int maxSteps, double rollWithoutYaw, double unit = 1000.0 )
	{
		const auto fewDecimals = [unit]( double degrees ) { return std::round( degrees * unit ) / unit; };
		std::vector< float > rolls;
		for ( int i = 0; i <= maxSteps; ++i )
		{
			for ( const double degrees : { center + i * step, center - i * step } )
			{
				rolls.push_back( NearestDecimal( std::remainder( fewDecimals( degrees ), 360.0 ) ) );
				rolls.push_back( NearestDecimal( std::remainder( rollWithoutYaw + fewDecimals( degrees - rollWithoutYaw ), 360.0 ) ) );
			}
		}
		return rolls;
	}

	// Searches the angles that the linker turns into a given quaternion.
	class QuatSearch
	{
	public:
		QuatSearch( const float quat[4], const AngleTest &isPossible ) :
			m_wanted( quat ),
			m_isPossible( isPossible ),
			m_quat{ quat[0], quat[1], quat[2], quat[3] },
			m_pitch( PitchOfQuat( m_quat ) ),
			m_roll( RollOfQuat( m_quat ) ),
			m_pitches( PrintedAngles( m_pitch, AngleErrorOfQuat( m_quat, PitchOfQuat ) ) )
		{
			m_yawError = AngleErrorOfQuat( m_quat, [this]( const Quat &moved ) { return Yaw( moved ); } );
		}

		// false when no angles give exactly the quaternion
		bool Run( float outAngles[3] )
		{
			const double rollError = AngleErrorOfQuat( m_quat, RollOfQuat );
			if ( rollError > 1.0 )
				SearchVertical();
			else
				TryRolls( PrintedAngles( m_roll, rollError, ROLL_STEPS ) );
			Refine( m_pitch, AngleErrorOfQuat( m_quat, PitchOfQuat ), 0 );
			Refine( m_roll, std::min( rollError, 1.0 ), 2 );
			TryYaws( PrintedAngles( m_roll, std::min( rollError, 1.0 ) ) );
			// A map that was made with other programs can have angles with more digits.
			if ( !m_closest.IsExact() )
				Try( static_cast< float >( m_pitch ), static_cast< float >( Yaw( m_quat ) ), static_cast< float >( m_roll ) );
			m_closest.Get( outAngles );
			return m_closest.IsExact();
		}

	private:
		double Yaw( const Quat &q ) const
		{
			return YawOfQuat( q, static_cast< float >( m_pitch ), static_cast< float >( m_roll ) );
		}

		void SearchVertical()
		{
			struct Range
			{
				double center;
				double step;
				int steps;
			};
			// Only few pairs give the last bits of a small component, because they come from rounding errors. These also show where the roll is.
			// When a component is nothing but a rounding error hardly any pair fits except the original one, so the last range has all rolls.
			const Range ranges[] = { { 0.0, 0.9, 200 }, { 0.0, 0.09, 2000 }, { m_roll + 180.0, 0.001, 5000 }, { m_roll, 0.001, 5000 }, { 0.0, 0.001, 180000 } };

			const double rollWithoutYaw = 2.0 * std::atan2( m_quat.x, m_quat.w ) * RADIANS_TO_DEGREES;
			TryRolls( RollsWithQuarterTurn( rollWithoutYaw ) );
			for ( const Range &range : ranges )
			{
				if ( !m_closest.IsExact() )
					TryRolls( RollsNear( range.center, range.step, range.steps, rollWithoutYaw ) );
			}

			// The original pair can have four decimals when both angles are below 100 degrees.
			if ( !m_closest.IsExact() )
			{
				float angles[3];
				m_closest.Get( angles );
				TryRolls( RollsNear( angles[2], 0.0001, 200, rollWithoutYaw, 10000.0 ) );
			}
		}

		// Tries many more values for one of the closest angles.
		void Refine( double degrees, double error, int index )
		{
			float angles[3];
			m_closest.Get( angles );
			if ( m_closest.IsExact() )
				return;
			for ( const float angle : PrintedAngles( degrees, error, REFINEMENT_STEPS ) )
			{
				angles[index] = angle;
				Try( angles[0], angles[1], angles[2] );
			}
		}

		// The error of a small yaw contains too many values with six digits to try them all. These are spread over the whole range.
		void TryYaws( const std::vector< float > &rolls )
		{
			for ( const float roll : rolls )
			{
				for ( const float pitch : m_pitches )
				{
					const double center = YawOfQuat( m_quat, pitch, roll );
					for ( int i = -YAW_STEPS; i <= YAW_STEPS && !m_closest.IsExact(); ++i )
						Try( pitch, NearestDecimal( center + m_yawError * i / YAW_STEPS ), roll );
				}
			}
		}

		void TryRolls( const std::vector< float > &rolls )
		{
			for ( const float roll : rolls )
			{
				for ( const float pitch : m_pitches )
				{
					for ( const float yaw : PrintedAngles( YawOfQuat( m_quat, pitch, roll ), m_yawError ) )
						Try( pitch, yaw, roll );
					if ( m_closest.IsExact() )
						return;
				}
			}
		}

		void Try( float pitch, float yaw, float roll )
		{
			const float angles[3] = { pitch, yaw, roll };
			float axis[3][3];
			float quat[4];
			AnglesToAxis( angles, axis );
			AxisToQuat( axis, quat );
			const int64_t distance = VectorDistance( quat, m_wanted ) + FloatDistance( quat[3], m_wanted[3] );
			if ( distance > 0 || !m_isPossible || m_isPossible( angles ) )
				m_closest.Offer( distance, pitch, yaw, roll );
		}

		const float *m_wanted;
		const AngleTest &m_isPossible;
		Quat m_quat;
		double m_pitch;
		double m_roll;
		double m_yawError;
		std::vector< float > m_pitches;
		ClosestAngles m_closest;
	};
}

void AnglesToAxis( const float angles[3], float outAxis[3][3] )
{
	const SinCos pitch = SinCosOfDegrees( angles[0] );
	const SinCos yaw = SinCosOfDegrees( angles[1] );
	outAxis[0][0] = pitch.cosine * yaw.cosine;
	outAxis[0][1] = pitch.cosine * yaw.sine;
	outAxis[0][2] = -pitch.sine;
	LeftAndUpFromAngles( pitch, yaw, SinCosOfDegrees( angles[2] ), outAxis[1], outAxis[2] );
}

void AnglesFromForward( const float forward[3], float outAngles[3] )
{
	ClosestAngles closest;
	if ( IsFinite( forward, 3 ) )
	{
		// Angles typed by hand can point over the top: a pitch of 209 degrees looks into the same direction as one of -29.
		const double pitchDegrees = PitchOfForward( forward );
		const auto offer = [&]( float pitch, float yaw, int64_t distance ) { closest.Offer( distance, pitch, yaw, 0.0f ); };
		SearchForwardAngles( forward, pitchDegrees, closest, offer );
		SearchForwardAngles( forward, NormalizedDegrees( 180.0 - pitchDegrees ), closest, offer );

		const float pitch = static_cast< float >( pitchDegrees );
		const float yaw = static_cast< float >( YawOfForward( forward, 1.0 ) );
		offer( pitch, yaw, ForwardDistance( SinCosOfDegrees( pitch ), SinCosOfDegrees( yaw ), forward ) );
	}
	closest.Get( outAngles );
}

void AnglesFromAxis( const float axis[3][3], float outAngles[3] )
{
	ClosestAngles closest;
	if ( IsFinite( axis[0], 9 ) )
	{
		const auto offer = [&]( float pitch, float yaw, float roll, int64_t forwardDistance )
		{
			float left[3];
			float up[3];
			LeftAndUpFromAngles( SinCosOfDegrees( pitch ), SinCosOfDegrees( yaw ), SinCosOfDegrees( roll ), left, up );
			closest.Offer( forwardDistance + VectorDistance( left, axis[1] ) + VectorDistance( up, axis[2] ), pitch, yaw, roll );
		};

		const double pitchDegrees = PitchOfForward( axis[0] );
		SearchForwardAngles( axis[0], pitchDegrees, closest, [&]( float pitch, float yaw, int64_t forwardDistance )
		{
			const double direction = SinCosOfDegrees( pitch ).cosine < 0.0f ? -1.0 : 1.0;
			for ( const float roll : PrintedAngles( RollOfAxis( axis, direction ), ANGLE_ERROR ) )
				offer( pitch, yaw, roll, forwardDistance );
		} );

		const float pitch = static_cast< float >( pitchDegrees );
		const float yaw = static_cast< float >( YawOfForward( axis[0], 1.0 ) );
		offer( pitch, yaw, static_cast< float >( RollOfAxis( axis, 1.0 ) ), ForwardDistance( SinCosOfDegrees( pitch ), SinCosOfDegrees( yaw ), axis[0] ) );
	}
	closest.Get( outAngles );
}

void AnglesFromQuat( const float quat[4], float outAngles[3] )
{
	AnglesFromQuat( quat, nullptr, outAngles );
}

bool AnglesFromQuat( const float quat[4], const AngleTest &isPossible, float outAngles[3] )
{
	std::fill_n( outAngles, 3, 0.0f );
	if ( !IsFinite( quat, 4 ) || ( quat[0] == 0.0f && quat[1] == 0.0f && quat[2] == 0.0f && quat[3] == 0.0f ) )
		return false;
	return QuatSearch( quat, isPossible ).Run( outAngles );
}

}
