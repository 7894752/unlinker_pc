/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#include "engine.h"
#include "dump/fx_color_bytes.h"
#include "dump/fx_interval_fit.h"
#include "dump/fx_linker_samples.h"

#include <cstring>

/*
The linker rounds to float at every assignment and calculates in double precision between them. The code below does the same step
by step; a shorter form of a formula would give other last digits.
*/
namespace fx_curve
{

namespace
{
	constexpr int AXES = 3;
	constexpr int HAS_VELOCITY_LOCAL = 0x01000000;
	constexpr int HAS_VELOCITY_WORLD = 0x02000000;

	float Add( float a, float b )
	{
		return static_cast< float >( static_cast< double >( a ) + b );
	}

	float Subtract( float a, float b )
	{
		return static_cast< float >( static_cast< double >( a ) - b );
	}

	float Average( float a, float b )
	{
		return static_cast< float >( ( static_cast< double >( a ) + b ) * 0.5 );
	}

	bool IsSame( const void *a, const void *b, size_t size )
	{
		return std::memcmp( a, b, size ) == 0;
	}

	/*
	The linker stores no samples when none of the graphs is used.
	*/
	int CountIntervals( const std::vector< const Curve * > &curves, const FxElemDef &elem )
	{
		if ( curves.empty() )
			return 0;
		const int maxCount = MaxIntervalCount( elem );
		ErrorProfile errors = {};
		for ( const Curve *curve : curves )
			KeepLargerErrors( errors, MeasureErrors( *curve, maxCount ) );
		return ChooseIntervalCount( errors, maxCount );
	}

	/*
	The speed in one space.
	*/
	class VelocitySampler
	{
	public:
		VelocitySampler( const VelocityGraphs &graphs, bool isWorld, int intervalCount );

		FxElemVelStateInFrame Next();
		bool HasSpeed() const { return m_hasSpeed; }

	private:
		bool IsRandom( int graph ) const { return m_isUsed[graph] && m_graphs.graph[graph].isRandom; }
		float SampleOf( int graph, int axis, int curve, float time ) const;
		FxElemVec3Range SpeedAt( float time ) const;
		bool IsFar( const float ( &way )[AXES] ) const;

		const VelocityGraphs &m_graphs;
		const int m_intervalCount;
		bool m_isUsed[2];
		double m_smallestWaySquared = 0.0;		// shorter ways do not count as a movement
		bool m_hasSpeed = false;
		int m_sample = 0;
		FxElemVelStateInFrame m_previous = {};
	};

	VelocitySampler::VelocitySampler( const VelocityGraphs &graphs, bool isWorld, int intervalCount )
		: m_graphs( graphs )
		, m_intervalCount( intervalCount )
	{
		constexpr double SMALLEST_WAY = 0.001;
		for ( int i = 0; i < 2; ++i )
		{
			m_isUsed[i] = graphs.graph[i].isWorld == isWorld;
			for ( int axis = 0; axis < AXES && m_isUsed[i]; ++axis )
			{
				const double scale = VelocityRule( intervalCount ).Apply( graphs.graph[i].axis[axis].scale );
				m_smallestWaySquared += scale * scale;
			}
		}
		m_smallestWaySquared *= SMALLEST_WAY * SMALLEST_WAY;
	}

	float VelocitySampler::SampleOf( int graph, int axis, int curve, float time ) const
	{
		const Graph &source = m_graphs.graph[graph].axis[axis];
		return Sample( source.curve[curve], VelocityRule( m_intervalCount ).Apply( source.scale ), time );
	}

	/*
	The first curves are the base of the random range, the second ones its other end. The older rule asks for graph 1 whether graph 0
	is random before it takes back the base.
	*/
	FxElemVec3Range VelocitySampler::SpeedAt( float time ) const
	{
		FxElemVec3Range speed = {};
		for ( int axis = 0; axis < AXES; ++axis )
		{
			float &base = speed.base[axis], &amplitude = speed.amplitude[axis];
			for ( int graph = 0; graph < 2; ++graph )
			{
				if ( !m_isUsed[graph] )
					continue;
				const float first = SampleOf( graph, axis, 0, time );
				base = Add( base, first );
				if ( IsRandom( m_graphs.isBackCompatible ? 0 : graph ) )
					amplitude = Subtract( amplitude, first );
			}
			for ( int graph = 0; graph < 2; ++graph )
			{
				if ( IsRandom( graph ) )
					amplitude = Add( amplitude, SampleOf( graph, axis, 1, time ) );
			}
		}
		return speed;
	}

