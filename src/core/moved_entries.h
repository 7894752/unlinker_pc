/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#ifndef MOVED_ENTRIES_H
#define MOVED_ENTRIES_H

#include <cstddef>
#include <cstdint>
#include <vector>

// The entries of a list have the given places in another one. Returns as few of them as possible, so that the others have the same order in
// both lists.
std::vector< size_t > FindMovedEntries( const std::vector< uint32_t > &places );

#endif
