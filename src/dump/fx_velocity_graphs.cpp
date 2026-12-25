/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#include "engine.h"
#include "dump/fx_interval_fit.h"
#include "dump/fx_velocity_graphs.h"
#include "dump/fx_velocity_pair.h"

#include <list>

namespace fx_curve
{

namespace
{
	constexpr int AXES = 3;

	/*
	The stored speeds of one space.
	*/
	struct Speeds
	{
		SpeedSamples axis[AXES];
		bool isWorld = false;
		bool isUsed = false;
		bool isRandom = false;
	};

	/*
	What the amplitude says about the second curve of a graph.
	*/
	enum class SecondCurve
	{
		NONE,
		OTHER_END,			// the amplitude is the difference between both curves
		AMPLITUDE,			// the curve is the amplitude itself
		ONLY_AMPLITUDE		// the same, and the first curve is 0 because the base belongs to the other graph
	};

	struct FittedVelocity
	{
		GraphFit axis[AXES];
		bool isWorld = false;
		bool isRandom = false;
	};

	struct Solution
	{
		FittedVelocity graph[2];
		bool isBackCompatible = false;
		bool isClean = true;		// no additional keys because of rounding errors
		int cost = 0;
	};

	class VelocityRecovery
	{
	public:
		VelocityRecovery( const FxElemDef &elem, VelocityGraphs &graphs );

		void Recover();

	private:
		Speeds ReadSpeeds( bool isWorld ) const;
		void AddTwoSpaces( const Speeds &first, SecondCurve firstKind, const Speeds &second, SecondCurve secondKind );

		bool ChooseGraphs( const Speeds &speeds, int axis, RandomRule rule, Solution &solution ) const;
		bool AddOneSpace( const Speeds &speeds, RandomRule rule );
		void ListOneSpace( const Speeds &speeds, bool stopsWhenClean );

		void AddSolution( Solution &&solution );
		void ListSolutions( bool stopsWhenClean );
		bool ChooseKeysForIntervalCount( Solution &solution, bool canChangeLayouts ) const;
		bool HasIntervalCount( Solution &solution ) const;
		void Keep( Solution &solution );

		const FxElemDef &m_elem;
		VelocityGraphs &m_graphs;
		const Speeds m_local;
		const Speeds m_world;
		std::list< Solution > m_solutions;		// the cheapest one first
	};

	VelocityRecovery::VelocityRecovery( const FxElemDef &elem, VelocityGraphs &graphs )
		: m_elem( elem )
		, m_graphs( graphs )
		, m_local( ReadSpeeds( false ) )
		, m_world( ReadSpeeds( true ) )
	{
	}

	Speeds VelocityRecovery::ReadSpeeds( bool isWorld ) const
	{
		Speeds speeds;
		speeds.isWorld = isWorld;
		for ( int axis = 0; axis < AXES; ++axis )
		{
			SpeedSamples &samples = speeds.axis[axis];
			for ( int i = 0; i <= m_elem.velIntervalCount; ++i )
			{
				const FxElemVec3Range &velocity = isWorld ? m_elem.velSamples[i].world.velocity : m_elem.velSamples[i].local.velocity;
				samples.base.push_back( velocity.base[axis] );
				samples.amplitude.push_back( velocity.amplitude[axis] );
				speeds.isRandom = speeds.isRandom || velocity.amplitude[axis] != 0.0f;
				speeds.isUsed = speeds.isUsed || velocity.base[axis] != 0.0f || velocity.amplitude[axis] != 0.0f;
			}
		}
		return speeds;
	}

	/*
	The solution with fewer and shorter numbers comes first.
	*/
	void VelocityRecovery::AddSolution( Solution &&solution )
	{
		for ( int axis = 0; axis < AXES; ++axis )
			solution.cost += Cost( { solution.graph[0].axis[axis], solution.graph[1].axis[axis] } );
		const auto place = std::find_if( m_solutions.begin(), m_solutions.end(), [&]( const Solution &other ) { return solution.cost < other.cost; } );
		m_solutions.insert( place, std::move( solution ) );
	}