	bool VelocitySampler::IsFar( const float ( &way )[AXES] ) const
	{
		double squared = 0.0;
		for ( const float distance : way )
			squared += static_cast< double >( distance ) * distance;
		return squared > m_smallestWaySquared;
	}

	FxElemVelStateInFrame VelocitySampler::Next()
	{
		FxElemVelStateInFrame state = { SpeedAt( SampleTime( m_sample, m_intervalCount ) ), {} };
		if ( m_sample > 0 )
		{
			for ( int axis = 0; axis < AXES; ++axis )
			{
				state.totalDelta.base[axis] = Add( Average( m_previous.velocity.base[axis], state.velocity.base[axis] ), m_previous.totalDelta.base[axis] );
				state.totalDelta.amplitude[axis] = Add( Average( m_previous.velocity.amplitude[axis], state.velocity.amplitude[axis] ), m_previous.totalDelta.amplitude[axis] );
			}
			m_hasSpeed = m_hasSpeed || IsFar( state.totalDelta.base ) || IsFar( state.totalDelta.amplitude );
		}
		++m_sample;
		m_previous = state;
		return state;
	}

	void SampleColors( const VisualGraphs &graphs, float time, FxElemVisStateSample &sample )
	{
		for ( int curve = 0; curve < 2; ++curve )
		{
			float color[4];
			Evaluate( graphs.color.graph.curve[graphs.color.isRandom ? curve : 0], time, color );
			Evaluate( graphs.alpha.graph.curve[graphs.alpha.isRandom ? curve : 0], time, &color[3] );
			if ( graphs.isColorTimesAlpha )
			{
				for ( int i = 0; i < 3; ++i )
					color[i] = static_cast< float >( static_cast< double >( color[i] ) * color[3] );
				color[3] = 1.0f;
			}
			unsigned char ( &bytes )[4] = ( curve == 0 ? sample.base : sample.amplitude ).color;
			for ( int i = 0; i < 3; ++i )
				bytes[2 - i] = static_cast< unsigned char >( ColorByte( color[i] ) );
			bytes[3] = static_cast< unsigned char >( ColorByte( color[3] ) );
		}
	}

	void SampleNumber( const RandomGraph &graph, const ScaleRule &rule, float time, float &base, float &amplitude )
	{
		const float factor = rule.Apply( graph.graph.scale );
		base = Sample( graph.graph.curve[0], factor, time );
		if ( graph.isRandom )
			amplitude = Subtract( Sample( graph.graph.curve[1], factor, time ), base );
	}

	/*
	Elements without a graph for the height use the width for both.
	*/
	void SampleSizes( const FxElemDef &elem, const VisualGraphs &graphs, float time, FxElemVisStateSample &sample )
	{
		const bool isSprite = elem.elemType == FX_ELEM_TYPE_SPRITE_BILLBOARD || elem.elemType == FX_ELEM_TYPE_SPRITE_ORIENTED || elem.elemType == FX_ELEM_TYPE_TRAIL;
		if ( graphs.size[0].isUsed )
			SampleNumber( graphs.size[0], SIZE_RULE, time, sample.base.size[0], sample.amplitude.size[0] );
		if ( graphs.size[1].isUsed )
		{
			SampleNumber( graphs.size[1], SIZE_RULE, time, sample.base.size[1], sample.amplitude.size[1] );
		}
		else if ( isSprite )
		{
			sample.base.size[1] = sample.base.size[0];
			sample.amplitude.size[1] = sample.amplitude.size[0];
		}
	}

	/*
	The angle is the sum of the averages of all intervals; unlike the way of a moving element it is rounded only once.
	*/
	float AddRotation( float previousTotal, float previousDelta, float delta )
	{
		return static_cast< float >( ( static_cast< double >( delta ) + previousDelta ) * 0.5 + previousTotal );
	}

