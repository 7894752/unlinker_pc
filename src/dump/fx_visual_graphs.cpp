/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#include "engine.h"
#include "dump/binary_util.h"
#include "dump/fx_color_graphs.h"
#include "dump/fx_interval_fit.h"
#include "dump/fx_visual_graphs.h"

#include <algorithm>
#include <cmath>
#include <functional>
#include <list>
#include <utility>

namespace fx_curve
{

namespace
{
	constexpr int FX_ELEM_NONUNIFORM_SCALE = 0x10000000;

	/*
	One graph together with what is needed to move its keys later.
	*/
	struct FittedGraph
	{
		RandomGraph *target;
		GraphSamples samples;
		GraphFit fit;
	};

	class VisualRecovery
	{
	public:
		VisualRecovery( const FxElemDef &elem, VisualGraphs &graphs ) : m_elem( elem ), m_graphs( graphs ) {}

		void ChooseGraphs();
		void Recover();

	private:
		int SampleCount() const { return m_elem.visStateIntervalCount + 1; }
		const FxElemVisualState &State( int sample, int curve ) const { return curve ? m_elem.visSamples[sample].amplitude : m_elem.visSamples[sample].base; }

		bool HasOnlyNumbers() const;
		void RecoverNumbers( RandomGraph &target, const ScaleRule &rule, const EditorWindow &window, const std::function< float( const FxElemVisualState & ) > &value );
		void RecoverColors();
		IntervalFit PrepareIntervalFit( ColorGraphs &colors );
		bool MoveKeys( ColorGraphs &colors ) { return PrepareIntervalFit( colors ).MoveKeys(); }
		bool ChangeLayouts( ColorGraphs &colors ) { return PrepareIntervalFit( colors ).ChangeLayouts(); }
		bool PutKeysAtSamples( ColorGraphs &colors );
		bool CanBeInvisible() const;
		bool UseWhereNecessary( const std::vector< GraphFit * > &fits, std::vector< GraphFit > others ) const;
		const ColorGraphs &ChooseColors();

		const FxElemDef &m_elem;
		VisualGraphs &m_graphs;
		std::list< FittedGraph > m_numbers;
		std::vector< ColorGraphs > m_colors;		// the best ones first, a single one without curves when the element has no color
	};

	/*
	Which graphs an element has depends on its type.
	*/
	void VisualRecovery::ChooseGraphs()
	{
		const bool isSprite = m_elem.elemType <= FX_ELEM_TYPE_TRAIL;
		const bool isCloud = m_elem.elemType == FX_ELEM_TYPE_CLOUD;
		const bool isFlat = m_elem.elemType == FX_ELEM_TYPE_SPOT_LIGHT || m_elem.elemType == FX_ELEM_TYPE_DECAL;
		const bool isLight = m_elem.elemType == FX_ELEM_TYPE_OMNI_LIGHT;
		const bool isLong = m_elem.elemType == FX_ELEM_TYPE_TAIL
#ifdef GAME_COD5
			|| m_elem.elemType == FX_ELEM_TYPE_LINE
#endif
			;
		m_graphs.color.isUsed = m_graphs.alpha.isUsed = m_graphs.size[0].isUsed = isSprite || isCloud || isFlat || isLight;
		m_graphs.size[1].isUsed = isCloud || isLong || ( isSprite && ( m_elem.flags & FX_ELEM_NONUNIFORM_SCALE ) );
		m_graphs.scale.isUsed = isCloud || m_elem.elemType == FX_ELEM_TYPE_MODEL || m_elem.elemType == FX_ELEM_TYPE_SOUND;
		m_graphs.rotation.isUsed = isSprite || isFlat;
	}

	bool VisualRecovery::HasOnlyNumbers() const
	{
		for ( int i = 0; i < SampleCount(); ++i )
		{
			for ( const FxElemVisualState &state : { State( i, 0 ), State( i, 1 ) } )
			{
				if ( !std::isfinite( state.rotationDelta ) || !std::isfinite( state.size[0] ) || !std::isfinite( state.size[1] ) || !std::isfinite( state.scale ) )
					return false;
			}
		}
		return true;
	}

	void VisualRecovery::RecoverNumbers( RandomGraph &target, const ScaleRule &rule, const EditorWindow &window, const std::function< float( const FxElemVisualState & ) > &value )
	{
		if ( !target.isUsed )
			return;
		for ( int i = 0; i < SampleCount(); ++i )
		{
			const float amplitude = value( State( i, 1 ) );
			target.isRandom = target.isRandom || amplitude != 0.0f || IsNegativeZero( amplitude );
		}

		GraphSamples samples( rule, window );
		for ( int i = 0; i < SampleCount(); ++i )
		{
			const float base = value( State( i, 0 ) );
			samples.curve[0].push_back( { base, base } );
			if ( target.isRandom )
				samples.curve[1].push_back( SecondEnd( base, value( State( i, 1 ) ) ) );
		}
		if ( const GraphFit *fit = FitGraph( samples ) )
			m_numbers.push_back( { &target, std::move( samples ), *fit } );
	}

