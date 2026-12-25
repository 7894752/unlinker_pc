/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#include "moved_entries.h"

#include <algorithm>

// The entries that stay are the longest sequence with rising places.
std::vector< size_t > FindMovedEntries( const std::vector< uint32_t > &places )
{
	constexpr size_t NONE = SIZE_MAX;
	std::vector< size_t > lastEntries;		// of the sequences with one entry, two entries and so on: the one with the lowest place
	std::vector< size_t > previous( places.size(), NONE );
	for ( size_t entry = 0; entry < places.size(); ++entry )
	{
		const auto last = std::ranges::upper_bound( lastEntries, places[entry], {}, [&]( size_t other ) { return places[other]; } );
		if ( last != lastEntries.begin() )
			previous[entry] = *( last - 1 );
		if ( last == lastEntries.end() )
			lastEntries.push_back( entry );
		else
			*last = entry;
	}

	std::vector< bool > stays( places.size() );
	for ( size_t entry = lastEntries.empty() ? NONE : lastEntries.back(); entry != NONE; entry = previous[entry] )
		stays[entry] = true;
	std::vector< size_t > moved;
	for ( size_t entry = 0; entry < places.size(); ++entry )
	{
		if ( !stays[entry] )
			moved.push_back( entry );
	}
	return moved;
}
