/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#include "dump/fx_known_results.h"
#include "dump/fx_scaled_curve.h"
#include "dump/fx_straight_pair.h"
#include "dump/fx_sum_division.h"
#include "dump/fx_velocity_pair.h"

#include <cfloat>
#include <map>
#include <optional>
#include <utility>

namespace fx_curve
{

namespace
{
	// The sums of one axis.
	struct AxisSums
	{
		explicit AxisSums( const SpeedSamples &samples ) : samples( samples ), first( samples, false ), second( samples, true ) {}

		size_t KeyCount( bool isSecondCurve ) const { return ( isSecondCurve ? second : first ).Bends().layout.KeyCount(); }

		const SpeedSamples samples;
		const SumDivider first;			// of the first curves
		const SumDivider second;		// of the second curves; only the sum of both graphs when both are random
	};

	class VelocityPairSearch
	{
	public:
		VelocityPairSearch( const AxisSums &sums, RandomRule rule );

		std::optional< GraphPair > Find();
		bool CanHaveRandomGraph();

	private:
		// divisions of both sums; the second one only when both graphs are random
		struct DivisionPair
		{
			const Division *first;
			const Division *second;
		};

		int IntervalCount() const { return m_sums.samples.IntervalCount(); }
		size_t MaxKeys() const { return m_sums.KeyCount( false ) + m_sums.KeyCount( true ); }
		int RandomGraph() const { return m_rule == RandomRule::SECOND_BACK_COMPATIBLE ? 1 : 0; }

		bool PrepareSecondCurve();
		bool HasSimpleSecondCurve() const;
		void FindRandomScales();
		bool CanHaveScale( int graph, size_t scale ) const { return graph != RandomGraph() || m_randomScales.empty() || m_randomScales[scale]; }
		bool FindSecondCurve( const GraphFit &random, CurveFit &second );
		bool AddSecondCurve( GraphPair &graphs );
		bool Keep( GraphPair graphs );
		bool HasFewestKeys() const;

		std::vector< size_t > FindScales() const;
		bool FitWithCommonScale( const DivisionPair &divisions, int graph, GraphFit &fit ) const;
		bool FitWithAnyScale( const DivisionPair &divisions, GraphFit &fit ) const;
		GraphPair MakeGraphs( const DivisionPair &divisions, int bentIndex, const GraphFit &other ) const;
		void Combine( const std::vector< Division > &first, const std::vector< Division > &second, int bentIndex );
		void FindWithScale( size_t scale, size_t minBendsOfFirst, size_t minBendsOfSecond );

		GraphPair MakeGraphs( const CurvePair &first, const CurvePair *second ) const;
		void FindStraightPair( const std::vector< size_t > &bentScales );
		void PrepareForLaterChanges( GraphPair &graphs ) const;

		const AxisSums &m_sums;
		const RandomRule m_rule;
		const SumDivider *const m_second;
		std::vector< ValueRange > m_secondSpeeds;		// of the random graph, when they do not depend on its first curve
		std::vector< bool > m_randomScales;				// the common scales that the random graph can have; empty when nothing is known
		std::map< float, std::optional< CurveFit > > m_secondCurves;	// with these speeds, for every scale that was tried
		std::optional< GraphPair > m_best;
	};

	VelocityPairSearch::VelocityPairSearch( const AxisSums &sums, RandomRule rule )
		: m_sums( sums )
		, m_rule( rule )
		, m_second( rule == RandomRule::BOTH ? &sums.second : nullptr )
	{
	}

	/*
	When only one graph is random, the amplitude says what its second curve is, with the older rule whatever the graphs look like.
	*/
	bool VelocityPairSearch::PrepareSecondCurve()
	{
		if ( m_rule == RandomRule::FIRST )
			FindRandomScales();
		if ( m_rule != RandomRule::FIRST_BACK_COMPATIBLE && m_rule != RandomRule::SECOND_BACK_COMPATIBLE )
			return true;
		for ( int i = 0; i <= IntervalCount(); ++i )
		{
			const float amplitude = m_sums.samples.amplitude[i];
			ValueRange &speed = m_secondSpeeds.emplace_back( ValueRange{ amplitude, amplitude } );
			if ( m_rule == RandomRule::FIRST_BACK_COMPATIBLE && !FindSecondEnds( m_sums.samples.base[i], { amplitude, amplitude }, speed ) )
				return false;
		}
		const PossibleScales scales( IntervalCount(), { IntervalBeforeRounding( m_secondSpeeds.front() ), IntervalBeforeRounding( m_secondSpeeds.back() ) } );
		for ( size_t i = 0; i < CommonScales().size(); ++i )
			m_randomScales.push_back( scales.Has( i, false ) || scales.Has( i, true ) );
		return true;
	}

