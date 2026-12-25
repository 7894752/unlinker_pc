/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#ifndef DUMP_FX_COLOR_GRAPHS_H
#define DUMP_FX_COLOR_GRAPHS_H

#include "dump/fx_graph_fit.h"

#include <array>
#include <vector>

/*
The color and the alpha graph of an element. With the editor flag modColorByAlpha the fastfile only has the products of both.
*/
namespace fx_curve
{

struct ColorGraphs
{
	GraphFit color;
	GraphFit alpha;
	bool isProduct = false;		// the linker multiplies the color with alpha
	bool isInvisible = false;	// alpha is 0, so the color can be anything

	size_t NumberCount() const;
};

struct StoredColors
{
	using Sample = std::array< unsigned char, 4 >;		// blue, green, red and alpha

	std::vector< Sample > curve[2];						// the ends of the random range
};

/*
All ways to edit these colors, the one with the fewest numbers first.
*/
std::vector< ColorGraphs > FindColorGraphs( const StoredColors &stored );

/*
The graphs of an element with an alpha of 0. The linker stores black for it, whatever its color is.
*/
ColorGraphs InvisibleColorGraphs();

}

#endif
