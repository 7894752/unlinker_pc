/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#ifndef DUMP_FX_LINE_FAN_H
#define DUMP_FX_LINE_FAN_H

#include "dump/fx_decimals.h"

#include <vector>

namespace fx_curve
{

/*
All straight lines that pass through the value intervals of some samples. The lines form a convex polygon when each one is
described by its values at two fixed times.
*/
class LineFan
{
public:
	LineFan() = default;
	LineFan( double time0, const Interval &value0, double time1, const Interval &value1 );

	bool IsEmpty() const { return m_corners.empty(); }

	// keeps only the lines that pass through one more interval
	void Restrict( double time, const Interval &value );

	Interval At( double time ) const;

	// value of a line in the middle of all others
	double MiddleAt( double time ) const;

	// the part of the times at which a line of this fan can meet a line of the other one; empty when they never do
	Interval MeetingTimes( const LineFan &other, const Interval &times ) const;

private:
	struct Line
	{
		double value0;
		double value1;
	};

	double Weight( double time ) const { return ( time - m_time0 ) / ( m_time1 - m_time0 ); }
	void CutOff( double weight, double limit, double side );

	double m_time0 = 0.0;
	double m_time1 = 1.0;
	std::vector< Line > m_corners;
};

}

#endif