	void VisualRecovery::RecoverColors()
	{
		if ( !m_graphs.color.isUsed )
		{
			m_colors.resize( 1 );
			return;
		}
		StoredColors stored;
		for ( int curve = 0; curve < 2; ++curve )
		{
			for ( int i = 0; i < SampleCount(); ++i )
				stored.curve[curve].push_back( std::to_array( State( i, curve ).color ) );
		}
		m_colors = FindColorGraphs( stored );
	}

	bool HasOneSign( const Curve &curve )
	{
		const auto isNegative = []( const Key &key ) { return key.value[0] < 0.0f; };
		const size_t negativeKeys = std::count_if( curve.keys.begin(), curve.keys.end(), isNegative );
		return negativeKeys == 0 || negativeKeys == curve.keys.size();
	}

	IntervalFit VisualRecovery::PrepareIntervalFit( ColorGraphs &colors )
	{
		IntervalFit intervals( m_elem.visStateIntervalCount, MaxIntervalCount( m_elem ) );
		const auto add = [&]( GraphFit &fit )
		{
			for ( int curve = 0; curve < fit.curveCount; ++curve )
				intervals.Add( fit.curve[curve] );
		};
		add( colors.alpha );
		if ( colors.isInvisible )
			intervals.AddUnused( colors.color.curve[0].curve );
		else
			add( colors.color );
		for ( FittedGraph &fitted : m_numbers )
		{
			if ( fitted.fit.scale != 0.0f )
			{
				add( fitted.fit );
				continue;
			}
			Curve &first = fitted.fit.curve[0].curve;
			if ( HasOneSign( first ) )
				intervals.AddUnused( first );
			else
				intervals.AddFixed( first );
			if ( fitted.fit.curveCount == 2 )
				intervals.AddFixed( fitted.fit.curve[1].curve );
		}
		return intervals;
	}

	/*
	Puts other curves in the place of the present ones when they make the linker take the stored number of intervals. Graphs that make
	no difference stay as they are.
	*/
	bool VisualRecovery::UseWhereNecessary( const std::vector< GraphFit * > &fits, std::vector< GraphFit > others ) const
	{
		const auto hasStoredCount = [&]
		{
			const int maxCount = MaxIntervalCount( m_elem );
			ErrorProfile errors = {};
			for ( const GraphFit *fit : fits )
			{
				for ( int curve = 0; curve < fit->curveCount; ++curve )
					KeepLargerErrors( errors, MeasureErrors( fit->curve[curve].curve, maxCount ) );
			}
			return ChooseIntervalCount( errors, maxCount ) == m_elem.visStateIntervalCount;
		};
		const auto swap = [&]( size_t graph ) { std::swap( *fits[graph], others[graph] ); };
		for ( size_t graph = 0; graph < fits.size(); ++graph )
			swap( graph );
		const bool isRight = hasStoredCount();
		for ( size_t graph = 0; graph < fits.size(); ++graph )
		{
			swap( graph );
			if ( isRight && !hasStoredCount() )
				swap( graph );
		}
		return isRight;
	}

	/*
	The same curve with keys at all samples. The linker does not always calculate exactly the value of a key at its time; then the
	curve stays as it is.
	*/
	static void AddKeysAtSamples( Curve &curve, int intervalCount )
	{
		Curve changed = { curve.dimensions, {} };
		for ( int sample = 0; sample <= intervalCount; ++sample )
		{
			Key &key = changed.keys.emplace_back();
			key.time = SampleTime( sample, intervalCount );
			Evaluate( curve, key.time, key.value );
		}
		const auto isExact = [&]( const Key &key )
		{
			float value[MAX_DIMENSIONS];
			Evaluate( changed, key.time, value );
			return std::equal( value, value + changed.dimensions, key.value, HasSameBits );
		};
		if ( std::all_of( changed.keys.begin(), changed.keys.end(), isExact ) )
			curve = std::move( changed );
	}

