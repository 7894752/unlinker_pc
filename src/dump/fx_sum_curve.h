/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#ifndef DUMP_FX_SUM_CURVE_H
#define DUMP_FX_SUM_CURVE_H

#include "dump/fx_curve_runs.h"

/*
The sum of two graphs has the rounding errors of both, so no single curve with short numbers gives its samples. When the two graphs are
not found, this part looks for a curve with few keys that can lie anywhere and need all digits of a float.
*/
namespace fx_curve
{

// Every sample needs a float that gives it. False when no curve is found.
bool FindCurveOfSum( const CurveSamples &samples, Curve &curve );

}

#endif
