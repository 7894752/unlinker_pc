/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#ifndef DUMP_FX_COLOR_SPLIT_H
#define DUMP_FX_COLOR_SPLIT_H

#include "dump/fx_curve_keys.h"
#include "dump/fx_product_model.h"

/*
With the editor flag modColorByAlpha the fastfile only has the products of color and alpha. This part finds curves for both with
as few keys as possible that give exactly the stored products.
*/
namespace fx_curve
{

struct ProductSplit
{
	std::vector< Curve > colors;
	std::vector< CurveFit > alphas;

	size_t NumberCount() const;
	bool HasSameCurves( const ProductSplit &other ) const;
};

/*
The products name the colors and the alphas that they share. The splits with the fewest numbers come first.
*/
std::vector< ProductSplit > SplitProducts( const std::vector< StoredProducts > &products );

}

#endif
