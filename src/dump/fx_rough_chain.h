/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#ifndef DUMP_FX_ROUGH_CHAIN_H
#define DUMP_FX_ROUGH_CHAIN_H

#include "dump/fx_key_finder.h"

/*
Chooses keys for samples that are only known roughly, like the bytes of a color. A line through many such samples has little
freedom, but every value on it could lie anywhere in a wide range. So this part calculates for all keys, from the last one to
the first, with which values the rest of the curve is still possible.
*/
namespace fx_curve
{

class RoughChain
{
public:
	using Times = std::vector< float >;

	explicit RoughChain( const KeyFinder &finder ) : m_finder( finder ) {}

	// places for all keys of a joint, spread over the time between the runs
	std::vector< Times > ListTimes( size_t joint, Joint kind, int count ) const;

	/*
	Takes one of the given times for every key. The first and the last list have one time each.
	*/
	bool Solve( const std::vector< Times > &times, std::vector< Key > &keys ) const;

private:
	using Values = std::array< Interval, MAX_DIMENSIONS >;

	struct Step
	{
		float time;
		Values values;			// with these the rest of the curve is possible
		int cost;
		int next;				// step of the next key
	};

	using Steps = std::vector< Step >;

	Interval CornerTimes( size_t joint ) const;
	std::vector< Interval > KeyIntervals( size_t joint, Joint kind ) const;
	Times SpreadTimes( const Interval &interval, int count ) const;
	Values AllowedValues( float time ) const;
	LineFan LinesBetween( float time, const Interval &values, const Step &next, int dimension ) const;

	// All lines from the samples behind a time to the next key. Many places of a key have the same samples behind them.
	struct SampleLines
	{
		int firstSample = -1;
		std::array< LineFan, MAX_DIMENSIONS > lines;
	};

	void FindSampleLines( int firstSample, const Step &next, SampleLines &lines ) const;
	bool ValuesBefore( const Step &next, float time, SampleLines &lines, Values &values ) const;
	bool FindSteps( const Times &times, const Steps &next, Steps &steps ) const;
	int CostOf( const Values &values, const Values &next ) const;
	float ChooseValue( const Interval &values ) const;
	float ChooseMiddleValue( const Interval &values, float time, const Step *next, int dimension ) const;
	bool FollowSteps( const std::vector< Steps > &steps, std::vector< Key > &keys ) const;

	const KeyFinder &m_finder;
};

}

#endif
