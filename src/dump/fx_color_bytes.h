/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#ifndef DUMP_FX_COLOR_BYTES_H
#define DUMP_FX_COLOR_BYTES_H

#include "dump/fx_curve_runs.h"

/*
Colors are numbers between 0 and 1 in the editor and bytes in the fastfile.
*/
namespace fx_curve
{

using ColorBytes = std::array< unsigned char, 3 >;		// red, green and blue

// the byte that the linker stores for a color component
int ColorByte( float value );

// all values that become a byte
ValueRange ColorRange( unsigned char byteValue );

}

#endif
