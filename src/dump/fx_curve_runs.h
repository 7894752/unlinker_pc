/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#ifndef DUMP_FX_CURVE_RUNS_H
#define DUMP_FX_CURVE_RUNS_H

#include "dump/fx_curve.h"
#include "dump/fx_editor_numbers.h"
#include "dump/fx_line_fan.h"

#include <array>
#include <vector>

/*
A curve consists of straight lines, so its samples fall into runs that lie on one line each. Between two runs there were keys of
the editor. This part finds the runs, fx_curve_keys.h calculates the keys.
*/
namespace fx_curve
{

/*
The values a sample may have, both ends included. Random ranges are stored as rounded differences and colors as bytes, so
several values can lead to the same stored number.
*/
struct ValueRange
{
	float low;
	float high;
};

/*
Rounding to float explains no more than this; bytes leave much more freedom.
*/
constexpr double EXACT_LENGTH = 1e-4;

inline bool IsRough( const ValueRange &range )
{
	return range.high - range.low > EXACT_LENGTH;
}

/*
What is known about one curve: the range of every sample in every dimension, and the values the editor allows.
*/
struct CurveSamples
{
	int dimensions = 1;
	float lowest = 0.0f;
	float highest = 1.0f;
	const EditorWindow *window = &EditorWindow::None();
	bool hasOnlyPixels = false;			// no other numbers than those of the window
	std::vector< std::array< ValueRange, MAX_DIMENSIONS > > ranges;

	int IntervalCount() const { return static_cast< int >( ranges.size() ) - 1; }
};

/*
The same ranges before the last rounding to float, one list for every dimension. Rough samples can be made smaller at both ends.
*/
using SampleIntervals = std::array< std::vector< Interval >, MAX_DIMENSIONS >;

SampleIntervals IntervalsBeforeRounding( const CurveSamples &samples, double distance = 0.0 );

/*
How a run of samples is connected with the run before it.
*/
enum class Joint
{
	NONE,			// nothing before the first run or behind the last one
	CORNER,			// one key where both lines meet
	BRIDGE,			// a key on each line and no sample between them
	LONE_SAMPLE,	// a key on each line and one sample between them
	LONE_KEY,		// a key on each line and another one at the sample between them
	LONE_PAIR		// a key on each line and two samples between them, with a third key between these samples
};

/*
Number of samples between two runs.
*/
constexpr int LoneSamples( Joint joint )
{
	return joint == Joint::LONE_PAIR ? 2 : joint == Joint::LONE_SAMPLE || joint == Joint::LONE_KEY ? 1 : 0;
}

/*
Number of keys between two runs.
*/
constexpr size_t JointKeyCount( Joint joint )
{
	return joint == Joint::NONE ? 0 : joint == Joint::CORNER ? 1 : joint == Joint::BRIDGE || joint == Joint::LONE_SAMPLE ? 2 : 3;
}

struct Run
{
	int first;
	int last;
	Joint joint;

	bool operator==( const Run & ) const = default;
};

/*
The first and the last sample are always keys. Joints with lone samples at the ends of the curve have no key before the first or
behind the last sample.
*/
struct RunLayout
{
	std::vector< Run > runs;
	Joint end = Joint::NONE;

	Joint At( size_t joint ) const { return joint < runs.size() ? runs[joint].joint : end; }
	size_t KeyCount() const;
	bool operator==( const RunLayout & ) const = default;
};

/*
The ways to divide the samples into runs, those first that need the fewest keys and have the longest runs: only the best one, those
that need the same number of keys, or those that need at most one key more.
*/
RunLayout FindRuns( const SampleIntervals &intervals, int dimensions );
std::vector< RunLayout > FindSimplestLayouts( const SampleIntervals &intervals, int dimensions, size_t maxCount );
std::vector< RunLayout > FindMoreLayouts( const SampleIntervals &intervals, int dimensions, size_t maxCount );

/*
All lines through the samples of a run, in every dimension.
*/
struct RunLines
{
	int dimensions = 1;
	std::array< LineFan, MAX_DIMENSIONS > fan;

	RunLines( const SampleIntervals &intervals, int dimensions, int first, int last );

	bool IsEmpty() const;

	// the times at which the lines of two runs can meet
	Interval MeetingTimes( const RunLines &other, const Interval &times ) const;
};

}

#endif
