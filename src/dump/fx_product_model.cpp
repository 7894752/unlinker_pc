/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#include "dump/fx_product_model.h"

#include <algorithm>
#include <cmath>
#include <utility>

namespace fx_curve
{

static constexpr double UNITS = 2.0 * 255.0;		// errors are measured in halves of a byte step
static constexpr double PREFERENCE = 1.0;			// how much a color should be as bright as possible where nothing else decides
static constexpr double INSIDE = 1e-3;				// how much products count that are close enough

template< size_t DIMENSIONS >
typename KeyPath< DIMENSIONS >::Place KeyPath< DIMENSIONS >::PlaceOf( double time ) const
{
	if ( times.size() == 1 )
		return { 0, 0.0 };
	size_t key = 0;
	while ( key + 2 < times.size() && time > times[key + 1] )
		++key;
	return { key, ( time - times[key] ) / ( times[key + 1] - times[key] ) };
}

template< size_t DIMENSIONS >
typename KeyPath< DIMENSIONS >::Value KeyPath< DIMENSIONS >::At( double time ) const
{
	if ( values.size() == 1 )
		return values[0];
	const Place place = PlaceOf( time );
	Value value;
	for ( size_t i = 0; i < DIMENSIONS; ++i )
		value[i] = values[place.key][i] + ( values[place.key + 1][i] - values[place.key][i] ) * place.part;
	return value;
}

template struct KeyPath< 1 >;
template struct KeyPath< 3 >;

/*
The unknown numbers stand in this order: for every alpha path all keys, each with its value and its time, then the same for every
color path. So most numbers only have to do with their neighbors, which the solver uses.
*/
size_t ProductModel::UnknownCount() const
{
	size_t count = 0;
	for ( const AlphaPath &path : alphas )
		count += path.UnknownCount();
	for ( const ColorPath &path : colors )
		count += path.UnknownCount();
	return count;
}

/*
How the value at a time changes with the keys next to it: with their values and, between the ends of the curve, with their times.
*/
template< size_t DIMENSIONS >
static size_t ListDerivatives( const KeyPath< DIMENSIONS > &path, const typename KeyPath< DIMENSIONS >::Place &place, size_t dimension, size_t firstUnknown, double factor,
	LeastSquares::Derivative *derivatives )
{
	const size_t key = place.key;
	if ( path.times.size() == 1 )
	{
		derivatives[0] = { firstUnknown + dimension, factor };
		return 1;
	}
	const double slope = ( path.values[key + 1][dimension] - path.values[key][dimension] ) / ( path.times[key + 1] - path.times[key] );
	const size_t before = firstUnknown + key * ( DIMENSIONS + 1 ), behind = before + DIMENSIONS + 1;
	derivatives[0] = { before + dimension, factor * ( 1.0 - place.part ) };
	derivatives[1] = { before + DIMENSIONS, factor * slope * ( place.part - 1.0 ) };
	derivatives[2] = { behind + dimension, factor * place.part };
	derivatives[3] = { behind + DIMENSIONS, -factor * slope * place.part };
	return 4;
}

void ProductModel::AddProducts( LeastSquares &equations ) const
{
	std::vector< size_t > firstAlpha, firstColor;
	size_t next = 0;
	for ( const AlphaPath &path : alphas )
	{
		firstAlpha.push_back( next );
		next += path.UnknownCount();
	}
	for ( const ColorPath &path : colors )
	{
		firstColor.push_back( next );
		next += path.UnknownCount();
	}
	for ( const StoredProducts &stored : products )
	{
		const ColorPath &colorPath = colors[stored.color];
		const AlphaPath &alphaPath = alphas[stored.alpha];
		for ( int sample = 0; sample < SampleCount(); ++sample )
		{
			const double time = Time( sample );
			const ColorPath::Place colorPlace = colorPath.PlaceOf( time );
			const AlphaPath::Place alphaPlace = alphaPath.PlaceOf( time );
			const ColorPath::Value color = colorPath.At( time );
			const double alpha = alphaPath.At( time )[0];
			for ( size_t channel = 0; channel < color.size(); ++channel )
			{
				LeastSquares::Derivative derivatives[8];
				size_t count = ListDerivatives( colorPath, colorPlace, channel, firstColor[stored.color], alpha * UNITS, derivatives );
				count += ListDerivatives( alphaPath, alphaPlace, 0, firstAlpha[stored.alpha], color[channel] * UNITS, derivatives + count );
				const double error = ErrorOf( stored.samples[sample][channel], alpha * color[channel] );
				equations.AddError( derivatives, count, error, error != 0.0 ? 1.0 : INSIDE );
			}
		}
	}
}

/*
The brightest channel of a color is 1 as long as the products do not demand something else. Black stays black.
*/
static double PreferenceError( double brightest )
{
	return brightest > 0.0 ? ( brightest - 1.0 ) * PREFERENCE : 0.0;
}

void ProductModel::AddPreferences( LeastSquares &equations ) const
{
	size_t next = 0;
	for ( const AlphaPath &path : alphas )
		next += path.UnknownCount();
	for ( const ColorPath &path : colors )
	{
		for ( const ColorPath::Value &color : path.values )
		{
			const size_t brightest = std::max_element( color.begin(), color.end() ) - color.begin();
			if ( color[brightest] > 0.0 )
				equations.AddError( { { next + brightest, PREFERENCE } }, PreferenceError( color[brightest] ) );
			next += color.size() + 1;
		}
	}
}

/*
All values lie between 0 and 1. One that has reached such a limit and would like to go on stays there, and so does the time of a
key when no sample shows where it is.
*/
void ProductModel::FixUnknowns( LeastSquares &equations, bool areTimesFixed ) const
{
	constexpr double NO_INFLUENCE = 100.0;
	size_t next = 0;
	const auto fix = [&]( const auto &path )
	{
		for ( size_t key = 0; key < path.times.size(); ++key )
		{
			const bool isLast = key + 1 == path.times.size();
			for ( const double component : path.values[key] )
			{
				const bool isAtLimit = equations.Direction( next ) > 0.0 ? component >= 1.0 : component <= 0.0;
				if ( path.areValuesFixed || isAtLimit || ( path.isEndFixed && isLast ) )
					equations.Fix( next );
				++next;
			}
			if ( key == 0 || isLast || areTimesFixed || path.areTimesFixed || equations.Influence( next ) < NO_INFLUENCE )
				equations.Fix( next );
			++next;
		}
	};
	std::for_each( alphas.begin(), alphas.end(), fix );
	std::for_each( colors.begin(), colors.end(), fix );
}

template< size_t DIMENSIONS >
static bool MovePath( KeyPath< DIMENSIONS > &path, const double *&change )
{
	constexpr double SMALLEST_DISTANCE = 1e-3;
	for ( size_t key = 0; key < path.times.size(); ++key )
	{
		for ( double &component : path.values[key] )
			component = std::clamp( component + *change++, 0.0, 1.0 );
		path.times[key] += *change++;
		if ( key > 0 && path.times[key] < path.times[key - 1] + SMALLEST_DISTANCE )
			return false;
	}
	return true;
}

/*
Applies the changes that the equations gave. False when the order of the keys would not stay the same.
*/
bool ProductModel::Move( const std::vector< double > &changes )
{
	const double *next = changes.data();
	const auto move = [&]( auto &path ) { return MovePath( path, next ); };
	return std::all_of( alphas.begin(), alphas.end(), move ) && std::all_of( colors.begin(), colors.end(), move );
}

double ProductModel::ErrorOf( unsigned char stored, double product ) const
{
	const double error = ( product - stored / 255.0 ) * UNITS;
	return error - std::clamp( error, -m_allowedError, m_allowedError );
}

template< typename Visitor >
void ProductModel::ForEachError( Visitor visit ) const
{
	for ( const StoredProducts &stored : products )
	{
		for ( int sample = 0; sample < SampleCount(); ++sample )
		{
			const ColorPath::Value color = colors[stored.color].At( Time( sample ) );
			const double alpha = alphas[stored.alpha].At( Time( sample ) )[0];
			for ( size_t channel = 0; channel < color.size(); ++channel )
				visit( ErrorOf( stored.samples[sample][channel], alpha * color[channel] ) );
		}
	}
}

double ProductModel::LargestError() const
{
	double largest = 0.0;
	ForEachError( [&]( double error ) { largest = std::max( largest, std::fabs( error ) ); } );
	return largest;
}

/*
The sum that the equations make smaller.
*/
double ProductModel::SquaredError() const
{
	double sum = 0.0;
	const auto add = [&]( double error ) { sum += error * error; };
	ForEachError( add );
	if ( m_allowedError > 0.0 )
		return sum;
	for ( const ColorPath &path : colors )
	{
		for ( const ColorPath::Value &color : path.values )
			add( PreferenceError( *std::max_element( color.begin(), color.end() ) ) );
	}
	return sum;
}

/*
One step with the equations. False when it does not lead to a smaller error.
*/
bool ProductModel::TryStep( const LeastSquares &equations, double damping, double &error )
{
	std::vector< double > changes;
	ProductModel moved = *this;
	if ( !equations.Solve( damping, changes ) || !moved.Move( changes ) )
		return false;
	const double movedError = moved.SquaredError();
	if ( movedError >= error )
		return false;
	error = movedError;
	colors = std::move( moved.colors );
	alphas = std::move( moved.alphas );
	return true;
}

/*
Steps of Levenberg and Marquardt. A key that would jump over a sample spoils a step; then the values of the keys move alone.
*/
void ProductModel::Improve( int maxSteps )
{
	constexpr double FINISHED = 1e-3;
	constexpr double MAX_DAMPING = 1e3;
	double damping = 1e-3;
	double error = SquaredError();
	for ( int step = 0; step < maxSteps && damping <= MAX_DAMPING; ++step )
	{
		LeastSquares equations( UnknownCount() );
		AddProducts( equations );
		if ( m_allowedError == 0.0 )
			AddPreferences( equations );
		LeastSquares valuesOnly = equations;
		FixUnknowns( equations, false );
		FixUnknowns( valuesOnly, true );

		const double before = error;
		while ( damping <= MAX_DAMPING && !TryStep( equations, damping, error ) && !TryStep( valuesOnly, damping, error ) )
			damping *= 10.0;
		damping *= 0.1;
		if ( before - error < FINISHED * before )
			break;
	}
}

/*
Errors that the rounding explains do not count here, so the keys only move because of the others. The more room is left for the
numbers of the keys, the better.
*/
bool ProductModel::Satisfy()
{
	constexpr double LIMIT = 0.996;
	constexpr double TOLERANCE = 0.02;
	for ( const double allowed : { 0.77, 0.87, 0.94, 0.98 } )
	{
		if ( LargestError() <= std::min( allowed + TOLERANCE, LIMIT ) )
			return true;
		m_allowedError = allowed;
		Improve( 15 );
		m_allowedError = 0.0;
	}
	return LargestError() <= LIMIT;
}

}
