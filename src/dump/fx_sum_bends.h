/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#ifndef DUMP_FX_SUM_BENDS_H
#define DUMP_FX_SUM_BENDS_H

#include "dump/fx_speed_sum.h"

/*
Where the sum of two graphs bends, one of them has a key. Mostly one graph has nearly all of these keys and the other one is a
straight line. Keys that were set with the mouse lie on the pixels of the editor window, so the value of a graph changes by whole
pixels from key to key. Few scales allow that for all bends, whatever the other graph looks like.
*/
namespace fx_curve
{

struct Bend
{
	size_t run;					// the first one behind the bend
	float time;					// a pixel of the editor window
	double speed;				// of the sum
	double slopeChange;
	double speedError;			// largest ones
	double slopeError;
};

struct SumBends
{
	double startSpeed;
	double endSpeed;
	double tolerance;
	RunLayout layout;			// of a single graph with the same bends
	std::vector< Bend > bends;	// only those whose time is certain
	bool isBehindStart;			// the bends before these ones do not count, the sum is a line from the start to the first one

	bool AreAllCertain() const { return layout.KeyCount() == bends.size() + 2; }

	// how far a speed is above the line between both ends
	double Deviation( double time, double speed ) const { return speed - startSpeed - ( endSpeed - startSpeed ) * time; }
};

/*
The bends of a sum. Often a graph changes fast at the start, so the first bends lie between two samples and their times are not
certain. When there are certain ones behind them, a second list has only these.
*/
std::vector< SumBends > FindBends( const SpeedSum &sum );

// the speeds at the ends of a single graph and at its bends whose times are certain
std::vector< Interval > FindKeySpeeds( const std::vector< ValueRange > &speeds );

/*
A key whose value is the difference to the value at the start, in pixels.
*/
struct PixelKey
{
	float time;
	int rise;
};

/*
A graph that can have most of the bends.
*/
struct BentGraph
{
	const SumBends *sum;
	float scale;
	int rise;							// from the start to the end
	double accidents;					// how many wrong graphs with this scale are possible as well, on average
	std::vector< Bend > otherBends;		// those that belong to the other graph

	// the rise of the graph that belongs to a speed of the sum
	double RiseAt( double time, double speed ) const;

	// its error when the speed has a certain error
	double RiseErrorAt( double time, double speedError ) const;

	// does it have the bend before a run?
	bool HasBendBefore( size_t run ) const;

	bool AreKeysCertain() const { return sum->isBehindStart || sum->AreAllCertain(); }
	std::vector< PixelKey > ListKeys() const;

private:
	bool IsOther( const Bend &bend ) const;
};

/*
Between two values that differ by some pixels, a line has also climbed a part of a pixel at the time of a bend. This table finds
the differences that give a certain part.
*/
class RiseTable
{
public:
	explicit RiseTable( double time );

	template< typename Visitor >
	void Visit( double part, double tolerance, Visitor visit ) const;

private:
	static constexpr int SECTIONS = 2 * HEIGHT_OF_VELOCITIES + 1;	// as many as there are differences

	struct Entry
	{
		double part;
		int rise;
	};

	std::vector< Entry > m_entries;		// those of the first section first
	std::vector< int > m_starts;		// the first entry of every section and the end
};

/*
Finds all graphs that are possible as the bent one. A graph with two bends already says something about its scale.
*/
constexpr size_t TELLING_BENDS = 2;

// a graph without bends can have every rise
constexpr double ACCIDENTS_OF_STRAIGHT_GRAPH = 2.0 * HEIGHT_OF_VELOCITIES;

class BentGraphSearch
{
public:
	explicit BentGraphSearch( const SumBends &sum );

	size_t BendCount() const { return m_sum.bends.size(); }

	// those with at least so many bends, which must be one or more; they refer to this object
	std::vector< BentGraph > Find( float scale, size_t minBends ) const;

	// For every common scale the graph with the fewest accidents. Nothing changes for scales without a graph.
	void CountAccidents( size_t minBends, std::vector< double > &accidents ) const;

private:
	// The part of a rise that comes from the sum, and its error, both for the scale 1.
	struct OwnBend
	{
		size_t bend;
		double time;
		double rise;
		double error;
	};

	// Which bends belong to the other graph.
	struct Combination
	{
		std::vector< size_t > otherBends;
		std::vector< OwnBend > ownBends;	// the most exact one first
		double largestFactor;				// 1 / scale; with a larger one the graph does not fit into the editor window
	};

	size_t MaxOtherBends( size_t minBends ) const;
	void Calculate( Combination &combination ) const;
	double CountAccidents( const Combination &combination, double factor ) const;

	template< typename Visitor >
	void VisitCombinations( size_t maxOtherBends, Combination &combination, Visitor visit ) const;

	template< typename Visitor >
	void VisitRises( const Combination &combination, double factor, Visitor visit ) const;

	const SumBends m_sum;
	std::vector< RiseTable > m_tables;		// for every bend
};

}

#endif