	/*
	Keys at the samples leave no error at the stored number of intervals. The first way needs fewer keys, and its values fill the
	editor window, which shows the linker the largest errors at all other numbers. The second way keeps the values of the curves.
	*/
	bool VisualRecovery::PutKeysAtSamples( ColorGraphs &colors )
	{
		std::vector< GraphFit * > fits = { &colors.color, &colors.alpha };
		std::vector< GraphFit > fewKeys = { colors.color, colors.alpha };
		for ( GraphFit &fit : fewKeys )
		{
			for ( CurveFit &curve : fit.curve )
			{
				if ( !curve.samples.ranges.empty() )
					KeysAtSamples( curve.samples, curve.curve );
			}
		}
		for ( FittedGraph &fitted : m_numbers )
		{
			GraphFit found;
			const bool isFound = fitted.fit.scale != 0.0f && FitGraphAtSamples( fitted.samples, found );
			fits.push_back( &fitted.fit );
			fewKeys.push_back( isFound ? std::move( found ) : fitted.fit );
		}
		if ( UseWhereNecessary( fits, std::move( fewKeys ) ) )
			return true;

		std::vector< GraphFit > allKeys;
		for ( const GraphFit *fit : fits )
		{
			GraphFit &changed = allKeys.emplace_back( *fit );
			for ( int curve = 0; curve < changed.curveCount; ++curve )
				AddKeysAtSamples( changed.curve[curve].curve, m_elem.visStateIntervalCount );
		}
		return UseWhereNecessary( fits, std::move( allKeys ) );
	}

	// Black with an alpha of 1 is also what the linker stores when it multiplies a color with an alpha of 0.
	bool VisualRecovery::CanBeInvisible() const
	{
		const auto isBlack = []( const FxElemVisualState &state ) { return state.color[0] == 0 && state.color[1] == 0 && state.color[2] == 0 && state.color[3] == 255; };
		for ( int i = 0; i < SampleCount(); ++i )
		{
			if ( !isBlack( State( i, 0 ) ) || !isBlack( State( i, 1 ) ) )
				return false;
		}
		return m_graphs.color.isUsed;
	}

	/*
	The linker chooses the number of intervals from the places of all keys. Small changes of the best curves come first. The keys of a color
	that nobody sees come last.
	*/
	const ColorGraphs &VisualRecovery::ChooseColors()
	{
		if ( m_elem.visStateIntervalCount <= MaxIntervalCount( m_elem ) )
		{
			for ( const auto change : { &VisualRecovery::MoveKeys, &VisualRecovery::ChangeLayouts, &VisualRecovery::PutKeysAtSamples } )
			{
				for ( ColorGraphs &colors : m_colors )
				{
					if ( ( this->*change )( colors ) )
						return colors;
				}
			}
			ColorGraphs invisible = InvisibleColorGraphs();
			if ( CanBeInvisible() && MoveKeys( invisible ) )
				return m_colors.emplace_back( std::move( invisible ) );
		}
		return m_colors.front();
	}

	/*
	Elements without samples keep the graphs that the editor starts with, and so do those of a damaged file with more samples than the
	linker ever takes.
	*/
	void VisualRecovery::Recover()
	{
		if ( !m_elem.visSamples || m_elem.visStateIntervalCount == 0 || m_elem.visStateIntervalCount > MAX_INTERVALS || !HasOnlyNumbers() )
			return;
		RecoverColors();
		RecoverNumbers( m_graphs.size[0], SIZE_RULE, EditorWindow::Size(), []( const FxElemVisualState &state ) { return state.size[0]; } );
		RecoverNumbers( m_graphs.size[1], SIZE_RULE, EditorWindow::Size(), []( const FxElemVisualState &state ) { return state.size[1]; } );
		RecoverNumbers( m_graphs.scale, {}, EditorWindow::Size(), []( const FxElemVisualState &state ) { return state.scale; } );
		RecoverNumbers( m_graphs.rotation, RotationRule( m_elem.visStateIntervalCount ), EditorWindow::Rotation(), []( const FxElemVisualState &state ) { return state.rotationDelta; } );

		const ColorGraphs &colors = ChooseColors();
		if ( m_graphs.color.isUsed )
		{
			m_graphs.isColorTimesAlpha = colors.isProduct;
			m_graphs.color = { colors.color.MakeGraph(), true, colors.color.curveCount == 2 };
			m_graphs.alpha = { colors.alpha.MakeGraph(), true, colors.alpha.curveCount == 2 };
		}
		for ( FittedGraph &fitted : m_numbers )
			fitted.target->graph = fitted.fit.MakeGraph();
	}
}

VisualGraphs RecoverVisualGraphs( const FxElemDef &elem )
{
	VisualGraphs graphs;
	graphs.color.graph.scale = graphs.alpha.graph.scale = 1.0f;
	VisualRecovery recovery( elem, graphs );
	recovery.ChooseGraphs();
	recovery.Recover();
	CompleteGraph( graphs.color.graph, 3, 1.0f, 0.0f );
	CompleteGraph( graphs.rotation.graph, 1, 0.0f, 0.0f );
	for ( RandomGraph *graph : { &graphs.alpha, &graphs.size[0], &graphs.size[1], &graphs.scale } )
		CompleteGraph( graph->graph, 1, 1.0f, 0.0f );
	return graphs;
}

}
