/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#ifndef SURFACE_TYPES_H
#define SURFACE_TYPES_H

#include "engine.h"

#include <iterator>

// The names of the surface types in the files of weapons and impact effects
inline constexpr const char *SURFACE_TYPE_NAMES[] =
{
	"default", "bark", "brick", "carpet", "cloth", "concrete", "dirt", "flesh", "foliage", "glass",
	"grass", "gravel", "ice", "metal", "mud", "paper", "plaster", "rock", "sand", "snow",
	"water", "wood", "asphalt", "ceramic", "plastic", "rubber", "cushion", "fruit", "paintedmetal",
#ifdef GAME_COD5
	"player", "tallgrass",
#endif
};
static_assert( std::size( SURFACE_TYPE_NAMES ) == SURF_TYPECOUNT );

#endif