	/*
	The samples of one graph for an axis; false when the amplitude is no difference of two stored numbers.
	*/
	static bool ListSamples( const SpeedSamples &speeds, SecondCurve secondCurve, GraphSamples &samples )
	{
		samples.isDoubtful = true;
		for ( size_t i = 0; i < speeds.base.size(); ++i )
		{
			const float base = secondCurve == SecondCurve::ONLY_AMPLITUDE ? 0.0f : speeds.base[i];
			const float amplitude = speeds.amplitude[i];
			samples.curve[0].push_back( { base, base } );
			if ( secondCurve == SecondCurve::AMPLITUDE || secondCurve == SecondCurve::ONLY_AMPLITUDE )
				samples.curve[1].push_back( { amplitude, amplitude } );
			if ( secondCurve == SecondCurve::OTHER_END && !FindSecondEnds( base, { amplitude, amplitude }, samples.curve[1].emplace_back() ) )
				return false;
		}
		return true;
	}

	static const GraphFit *FitAxis( const SpeedSamples &speeds, SecondCurve secondCurve )
	{
		GraphSamples samples( VelocityRule( speeds.IntervalCount() ), EditorWindow::Velocity() );
		return ListSamples( speeds, secondCurve, samples ) ? FitGraph( samples ) : nullptr;
	}

	static bool FitVelocity( const Speeds &speeds, SecondCurve secondCurve, FittedVelocity &fitted )
	{
		fitted.isWorld = speeds.isWorld;
		fitted.isRandom = secondCurve != SecondCurve::NONE;
		for ( int axis = 0; axis < AXES; ++axis )
		{
			const GraphFit *fit = FitAxis( speeds.axis[axis], secondCurve );
			if ( !fit )
				return false;
			fitted.axis[axis] = *fit;
		}
		return true;
	}

	void VelocityRecovery::AddTwoSpaces( const Speeds &first, SecondCurve firstKind, const Speeds &second, SecondCurve secondKind )
	{
		Solution solution;
		solution.isBackCompatible = secondKind == SecondCurve::AMPLITUDE;
		if ( FitVelocity( first, firstKind, solution.graph[0] ) && FitVelocity( second, secondKind, solution.graph[1] ) )
			AddSolution( std::move( solution ) );
	}

	/*
	The graphs of an axis when each stored curve belongs to one graph: graph 0 is alone, or it has the base and graph 1 the amplitude.
	The second way also works when both graphs are random, because the curves of graph 0 can be equal.
	*/
	static bool FitSimpleGraphs( const SpeedSamples &samples, RandomRule rule, GraphPair &graphs )
	{
		if ( rule != RandomRule::SECOND_BACK_COMPATIBLE )
		{
			if ( const GraphFit *single = FitAxis( samples, rule == RandomRule::NONE ? SecondCurve::NONE : SecondCurve::OTHER_END ) )
			{
				graphs = { *single, GraphFit() };
				return true;
			}
		}
		if ( rule != RandomRule::SECOND_BACK_COMPATIBLE && rule != RandomRule::BOTH )
			return false;
		const GraphFit *base = FitAxis( samples, SecondCurve::NONE ), *amplitude = FitAxis( samples, SecondCurve::ONLY_AMPLITUDE );
		if ( !base || !amplitude )
			return false;
		graphs = { *base, *amplitude };
		if ( rule == RandomRule::BOTH )
		{
			graphs[0].curveCount = 2;
			graphs[0].curve[1] = graphs[0].curve[0];
		}
		return true;
	}

	/*
	The keys that are only necessary because of the rounding errors of a sum.
	*/
	static size_t CountSuperfluousKeys( const SpeedSamples &samples, const GraphPair &graphs )
	{
		const auto count = [&]( const CurveFit &fit, bool isSecondCurve )
		{
			const size_t necessary = CountKeysOfSum( samples, isSecondCurve );
			return fit.curve.keys.size() > necessary ? fit.curve.keys.size() - necessary : 0;
		};
		const GraphFit &random = graphs[1].curveCount == 2 ? graphs[1] : graphs[0];
		return count( graphs[0].curve[0], false ) + ( random.curveCount == 2 ? count( random.curve[1], true ) : 0 );
	}

