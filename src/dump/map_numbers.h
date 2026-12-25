/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#ifndef MAP_NUMBERS_H
#define MAP_NUMBERS_H

#include <cstdint>
#include <functional>
#include <string>
#include <vector>

/*
The map compiler and the console write numbers with "%g", that is with six significant digits at most. A number that the linker
calculated from such a text is recovered by trying the texts near the calculated value.
*/
namespace map_dump
{

// The numbers within `error` of `value` that "%g" can have written, the nearest first. At most `maxSteps` on each side.
std::vector< float > DecimalsNear( double value, double error, int maxSteps );

// The number nearest to `value` that "%g" can have written
float NearestDecimal( double value );

// The number with the fewest digits near `value` that passes the test. If there is none, the nearest one with six digits.
float ShortestDecimal( double value, const std::function< bool( float ) > &isRight );

// Number of representable floats between two values. +0 and -0 are neighbors.
int64_t FloatDistance( float a, float b );
int64_t VectorDistance( const float a[3], const float b[3] );

// The text of the map compiler if it gives the same number back, otherwise with as many digits as necessary.
std::string FormatNumber( float value );
std::string FormatVector( const float vector[3] );

// False if every component is +0, the value of a key that is absent. The sign of a zero counts, it can change the sign of a result.
bool IsVectorSet( const float vector[3] );

bool IsFinite( const float *values, int count );

}

#endif
