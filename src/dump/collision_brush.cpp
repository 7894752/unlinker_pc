/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#include "collision_brush.h"

#include <algorithm>
#include <cmath>
#include <optional>
#include <random>

namespace
{
	struct Intersection
	{
		BrushPoint xyz;
		int planes[3];
	};

	constexpr size_t MAX_INTERSECTIONS = 1024;
	constexpr float GRID = 0.25f;

	bool IntersectPlanes( const BrushPlane &a, const BrushPlane &b, const BrushPlane &c, BrushPoint &xyz )
	{
		const auto minor = []( const BrushPlane &p, const BrushPlane &q, int j, int k ) {
			return static_cast< double >( p.normal[j] ) * q.normal[k] - static_cast< double >( q.normal[j] ) * p.normal[k];
		};
		const double determinant = a.normal[0] * minor( b, c, 1, 2 ) + b.normal[0] * minor( c, a, 1, 2 ) + c.normal[0] * minor( a, b, 1, 2 );
		if ( !( std::fabs( determinant ) >= 0.001f ) )
			return false;
		const double inverse = 1.0 / determinant;
		for ( int i = 0; i < 3; ++i )
		{
			const int j = ( i + 1 ) % 3;
			const int k = ( i + 2 ) % 3;
			xyz[i] = static_cast< float >( ( a.dist * minor( b, c, j, k ) + b.dist * minor( c, a, j, k ) + c.dist * minor( a, b, j, k ) ) * inverse );
		}
		return true;
	}

	float DistanceToPlane( const BrushPlane &plane, const BrushPoint &xyz )
	{
		const float dot = static_cast< float >( Dot( plane.normal, xyz ) );
		return static_cast< float >( static_cast< double >( dot ) - plane.dist );
	}

	// Moves a point that is close to the quarter unit grid onto the grid, unless this takes it too far away from its planes.
	void SnapToGrid( const BrushPlane &a, const BrushPlane &b, const BrushPlane &c, BrushPoint &xyz )
	{
		constexpr float EPSILON = 0.01f;
		constexpr double ROUNDING_BIAS = 1.0 / ( 1 << 30 );
		constexpr float MAX_GRID_UNITS = 2147483000.0f;

		BrushPoint snapped = xyz;
		for ( float &coordinate : snapped )
		{
			const float gridUnits = coordinate / GRID;
			if ( !( std::fabs( gridUnits ) < MAX_GRID_UNITS ) )
				continue;
			const int nearest = static_cast< int >( std::nearbyint( gridUnits + ROUNDING_BIAS ) );
			const float rounded = static_cast< float >( static_cast< double >( nearest ) * GRID );
			if ( std::fabs( static_cast< float >( static_cast< double >( rounded ) - coordinate ) ) < EPSILON )
				coordinate = rounded;
		}
		if ( snapped == xyz )
			return;

		float maxError = EPSILON;
		float maxSnappedError = 0.0f;
		for ( const BrushPlane *plane : { &a, &b, &c } )
		{
			maxError = std::max( maxError, std::fabs( DistanceToPlane( *plane, xyz ) ) );
			maxSnappedError = std::max( maxSnappedError, std::fabs( DistanceToPlane( *plane, snapped ) ) );
		}
		if ( maxSnappedError < maxError )
			xyz = snapped;
	}

	bool IsInsideOtherPlanes( const std::vector< BrushPlane > &planes, const Intersection &point )
	{
		for ( int i = 0; i < static_cast< int >( planes.size() ); ++i )
		{
			if ( i != point.planes[0] && i != point.planes[1] && i != point.planes[2] && DistanceToPlane( planes[i], point.xyz ) > 0.01f )
				return false;
		}
		return true;
	}

	// All points of the brush in which three of its planes meet. A corner with more than three planes occurs several times.
	std::vector< Intersection > GetIntersections( const std::vector< BrushPlane > &planes )
	{
		const int planeCount = static_cast< int >( planes.size() );
		std::vector< Intersection > points;
		for ( int i = 0; i < planeCount - 2; ++i )
		{
			for ( int j = i + 1; j < planeCount - 1; ++j )
			{
				for ( int k = j + 1; k < planeCount; ++k )
				{
					Intersection point{ {}, { i, j, k } };
					if ( !IntersectPlanes( planes[i], planes[j], planes[k], point.xyz ) )
						continue;
					SnapToGrid( planes[i], planes[j], planes[k], point.xyz );
					if ( IsInsideOtherPlanes( planes, point ) )
						points.push_back( point );
				}
			}
		}
		return points;
	}