	/*
	Could both graphs give the speeds together? Superfluous keys are a sign of this, and so are curves with long numbers when keys at
	all samples would be superfluous.
	*/
	static bool CanBeSum( const SpeedSamples &samples, const GraphPair &graphs, size_t superfluousKeys )
	{
		constexpr size_t MIN_KEYS_OF_GRAPH = 2;
		if ( superfluousKeys > MIN_KEYS_OF_GRAPH )
			return true;
		size_t keys = 0;
		bool hasLongNumbers = false;
		for ( const GraphFit &graph : graphs )
		{
			for ( int curve = 0; curve < graph.curveCount; ++curve )
			{
				keys += samples.base.size() - graph.curve[curve].curve.keys.size();
				hasLongNumbers = hasLongNumbers || ( graph.scale != 0.0f && graph.curve[curve].layout.runs.empty() );
			}
		}
		return hasLongNumbers && superfluousKeys + keys > MIN_KEYS_OF_GRAPH;
	}

	bool VelocityRecovery::ChooseGraphs( const Speeds &speeds, int axis, RandomRule rule, Solution &solution ) const
	{
		const SpeedSamples &samples = speeds.axis[axis];
		GraphPair graphs;
		const bool hasSimpleGraphs = FitSimpleGraphs( samples, rule, graphs );
		const size_t superfluousKeys = hasSimpleGraphs ? CountSuperfluousKeys( samples, graphs ) : samples.base.size();
		const GraphPair *pair = !hasSimpleGraphs || CanBeSum( samples, graphs, superfluousKeys ) ? FitPair( samples, rule ) : nullptr;
		if ( !pair && !hasSimpleGraphs )
			return false;
		if ( pair && ( !hasSimpleGraphs || Cost( *pair ) < Cost( graphs ) ) )
			graphs = *pair;
		else if ( superfluousKeys > 0 )
			solution.isClean = false;
		for ( int graph = 0; graph < 2; ++graph )
			solution.graph[graph].axis[axis] = std::move( graphs[graph] );
		return true;
	}

	/*
	True when no other rule can give a better result.
	*/
	bool VelocityRecovery::AddOneSpace( const Speeds &speeds, RandomRule rule )
	{
		Solution solution;
		solution.isBackCompatible = rule == RandomRule::FIRST_BACK_COMPATIBLE || rule == RandomRule::SECOND_BACK_COMPATIBLE;
		solution.graph[0].isWorld = solution.graph[1].isWorld = speeds.isWorld;
		solution.graph[0].isRandom = rule != RandomRule::NONE && rule != RandomRule::SECOND_BACK_COMPATIBLE;
		solution.graph[1].isRandom = rule == RandomRule::BOTH || rule == RandomRule::SECOND_BACK_COMPATIBLE;
		for ( int axis = 0; axis < AXES; ++axis )
		{
			if ( !ChooseGraphs( speeds, axis, rule, solution ) )
				return false;
		}
		const bool isClean = solution.isClean;
		AddSolution( std::move( solution ) );
		return isClean;
	}

	/*
	How many keys the second curve needs at least.
	*/
	static size_t CountKeysOfSecondCurve( const SpeedSamples &speeds, SecondCurve secondCurve )
	{
		GraphSamples samples;
		if ( !ListSamples( speeds, secondCurve, samples ) )
			return speeds.base.size();
		const double peak = FindPeak( samples );
		return peak > 0.0 ? FindRuns( IntervalsWithoutScale( samples.curve[1], peak ), 1 ).KeyCount() : 0;
	}

