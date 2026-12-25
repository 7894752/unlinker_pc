/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#include "engine.h"
#include "dump/fx_interval_fit.h"
#include "dump/fx_joint_choices.h"

#include <cfloat>

namespace fx_curve
{

static constexpr float SMALL_ERROR = REQUIRED_GAIN;

int MaxIntervalCount( const FxElemDef &elem )
{
	constexpr int MSEC_PER_INTERVAL = 100;
	const long long longestLife = static_cast< long long >( elem.lifeSpanMsec.base ) + elem.lifeSpanMsec.amplitude / 2;
	return static_cast< int >( std::clamp< long long >( longestLife / MSEC_PER_INTERVAL, 0, MAX_INTERVALS ) );
}

IntervalFit::IntervalFit( int wantedCount, int maxCount )
	: m_wantedCount( wantedCount )
	, m_maxCount( std::min( maxCount, MAX_INTERVALS ) )
{
}

void IntervalFit::Add( CurveFit &fit )
{
	m_curves.push_back( { &fit.samples, fit.layout, &fit.curve, MeasureErrors( fit.curve, m_maxCount ), {} } );
}

void IntervalFit::AddFixed( Curve &curve )
{
	m_curves.push_back( { nullptr, {}, &curve, MeasureErrors( curve, m_maxCount ), {} } );
}

void IntervalFit::AddUnused( Curve &curve )
{
	m_unused = &curve;
}

/*
All smaller numbers must leave a clearly larger error than the wanted one, the larger numbers may only be a little better. The
result says how far away that is; it is 0 when the linker takes the wanted number.
*/
float IntervalFit::MissingError( const ErrorProfile &errors ) const
{
	if ( ChooseIntervalCount( errors, m_maxCount ) == m_wantedCount )
		return 0.0f;
	const float wantedError = errors[m_wantedCount - 1];
	float missing = FLT_MIN;
	for ( int count = 1; count <= m_maxCount; ++count )
	{
		if ( count != m_wantedCount )
			missing += std::max( 0.0f, wantedError + ( count < m_wantedCount ? REQUIRED_GAIN : -REQUIRED_GAIN ) - errors[count - 1] );
	}
	return missing;
}

static int CountDigits( const std::vector< Key > &keys, int dimensions )
{
	constexpr int COST_OF_KEY = 12;
	int digits = 0;
	for ( const Key &key : keys )
		digits += COST_OF_KEY + SignificantDigits( key.time ) + ( dimensions == 1 ? SignificantDigits( key.value[0] ) : 0 );
	return digits;
}

/*
The errors of a key depend on the lines next to it, which the samples fix. So the keys of every joint can be judged alone.
*/
IntervalFit::Part IntervalFit::ListPart( const Solution &solution, const JointKeys &present ) const
{
	const std::vector< Key > &keys = solution.curve.keys;
	const size_t firstKey = std::find_if( keys.begin(), keys.end(), [&]( const Key &key ) { return key.time == present.keys[0].time; } ) - keys.begin();
	const auto behind = keys.begin() + firstKey + present.keys.size();
	const float presentError = LargestError( solution.curve, m_wantedCount, firstKey, present.keys.size() );

	Part part;
	const auto addChoice = [&]( const std::vector< Key > &choice )
	{
		Curve changed = { solution.curve.dimensions, { keys.begin(), keys.begin() + firstKey } };
		changed.keys.insert( changed.keys.end(), choice.begin(), choice.end() );
		changed.keys.insert( changed.keys.end(), behind, keys.end() );

		// keys that leave a large error at the wanted number of intervals cannot help
		if ( LargestError( changed, m_wantedCount, firstKey, choice.size() ) <= std::max( SMALL_ERROR, presentError ) )
			part.push_back( { { present.joint, choice }, MeasureErrors( changed, m_maxCount, firstKey, choice.size() ), CountDigits( choice, changed.dimensions ) } );
	};
	addChoice( present.keys );
	const KeyFinder &finder = solution.search.Finder();
	for ( const std::vector< Key > &choice : JointChoices( finder, present.joint ).List( finder.Layout().At( present.joint ), &keys[firstKey - 1], &*behind ) )
		addChoice( choice );
	return part;
}

void IntervalFit::AddSolution( AdjustableCurve &curve, const RunLayout &layout ) const
{
	Solution solution = { KeySearch( *curve.samples, layout ), {}, {}, 0 };
	if ( !solution.search.Solve( solution.curve ) )
		return;
	for ( const JointKeys &joint : solution.search.SplitCurve( solution.curve ) )
		solution.parts.push_back( ListPart( solution, joint ) );
	solution.cost = CountDigits( solution.curve.keys, solution.curve.dimensions );
	curve.solutions.push_back( std::move( solution ) );
}

void IntervalFit::AddPresentSolutions()
{
	for ( AdjustableCurve &curve : m_curves )
	{
		if ( curve.solutions.empty() && curve.target->keys.size() > 2 && !curve.layout.runs.empty() )
			AddSolution( curve, curve.layout );
	}
}

/*
Mostly something rises or falls faster than the first or the last interval lasts. Layouts with one more joint of this kind come
first, for all curves.
*/
std::vector< IntervalFit::Alternative > IntervalFit::ListAlternatives() const
{
	constexpr size_t MAX_LAYOUTS = 16;
	std::vector< Alternative > alternatives;
	for ( size_t curve = 0; curve < m_curves.size(); ++curve )
	{
		const RunLayout &present = m_curves[curve].layout;
		if ( present.runs.empty() )
			continue;
		const CurveSamples &samples = *m_curves[curve].samples;
		int rank = 0;
		for ( RunLayout &layout : FindMoreLayouts( IntervalsBeforeRounding( samples ), samples.dimensions, MAX_LAYOUTS ) )
		{
			if ( layout == present )
				continue;
			const bool hasFastStart = present.At( 0 ) == Joint::NONE && layout.At( 0 ) == Joint::LONE_SAMPLE;
			const bool hasFastEnd = present.end == Joint::NONE && layout.end == Joint::LONE_SAMPLE;
			alternatives.push_back( { curve, std::move( layout ), hasFastStart != hasFastEnd ? 0 : ++rank } );
		}
	}
	std::stable_sort( alternatives.begin(), alternatives.end(), []( const Alternative &a, const Alternative &b ) { return a.rank < b.rank; } );
	return alternatives;
}

/*
The error that the best keys leave at the wanted number of intervals.
*/
float IntervalFit::SmallestError( const Solution &solution ) const
{
	float smallest = 0.0f;
	for ( const Part &part : solution.parts )
	{
		float smallestOfPart = FLT_MAX;
		for ( const Choice &choice : part )
			smallestOfPart = std::min( smallestOfPart, choice.profile[m_wantedCount - 1] );
		smallest = std::max( smallest, smallestOfPart );
	}
	return smallest;
}

/*
Takes the first keys of every joint, or the simplest others when these leave too large an error at the wanted number.
*/
bool IntervalFit::SelectSmallErrors( const Solution &solution, float allowedError, CurveSelection &selection ) const
{
	selection.parts.clear();
	for ( const Part &part : solution.parts )
	{
		const auto isAllowed = [&]( const Choice &choice ) { return choice.profile[m_wantedCount - 1] <= allowedError; };
		size_t best = part.size();
		for ( size_t i = 0; i < part.size() && best != 0; ++i )
		{
			if ( isAllowed( part[i] ) && ( best == part.size() || part[i].cost < part[best].cost ) )
				best = i;
		}
		if ( best == part.size() )
			return false;
		selection.parts.push_back( { best, false } );
	}
	return true;
}

bool IntervalFit::SelectSmallErrors( float allowedError, Selection &selection ) const
{
	selection.assign( m_curves.size(), {} );
	for ( size_t curve = 0; curve < m_curves.size(); ++curve )
	{
		const std::vector< Solution > &solutions = m_curves[curve].solutions;
		size_t &chosen = selection[curve].solution;
		while ( chosen < solutions.size() && !SelectSmallErrors( solutions[chosen], allowedError, selection[curve] ) )
			++chosen;
		if ( chosen == solutions.size() && chosen != 0 )
			return false;
	}
	return true;
}

ErrorProfile IntervalFit::Errors( size_t curve, const CurveSelection &selection ) const
{
	const AdjustableCurve &adjustable = m_curves[curve];
	if ( adjustable.solutions.empty() )
		return adjustable.profile;
	ErrorProfile errors = {};
	for ( size_t part = 0; part < selection.parts.size(); ++part )
		KeepLargerErrors( errors, adjustable.solutions[selection.solution].parts[part][selection.parts[part].choice].profile );
	return errors;
}

ErrorProfile IntervalFit::Errors( const Selection &selection ) const
{
	ErrorProfile errors = {};
	for ( size_t curve = 0; curve < m_curves.size(); ++curve )
		KeepLargerErrors( errors, Errors( curve, selection[curve] ) );
	return errors;
}

/*
Other keys for one curve that lead closer to the wanted number of intervals.
*/
void IntervalFit::ListRemedies( size_t curve, const Selection &selection, float missingError, float allowedError, std::vector< Remedy > &remedies ) const
{
	const std::vector< Solution > &solutions = m_curves[curve].solutions;
	const CurveSelection &present = selection[curve];
	const bool hasFixedKeys = std::any_of( present.parts.begin(), present.parts.end(), []( const PartSelection &part ) { return part.isFixed; } );

	ErrorProfile others = {};
	for ( size_t i = 0; i < m_curves.size(); ++i )
	{
		if ( i != curve )
			KeepLargerErrors( others, Errors( i, selection[i] ) );
	}

	for ( size_t index = 0; index < solutions.size(); ++index )
	{
		const Solution &solution = solutions[index];
		CurveSelection base = present;
		if ( index != present.solution )
		{
			base.solution = index;
			if ( hasFixedKeys || !SelectSmallErrors( solution, allowedError, base ) )
				continue;
		}
		for ( size_t part = 0; part < solution.parts.size(); ++part )
		{
			if ( base.parts[part].isFixed )
				continue;
			ErrorProfile withoutPart = others;
			for ( size_t i = 0; i < solution.parts.size(); ++i )
			{
				if ( i != part )
					KeepLargerErrors( withoutPart, solution.parts[i][base.parts[i].choice].profile );
			}
			for ( size_t choice = 0; choice < solution.parts[part].size(); ++choice )
			{
				const Choice &tested = solution.parts[part][choice];
				if ( tested.profile[m_wantedCount - 1] > allowedError )
					continue;
				ErrorProfile errors = withoutPart;
				KeepLargerErrors( errors, tested.profile );
				const float remaining = MissingError( errors );
				if ( remaining >= missingError )
					continue;
				remedies.push_back( { curve, base, remaining, solution.cost - solutions[0].cost + tested.cost - solution.parts[part][0].cost } );
				remedies.back().selection.parts[part] = { choice, true };
			}
		}
	}
}

/*
Changes one joint after the other until the linker takes the wanted number of intervals.
*/
bool IntervalFit::Resolve( const Selection &selection, float allowedError, int depth )
{
	constexpr size_t MAX_REMEDIES = 8;
	const float missingError = MissingError( Errors( selection ) );
	if ( missingError == 0.0f )
	{
		Selection simplified = selection;
		Simplify( simplified );
		return --m_remainingAttempts >= 0 && ( Carry( simplified ) || Carry( selection ) );
	}
	if ( depth == 0 || --m_remainingSteps < 0 )
		return false;

	std::vector< Remedy > remedies;
	for ( size_t curve = 0; curve < m_curves.size(); ++curve )
		ListRemedies( curve, selection, missingError, allowedError, remedies );
	const auto isBetter = []( const Remedy &a, const Remedy &b )
	{
		return a.missingError != b.missingError ? a.missingError < b.missingError : a.cost < b.cost;
	};
	const auto end = remedies.begin() + std::min( remedies.size(), MAX_REMEDIES );
	std::partial_sort( remedies.begin(), end, remedies.end(), isBetter );
	for ( auto remedy = remedies.begin(); remedy != end; ++remedy )
	{
		Selection changed = selection;
		changed[remedy->curve] = remedy->selection;
		if ( Resolve( changed, allowedError, depth - 1 ) )
			return true;
	}
	return false;
}

/*
Errors to allow at the wanted number of intervals: as few restrictions as possible first.
*/
std::vector< float > IntervalFit::ListErrorLevels() const
{
	float smallestError = 0.0f;
	for ( const AdjustableCurve &curve : m_curves )
	{
		float smallestOfCurve = curve.solutions.empty() ? 0.0f : FLT_MAX;
		for ( const Solution &solution : curve.solutions )
			smallestOfCurve = std::min( smallestOfCurve, SmallestError( solution ) );
		smallestError = std::max( smallestError, smallestOfCurve );
	}

	std::vector< float > levels = { FLT_MAX };
	for ( const float level : { SMALL_ERROR, SMALL_ERROR / 2.0f, SMALL_ERROR / 4.0f, 0.0f } )
	{
		if ( std::max( level, smallestError ) < levels.back() )
			levels.push_back( std::max( level, smallestError ) );
	}
	return levels;
}

bool IntervalFit::Search()
{
	constexpr int MAX_DEPTH = 5;
	constexpr int MAX_STEPS = 40;
	constexpr int MAX_ATTEMPTS = 12;
	for ( const float allowedError : ListErrorLevels() )
	{
		Selection selection;
		m_remainingSteps = MAX_STEPS;
		m_remainingAttempts = MAX_ATTEMPTS;
		if ( SelectSmallErrors( allowedError, selection ) && Resolve( selection, allowedError, MAX_DEPTH ) )
			return true;
	}
	return false;
}

/*
Takes back what is not necessary for the wanted number of intervals.
*/
void IntervalFit::Simplify( Selection &selection ) const
{
	const auto keep = [&]( Selection changed )
	{
		if ( ChooseIntervalCount( Errors( changed ), m_maxCount ) == m_wantedCount )
			selection = std::move( changed );
	};
	for ( size_t curve = 0; curve < m_curves.size(); ++curve )
	{
		if ( selection[curve].solution != 0 )
		{
			Selection changed = selection;
			SelectSmallErrors( m_curves[curve].solutions[0], FLT_MAX, changed[curve] );
			changed[curve].solution = 0;
			keep( std::move( changed ) );
		}
		for ( size_t part = 0; part < selection[curve].parts.size(); ++part )
		{
			if ( selection[curve].parts[part].choice == 0 )
				continue;
			Selection changed = selection;
			changed[curve].parts[part].choice = 0;
			keep( std::move( changed ) );
		}
	}
}

bool IntervalFit::CalculateCurves( const Selection &selection, std::vector< Curve > &curves, ErrorProfile &errors ) const
{
	errors = {};
	for ( size_t curve = 0; curve < m_curves.size(); ++curve )
	{
		Curve &calculated = curves.emplace_back( *m_curves[curve].target );
		if ( !m_curves[curve].solutions.empty() )
		{
			const Solution &solution = m_curves[curve].solutions[selection[curve].solution];
			std::vector< JointKeys > all, changed;
			for ( size_t part = 0; part < solution.parts.size(); ++part )
			{
				const size_t choice = selection[curve].parts[part].choice;
				all.push_back( solution.parts[part][choice].keys );
				if ( choice != 0 )
					changed.push_back( all.back() );
			}
			if ( changed.empty() )
				calculated = solution.curve;
			else if ( !solution.search.SolveWith( all, calculated ) && !solution.search.SolveWith( changed, calculated ) )
				return false;
		}
		KeepLargerErrors( errors, MeasureErrors( calculated, m_maxCount ) );
	}
	return true;
}

/*
Calculates the changed curves completely and keeps them when the linker takes the wanted number of intervals.
*/
bool IntervalFit::Carry( const Selection &selection )
{
	std::vector< Curve > curves;
	ErrorProfile errors;
	if ( !CalculateCurves( selection, curves, errors ) || ChooseIntervalCount( errors, m_maxCount ) != m_wantedCount )
		return false;
	for ( size_t curve = 0; curve < m_curves.size(); ++curve )
		*m_curves[curve].target = std::move( curves[curve] );
	return true;
}

/*
Peaks at the times of one or two samples, which only the wanted number of intervals and its multiples hit. The other curves
already have these errors. The values keep their sign, it decides about the sign of the stored zeros.
*/
static bool FindPeaks( const ErrorProfile &others, int wantedCount, int maxCount, Curve &curve )
{
	const bool isNegative = !curve.keys.empty() && curve.keys.front().value[0] < 0.0f;
	const float valley = isNegative ? -0.5f : 0.0f;
	const float peak = isNegative ? -0.01f : 0.5f;
	for ( int second = 1; second < wantedCount; ++second )
	{
		for ( int first = second; first > 0; --first )
		{
			std::vector< float > values( wantedCount + 1, valley );
			values[first] = values[second] = peak;
			curve.keys.clear();
			for ( int i = 0; i <= wantedCount; ++i )
			{
				const bool isEnd = i == 0 || i == wantedCount;
				if ( isEnd || values[i] != valley || values[i - 1] != valley || values[i + 1] != valley )
					curve.keys.push_back( { SampleTime( i, wantedCount ), { values[i] } } );
			}
			ErrorProfile errors = MeasureErrors( curve, maxCount );
			KeepLargerErrors( errors, others );
			if ( ChooseIntervalCount( errors, maxCount ) == wantedCount )
				return true;
		}
	}
	return false;
}

/*
Keys in a curve that has no influence on the samples but on their number.
*/
bool IntervalFit::CarryWithUnusedCurve()
{
	for ( const float allowedError : ListErrorLevels() )
	{
		Selection selection;
		std::vector< Curve > curves;
		ErrorProfile errors;
		Curve unused = *m_unused;
		if ( !SelectSmallErrors( allowedError, selection ) || !CalculateCurves( selection, curves, errors ) || !FindPeaks( errors, m_wantedCount, m_maxCount, unused ) )
			continue;
		*m_unused = std::move( unused );
		for ( size_t curve = 0; curve < m_curves.size(); ++curve )
			*m_curves[curve].target = std::move( curves[curve] );
		return true;
	}
	return false;
}

bool IntervalFit::MoveKeys()
{
	if ( m_wantedCount > m_maxCount )
		return false;
	ErrorProfile errors = {};
	for ( const AdjustableCurve &curve : m_curves )
		KeepLargerErrors( errors, curve.profile );
	if ( ChooseIntervalCount( errors, m_maxCount ) == m_wantedCount )
		return true;
	AddPresentSolutions();
	return Search() || ( m_unused && CarryWithUnusedCurve() );
}

bool IntervalFit::ChangeLayouts()
{
	constexpr size_t LAYOUTS_AT_ONCE = 8;
	if ( m_wantedCount > m_maxCount )
		return false;
	AddPresentSolutions();
	const std::vector< Alternative > alternatives = ListAlternatives();
	for ( size_t i = 0; i < alternatives.size(); ++i )
	{
		AdjustableCurve &curve = m_curves[alternatives[i].curve];
		if ( curve.solutions.empty() )
			AddSolution( curve, curve.layout );
		if ( !curve.solutions.empty() )
			AddSolution( curve, alternatives[i].layout );
		const bool isLast = i + 1 == alternatives.size();
		if ( ( isLast || ( i + 1 ) % LAYOUTS_AT_ONCE == 0 ) && Search() )
			return true;
	}
	return false;
}

}