	// The linker does not work with a plane that occurs twice (Call of Duty 4 even reads undefined memory then) or with two planes that leave
	// no space between them.
	bool HasUsablePlanes( const std::vector< BrushPlane > &planes )
	{
		const auto isSameDirection = []( const BrushPoint &a, const BrushPoint &b, float sign ) {
			constexpr float EPSILON_SQUARED = 0.001f * 0.001f;
			for ( int i = 0; i < 3; ++i )
			{
				const double difference = static_cast< double >( a[i] ) - sign * b[i];
				if ( difference * difference > EPSILON_SQUARED )
					return false;
			}
			return true;
		};
		for ( size_t i = 1; i < planes.size(); ++i )
		{
			for ( size_t j = 0; j < i; ++j )
			{
				if ( isSameDirection( planes[i].normal, planes[j].normal, 1.0f ) && std::fabs( planes[i].dist - planes[j].dist ) < 0.001 )
					return false;
				if ( isSameDirection( planes[i].normal, planes[j].normal, -1.0f ) && planes[i].dist <= -planes[j].dist )
					return false;
			}
		}
		return true;
	}

	// The side that the linker adds at the bounds of the brush when the file does not have it.
	BrushPlane GetBoundsPlane( int side, const BrushPoint &mins, const BrushPoint &maxs )
	{
		const int axis = side / 2;
		const bool isUpper = ( side & 1 ) != 0;
		BrushPlane plane{};
		plane.normal[axis] = isUpper ? 1.0f : -1.0f;
		plane.dist = isUpper ? maxs[axis] : -mins[axis];
		return plane;
	}

	// -1 when the plane is not axial
	int GetAxialSide( const BrushPlane &plane )
	{
		for ( int side = 0; side < AXIAL_SIDE_COUNT; ++side )
		{
			if ( plane.normal[side / 2] == ( ( side & 1 ) ? 1.0f : -1.0f ) )
				return side;
		}
		return -1;
	}

	/*
	The linker exchanges the axial sides with the ones at the first six places, after it has added the missing ones at the end. Works on
	the numbers of the sides: 0 to 5 are the axial ones in the order -x, +x, -y, +y, -z, +z.
	*/
	void MoveAxialSidesToFront( std::vector< int > &sides )
	{
		for ( int axial = 0; axial < AXIAL_SIDE_COUNT; ++axial )
		{
			auto place = std::find( sides.begin(), sides.end(), axial );
			if ( place == sides.end() )
				place = sides.insert( sides.end(), axial );
			std::iter_swap( sides.begin() + axial, place );
		}
	}
}

bool CompileCollisionBrush( const std::vector< BrushPlane > &filePlanes, CollisionBrush &brush )
{
	if ( filePlanes.size() < 3 || filePlanes.size() > MAX_BRUSH_SIDES || !HasUsablePlanes( filePlanes ) )
		return false;

	std::vector< Intersection > points = GetIntersections( filePlanes );
	if ( points.empty() || points.size() > MAX_INTERSECTIONS )
		return false;
	brush.mins = points[0].xyz;
	brush.maxs = points[0].xyz;
	for ( const Intersection &point : points )
	{
		for ( int i = 0; i < 3; ++i )
		{
			if ( point.xyz[i] < brush.mins[i] )
				brush.mins[i] = point.xyz[i];
			else if ( point.xyz[i] > brush.maxs[i] )
				brush.maxs[i] = point.xyz[i];
		}
	}

	std::vector< int > sides;
	for ( const BrushPlane &plane : filePlanes )
	{
		const int axialSide = GetAxialSide( plane );
		const bool isFirst = std::find( sides.begin(), sides.end(), axialSide ) == sides.end();
		sides.push_back( axialSide >= 0 && isFirst ? axialSide : AXIAL_SIDE_COUNT + static_cast< int >( sides.size() ) );
	}
	const std::vector< int > fileSides = sides;
	MoveAxialSidesToFront( sides );
	if ( sides.size() > MAX_BRUSH_SIDES )
		return false;

	std::vector< BrushPlane > planes;
	for ( int side : sides )
	{
		const auto place = std::find( fileSides.begin(), fileSides.end(), side );
		planes.push_back( place != fileSides.end() ? filePlanes[place - fileSides.begin()] : GetBoundsPlane( side, brush.mins, brush.maxs ) );
	}
	brush.planes.assign( planes.begin() + AXIAL_SIDE_COUNT, planes.end() );

	points = GetIntersections( planes );
	if ( points.empty() || points.size() > MAX_INTERSECTIONS )
		return false;
	brush.verts.clear();
	for ( const Intersection &point : points )
		brush.verts.push_back( point.xyz );
	return true;
}