	/*
	The amplitude says in advance whether it can come from one random graph. Even when it cannot, it can be a simpler curve than the
	other end of the range.
	*/
	static bool IsPromising( const Speeds &speeds, RandomRule rule )
	{
		if ( std::all_of( std::begin( speeds.axis ), std::end( speeds.axis ), [&]( const SpeedSamples &axis ) { return CanHaveRule( axis, rule ); } ) )
			return true;
		if ( rule != RandomRule::SECOND_BACK_COMPATIBLE )
			return false;
		size_t keysOfAmplitude = 0, keysOfOtherEnd = 0;
		for ( const SpeedSamples &axis : speeds.axis )
		{
			keysOfAmplitude += CountKeysOfSecondCurve( axis, SecondCurve::AMPLITUDE );
			keysOfOtherEnd += CountKeysOfSecondCurve( axis, SecondCurve::OTHER_END );
		}
		return keysOfAmplitude < keysOfOtherEnd;
	}

	/*
	Both graphs can belong to the only space that has speeds.
	*/
	void VelocityRecovery::ListOneSpace( const Speeds &speeds, bool stopsWhenClean )
	{
		if ( !speeds.isRandom )
		{
			AddOneSpace( speeds, RandomRule::NONE );
			return;
		}
		for ( const RandomRule rule : { RandomRule::BOTH, RandomRule::FIRST_BACK_COMPATIBLE, RandomRule::FIRST, RandomRule::SECOND_BACK_COMPATIBLE } )
		{
			if ( stopsWhenClean && !IsPromising( speeds, rule ) )
				continue;
			if ( AddOneSpace( speeds, rule ) && stopsWhenClean )
				break;
		}
	}

	/*
	Mostly graph 0 is the speed in the space of the effect and graph 1 that in the space of the world.
	*/
	void VelocityRecovery::ListSolutions( bool stopsWhenClean )
	{
		const auto kindOf = []( const Speeds &speeds ) { return speeds.isRandom ? SecondCurve::OTHER_END : SecondCurve::NONE; };
		if ( m_local.isUsed && m_world.isUsed )
		{
			AddTwoSpaces( m_local, kindOf( m_local ), m_world, kindOf( m_world ) );
			if ( m_world.isRandom )
				AddTwoSpaces( m_local, kindOf( m_local ), m_world, SecondCurve::AMPLITUDE );
			if ( m_local.isRandom )
				AddTwoSpaces( m_world, kindOf( m_world ), m_local, SecondCurve::AMPLITUDE );
			return;
		}
		ListOneSpace( m_world.isUsed ? m_world : m_local, stopsWhenClean );
	}

	/*
	All curves of both graphs count, even those that are multiplied with 0 or are not used because a graph is not random.
	*/
	bool VelocityRecovery::ChooseKeysForIntervalCount( Solution &solution, bool canChangeLayouts ) const
	{
		const int maxCount = MaxIntervalCount( m_elem );
		if ( maxCount < 1 )
			return m_elem.velIntervalCount == 1;

		IntervalFit intervals( m_elem.velIntervalCount, maxCount );
		for ( FittedVelocity &graph : solution.graph )
		{
			for ( GraphFit &fit : graph.axis )
			{
				for ( int curve = 0; curve < 2; ++curve )
				{
					if ( fit.scale == 0.0f || curve >= fit.curveCount )
						intervals.AddUnused( fit.curve[curve].curve );
					else
						intervals.Add( fit.curve[curve] );
				}
			}
		}
		return intervals.MoveKeys() || ( canChangeLayouts && intervals.ChangeLayouts() );
	}