	bool VelocityPairSearch::HasSimpleSecondCurve() const
	{
		GraphSamples samples;
		samples.curve[0] = m_secondSpeeds;
		const double peak = FindPeak( samples );
		return peak == 0.0 || FindRuns( IntervalsWithoutScale( m_secondSpeeds, peak ), 1 ).KeyCount() <= MaxKeys();
	}

	/*
	The amplitude is the difference between both curves, at the start and at the end that of two pixels, and it is not higher than the
	editor window. A typed value can be at one end, or the same one at both ends.
	*/
	void VelocityPairSearch::FindRandomScales()
	{
		constexpr double DIGITS_ERROR = 5e-4;
		constexpr double HIGHEST = 1.00001;
		constexpr unsigned int PIXEL = 1;
		const ScaleRule rule = VelocityRule( IntervalCount() );
		double peak = 0.0;
		for ( const float amplitude : m_sums.samples.amplitude )
			peak = std::max( peak, std::fabs( static_cast< double >( amplitude ) ) );
		for ( const float scale : CommonScales() )
		{
			if ( peak > rule.Apply( scale ) * HIGHEST )
			{
				m_randomScales.push_back( false );
				continue;
			}
			const double factor = HEIGHT_OF_VELOCITIES / static_cast< double >( rule.Apply( scale ) );
			const auto listValues = [&]( float amplitude )
			{
				const double change = amplitude * factor, error = HalfStep( amplitude ) * factor + DIGITS_ERROR;
				const auto isPixel = [&]( double pixels )
				{
					const double positive = pixels + 2.0 * HEIGHT_OF_VELOCITIES;
					return std::fabs( positive - static_cast< int >( positive + 0.5 ) ) <= error;
				};
				unsigned int values = isPixel( change ) ? PIXEL : 0;
				for ( size_t i = 0; i < TypedVelocities().size(); ++i )
					values |= isPixel( change + ( TypedVelocities()[i] + 0.5 ) * HEIGHT_OF_VELOCITIES ) ? PIXEL << ( i + 1 ) : 0;
				return values;
			};
			const unsigned int first = listValues( m_sums.samples.amplitude.front() ), last = first ? listValues( m_sums.samples.amplitude.back() ) : 0;
			m_randomScales.push_back( first != 0 && last != 0 && ( ( first | last ) & PIXEL || ( first & last ) != 0 ) );
		}
	}

	/*
	With the older rules the second curve depends on nothing but the scale.
	*/
	bool VelocityPairSearch::FindSecondCurve( const GraphFit &random, CurveFit &second )
	{
		const auto fitCurve = [&]( const std::vector< ValueRange > &speeds )
		{
			return FitPixelCurve( speeds, random.scale, MaxKeys(), second ) || FitMirroredCurve( speeds, random.scale, MaxKeys(), second );
		};
		if ( m_rule != RandomRule::FIRST )
		{
			const auto [known, isNew] = m_secondCurves.try_emplace( random.scale );
			if ( isNew && fitCurve( m_secondSpeeds ) )
				known->second = second;
			if ( known->second )
				second = *known->second;
			return known->second.has_value();
		}
		std::vector< ValueRange > secondSpeeds;
		const std::vector< ValueRange > firstSpeeds = CalculateSpeeds( random.curve[0].curve, random.scale, IntervalCount() );
		for ( int i = 0; i <= IntervalCount(); ++i )
		{
			const float amplitude = m_sums.samples.amplitude[i];
			if ( !FindSecondEnds( firstSpeeds[i].low, { amplitude, amplitude }, secondSpeeds.emplace_back() ) )
				return false;
		}
		return fitCurve( secondSpeeds );
	}

	bool VelocityPairSearch::AddSecondCurve( GraphPair &graphs )
	{
		if ( m_rule == RandomRule::NONE || m_rule == RandomRule::BOTH )
			return true;
		GraphFit &random = graphs[RandomGraph()];
		random.curveCount = 2;
		return FindSecondCurve( random, random.curve[1] );
	}

