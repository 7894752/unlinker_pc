/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#ifndef DUMP_FX_PRODUCT_MODEL_H
#define DUMP_FX_PRODUCT_MODEL_H

#include "dump/fx_color_bytes.h"
#include "dump/fx_least_squares.h"

#include <array>
#include <vector>

/*
A color that is multiplied with alpha leaves much open: every sample can have a brighter color and a lower alpha. But the
original curves had only a few keys. This part moves the keys of the colors and of the alphas together until their products come
as close as possible to the stored ones.
*/
namespace fx_curve
{

template< size_t DIMENSIONS >
struct KeyPath
{
	using Value = std::array< double, DIMENSIONS >;

	std::vector< double > times;			// rising, the first 0 and the last 1; a constant curve has only one key
	std::vector< Value > values;
	bool areTimesFixed = false;				// the model does not move them
	bool areValuesFixed = false;
	bool isEndFixed = false;				// the value of the last key stays

	struct Place							// a time between two keys
	{
		size_t key;							// the key before
		double part;						// 0 at this key and 1 at the next one
	};

	Place PlaceOf( double time ) const;
	Value At( double time ) const;
	size_t InnerKeyCount() const { return times.size() > 2 ? times.size() - 2 : 0; }
	size_t UnknownCount() const { return times.size() * ( DIMENSIONS + 1 ); }
};

using ColorPath = KeyPath< 3 >;
using AlphaPath = KeyPath< 1 >;

struct StoredProducts						// the samples of one stored curve
{
	std::vector< ColorBytes > samples;
	size_t color;							// the color path and the alpha path that were multiplied
	size_t alpha;
};

class ProductModel
{
public:
	std::vector< StoredProducts > products;
	std::vector< ColorPath > colors;
	std::vector< AlphaPath > alphas;

	int SampleCount() const { return static_cast< int >( products.front().samples.size() ); }
	double Time( int sample ) const { return static_cast< double >( sample ) / ( SampleCount() - 1 ); }

	// moves the keys to the smallest sum of squared errors
	void Improve( int maxSteps );

	// moves them until every single error is small enough for the stored bytes; false when that is not possible
	bool Satisfy();

	// 1 is the largest error that the rounding to bytes allows
	double LargestError() const;

	double SquaredError() const;

private:
	double ErrorOf( unsigned char stored, double product ) const;
	template< typename Visitor >
	void ForEachError( Visitor visit ) const;
	size_t UnknownCount() const;
	void AddProducts( LeastSquares &equations ) const;
	void AddPreferences( LeastSquares &equations ) const;
	void FixUnknowns( LeastSquares &equations, bool areTimesFixed ) const;
	bool Move( const std::vector< double > &changes );
	bool TryStep( const LeastSquares &equations, double damping, double &error );

	double m_allowedError = 0.0;		// smaller errors do not count
};

}

#endif