namespace
{
	// The axial sides of a file in the order -x, +x, -y, +y, -z, +z; the linker adds the missing ones.
	using AxialSides = std::array< std::optional< BrushPlane >, AXIAL_SIDE_COUNT >;

	struct AxialVariant
	{
		AxialSides sides;
		int unusualCount;
	};

	// Equal except for rounding errors.
	bool IsClose( const BrushPoint &a, const BrushPoint &b )
	{
		return std::equal( a.begin(), a.end(), b.begin(), []( float x, float y ) { return std::fabs( x - y ) <= ( std::fabs( x ) + 1.0f ) * 0.000001f; } );
	}

	template< typename Compare >
	bool HasSameVerts( const CollisionBrush &brush, const CollisionBrush &result, const Compare &compare )
	{
		return brush.verts.empty() || std::equal( brush.verts.begin(), brush.verts.end(), result.verts.begin(), result.verts.end(), compare );
	}

	/*
	The other sides have to be in the file in such an order that MoveAxialSidesToFront brings them into the order of the brush. The places
	of the axial sides decide that; places has the numbers of the axial sides, everything else stands for one of the other sides.
	*/
	std::vector< BrushPlane > GetFilePlanes( const CollisionBrush &brush, const AxialSides &axialSides, const std::vector< int > &places )
	{
		std::vector< int > fileSides;
		for ( int side : places )
			fileSides.push_back( side < AXIAL_SIDE_COUNT ? side : AXIAL_SIDE_COUNT + static_cast< int >( fileSides.size() ) );
		std::vector< int > sides = fileSides;
		MoveAxialSidesToFront( sides );

		std::vector< BrushPlane > filePlanes;
		for ( int side : fileSides )
		{
			const size_t place = std::find( sides.begin(), sides.end(), side ) - sides.begin();
			filePlanes.push_back( side < AXIAL_SIDE_COUNT ? *axialSides[side] : brush.planes[place - AXIAL_SIDE_COUNT] );
		}
		return filePlanes;
	}

	/*
	The first corner that the linker finds decides the last digit of the bounds and the sign of a zero, so the order of the sides has to be
	right. Starts with the order of a box in the level editor, then tries random ones. False when the bounds or the corners show that it is
	not the order that is wrong, or when there are no tries left.
	*/
	bool FindSideOrder( const CollisionBrush &brush, const AxialSides &axialSides, int &triesLeft, std::vector< BrushPlane > &filePlanes )
	{
		constexpr int EDITOR_ORDER[AXIAL_SIDE_COUNT] = { 4, 5, 2, 1, 3, 0 };

		std::vector< int > places;
		std::copy_if( std::begin( EDITOR_ORDER ), std::end( EDITOR_ORDER ), std::back_inserter( places ), [&]( int side ) { return axialSides[side].has_value(); } );
		places.insert( places.end(), brush.planes.size(), AXIAL_SIDE_COUNT );

		const auto isSame = []( const BrushPoint &a, const BrushPoint &b ) { return SameBits( a, b ); };
		std::minstd_rand random;
		for ( ; triesLeft > 0; --triesLeft )
		{
			filePlanes = GetFilePlanes( brush, axialSides, places );
			CollisionBrush result;
			if ( !CompileCollisionBrush( filePlanes, result ) )
				return false;
			if ( !IsClose( brush.mins, result.mins ) || !IsClose( brush.maxs, result.maxs ) || !HasSameVerts( brush, result, IsClose ) )
				return false;
			if ( SameBits( brush.mins, result.mins ) && SameBits( brush.maxs, result.maxs ) )
				return HasSameVerts( brush, result, isSame );
			for ( size_t i = places.size(); i > 1; --i )
				std::swap( places[i - 1], places[random() % i] );
		}
		return false;
	}