	/*
	Keeps the graphs when they are simpler than the best ones so far. False when they are impossible.
	*/
	bool VelocityPairSearch::Keep( GraphPair graphs )
	{
		if ( !AddSecondCurve( graphs ) )
			return false;
		if ( !m_best || Cost( graphs ) < Cost( *m_best ) )
			m_best = std::move( graphs );
		return true;
	}

	/*
	Is there a pair without superfluous keys? Every bend of a sum is a key of one of the graphs, and both have a key at each end.
	*/
	bool VelocityPairSearch::HasFewestKeys() const
	{
		constexpr size_t ENDS = 2;
		if ( !m_best )
			return false;
		const auto &[graph, otherGraph] = *m_best;
		const auto hasFewestKeys = [&]( int curve )
		{
			return graph.curve[curve].curve.keys.size() + otherGraph.curve[curve].curve.keys.size() <= m_sums.KeyCount( curve == 1 ) + ENDS;
		};
		return hasFewestKeys( 0 ) && ( !m_second || hasFewestKeys( 1 ) );
	}

	/*
	The scales of the bent graph, the most probable ones first: those with which it has a pixel at many bends of both sums.
	*/
	std::vector< size_t > VelocityPairSearch::FindScales() const
	{
		constexpr size_t MAX_SCALES = 12;
		constexpr double NO_GRAPH = DBL_MAX;
		std::vector< double > accidents( CommonScales().size(), NO_GRAPH );
		for ( const SumDivider *sum : { &m_sums.first, m_second } )
		{
			if ( !sum || sum->Bends().bends.size() < TELLING_BENDS )
				continue;
			const std::vector< double > accidentsOfSum = sum->CountAccidents( TELLING_BENDS );
			for ( size_t i = 0; i < accidents.size(); ++i )
			{
				if ( accidentsOfSum[i] != NO_GRAPH )
					accidents[i] = accidents[i] == NO_GRAPH ? accidentsOfSum[i] : accidents[i] * accidentsOfSum[i];
			}
		}

		std::vector< size_t > scales;
		for ( size_t i = 0; i < accidents.size(); ++i )
		{
			if ( accidents[i] != NO_GRAPH )
				scales.push_back( i );
		}
		std::stable_sort( scales.begin(), scales.end(), [&]( size_t a, size_t b ) { return accidents[a] < accidents[b]; } );
		if ( scales.size() > MAX_SCALES )
			scales.resize( MAX_SCALES );
		return scales;
	}

	/*
	The other graph with one of the common scales.
	*/
	bool VelocityPairSearch::FitWithCommonScale( const DivisionPair &divisions, int graph, GraphFit &fit ) const
	{
		constexpr std::pair< bool, bool > IS_NEGATIVE[] = { { false, false }, { true, true }, { false, true }, { true, false } };
		const auto [first, second] = divisions;
		fit.curveCount = second ? 2 : 1;
		if ( first->scalesOfRest.IsEmpty() || ( second && second->scalesOfRest.IsEmpty() ) )
			return false;
		for ( size_t i = 0; i < CommonScales().size(); ++i )
		{
			if ( !CanHaveScale( graph, i ) )
				continue;
			for ( const auto &[isFirstNegative, isSecondNegative] : IS_NEGATIVE )
			{
				if ( !first->scalesOfRest.Has( i, isFirstNegative ) || ( second && !second->scalesOfRest.Has( i, isSecondNegative ) ) )
					continue;
				fit.scale = isFirstNegative ? -CommonScales()[i] : CommonScales()[i];
				if ( !FitPixelCurve( first->rest, fit.scale, MaxKeys(), fit.curve[0] ) )
					continue;
				const auto fitSecond = isFirstNegative == isSecondNegative ? FitPixelCurve : FitMirroredCurve;
				if ( !second || fitSecond( second->rest, fit.scale, MaxKeys(), fit.curve[1] ) )
					return true;
			}
		}
		return false;
	}

	bool VelocityPairSearch::FitWithAnyScale( const DivisionPair &divisions, GraphFit &fit ) const
	{
		GraphSamples samples( VelocityRule( IntervalCount() ), EditorWindow::Velocity() );
		samples.isDoubtful = true;
		samples.curve[0] = divisions.first->rest;
		if ( divisions.second )
			samples.curve[1] = divisions.second->rest;
		const GraphFit *found = FitGraph( samples );
		if ( found )
			fit = *found;
		return found != nullptr;
	}

