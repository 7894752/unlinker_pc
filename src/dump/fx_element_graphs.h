/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#ifndef DUMP_FX_ELEMENT_GRAPHS_H
#define DUMP_FX_ELEMENT_GRAPHS_H

#include "dump/fx_velocity_graphs.h"
#include "dump/fx_visual_graphs.h"

#include <map>
#include <vector>

namespace fx_curve
{

struct ElementGraphs
{
	VelocityGraphs velocity;
	VisualGraphs look;
};

/*
The graphs of many elements. To find them takes much longer than everything else about an effect, and no element needs the result of
another one. So several threads share the work.
*/
class GraphStore
{
public:
	explicit GraphStore( const std::vector< const FxElemDef * > &elems );

	const ElementGraphs &Of( const FxElemDef &elem );

private:
	std::map< const FxElemDef *, ElementGraphs > m_graphs;
};

}

#endif