	/*
	All combinations of axial sides that the file can have, the most likely ones first: the sides with a face, exactly at the bounds. The
	bounds also can have a face that only the linker has added, and a side without a face can be in the file, at the bounds or outside.
	*/
	std::vector< AxialVariant > GetAxialVariants( const CollisionBrush &brush, const std::array< bool, AXIAL_SIDE_COUNT > &hasFace )
	{
		constexpr float OUTSIDE = 8.0f;

		std::vector< AxialVariant > variants( 1 );
		for ( int side = 0; side < AXIAL_SIDE_COUNT; ++side )
		{
			BrushPlane plane = GetBoundsPlane( side, brush.mins, brush.maxs );
			// no side from a file has a negative zero as its distance
			if ( plane.dist == 0.0f )
				plane.dist = 0.0f;
			BrushPlane outside = plane;
			outside.dist = std::ceil( plane.dist + OUTSIDE );

			std::vector< AxialVariant > extended;
			for ( const AxialVariant &variant : variants )
			{
				const auto add = [&]( const std::optional< BrushPlane > &choice, bool isUnusual ) {
					extended.push_back( variant );
					extended.back().sides[side] = choice;
					extended.back().unusualCount += isUnusual ? 1 : 0;
				};
				add( plane, !hasFace[side] );
				add( std::nullopt, hasFace[side] );
				if ( !hasFace[side] )
					add( outside, true );
			}
			variants.swap( extended );
		}
		std::stable_sort( variants.begin(), variants.end(), []( const AxialVariant &a, const AxialVariant &b ) { return a.unusualCount < b.unusualCount; } );
		return variants;
	}

	// Returns one more than the brush has when even their number is another one.
	size_t CountWrongVerts( const CollisionBrush &brush, const std::vector< BrushPlane > &planes )
	{
		const std::vector< Intersection > points = GetIntersections( planes );
		if ( points.size() != brush.verts.size() )
			return brush.verts.size() + 1;
		size_t count = 0;
		for ( size_t i = 0; i < points.size(); ++i )
			count += SameBits( points[i].xyz, brush.verts[i] ) ? 0 : 1;
		return count;
	}

	// The distances of an axial side at which one of the wrong corners gets to its right place.
	std::vector< float > GetPossibleDistances( const CollisionBrush &brush, const std::vector< BrushPlane > &planes, int side )
	{
		constexpr float MAX_CHANGE = 0.0101f;
		constexpr float VISIBLE_CHANGE = 0.005f;
		constexpr float MIN_SLOPE = 0.01f;
		constexpr int MAX_STEPS = 8;

		std::vector< float > distances;
		const std::vector< Intersection > points = GetIntersections( planes );
		for ( size_t i = 0; i < points.size() && i < brush.verts.size(); ++i )
		{
			const int *numbers = points[i].planes;
			if ( SameBits( points[i].xyz, brush.verts[i] ) || std::find( numbers, numbers + 3, side ) == numbers + 3 )
				continue;
			if ( points[i].xyz == brush.verts[i] )
			{
				// only the sign of a zero is wrong: a corner has no negative zero any more after the linker has moved it to the grid
				distances.push_back( planes[side].dist - VISIBLE_CHANGE );
				distances.push_back( planes[side].dist + VISIBLE_CHANGE );
				continue;
			}

			std::vector< BrushPlane > corner = { planes[numbers[0]], planes[numbers[1]], planes[numbers[2]] };
			BrushPoint start;
			BrushPoint moved;
			if ( !IntersectPlanes( corner[0], corner[1], corner[2], start ) )
				continue;
			corner[std::find( numbers, numbers + 3, side ) - numbers].dist += 1.0f;
			if ( !IntersectPlanes( corner[0], corner[1], corner[2], moved ) )
				continue;
			for ( int axis = 0; axis < 3; ++axis )
			{
				const float slope = moved[axis] - start[axis];
				const float change = ( brush.verts[i][axis] - start[axis] ) / slope;
				if ( axis == side / 2 || !( std::fabs( slope ) > MIN_SLOPE ) || !( std::fabs( change ) < MAX_CHANGE ) )
					continue;
				float lower = planes[side].dist + change;
				float upper = lower;
				distances.push_back( lower );
				for ( int step = 0; step < MAX_STEPS; ++step )
				{
					distances.push_back( lower = std::nextafter( lower, -HUGE_VALF ) );
					distances.push_back( upper = std::nextafter( upper, HUGE_VALF ) );
				}
			}
		}
		return distances;
	}

