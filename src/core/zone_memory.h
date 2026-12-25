/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#ifndef ZONE_MEMORY_H
#define ZONE_MEMORY_H

#include <cstddef>

// The memory of one block of a zone. A zone is full of pointers into its blocks, so a block must not move when it grows: its addresses are
// reserved for the largest size
class ZoneMemory
{
public:
	ZoneMemory() = default;
	ZoneMemory( const ZoneMemory & ) = delete;
	ZoneMemory &operator=( const ZoneMemory & ) = delete;
	~ZoneMemory();

	void Reserve( size_t size );
	void Grow( size_t size );		// new memory is filled with zeros

	unsigned char *Data() const { return m_data; }
	bool Contains( const void *ptr ) const;

private:
	unsigned char *m_data = nullptr;
	size_t m_reserved = 0;
	size_t m_size = 0;
};

#endif
