/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#ifndef DUMP_FX_HUE_PATH_H
#define DUMP_FX_HUE_PATH_H

#include "dump/fx_product_model.h"

namespace fx_curve
{

/*
Alpha changes how bright a color is, but not its hue. So the samples show between which keys the hue changed evenly, without
anything known about alpha. The colors of the result are as bright as possible.
*/
ColorPath FindHuePath( const std::vector< const std::vector< ColorBytes > * > &products );

}

#endif
