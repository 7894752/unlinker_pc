/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#include "brush_side.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <iterator>

/*
The linker calculates with double precision and keeps floats: a sum of products is rounded once, when it is stored. GetSidePlane follows
that exactly, because a .map file is only right when it leads to the same bits.
*/

double Dot( const BrushPoint &a, const BrushPoint &b )
{
	return static_cast< double >( a[0] ) * b[0] + static_cast< double >( a[1] ) * b[1] + static_cast< double >( a[2] ) * b[2];
}

bool SameBits( const BrushPoint &a, const BrushPoint &b )
{
	return std::memcmp( a.data(), b.data(), sizeof( a ) ) == 0;
}

bool SameBits( const BrushPlane &a, const BrushPlane &b )
{
	return SameBits( a.normal, b.normal ) && std::memcmp( &a.dist, &b.dist, sizeof( a.dist ) ) == 0;
}

namespace
{
	BrushPoint Subtract( const BrushPoint &a, const BrushPoint &b )
	{
		BrushPoint result;
		for ( int i = 0; i < 3; ++i )
			result[i] = static_cast< float >( static_cast< double >( a[i] ) - b[i] );
		return result;
	}

	BrushPoint Cross( const BrushPoint &a, const BrushPoint &b )
	{
		BrushPoint result;
		for ( int i = 0; i < 3; ++i )
		{
			const int j = ( i + 1 ) % 3;
			const int k = ( i + 2 ) % 3;
			result[i] = static_cast< float >( static_cast< double >( a[j] ) * b[k] - static_cast< double >( a[k] ) * b[j] );
		}
		return result;
	}

	float LengthSquared( const BrushPoint &v )
	{
		return static_cast< float >( Dot( v, v ) );
	}

	bool PlaneFromPoints( const BrushSide &side, BrushPlane &plane )
	{
		constexpr double MIN_SINE_SQUARED = 0.001f * 0.001f;

		const BrushPoint edge1 = Subtract( side[1], side[0] );
		const BrushPoint edge2 = Subtract( side[2], side[0] );
		plane.normal = Cross( edge2, edge1 );
		const float lengthSquared = LengthSquared( plane.normal );
		if ( !( lengthSquared > 0.0f ) || !std::isfinite( lengthSquared ) )
			return false;
		// the linker has a second try from another corner for such a narrow triangle; there is no need to use one
		if ( lengthSquared < 2.0f && lengthSquared <= static_cast< double >( LengthSquared( edge1 ) ) * LengthSquared( edge2 ) * MIN_SINE_SQUARED )
			return false;

		const float length = static_cast< float >( std::sqrt( static_cast< double >( lengthSquared ) ) );
		for ( float &coordinate : plane.normal )
			coordinate = static_cast< float >( static_cast< double >( coordinate ) / length );
		plane.dist = static_cast< float >( Dot( side[0], plane.normal ) );
		return true;
	}

	// Turns a plane that is almost axial into an axial one and rounds a distance that is almost an integer.
	void SnapPlane( BrushPlane &plane )
	{
		for ( int axis = 0; axis < 3; ++axis )
		{
			if ( std::fabs( std::fabs( plane.normal[axis] ) - 1.0f ) < 0.0000001 )
			{
				const float direction = plane.normal[axis] > 0.0f ? 1.0f : -1.0f;
				plane.normal = {};
				plane.normal[axis] = direction;
				break;
			}
		}
		const float rounded = std::floor( static_cast< float >( plane.dist + 0.5 ) );
		if ( std::fabs( static_cast< float >( static_cast< double >( plane.dist ) - rounded ) ) < 0.001 )
			plane.dist = rounded;
	}
}

bool GetSidePlane( const BrushSide &side, BrushPlane &plane )
{
	if ( !PlaneFromPoints( side, plane ) )
		return false;
	SnapPlane( plane );
	return true;
}

namespace
{
	bool LeadsToPlane( const BrushSide &side, const BrushPlane &plane )
	{
		BrushPlane result;
		return GetSidePlane( side, result ) && SameBits( result, plane );
	}

	// Three of the points that give exactly the plane.
	bool ChoosePoints( const std::vector< BrushPoint > &points, const BrushPlane &plane, BrushSide &side )
	{
		for ( const BrushPoint &first : points )
		{
			for ( const BrushPoint &second : points )
			{
				for ( const BrushPoint &third : points )
				{
					if ( LeadsToPlane( { first, second, third }, plane ) )
					{
						side = { first, second, third };
						return true;
					}
				}
			}
		}
		return false;
	}