	GraphPair VelocityPairSearch::MakeGraphs( const DivisionPair &divisions, int bentIndex, const GraphFit &other ) const
	{
		GraphPair graphs;
		graphs[1 - bentIndex] = other;
		GraphFit &bent = graphs[bentIndex];
		bent.scale = divisions.first->scale;
		bent.curveCount = other.curveCount;
		bent.curve[0].curve = divisions.first->curve;
		if ( divisions.second )
			bent.curve[1].curve = divisions.second->scale == bent.scale ? divisions.second->curve : MirrorCurve( divisions.second->curve );
		return graphs;
	}

	/*
	Only when no common scale is possible for the other graph and the bent graph is certain, the other graph may have any scale.
	*/
	void VelocityPairSearch::Combine( const std::vector< Division > &first, const std::vector< Division > &second, int bentIndex )
	{
		constexpr size_t MAX_PAIRS = 64;
		constexpr size_t MAX_PAIRS_WITH_ANY_SCALE = 16;
		constexpr double MAX_ACCIDENTS = 0.01;
		std::vector< DivisionPair > pairs;
		for ( const Division &division : first )
		{
			if ( !m_second )
				pairs.push_back( { &division, nullptr } );
			for ( const Division &secondDivision : second )
				pairs.push_back( { &division, &secondDivision } );
		}
		const bool isAmbiguous = pairs.size() > MAX_PAIRS_WITH_ANY_SCALE;
		if ( pairs.size() > MAX_PAIRS )
			pairs.resize( MAX_PAIRS );

		bool isFound = false;
		GraphFit other;
		for ( const DivisionPair &pair : pairs )
			isFound |= FitWithCommonScale( pair, 1 - bentIndex, other ) && Keep( MakeGraphs( pair, bentIndex, other ) );
		if ( isFound || isAmbiguous )
			return;
		for ( const DivisionPair &pair : pairs )
		{
			const bool isCertain = pair.first->accidents * ( pair.second ? pair.second->accidents : 1.0 ) < MAX_ACCIDENTS;
			if ( isCertain && FitWithAnyScale( pair, other ) )
				Keep( MakeGraphs( pair, bentIndex, other ) );
		}
	}

	/*
	For the first sum it makes no difference which graph is the bent one.
	*/
	void VelocityPairSearch::FindWithScale( size_t scale, size_t minBendsOfFirst, size_t minBendsOfSecond )
	{
		const float bentScale = CommonScales()[scale];
		const BentGraphs firstGraphs = m_sums.first.FindBentGraphs( bentScale, minBendsOfFirst );
		const BentGraphs secondGraphs = m_second ? m_second->FindBentGraphs( bentScale, minBendsOfSecond ) : BentGraphs();
		if ( firstGraphs.IsEmpty() || ( m_second && secondGraphs.IsEmpty() ) )
			return;
		const auto divideFirst = [&] { return m_sums.first.Divide( firstGraphs, bentScale, 0, m_second ? secondGraphs.FewestAccidents() : 1.0 ); };

		// a straight graph has the most places, so the other sum comes first
		std::optional< std::vector< Division > > first;
		if ( !m_second || !firstGraphs.canBeStraight || secondGraphs.canBeStraight )
			first = divideFirst();
		for ( const int bentIndex : { 0, 1 } )
		{
			if ( !CanHaveScale( bentIndex, scale ) || ( first && first->empty() ) )
				continue;
			const std::vector< Division > second = m_second ? m_second->Divide( secondGraphs, bentScale, bentIndex, firstGraphs.FewestAccidents() ) : std::vector< Division >();
			if ( m_second && second.empty() )
				continue;
			if ( !first )
				first = divideFirst();
			Combine( *first, second, bentIndex );
		}
	}

	GraphPair VelocityPairSearch::MakeGraphs( const CurvePair &first, const CurvePair *second ) const
	{
		GraphPair graphs;
		for ( const int graph : { 0, 1 } )
		{
			graphs[graph].scale = first.scales[graph];
			graphs[graph].curveCount = second ? 2 : 1;
			graphs[graph].curve[0].curve = first.curves[graph];
			if ( second )
				graphs[graph].curve[1].curve = second->scales[graph] == first.scales[graph] ? second->curves[graph] : MirrorCurve( second->curves[graph] );
		}
		return graphs;
	}

