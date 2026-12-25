/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#ifndef DUMP_FX_KNOWN_RESULTS_H
#define DUMP_FX_KNOWN_RESULTS_H

#include <map>
#include <mutex>
#include <optional>
#include <string>
#include <type_traits>
#include <vector>

/*
Many elements are copies of others, so the same samples come again and again. The results for them are kept.
*/
namespace fx_curve
{

/*
Everything a result depends on, as bytes: 0 and -0 need different curves.
*/
class ResultKey
{
public:
	template< typename Value >
	void Add( const Value &value )
	{
		static_assert( std::is_trivially_copyable_v< Value > );
		m_bytes.append( reinterpret_cast< const char * >( &value ), sizeof( value ) );
	}

	template< typename Value >
	void Add( const std::vector< Value > &values )
	{
		Add( values.size() );
		for ( const Value &value : values )
			Add( value );
	}

	bool operator<( const ResultKey &other ) const { return m_bytes < other.m_bytes; }

private:
	std::string m_bytes;
};

template< typename Result >
class KnownResults
{
public:
	// Calls calculate() when the key is new. Another thread with the same key waits for the result.
	template< typename Calculation >
	const Result &Get( const ResultKey &key, Calculation calculate )
	{
		Entry &entry = Find( key );
		std::call_once( entry.isKnown, [&] { entry.result.emplace( calculate() ); } );
		return *entry.result;
	}

private:
	struct Entry
	{
		std::once_flag isKnown;
		std::optional< Result > result;
	};

	Entry &Find( const ResultKey &key )
	{
		const std::lock_guard lock( m_mutex );
		return m_entries[key];
	}

	std::mutex m_mutex;
	std::map< ResultKey, Entry > m_entries;		// their places in the memory do not change
};

}

#endif
