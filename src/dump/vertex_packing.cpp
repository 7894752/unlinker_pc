/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#include "vertex_packing.h"

#include <algorithm>
#include <array>
#include <bit>
#include <cmath>

namespace
{
	using Vector = std::array< double, 3 >;

	double Dot( const Vector &a, const Vector &b )
	{
		return a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
	}

	Vector Cross( const Vector &a, const Vector &b )
	{
		return { a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0] };
	}

	// a += b * factor
	void Add( Vector &a, const Vector &b, double factor )
	{
		for ( int i = 0; i < 3; ++i )
			a[i] += b[i] * factor;
	}

	int GetByte( uint32_t packed, int index )
	{
		return packed >> ( index * 8 ) & 0xFF;
	}

	// Vec3PackUnitVec of the linker. It always gives this scale, other tools choose one that comes closer to the vector.
	uint32_t PackUnitVec( const Vector &v )
	{
		constexpr uint32_t SCALE = 63;
		uint32_t packed = SCALE << 24;
		for ( int i = 0; i < 3; ++i )
			packed |= static_cast< uint32_t >( static_cast< int >( static_cast< float >( v[i] ) * 127.0 + 127.5 ) & 0xFF ) << ( i * 8 );
		return packed;
	}

	Vector UnpackUnitVec( uint32_t packed )
	{
		const double scale = ( GetByte( packed, 3 ) + 192.0 ) / ( 255.0 * 127.0 );
		Vector v;
		for ( int i = 0; i < 3; ++i )
			v[i] = std::clamp( ( GetByte( packed, i ) - 127.0 ) * scale, -1.0, 1.0 );
		return v;
	}

	// Moves a vector back into the range that is rounded to these bytes
	void Clamp( Vector &v, uint32_t packed )
	{
		constexpr double RANGE = 0.49;
		for ( int i = 0; i < 3; ++i )
		{
			const double middle = GetByte( packed, i ) - 127.0;
			v[i] = std::clamp( v[i], ( middle - RANGE ) / 127.0, ( middle + RANGE ) / 127.0 );
		}
	}

	// Leaves the vectors alone that are not meant to be unit vectors
	void Normalize( Vector &v )
	{
		const double length = std::sqrt( Dot( v, v ) );
		if ( length > 0.5 )
		{
			for ( double &coordinate : v )
				coordinate /= length;
		}
	}

	// Moves a vector away from the direction of another one, by a step that is lost in the rounding
	void StepAside( Vector &v, const Vector &other, uint32_t packed )
	{
		constexpr double STEP = 0.003;
		const auto isSmaller = []( double a, double b ) { return std::fabs( a ) < std::fabs( b ); };
		const int axis = static_cast< int >( std::min_element( other.begin(), other.end(), isSmaller ) - other.begin() );
		const double middle = ( GetByte( packed, axis ) - 127.0 ) / 127.0;
		v[axis] += v[axis] > middle ? -STEP : STEP;
	}

	float UnpackTexCoord( uint32_t packed )
	{
		if ( !packed )
			return 0.0f;
		const uint32_t sign = ( packed & 0x8000 ) << 16;
		const uint32_t payload = ( ( packed & 0x3FFF ) << 14 ) - ( 0x10000000 & ~( packed << 14 ) );
		return std::bit_cast< float >( sign | ( payload ^ 0x80000001 ) >> 1 );
	}
}

void UnpackTexCoords( uint32_t packed, float texCoords[2] )
{
	texCoords[0] = UnpackTexCoord( packed >> 16 );
	texCoords[1] = UnpackTexCoord( packed & 0xFFFF );
}

/*
The rounded vectors are not perpendicular to each other. They are turned step by step, each of them always inside the range that is rounded
to the same bytes. The original vectors are such a solution, so there is one.
*/
bool UnpackOrthogonalNormalTangent( uint32_t packedNormal, uint32_t packedTangent, float binormalSign, float normal[3], float tangent[3], float binormal[3] )
{
	constexpr int MAX_STEPS = 64;
	constexpr double TOLERANCE = 1e-5;

	Vector n = UnpackUnitVec( packedNormal );
	Vector t = UnpackUnitVec( packedTangent );
	const uint32_t newNormal = PackUnitVec( n );
	const uint32_t newTangent = PackUnitVec( t );

	double slope = 1.0;
	for ( int step = 0; step < MAX_STEPS && std::fabs( slope ) > TOLERANCE; ++step )
	{
		const double half = Dot( n, t ) * 0.5;
		const Vector oldNormal = n;
		Add( n, t, -half );
		Add( t, oldNormal, -half );
		Normalize( n );
		Normalize( t );
		Clamp( n, newNormal );
		Clamp( t, newTangent );
		slope = Dot( n, t );
	}

	// Parallel vectors and vectors of length 0 have no binormal. One step is enough, except if both lengths are 0.
	Vector b = Cross( n, t );
	for ( int step = 0; step < 2 && Dot( b, b ) < TOLERANCE * TOLERANCE; ++step )
	{
		if ( Dot( n, n ) < Dot( t, t ) )
			StepAside( n, t, newNormal );
		else
			StepAside( t, n, newTangent );
		b = Cross( n, t );
	}
	const double length = std::sqrt( Dot( b, b ) );
	for ( int i = 0; i < 3; ++i )
	{
		normal[i] = static_cast< float >( n[i] );
		tangent[i] = static_cast< float >( t[i] );
		binormal[i] = static_cast< float >( b[i] / ( binormalSign < 0.0f ? -length : length ) );
	}

	bool isValid = newNormal == packedNormal && newTangent == packedTangent;
#ifdef GAME_COD4
	// linker_pc of Call of Duty 4 checks the angles
	constexpr double MAX_SLOPE = 0.002;
	isValid &= std::fabs( slope ) < MAX_SLOPE;
#endif
	return isValid;
}