	/*
	Takes the pair with the shortest scales. One of them belongs to the bent graph.
	*/
	void VelocityPairSearch::FindStraightPair( const std::vector< size_t > &bentScales )
	{
		constexpr int MAX_PAIRS = 256;
		int remaining = MAX_PAIRS;
		std::vector< bool > canBeBent( CommonScales().size(), bentScales.empty() );
		for ( const size_t scale : bentScales )
			canBeBent[scale] = true;
		StraightPairSearch firstSearch( m_sums.first.Speeds(), m_sums.first.Bends() ), secondSearch( m_sums.second.Speeds(), m_sums.second.Bends() );
		for ( const ScalePair &scales : CommonScalePairs() )
		{
			const auto [scale, otherScale] = scales.places;
			if ( ( !canBeBent[scale] && !canBeBent[otherScale] ) || !CanHaveScale( 0, scale ) || !CanHaveScale( 1, otherScale ) )
				continue;
			const std::vector< CurvePair > first = firstSearch.Find( scales ), second = m_second && !first.empty() ? secondSearch.Find( scales ) : std::vector< CurvePair >();
			if ( m_second && second.empty() )
				continue;
			for ( const CurvePair &pair : first )
			{
				if ( Keep( MakeGraphs( pair, m_second ? &second.front() : nullptr ) ) || --remaining == 0 )
					return;
			}
		}
	}

	/*
	Curves that come from a sum do not have what is needed to move their keys.
	*/
	void VelocityPairSearch::PrepareForLaterChanges( GraphPair &graphs ) const
	{
		for ( GraphFit &graph : graphs )
		{
			for ( int i = 0; i < graph.curveCount; ++i )
			{
				if ( graph.curve[i].layout.runs.empty() )
					graph.curve[i] = MakeCurveFit( graph.curve[i].curve, graph.scale, IntervalCount() );
			}
		}
	}

	bool VelocityPairSearch::CanHaveRandomGraph()
	{
		const auto hasScale = [&] { return m_randomScales.empty() || std::find( m_randomScales.begin(), m_randomScales.end(), true ) != m_randomScales.end(); };
		return PrepareSecondCurve() && hasScale() && HasSimpleSecondCurve();
	}

	std::optional< GraphPair > VelocityPairSearch::Find()
	{
		if ( !PrepareSecondCurve() || !HasSimpleSecondCurve() )
			return std::nullopt;

		// one sum is enough to know the scale; the bent graph can be a straight line in the other one
		constexpr std::pair< size_t, size_t > MIN_BENDS[] = { { 1, 1 }, { 1, 0 }, { 0, 1 } };
		const std::vector< size_t > scales = FindScales();
		for ( const auto &[first, second] : MIN_BENDS )
		{
			for ( size_t i = 0; !HasFewestKeys() && i < scales.size(); ++i )
				FindWithScale( scales[i], first, second );
			if ( m_best || !m_second )
				break;
		}

		if ( !m_best && m_sums.first.Bends().AreAllCertain() && ( !m_second || m_second->Bends().AreAllCertain() ) )
			FindStraightPair( scales );
		if ( m_best )
			PrepareForLaterChanges( *m_best );
		return std::move( m_best );
	}

	ResultKey KeyOf( const SpeedSamples &speeds )
	{
		ResultKey key;
		key.Add( speeds.base );
		key.Add( speeds.amplitude );
		return key;
	}

	const AxisSums &SumsOf( const SpeedSamples &speeds )
	{
		static KnownResults< AxisSums > known;
		return known.Get( KeyOf( speeds ), [&] { return AxisSums( speeds ); } );
	}
}

int Cost( const GraphPair &graphs )
{
	int cost = 0;
	for ( const GraphFit &graph : graphs )
		cost += graph.CountDigits( EditorWindow::Velocity() ) + static_cast< int >( graph.KeyCount() );
	return cost;
}

const GraphPair *FitPair( const SpeedSamples &speeds, RandomRule rule )
{
	static KnownResults< std::optional< GraphPair > > known;
	ResultKey key = KeyOf( speeds );
	key.Add( rule );
	const std::optional< GraphPair > &graphs = known.Get( key, [&] { return VelocityPairSearch( SumsOf( speeds ), rule ).Find(); } );
	return graphs ? &*graphs : nullptr;
}

bool CanHaveRule( const SpeedSamples &speeds, RandomRule rule )
{
	return VelocityPairSearch( SumsOf( speeds ), rule ).CanHaveRandomGraph();
}

size_t CountKeysOfSum( const SpeedSamples &speeds, bool isSecondCurve )
{
	return SumsOf( speeds ).KeyCount( isSecondCurve );
}

}