	/*
	The points of a side that lie on the grid of the level editor, the ones next to the center first. A designer makes a side from three such
	points. They often are no corners of the brush, because a later cut has removed them.
	*/
	std::vector< BrushPoint > GetGridPoints( const BrushPlane &plane, const double center[3], double grid )
	{
		constexpr int MAX_STEPS = 128;
		constexpr size_t MAX_POINTS = 16;
		constexpr double MAX_COORDINATE = 65536.0;

		int up = 0;
		for ( int i = 1; i < 3; ++i )
		{
			if ( std::fabs( plane.normal[i] ) > std::fabs( plane.normal[up] ) )
				up = i;
		}
		const int right = ( up + 1 ) % 3;
		const int forward = ( up + 2 ) % 3;
		const double slopeRight = plane.normal[right] / static_cast< double >( plane.normal[up] );
		const double slopeForward = plane.normal[forward] / static_cast< double >( plane.normal[up] );
		const double firstRight = std::nearbyint( center[right] / grid ) - MAX_STEPS;
		const double firstForward = std::nearbyint( center[forward] / grid ) - MAX_STEPS;
		const double height = plane.dist / static_cast< double >( plane.normal[up] ) / grid;
		// the normal and the distance have the precision of floats
		const double tolerance = ( std::fabs( center[0] ) + std::fabs( center[1] ) + std::fabs( center[2] ) + MAX_STEPS * grid ) * 4e-7 / grid;
		const double size = std::fabs( height ) + std::fabs( firstRight ) + std::fabs( firstForward ) + std::fabs( slopeRight ) + std::fabs( slopeForward );
		if ( !( size < MAX_COORDINATE / grid ) ) // also if one of them is not a number
			return {};

		struct GridPoint
		{
			BrushPoint xyz;
			double distance;
		};
		std::vector< GridPoint > found;
		for ( int i = 0; i <= MAX_STEPS * 2; ++i )
		{
			const double x = firstRight + i;
			for ( int j = 0; j <= MAX_STEPS * 2; ++j )
			{
				const double y = firstForward + j;
				const double z = height - x * slopeRight - y * slopeForward;
				const int nearest = static_cast< int >( z + ( z < 0.0 ? -0.5 : 0.5 ) );
				if ( std::fabs( z - nearest ) > tolerance )
					continue;
				GridPoint point;
				point.xyz[right] = static_cast< float >( x * grid );
				point.xyz[forward] = static_cast< float >( y * grid );
				point.xyz[up] = static_cast< float >( nearest * grid );
				point.distance = 0.0;
				for ( int k = 0; k < 3; ++k )
					point.distance += ( point.xyz[k] - center[k] ) * ( point.xyz[k] - center[k] );
				found.push_back( point );
			}
		}

		const size_t count = std::min( found.size(), MAX_POINTS );
		std::partial_sort( found.begin(), found.begin() + count, found.end(), []( const GridPoint &a, const GridPoint &b ) { return a.distance < b.distance; } );
		std::vector< BrushPoint > points;
		for ( size_t i = 0; i < count; ++i )
			points.push_back( found[i].xyz );
		return points;
	}

	/*
	Starts close to the point where the plane crosses the axis of the largest coordinate of its normal. Each of the other two points has one
	coordinate that decides the ratio of two coordinates of the normal. It is close to zero, where floats are precise enough for every ratio.
	What is left are the rounding errors of the linker, which change with the size of the triangle.
	*/
	bool ConstructPoints( const BrushPlane &plane, BrushSide &side )
	{
		constexpr int MAX_TRIES = 8192;

		const BrushPoint &normal = plane.normal;
		int order[3] = { 0, 1, 2 };
		std::sort( order, order + 3, [&]( int i, int j ) { return std::fabs( normal[i] ) < std::fabs( normal[j] ); } );
		const int small = order[0];
		const int middle = order[1];
		const int large = order[2];
		if ( !( std::fabs( normal[large] ) > 0.0f ) || !std::isfinite( normal[large] ) || !std::isfinite( plane.dist ) )
			return false;

		const auto divide = []( double value, float divisor ) { return divisor == 0.0f ? 0.0f : static_cast< float >( value / divisor ); };
		for ( int attempt = 0; attempt < MAX_TRIES; ++attempt )
		{
			const float height = ( 16.0f + attempt % 61 ) * ( ( attempt & 1 ) ? -1.0f : 1.0f );
			const float width = ( 16.0f + attempt % 67 ) * ( ( attempt & 2 ) ? -1.0f : 1.0f );
			const double offset = ( attempt & 4 ) ? attempt % 59 * 0.25 : 0.0;

			BrushSide candidate{};
			BrushPoint &start = candidate[0];
			start[large] = divide( plane.dist - offset * normal[middle], normal[large] );
			start[middle] = divide( plane.dist - static_cast< double >( start[large] ) * normal[large], normal[middle] );
			candidate[1] = start;
			candidate[1][small] = height;
			candidate[1][middle] += divide( -static_cast< double >( height ) * normal[small], normal[middle] );
			candidate[2] = start;
			if ( normal[middle] == 0.0f )
				candidate[2][middle] = width;
			else
			{
				candidate[2][large] = static_cast< float >( start[large] + static_cast< double >( width ) * normal[middle] );
				candidate[2][middle] += divide( ( static_cast< double >( start[large] ) - candidate[2][large] ) * normal[large], normal[middle] );
			}
			for ( int variant = 0; variant < 2; ++variant )
			{
				if ( LeadsToPlane( candidate, plane ) )
				{
					side = candidate;
					return true;
				}
				std::swap( candidate[1], candidate[2] );
				BrushPlane result;
				if ( attempt == 0 && PlaneFromPoints( candidate, result ) && Dot( result.normal, normal ) > 0.0 )
					side = candidate;
			}
		}
		return false;
	}
}

bool FindSidePoints( const BrushPlane &plane, const std::vector< BrushPoint > &corners, BrushSide &side )
{
	double center[3];
	for ( int i = 0; i < 3; ++i )
	{
		double sum = 0.0;
		for ( const BrushPoint &corner : corners )
			sum += corner[i];
		center[i] = corners.empty() ? static_cast< double >( plane.normal[i] ) * plane.dist : sum / corners.size();
	}

	std::vector< BrushPoint > gridCorners;
	std::copy_if( corners.begin(), corners.end(), std::back_inserter( gridCorners ), []( const BrushPoint &corner ) {
		return std::all_of( corner.begin(), corner.end(), []( float coordinate ) { return std::fmod( coordinate, 0.125f ) == 0.0f; } );
	} );
	if ( ChoosePoints( gridCorners, plane, side ) )
		return true;
	for ( double grid : { 1.0, 0.5, 0.25, 0.125 } )
	{
		if ( ChoosePoints( GetGridPoints( plane, center, grid ), plane, side ) )
			return true;
	}
	return ChoosePoints( corners, plane, side ) || ConstructPoints( plane, side );
}
