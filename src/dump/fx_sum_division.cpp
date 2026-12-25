/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#include "dump/fx_sum_division.h"

#include <cfloat>
#include <numeric>

namespace fx_curve
{

double BentGraphs::FewestAccidents() const
{
	const double accidents = canBeStraight ? ACCIDENTS_OF_STRAIGHT_GRAPH : DBL_MAX;
	return graphs.empty() ? accidents : std::min( accidents, graphs.front().accidents );
}

SumDivider::SumDivider( const SpeedSamples &samples, bool isSecondCurve )
	: m_speeds( samples, isSecondCurve )
	, m_bends( FindBends( m_speeds ) )
	, m_scaleRule( VelocityRule( samples.IntervalCount() ) )
{
	for ( const SumBends &bends : m_bends )
		m_graphs.emplace_back( bends );
}

std::vector< double > SumDivider::CountAccidents( size_t minBends ) const
{
	std::vector< double > accidents( CommonScales().size(), DBL_MAX );
	for ( const BentGraphSearch &search : m_graphs )
		search.CountAccidents( minBends, accidents );
	return accidents;
}

BentGraphs SumDivider::FindBentGraphs( float scale, size_t minBends ) const
{
	BentGraphs found;
	found.canBeStraight = std::min( minBends, Bends().bends.size() ) == 0;
	for ( const BentGraphSearch &search : m_graphs )
	{
		const std::vector< BentGraph > part = search.Find( scale, std::max< size_t >( minBends, 1 ) );
		found.graphs.insert( found.graphs.end(), part.begin(), part.end() );
	}
	std::stable_sort( found.graphs.begin(), found.graphs.end(), []( const BentGraph &a, const BentGraph &b ) { return a.accidents < b.accidents; } );
	return found;
}

/*
Empty when no curve on pixels fits.
*/
std::vector< PixelKey > SumDivider::FindKeys( const BentGraph &graph ) const
{
	constexpr size_t MAX_LAYOUTS = 4;
	if ( graph.AreKeysCertain() )
		return graph.ListKeys();

	CurveSamples samples;
	samples.window = &EditorWindow::VelocityChanges();
	samples.lowest = samples.window->values.All().front();
	samples.highest = samples.window->values.All().back();
	samples.hasOnlyPixels = true;
	for ( int i = 0; i <= IntervalCount(); ++i )
	{
		const double rise = graph.RiseAt( Time( i ), m_speeds.At( i ) ), error = graph.RiseErrorAt( Time( i ), graph.sum->tolerance );
		const auto toValue = []( double pixels ) { return static_cast< float >( pixels / HEIGHT_OF_VELOCITIES ); };
		samples.ranges.push_back( { ValueRange{ toValue( rise - error ), toValue( rise + error ) } } );
	}
	for ( const RunLayout &layout : FindSimplestLayouts( IntervalsBeforeRounding( samples ), 1, MAX_LAYOUTS ) )
	{
		Curve curve;
		if ( !KeySearch( samples, layout ).Solve( curve ) )
			continue;
		std::vector< PixelKey > keys;
		for ( const Key &key : curve.keys )
			keys.push_back( { key.time, static_cast< int >( std::lround( static_cast< double >( key.value[0] ) * HEIGHT_OF_VELOCITIES ) ) } );
		return keys;
	}
	return {};
}

SumDivider::Shape SumDivider::MakeShape( std::vector< PixelKey > keys, std::vector< Run > linesOfOther ) const
{
	Shape shape = { std::move( keys ), std::move( linesOfOther ), {} };
	size_t next = 1;
	for ( int i = 0; i <= IntervalCount(); ++i )
	{
		while ( next + 1 < shape.keys.size() && shape.keys[next].time < Time( i ) )
			++next;
		const double start = shape.keys[next - 1].time;
		shape.samples.push_back( { next - 1, Time( i ) - start, shape.keys[next].time - start } );
	}
	return shape;
}

/*
Bends of the bent graph do not end the lines of the other one.
*/
SumDivider::Shape SumDivider::MakeShape( const BentGraph &graph ) const
{
	std::vector< PixelKey > keys = FindKeys( graph );
	if ( keys.empty() )
		return {};
	const std::vector< Run > &runs = graph.sum->layout.runs;
	std::vector< Run > lines = { runs.front() };
	for ( size_t i = 1; i < runs.size(); ++i )
	{
		if ( graph.HasBendBefore( i ) )
			lines.back().last = runs[i].last;
		else
			lines.push_back( runs[i] );
	}
	return MakeShape( std::move( keys ), std::move( lines ) );
}

/*
The same as Sample() for the curve.
*/
float SumDivider::PlacedShape::At( int sample ) const
{
	const Place &place = shape.samples[sample];
	const double from = values[place.key], to = values[place.key + 1];
	const float value = static_cast< float >( place.elapsed * ( to - from ) / place.duration + from );
	return static_cast< float >( static_cast< double >( value ) * factor );
}

bool SumDivider::FindRest( const PlacedShape &graph, int sample, ValueRange &rest ) const
{
	return m_speeds.FindOtherSample( sample, graph.bentIndex, graph.At( sample ), rest );
}

/*
A quick test that excludes nearly all wrong places: is every sample close enough to the line between the ends?
*/
bool SumDivider::CanLeaveLine( const PlacedShape &graph, const Run &line ) const
{
	double first, last, middle, firstError, lastError, error;
	const auto estimate = [&]( int sample, double &value, double &valueError ) { return m_speeds.EstimateOtherSample( sample, graph.bentIndex, graph.At( sample ), value, valueError ); };
	if ( !estimate( line.first, first, firstError ) || !estimate( line.last, last, lastError ) )
		return false;
	const double start = Time( line.first ), duration = Time( line.last ) - start;
	for ( int i = line.first + 1; i < line.last; ++i )
	{
		const double part = ( Time( i ) - start ) / duration;
		if ( !estimate( i, middle, error ) )
			return false;
		if ( std::fabs( first + ( last - first ) * part - middle ) > error + firstError * ( 1.0 - part ) + lastError * part )
			return false;
	}
	return true;
}

/*
Lines through both ends come first, because the other samples exclude most of them.
*/
bool SumDivider::LeavesLine( const PlacedShape &graph, const Run &line ) const
{
	ValueRange first, last, middle;
	if ( !FindRest( graph, line.first, first ) || !FindRest( graph, line.last, last ) )
		return false;
	if ( line.first == line.last )
		return true;
	LineFan lines( Time( line.first ), IntervalBeforeRounding( first ), Time( line.last ), IntervalBeforeRounding( last ) );
	for ( int i = line.first + 1; i < line.last && !lines.IsEmpty(); ++i )
	{
		if ( !FindRest( graph, i, middle ) )
			return false;
		lines.Restrict( Time( i ), IntervalBeforeRounding( middle ) );
	}
	return !lines.IsEmpty();
}

/*
False when there is a sample that no rest explains.
*/
bool SumDivider::FindAllRests( const PlacedShape &graph, std::vector< ValueRange > &rest ) const
{
	for ( int i = 0; i <= IntervalCount(); ++i )
	{
		if ( !FindRest( graph, i, rest.emplace_back() ) )
			return false;
	}
	return true;
}

/*
Tries places for the start of the bent graph. A mirrored graph with a negative scale is only different when the editor writes one of
its numbers with other digits.
*/
void SumDivider::AddDivisions( const Shape &shape, float scale, double accidents, int bentIndex, const std::vector< int > &places, std::vector< Division > &divisions ) const
{
	const std::vector< float > &pixels = EditorWindow::Velocity().values.All();
	const std::vector< PixelKey > &keys = shape.keys;
	const std::vector< Run > &lines = shape.linesOfOther;
	const auto [lowest, highest] = std::minmax_element( keys.begin(), keys.end(), []( const PixelKey &a, const PixelKey &b ) { return a.rise < b.rise; } );
	PlacedShape graph = { shape, std::vector< float >( keys.size() ), 0.0f, bentIndex };
	for ( const int place : places )
	{
		if ( place + lowest->rise < 0 || place + highest->rise > HEIGHT_OF_VELOCITIES )
			continue;
		const auto pixelOf = [&]( const PixelKey &key ) { return place + key.rise; };
		const auto isDifferent = [&]( const PixelKey &key ) { return pixels[pixelOf( key )] != -pixels[HEIGHT_OF_VELOCITIES - pixelOf( key )]; };
		for ( const bool isMirrored : { false, true } )
		{
			if ( isMirrored && std::none_of( keys.begin(), keys.end(), isDifferent ) )
				break;
			graph.factor = m_scaleRule.Apply( isMirrored ? -scale : scale );
			for ( size_t i = 0; i < keys.size(); ++i )
				graph.values[i] = pixels[isMirrored ? HEIGHT_OF_VELOCITIES - pixelOf( keys[i] ) : pixelOf( keys[i] )];
			if ( !std::all_of( lines.begin(), lines.end(), [&]( const Run &line ) { return CanLeaveLine( graph, line ); } ) )
				continue;
			if ( !std::all_of( lines.begin(), lines.end(), [&]( const Run &line ) { return LeavesLine( graph, line ); } ) )
				continue;
			Division division = { isMirrored ? -scale : scale, accidents };
			if ( !FindAllRests( graph, division.rest ) )
				continue;
			for ( size_t i = 0; i < keys.size(); ++i )
				division.curve.keys.push_back( { keys[i].time, { graph.values[i] } } );
			divisions.push_back( std::move( division ) );
		}
	}
}

/*
The places at which the graph starts or ends in the middle or at the border of the window.
*/
static void ListCommonPlaces( int rise, std::vector< int > &places )
{
	places.clear();
	for ( const int pixel : { HEIGHT_OF_VELOCITIES / 2, 0, HEIGHT_OF_VELOCITIES } )
	{
		places.push_back( pixel );
		places.push_back( pixel - rise );
	}
	std::sort( places.begin(), places.end() );
	places.erase( std::unique( places.begin(), places.end() ), places.end() );
}

/*
Improbable graphs are only tried where most curves lie.
*/
std::vector< Division > SumDivider::Divide( const BentGraphs &graphs, float scale, int bentIndex, double otherAccidents ) const
{
	constexpr int MAX_KEY_SEARCHES = 8;
	constexpr int MAX_DIVISIONS = 64;
	std::vector< Division > divisions;
	const auto hasCommonEnds = []( const Division &division ) { return CountCommonEnds( division.curve ) > 0; };
	const auto isFull = [&] { return static_cast< int >( divisions.size() ) >= MAX_DIVISIONS && std::count_if( divisions.begin(), divisions.end(), hasCommonEnds ) >= MAX_DIVISIONS; };
	std::vector< int > allPlaces( HEIGHT_OF_VELOCITIES + 1 ), commonPlaces;
	std::iota( allPlaces.begin(), allPlaces.end(), 0 );
	int keySearches = 0;
	for ( const BentGraph &graph : graphs.graphs )
	{
		const bool isProbable = graph.accidents * std::min( otherAccidents, 1.0 ) < 1.0;
		if ( !graph.AreKeysCertain() && ( !isProbable || ++keySearches > MAX_KEY_SEARCHES ) )
			continue;
		const Shape shape = MakeShape( graph );
		ListCommonPlaces( graph.rise, commonPlaces );
		if ( !shape.keys.empty() )
			AddDivisions( shape, scale, graph.accidents, bentIndex, isProbable ? allPlaces : commonPlaces, divisions );
	}
	if ( graphs.canBeStraight )
	{
		Shape shape = MakeShape( { { 0.0f, 0 }, { 1.0f, 0 } }, Bends().layout.runs );
		for ( int rise = -HEIGHT_OF_VELOCITIES; rise <= HEIGHT_OF_VELOCITIES && !isFull(); ++rise )
		{
			shape.keys.back().rise = rise;
			ListCommonPlaces( rise, commonPlaces );
			AddDivisions( shape, scale, ACCIDENTS_OF_STRAIGHT_GRAPH, bentIndex, commonPlaces, divisions );
		}
	}

	std::stable_partition( divisions.begin(), divisions.end(), hasCommonEnds );
	if ( static_cast< int >( divisions.size() ) > MAX_DIVISIONS )
		divisions.resize( MAX_DIVISIONS );
	for ( Division &division : divisions )
	{
		const PossibleScales scales( IntervalCount(), { IntervalBeforeRounding( division.rest.front() ), IntervalBeforeRounding( division.rest.back() ) } );
		if ( !scales.IsEmpty() )
			division.scalesOfRest = PossibleScales( IntervalCount(), FindKeySpeeds( division.rest ) );
	}
	return divisions;
}

}
