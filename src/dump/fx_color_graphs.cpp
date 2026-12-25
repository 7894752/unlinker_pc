/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#include "dump/fx_color_graphs.h"
#include "dump/fx_color_split.h"
#include "dump/fx_known_results.h"

#include <algorithm>
#include <iterator>

namespace fx_curve
{

static size_t NumberCount( const GraphFit &fit )
{
	return NumberCount( fit.curve[0].curve ) + ( fit.curveCount == 2 ? NumberCount( fit.curve[1].curve ) : 0 );
}

size_t ColorGraphs::NumberCount() const
{
	return fx_curve::NumberCount( color ) + fx_curve::NumberCount( alpha );
}

/*
Reads some bytes of the samples as a graph of their own.
*/
static GraphFit FitBytes( const StoredColors &stored, size_t firstByte, size_t byteCount )
{
	const auto isEqual = [&]( const StoredColors::Sample &a, const StoredColors::Sample &b )
	{
		return std::equal( a.begin() + firstByte, a.begin() + firstByte + byteCount, b.begin() + firstByte );
	};
	GraphFit fit;
	fit.scale = 1.0f;
	fit.curveCount = std::equal( stored.curve[0].begin(), stored.curve[0].end(), stored.curve[1].begin(), isEqual ) ? 1 : 2;
	for ( int curve = 0; curve < fit.curveCount; ++curve )
	{
		CurveSamples &samples = fit.curve[curve].samples;
		samples.dimensions = static_cast< int >( byteCount );
		samples.window = byteCount == 1 ? &EditorWindow::Alpha() : &EditorWindow::Color();
		for ( const StoredColors::Sample &sample : stored.curve[curve] )
		{
			auto &ranges = samples.ranges.emplace_back();
			for ( size_t dimension = 0; dimension < byteCount; ++dimension )
				ranges[dimension] = ColorRange( sample[firstByte + byteCount - 1 - dimension] );
		}
		FitCurve( fit.curve[curve] );
	}
	return fit;
}

static ColorGraphs MakeProductGraphs( const ProductSplit &split )
{
	ColorGraphs graphs;
	graphs.isProduct = true;
	graphs.color.scale = graphs.alpha.scale = 1.0f;
	graphs.color.curveCount = static_cast< int >( split.colors.size() );
	graphs.alpha.curveCount = static_cast< int >( split.alphas.size() );
	for ( size_t i = 0; i < split.colors.size(); ++i )
		graphs.color.curve[i].curve = split.colors[i];
	std::copy( split.alphas.begin(), split.alphas.end(), graphs.alpha.curve );
	return graphs;
}

ColorGraphs InvisibleColorGraphs()
{
	const Curve black = { 3, { { 0.0f, {} }, { 1.0f, {} } } };
	CurveFit transparent;
	transparent.curve = { 1, { { 0.0f, {} }, { 1.0f, {} } } };
	ColorGraphs graphs = MakeProductGraphs( { { black }, { transparent } } );
	graphs.isInvisible = true;
	return graphs;
}

/*
Reads the colors as products. The ends of a random range can have the same color, the same alpha or nothing in common.
*/
static void AddProducts( const StoredColors &stored, std::vector< ColorGraphs > &graphs )
{
	std::vector< ColorBytes > products[2];
	for ( int curve = 0; curve < 2; ++curve )
	{
		for ( const StoredColors::Sample &sample : stored.curve[curve] )
			products[curve].push_back( { sample[2], sample[1], sample[0] } );
	}

	const auto add = [&]( const std::vector< ProductSplit > &splits ) { std::transform( splits.begin(), splits.end(), std::back_inserter( graphs ), MakeProductGraphs ); };
	const std::vector< ProductSplit > first = SplitProducts( { { products[0], 0, 0 } } );
	if ( products[0] == products[1] )
	{
		add( first );
		return;
	}
	add( SplitProducts( { { products[0], 0, 0 }, { products[1], 0, 1 } } ) );
	add( SplitProducts( { { products[0], 0, 0 }, { products[1], 1, 0 } } ) );
	const std::vector< ProductSplit > second = SplitProducts( { { products[1], 0, 0 } } );
	for ( size_t i = 0; i < std::min( first.size(), second.size() ); ++i )
		add( { { { first[i].colors[0], second[i].colors[0] }, { first[i].alphas[0], second[i].alphas[0] } } } );
}

/*
Products have an alpha of 1. A constant color is not worth the search.
*/
static bool CanBeProduct( const StoredColors &stored, const ColorGraphs &graphs )
{
	const auto isOpaque = []( const StoredColors::Sample &sample ) { return sample[3] == 255; };
	return std::all_of( stored.curve[0].begin(), stored.curve[0].end(), isOpaque ) && std::all_of( stored.curve[1].begin(), stored.curve[1].end(), isOpaque )
		&& NumberCount( graphs.color.curve[0].curve ) + NumberCount( graphs.color.curve[1].curve ) > 2 * 4;
}

std::vector< ColorGraphs > FindColorGraphs( const StoredColors &stored )
{
	static KnownResults< std::vector< ColorGraphs > > known;
	ResultKey key;
	key.Add( stored.curve[0] );
	key.Add( stored.curve[1] );
	return known.Get( key, [&]
	{
		std::vector< ColorGraphs > graphs = { { FitBytes( stored, 0, 3 ), FitBytes( stored, 3, 1 ) } };
		if ( CanBeProduct( stored, graphs.front() ) )
			AddProducts( stored, graphs );
		std::stable_sort( graphs.begin(), graphs.end(), []( const ColorGraphs &a, const ColorGraphs &b ) { return a.NumberCount() < b.NumberCount(); } );
		return graphs;
	} );
}

}
