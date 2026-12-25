/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#ifndef SCRIPT_STRING_NODES_H
#define SCRIPT_STRING_NODES_H

#include <cstddef>
#include <string_view>

/*
The memory of the linker for script strings has nodes of a fixed size. A string takes one or more of them, with four bytes for its users
and its length. The string table of a fastfile is sorted by the numbers of the nodes.
*/
#ifdef GAME_COD5
constexpr size_t SCRIPT_STRING_NODE_SIZE = 32;
#else
constexpr size_t SCRIPT_STRING_NODE_SIZE = 64;
#endif

inline size_t CountStringNodes( std::string_view string )
{
	return ( 4 + string.size() + SCRIPT_STRING_NODE_SIZE ) / SCRIPT_STRING_NODE_SIZE;
}

#endif
