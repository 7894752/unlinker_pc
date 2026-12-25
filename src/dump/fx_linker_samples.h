/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#ifndef DUMP_FX_LINKER_SAMPLES_H
#define DUMP_FX_LINKER_SAMPLES_H

#include "dump/fx_velocity_graphs.h"
#include "dump/fx_visual_graphs.h"

/*
Calculates the samples of recovered graphs in the same way as the linker, so that the dumper knows whether they come back exactly.
*/
namespace fx_curve
{

struct SampleCheck
{
	bool hasSamples = false;		// the linker stores the same samples again
	bool hasCount = false;			// and it takes the same number of samples
	bool hasFlags = false;			// and it sets the same flags of the element
};

SampleCheck CheckVelocity( const FxElemDef &elem, const VelocityGraphs &graphs );
SampleCheck CheckVisuals( const FxElemDef &elem, const VisualGraphs &graphs );

}

#endif
