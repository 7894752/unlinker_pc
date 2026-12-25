/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#include "engine.h"
#include "dump/fx_element_graphs.h"

#include <algorithm>
#include <atomic>
#include <exception>
#include <numeric>
#include <optional>
#include <random>
#include <thread>

namespace fx_curve
{

static ElementGraphs Recover( const FxElemDef &elem )
{
	return { RecoverVelocityGraphs( elem ), RecoverVisualGraphs( elem ) };
}

GraphStore::GraphStore( const std::vector< const FxElemDef * > &elems )
{
	constexpr size_t MAX_THREADS = 4;		// the PC has other things to do as well
	std::vector< std::optional< ElementGraphs > > results( elems.size() );
	std::vector< size_t > order( elems.size() );
	std::iota( order.begin(), order.end(), size_t( 0 ) );
	std::shuffle( order.begin(), order.end(), std::minstd_rand() );
	std::atomic< size_t > next = 0;
	const auto recoverAll = [&]
	{
		for ( size_t n = next++; n < elems.size(); n = next++ )
		{
			// Copies often follow each other. A thread would wait for the result of the other one.
			const size_t i = order[n];
			try
			{
				results[i] = Recover( *elems[i] );
			}
			catch ( const std::exception & )
			{
				// Of() tries it again, so the error belongs to the right effect
			}
		}
	};
	{
		const size_t threadCount = std::min( { MAX_THREADS, elems.size(), static_cast< size_t >( std::thread::hardware_concurrency() ) } );
		std::vector< std::jthread > threads;
		for ( size_t i = 1; i < threadCount; ++i )
			threads.emplace_back( recoverAll );
		recoverAll();
	}
	for ( size_t i = 0; i < elems.size(); ++i )
	{
		if ( results[i] )
			m_graphs.emplace( elems[i], std::move( *results[i] ) );
	}
}

const ElementGraphs &GraphStore::Of( const FxElemDef &elem )
{
	const auto known = m_graphs.find( &elem );
	return known != m_graphs.end() ? known->second : m_graphs.emplace( &elem, Recover( elem ) ).first->second;
}

}