	/*
	The curves that do not consist of runs have keys anywhere. Only keys at the samples leave no error at the stored number of intervals,
	so the curves with the largest errors get them, first one after the other and then all.
	*/
	bool VelocityRecovery::HasIntervalCount( Solution &solution ) const
	{
		std::vector< CurveFit * > curvesOfSum;
		for ( FittedVelocity &graph : solution.graph )
		{
			for ( GraphFit &fit : graph.axis )
			{
				for ( int curve = 0; curve < fit.curveCount; ++curve )
				{
					if ( fit.scale != 0.0f && fit.curve[curve].layout.runs.empty() )
						curvesOfSum.push_back( &fit.curve[curve] );
				}
			}
		}
		if ( ChooseKeysForIntervalCount( solution, curvesOfSum.empty() ) )
			return true;
		constexpr size_t MAX_TRIES = 3;
		const auto errorOf = [&]( const CurveFit *fit ) { return LargestError( fit->curve, m_elem.velIntervalCount, 0, fit->curve.keys.size() ); };
		std::stable_sort( curvesOfSum.begin(), curvesOfSum.end(), [&]( const CurveFit *a, const CurveFit *b ) { return errorOf( a ) > errorOf( b ); } );
		for ( size_t i = 0; i < curvesOfSum.size(); ++i )
		{
			const bool isLast = i + 1 == curvesOfSum.size();
			if ( KeysAtSamples( curvesOfSum[i]->samples, curvesOfSum[i]->curve ) && ( i + 1 < MAX_TRIES || isLast ) && ChooseKeysForIntervalCount( solution, isLast ) )
				return true;
		}
		return false;
	}

	static bool HasSpeed( const FittedVelocity &graph )
	{
		return std::any_of( std::begin( graph.axis ), std::end( graph.axis ), []( const GraphFit &fit ) { return fit.scale != 0.0f; } );
	}

	/*
	Flags for a graph without speed would have no effect. Only the older rule for random speeds asks for graph 1 whether graph 0 is
	random.
	*/
	void VelocityRecovery::Keep( Solution &solution )
	{
		m_graphs.isBackCompatible = solution.isBackCompatible && HasSpeed( solution.graph[1] );
		for ( int i = 0; i < 2; ++i )
		{
			const bool hasEffect = HasSpeed( solution.graph[i] ) || ( i == 0 && m_graphs.isBackCompatible );
			m_graphs.graph[i].isWorld = hasEffect && solution.graph[i].isWorld;
			m_graphs.graph[i].isRandom = hasEffect && solution.graph[i].isRandom;
			for ( int axis = 0; axis < AXES; ++axis )
				m_graphs.graph[i].axis[axis] = solution.graph[i].axis[axis].MakeGraph();
		}
	}

	void VelocityRecovery::Recover()
	{
		for ( const bool stopsWhenClean : { true, false } )
		{
			m_solutions.clear();
			ListSolutions( stopsWhenClean );
			const auto fitting = std::find_if( m_solutions.begin(), m_solutions.end(), [&]( Solution &solution ) { return HasIntervalCount( solution ); } );
			if ( fitting != m_solutions.end() )
			{
				Keep( *fitting );
				return;
			}
		}
		if ( !m_solutions.empty() )
			Keep( m_solutions.front() );
	}
}

static bool HasOnlyNumbers( const FxElemDef &elem )
{
	const auto isNumber = []( float value ) { return std::isfinite( value ); };
	for ( int i = 0; i <= elem.velIntervalCount; ++i )
	{
		for ( const FxElemVec3Range *speed : { &elem.velSamples[i].local.velocity, &elem.velSamples[i].world.velocity } )
		{
			if ( !std::all_of( std::begin( speed->base ), std::end( speed->base ), isNumber ) || !std::all_of( std::begin( speed->amplitude ), std::end( speed->amplitude ), isNumber ) )
				return false;
		}
	}
	return true;
}

VelocityGraphs RecoverVelocityGraphs( const FxElemDef &elem )
{
	VelocityGraphs graphs;
	const bool hasPossibleCount = elem.velIntervalCount > 0 && elem.velIntervalCount <= MAX_INTERVALS;
	if ( elem.velSamples && hasPossibleCount && HasOnlyNumbers( elem ) )
		VelocityRecovery( elem, graphs ).Recover();
	for ( VelocityGraph &graph : graphs.graph )
	{
		for ( Graph &axis : graph.axis )
			CompleteGraph( axis, 1, 0.0f, 0.0f );
	}
	return graphs;
}

}
