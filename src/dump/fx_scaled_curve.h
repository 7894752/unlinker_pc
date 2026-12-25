/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#ifndef DUMP_FX_SCALED_CURVE_H
#define DUMP_FX_SCALED_CURVE_H

#include "dump/fx_curve_keys.h"
#include "dump/fx_graph_samples.h"

/*
Curves of velocity graphs whose scale is known.
*/
namespace fx_curve
{

// Nearly all curves start or end in the middle or at the border of the editor window. How many of both ends are there?
int CountCommonEnds( const Curve &curve );

// the samples that the linker stores for a curve
std::vector< ValueRange > CalculateSpeeds( const Curve &curve, float scale, int intervalCount );

/*
The common scales with which a graph can have keys with certain speeds on the pixels of the editor window.
*/
class PossibleScales
{
public:
	PossibleScales() = default;			// none
	PossibleScales( int intervalCount, const std::vector< Interval > &speeds );

	bool IsEmpty() const { return m_signs.empty(); }

	// the place of the scale in the list of common scales
	bool Has( size_t place, bool isNegative ) const { return !IsEmpty() && ( m_signs[place] & ( isNegative ? NEGATIVE : POSITIVE ) ) != 0; }

private:
	enum Signs : unsigned char { POSITIVE = 1, NEGATIVE = 2 };

	std::vector< unsigned char > m_signs;		// for every common scale
};

// a curve for stored samples with at most so many keys, all on the pixels of the editor window; false when there is none
bool FitPixelCurve( const std::vector< ValueRange > &speeds, float scale, size_t maxKeys, CurveFit &fit );

// the same speeds with the opposite scale
Curve MirrorCurve( Curve curve );

/*
Somebody inverted some graphs after they were drawn. Their numbers are those that the editor writes for the opposite scale, which
makes a difference for a few pixels.
*/
bool FitMirroredCurve( const std::vector< ValueRange > &speeds, float scale, size_t maxKeys, CurveFit &fit );

/*
A found curve with what is needed to move its keys later. Sometimes there is a simpler one that gives the same samples.
*/
CurveFit MakeCurveFit( const Curve &curve, float scale, int intervalCount );

}

#endif
