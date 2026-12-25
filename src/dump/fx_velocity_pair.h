/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#ifndef DUMP_FX_VELOCITY_PAIR_H
#define DUMP_FX_VELOCITY_PAIR_H

#include "dump/fx_graph_fit.h"
#include "dump/fx_speed_sum.h"

/*
Divides the speeds of one axis into two velocity graphs that belong to the same space.
*/
namespace fx_curve
{

/*
How the amplitude of the sum comes from the second curves.
*/
enum class RandomRule
{
	NONE,						// no graph is random
	BOTH,						// both are random: the second curves add up to the other end of the range
	FIRST,						// only graph 0 is random: the amplitude is the difference between its curves
	FIRST_BACK_COMPATIBLE,		// the same with the older rule: the second curve of graph 0 alone is the other end of the range
	SECOND_BACK_COMPATIBLE		// only graph 1 is random, older rule: its second curve is the amplitude
};

using GraphPair = std::array< GraphFit, 2 >;

// the length of all numbers and the number of keys
int Cost( const GraphPair &graphs );

/*
Two graphs that give the speeds together; null when there are none. At least one of them has a common scale and keys on the pixels
of the editor window.
*/
const GraphPair *FitPair( const SpeedSamples &speeds, RandomRule rule );

// A quick test of the amplitude: can the random graph have a common scale? Always true when both graphs are random.
bool CanHaveRule( const SpeedSamples &speeds, RandomRule rule );

// how many keys a single graph would need for its first or for its second curve without the rounding errors of the sum
size_t CountKeysOfSum( const SpeedSamples &speeds, bool isSecondCurve );

}

#endif