	/*
	The linker moves corners to the quarter unit grid, so an axial side of the file can be up to a hundredth of a unit beside the bounds. The
	corners that stay off the grid show its real place.
	*/
	bool FindAxialDistances( const CollisionBrush &brush, AxialSides &axialSides )
	{
		std::vector< BrushPlane > planes;
		for ( int side = 0; side < AXIAL_SIDE_COUNT; ++side )
			planes.push_back( axialSides[side].value_or( GetBoundsPlane( side, brush.mins, brush.maxs ) ) );
		planes.insert( planes.end(), brush.planes.begin(), brush.planes.end() );

		size_t wrongCount = CountWrongVerts( brush, planes );
		if ( wrongCount > brush.verts.size() )
			return false;
		while ( wrongCount > 0 )
		{
			int bestSide = -1;
			float bestDistance = 0.0f;
			for ( int side = 0; side < AXIAL_SIDE_COUNT; ++side )
			{
				// a corner that is not on the grid was not moved
				const bool isOnGrid = std::fmod( GetBoundsPlane( side, brush.mins, brush.maxs ).dist, GRID ) == 0.0f;
				if ( !axialSides[side] || !isOnGrid )
					continue;
				const float previous = planes[side].dist;
				for ( float distance : GetPossibleDistances( brush, planes, side ) )
				{
					planes[side].dist = distance;
					const size_t count = CountWrongVerts( brush, planes );
					if ( count < wrongCount )
					{
						wrongCount = count;
						bestSide = side;
						bestDistance = distance;
					}
				}
				planes[side].dist = previous;
			}
			if ( bestSide < 0 )
				return false;
			planes[bestSide].dist = bestDistance;
			axialSides[bestSide]->dist = bestDistance;
		}
		return true;
	}

	bool FindFilePlanes( const CollisionBrush &brush, const std::array< bool, AXIAL_SIDE_COUNT > &hasFace, std::vector< BrushPlane > &filePlanes )
	{
		constexpr int MAX_TRIES = 1000;

		int triesLeft = MAX_TRIES;
		const std::vector< AxialVariant > variants = GetAxialVariants( brush, hasFace );
		for ( const AxialVariant &variant : variants )
		{
			if ( FindSideOrder( brush, variant.sides, triesLeft, filePlanes ) )
				return true;
			AxialSides axialSides = variant.sides;
			if ( variant.unusualCount <= 1 && FindAxialDistances( brush, axialSides ) && FindSideOrder( brush, axialSides, triesLeft, filePlanes ) )
				return true;
		}
		triesLeft = 1;
		FindSideOrder( brush, variants[0].sides, triesLeft, filePlanes );
		return false;
	}

	std::vector< BrushPoint > GetCorners( const std::vector< Intersection > &points, int side )
	{
		constexpr size_t MAX_CORNERS = 24;

		std::vector< BrushPoint > corners;
		for ( const Intersection &point : points )
		{
			const bool isOnSide = std::find( point.planes, point.planes + 3, side ) != point.planes + 3;
			if ( isOnSide && corners.size() < MAX_CORNERS && std::find( corners.begin(), corners.end(), point.xyz ) == corners.end() )
				corners.push_back( point.xyz );
		}
		return corners;
	}
}

bool FindBrushSides( const CollisionBrush &brush, const std::array< bool, AXIAL_SIDE_COUNT > &hasFace, std::vector< BrushSide > &sides )
{
	sides.clear();
	if ( AXIAL_SIDE_COUNT + brush.planes.size() > MAX_BRUSH_SIDES )
		return false;

	std::vector< BrushPlane > filePlanes;
	bool isExact = FindFilePlanes( brush, hasFace, filePlanes );
	const std::vector< Intersection > points = GetIntersections( filePlanes );
	for ( int i = 0; i < static_cast< int >( filePlanes.size() ); ++i )
	{
		BrushSide side{};
		if ( !FindSidePoints( filePlanes[i], GetCorners( points, i ), side ) )
			isExact = false;
		sides.push_back( side );
	}
	return isExact;
}
