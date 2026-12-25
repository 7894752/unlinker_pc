/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#include "dump/fx_graph_fit.h"
#include "dump/fx_known_results.h"
#include "dump/fx_scale_search.h"
#include "dump/fx_sum_curve.h"

#include <array>
#include <optional>

namespace fx_curve
{

size_t GraphFit::KeyCount() const
{
	size_t count = 0;
	for ( int i = 0; i < curveCount; ++i )
		count += curve[i].curve.keys.size();
	return count;
}

static int CountDigitsOf( const Curve &curve, const EditorWindow &window )
{
	int digits = 0;
	for ( const Key &key : curve.keys )
	{
		if ( !window.times.Contains( key.time ) )
			digits += SignificantDigits( key.time );
		if ( !window.values.Contains( key.value[0] ) )
			digits += SignificantDigits( key.value[0] );
	}
	return digits;
}

int GraphFit::CountDigits( const EditorWindow &window ) const
{
	int digits = SignificantDigits( scale );
	for ( int i = 0; i < curveCount; ++i )
		digits += CountDigitsOf( curve[i].curve, window );
	return digits;
}

static bool PutKeysAtSamples( const GraphSamples &samples, double scale, GraphFit &fit )
{
	fit = {};
	fit.curveCount = samples.CurveCount();
	fit.scale = static_cast< float >( scale );
	for ( int curve = 0; curve < fit.curveCount; ++curve )
	{
		if ( !ConvertSamples( samples, fit.scale, curve, fit.curve[curve].samples ) || !KeysAtSamples( fit.curve[curve].samples, fit.curve[curve].curve ) )
			return false;
	}
	return true;
}

/*
Values that fill the editor window are the best ones, but not every scale leaves a float for every sample. A factor that is a power
of two changes no digit of the stored numbers, so it always works.
*/
static bool FitAtSamples( const GraphSamples &samples, GraphFit &fit )
{
	constexpr double ROUNDING = 1.5e-7;
	const double limit = std::max( std::fabs( samples.lowest ), std::fabs( samples.highest ) );
	const double factor = FindPeak( samples ) / limit;
	const double toScale = samples.scaleRule.divisor / samples.scaleRule.factor;
	bool isFitted = false;
	int remaining = 60;
	VisitDecimals( { factor * toScale * ( 1.0 - ROUNDING ), factor * toScale * ( 1.0 + ROUNDING ) }, 1, FLOAT_DIGITS, [&]( float scale, int )
	{
		isFitted = PutKeysAtSamples( samples, scale, fit );
		return !isFitted && --remaining > 0;
	} );
	return isFitted || PutKeysAtSamples( samples, std::exp2( std::ceil( std::log2( factor ) ) ) * toScale, fit );
}

/*
Rounding errors of a sum: keys anywhere on the lines instead of keys at the samples.
*/
static bool FitSum( const GraphSamples &samples, GraphFit &fit )
{
	if ( !FitAtSamples( samples, fit ) )
		return false;
	for ( int curve = 0; curve < fit.curveCount; ++curve )
	{
		Curve found;
		if ( FindCurveOfSum( fit.curve[curve].samples, found ) && found.keys.size() < fit.curve[curve].curve.keys.size() )
			fit.curve[curve].curve = std::move( found );
	}
	return true;
}

/*
Several ways to divide the samples into runs often need the same number of keys. The original one has the shortest numbers.
*/
static void ChooseLayout( const std::vector< RunLayout > &layouts, const EditorWindow &window, CurveFit &fit )
{
	int digits = CountDigitsOf( fit.curve, window );
	for ( const RunLayout &layout : layouts )
	{
		Curve other;
		if ( digits == 0 || layout == fit.layout || !KeySearch( fit.samples, layout ).Solve( other ) )
			continue;
		if ( other.keys.size() == fit.curve.keys.size() && CountDigitsOf( other, window ) < digits )
		{
			digits = CountDigitsOf( other, window );
			fit.layout = layout;
			fit.curve = std::move( other );
		}
	}
}

/*
Scale and curves for numbers of which at least one is not zero. When there is no scale for the simplest layouts of doubtful samples,
they are sums and the other layouts do not help either.
*/
static bool FitNumbers( const GraphSamples &samples, GraphFit &fit )
{
	constexpr size_t MAX_LAYOUTS = 4;
	std::array< std::vector< RunLayout >, 2 > layouts = { std::vector< RunLayout >( 1 ), std::vector< RunLayout >( 1 ) };
	const double peak = FindPeak( samples );
	for ( int curve = 0; curve < samples.CurveCount(); ++curve )
		layouts[curve] = FindSimplestLayouts( IntervalsWithoutScale( samples.curve[curve], peak ), 1, MAX_LAYOUTS );

	bool isFitted = false;
	const auto search = [&]( size_t first, size_t second )
	{
		GraphFit found;
		ScaleSearch scales( samples, { layouts[0][first], layouts[1][second] }, found );
		const bool isFound = scales.Find();
		if ( isFound && ( !isFitted || found.CountDigits( *samples.window ) < fit.CountDigits( *samples.window ) ) )
		{
			fit = std::move( found );
			isFitted = true;
		}
		return isFound && scales.IsCertain();
	};
	bool isCertain = search( 0, 0 );
	const bool hasOtherLayouts = isFitted || !samples.isDoubtful;
	for ( size_t i = 1; hasOtherLayouts && !isCertain && i < layouts[0].size(); ++i )
		isCertain = search( i, 0 );
	for ( size_t i = 1; hasOtherLayouts && !isCertain && i < layouts[1].size(); ++i )
		isCertain = search( 0, i );

	if ( isCertain )
	{
		for ( int curve = 0; curve < fit.curveCount; ++curve )
			ChooseLayout( layouts[curve], *samples.window, fit.curve[curve] );
		return true;
	}
	GraphFit sum;
	if ( FitSum( samples, sum ) && ( !isFitted || sum.KeyCount() < fit.KeyCount() ) )
	{
		fit = std::move( sum );
		return true;
	}
	return isFitted;
}

/*
A curve for zeros with signs: values below 0 become -0. Mostly the sign changes once, which a straight line does.
*/
static Curve FindSignedZeros( const std::vector< ValueRange > &zeros )
{
	constexpr float HIGHEST = 0.5f;
	const int intervalCount = static_cast< int >( zeros.size() ) - 1;
	const auto isNegative = [&]( int sample ) { return IsNegativeZero( zeros[sample].low ); };
	const auto valueAt = [&]( int sample ) { return isNegative( sample ) ? -HIGHEST : HIGHEST; };

	int changes = 0;
	int lastPositive = 0;
	for ( int i = 1; i <= intervalCount; ++i )
	{
		changes += isNegative( i ) != isNegative( i - 1 );
		if ( !isNegative( i ) )
			lastPositive = i;
	}
	Curve curve;
	if ( changes == 1 && !isNegative( 0 ) )
	{
		const float before = static_cast< float >( lastPositive ), behind = static_cast< float >( intervalCount - lastPositive );
		curve.keys = { { 0.0f, { std::min( before / behind, 1.0f ) * HIGHEST } }, { 1.0f, { -std::min( behind / before, 1.0f ) * HIGHEST } } };
		if ( lastPositive == 0 )
			curve.keys[1].value[0] = -HIGHEST;
		return curve;
	}
	for ( int i = 0; i <= intervalCount; ++i )
	{
		const bool isEnd = i == 0 || i == intervalCount;
		if ( isEnd || valueAt( i ) != valueAt( i - 1 ) || valueAt( i ) != valueAt( i + 1 ) )
			curve.keys.push_back( { SampleTime( i, intervalCount ), { valueAt( i ) } } );
	}
	return curve;
}

/*
The scale is 0, but the curves still decide about the sign of the zeros.
*/
static void FitZeros( const GraphSamples &samples, GraphFit &fit )
{
	fit.curveCount = samples.CurveCount();
	const bool hasNegativeZeros = std::any_of( samples.curve, samples.curve + fit.curveCount, []( const std::vector< ValueRange > &curve )
	{
		return std::any_of( curve.begin(), curve.end(), []( const ValueRange &range ) { return IsNegativeZero( range.low ); } );
	} );
	for ( int curve = 0; curve < fit.curveCount; ++curve )
	{
		if ( hasNegativeZeros )
			fit.curve[curve].curve = FindSignedZeros( samples.curve[curve] );
		else
			fit.curve[curve].curve.keys = { { 0.0f, { 0.0f } }, { 1.0f, { 0.0f } } };
	}
}

/*
A sample can be -0 only when the scale is negative.
*/
static bool HasNegativeScale( const GraphSamples &samples )
{
	return std::any_of( samples.curve[0].begin(), samples.curve[0].end(), []( const ValueRange &range ) { return IsNegativeZero( range.low ); } );
}

static GraphSamples Negate( GraphSamples samples )
{
	for ( std::vector< ValueRange > &curve : samples.curve )
	{
		for ( ValueRange &range : curve )
			range = { -range.high, -range.low };
	}
	return samples;
}

/*
False when the graph has too few samples or impossible ones.
*/
static bool HasOnlyNumbers( const GraphSamples &samples )
{
	constexpr float HIGHEST = 1e30f;
	return std::all_of( samples.curve, samples.curve + samples.CurveCount(), []( const std::vector< ValueRange > &curve )
	{
		const auto isNumber = []( const ValueRange &range ) { return range.low >= -HIGHEST && range.high <= HIGHEST; };
		return curve.size() >= 2 && std::all_of( curve.begin(), curve.end(), isNumber );
	} );
}

static bool HasOnlyZeros( const GraphSamples &samples )
{
	return std::all_of( samples.curve, samples.curve + samples.CurveCount(), []( const std::vector< ValueRange > &curve )
	{
		return std::all_of( curve.begin(), curve.end(), []( const ValueRange &range ) { return range.low <= 0.0f && range.high >= 0.0f; } );
	} );
}

using FitFunction = bool ( * )( const GraphSamples &, GraphFit & );

static bool CalculateGraph( const GraphSamples &samples, FitFunction fitNumbers, GraphFit &fit )
{
	if ( !HasOnlyNumbers( samples ) )
		return false;
	if ( HasOnlyZeros( samples ) )
	{
		FitZeros( samples, fit );
		return true;
	}
	if ( !HasNegativeScale( samples ) )
		return fitNumbers( samples, fit );
	const bool isFitted = fitNumbers( Negate( samples ), fit );
	fit.scale = -fit.scale;
	return isFitted;
}

const GraphFit *FitGraph( const GraphSamples &samples )
{
	static KnownResults< std::optional< GraphFit > > known;
	ResultKey key;
	key.Add( samples.scaleRule );
	key.Add( samples.lowest );
	key.Add( samples.highest );
	key.Add( samples.window );
	key.Add( samples.isDoubtful );
	key.Add( samples.curve[0] );
	key.Add( samples.curve[1] );
	const std::optional< GraphFit > &result = known.Get( key, [&]
	{
		GraphFit fit;
		return CalculateGraph( samples, FitNumbers, fit ) ? std::optional( std::move( fit ) ) : std::nullopt;
	} );
	return result ? &*result : nullptr;
}

bool FitGraphAtSamples( const GraphSamples &samples, GraphFit &fit )
{
	return CalculateGraph( samples, FitAtSamples, fit );
}

}
