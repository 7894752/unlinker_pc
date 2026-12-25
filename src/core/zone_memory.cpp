/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#include "zone_memory.h"

#include <windows.h>

#include <algorithm>
#include <new>

ZoneMemory::~ZoneMemory()
{
	if ( m_data )
		VirtualFree( m_data, 0, MEM_RELEASE );
}

void ZoneMemory::Reserve( size_t size )
{
	if ( size == 0 )
		return;
	m_data = static_cast< unsigned char * >( VirtualAlloc( nullptr, size, MEM_RESERVE, PAGE_READWRITE ) );
	if ( !m_data )
		throw std::bad_alloc();
	m_reserved = size;
}

void ZoneMemory::Grow( size_t size )
{
	constexpr size_t STEP = 1024 * 1024;

	if ( size <= m_size )
		return;
	if ( size > m_reserved )
		throw std::bad_alloc();
	const size_t newSize = std::min( ( size + STEP - 1 ) / STEP * STEP, m_reserved );
	if ( !VirtualAlloc( m_data + m_size, newSize - m_size, MEM_COMMIT, PAGE_READWRITE ) )
		throw std::bad_alloc();
	m_size = newSize;
}

bool ZoneMemory::Contains( const void *ptr ) const
{
	return ptr >= m_data && ptr < m_data + m_size;
}
