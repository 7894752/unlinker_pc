/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#ifndef DUMP_FX_KEY_FINDER_H
#define DUMP_FX_KEY_FINDER_H

#include "dump/fx_curve_runs.h"

/*
Lists the numbers a key can have when the runs next to it are known. The curves were drawn or typed with numbers of at most six
digits, and usually only one such number is close enough to the place where the lines of two runs meet.
*/
namespace fx_curve
{

struct Candidate
{
	Key key;
	int digits;			// how long its numbers are
};

using Candidates = std::vector< Candidate >;

constexpr float COST_OF_DETOUR = 400.0f;		// digits that a change over the whole range of values is worth

class KeyFinder
{
public:
	KeyFinder( const CurveSamples &samples, const RunLayout &layout );

	using ValueIntervals = std::array< Interval, MAX_DIMENSIONS >;

	const CurveSamples &Samples() const { return m_samples; }
	const SampleIntervals &Intervals() const { return m_intervals; }
	const RunLayout &Layout() const { return m_layout; }
	size_t JointCount() const { return m_layout.runs.size() + 1; }
	bool IsEnd( size_t joint ) const { return joint == 0 || joint == m_layout.runs.size(); }
	bool HasLines() const;

	float Time( int sample ) const { return SampleTime( sample, m_samples.IntervalCount() ); }
	int FirstSampleBehind( float time ) const;

	// bytes leave much more freedom than rounded numbers
	bool HasRoughSamples() const { return m_hasRoughSamples; }

	// times between the samples of the two runs that belong to a joint
	Interval Gap( size_t joint ) const;

	// lines of the runs before and behind a joint; at the ends of the curve both are the same
	const RunLines &LineBefore( size_t joint ) const { return m_lines[joint == 0 ? 0 : joint - 1]; }
	const RunLines &LineBehind( size_t joint ) const { return m_lines[joint == m_lines.size() ? joint - 1 : joint]; }
	RunLines LineThroughSample( const Key &key, int sample ) const;

	// how long the numbers are; those of the editor window are the best ones
	int TimeDigits( float time ) const;
	int KeyDigits( const Key &key ) const;

	void AddKeyOnLine( const RunLines &line, float time, Candidates &candidates ) const;
	void AddKeysOnLine( const RunLines &line, const Interval &times, size_t limit, Candidates &candidates ) const;

	// only keys that lie on the pixels of the editor window
	void AddPixelsOnLine( const RunLines &line, const Interval &times, Candidates &candidates ) const;

	// keys where the lines of two runs meet
	void AddMeetings( const RunLines &a, const RunLines &b, const Interval &times, size_t limit, Candidates &candidates ) const;

	// keys at the time of a sample
	void AddSample( int sample, Candidates &candidates ) const;

	// leaves only values with which the line from another key gives all samples up to the given time
	void NarrowValuesBehind( const Key &previous, float time, ValueIntervals &values ) const;

	// does the line between two keys give all samples behind the first and up to the second key?
	bool Reproduces( const Key &from, const Key &to ) const;
	bool Reproduces( const Key &from, const Key &to, int dimension ) const;

private:
	static constexpr int MAX_NUMBERS = 4;

	struct Numbers						// what could be typed for one value
	{
		int count = 0;
		float value[MAX_NUMBERS];
		int digits[MAX_NUMBERS];

		void Add( float newValue, int newDigits );
	};

	Numbers ListNumbers( const Interval &allowed ) const;
	void AddKeys( float time, const ValueIntervals &values, Candidates &candidates ) const;

	const CurveSamples &m_samples;
	SampleIntervals m_intervals;
	RunLayout m_layout;
	std::vector< RunLines > m_lines;
	bool m_hasRoughSamples;
};

}

#endif