	FxElemVisStateSample SampleVisuals( const FxElemDef &elem, const VisualGraphs &graphs, int index, const FxElemVisStateSample &previous )
	{
		constexpr unsigned char WHITE = 255;
		const float time = SampleTime( index, elem.visStateIntervalCount );
		FxElemVisStateSample sample = {};
		if ( graphs.color.isUsed )
		{
			SampleColors( graphs, time, sample );
		}
		else
		{
			std::memset( sample.base.color, WHITE, sizeof( sample.base.color ) );
			std::memset( sample.amplitude.color, WHITE, sizeof( sample.amplitude.color ) );
		}
		SampleSizes( elem, graphs, time, sample );
		if ( graphs.scale.isUsed )
			SampleNumber( graphs.scale, {}, time, sample.base.scale, sample.amplitude.scale );
		if ( graphs.rotation.isUsed )
			SampleNumber( graphs.rotation, RotationRule( elem.visStateIntervalCount ), time, sample.base.rotationDelta, sample.amplitude.rotationDelta );
		if ( graphs.rotation.isUsed && index > 0 )
		{
			sample.base.rotationTotal = AddRotation( previous.base.rotationTotal, previous.base.rotationDelta, sample.base.rotationDelta );
			if ( graphs.rotation.isRandom )
				sample.amplitude.rotationTotal = AddRotation( previous.amplitude.rotationTotal, previous.amplitude.rotationDelta, sample.amplitude.rotationDelta );
		}
		return sample;
	}
}

SampleCheck CheckVelocity( const FxElemDef &elem, const VelocityGraphs &graphs )
{
	if ( !elem.velSamples || elem.velIntervalCount == 0 )
		return {};
	std::vector< const Curve * > curves;
	for ( const VelocityGraph &velocity : graphs.graph )
	{
		for ( const Graph &graph : velocity.axis )
			curves.insert( curves.end(), { &graph.curve[0], &graph.curve[1] } );
	}

	SampleCheck check;
	check.hasCount = CountIntervals( curves, elem ) == elem.velIntervalCount;
	check.hasSamples = true;
	VelocitySampler local( graphs, false, elem.velIntervalCount ), world( graphs, true, elem.velIntervalCount );
	for ( int i = 0; i <= elem.velIntervalCount; ++i )
	{
		const FxElemVelStateSample sample = { local.Next(), world.Next() };
		check.hasSamples = check.hasSamples && IsSame( &sample, &elem.velSamples[i], sizeof( sample ) );
	}
	const int flags = ( local.HasSpeed() ? HAS_VELOCITY_LOCAL : 0 ) | ( world.HasSpeed() ? HAS_VELOCITY_WORLD : 0 );
	check.hasFlags = ( elem.flags & ( HAS_VELOCITY_LOCAL | HAS_VELOCITY_WORLD ) ) == flags;
	return check;
}

SampleCheck CheckVisuals( const FxElemDef &elem, const VisualGraphs &graphs )
{
	std::vector< const Curve * > curves;
	for ( const RandomGraph *graph : { &graphs.color, &graphs.alpha, &graphs.size[0], &graphs.size[1], &graphs.scale, &graphs.rotation } )
	{
		if ( graph->isUsed )
			curves.push_back( &graph->graph.curve[0] );
		if ( graph->isUsed && graph->isRandom )
			curves.push_back( &graph->graph.curve[1] );
	}
	const bool hasSamples = elem.visSamples && elem.visStateIntervalCount > 0;
	SampleCheck check = { hasSamples || curves.empty(), CountIntervals( curves, elem ) == ( hasSamples ? elem.visStateIntervalCount : 0 ), true };
	FxElemVisStateSample sample = {};
	for ( int i = 0; hasSamples && i <= elem.visStateIntervalCount; ++i )
	{
		sample = SampleVisuals( elem, graphs, i, sample );
		check.hasSamples = check.hasSamples && IsSame( &sample, &elem.visSamples[i], sizeof( sample ) );
	}
	return check;
}

}
