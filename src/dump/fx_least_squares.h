/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#ifndef DUMP_FX_LEAST_SQUARES_H
#define DUMP_FX_LEAST_SQUARES_H

#include <initializer_list>
#include <utility>
#include <vector>

/*
Changes some unknown numbers so that the sum of squared errors becomes as small as possible.
*/
namespace fx_curve
{

class LeastSquares
{
public:
	using Derivative = std::pair< size_t, double >;		// number of the unknown, change of the error with it

	explicit LeastSquares( size_t unknownCount ) : m_size( unknownCount ), m_matrix( unknownCount * unknownCount, 0.0 ), m_values( unknownCount, 0.0 ) {}

	void AddError( const Derivative *derivatives, size_t count, double error, double weight );
	void AddError( std::initializer_list< Derivative > derivatives, double error, double weight = 1.0 ) { AddError( derivatives.begin(), derivatives.size(), error, weight ); }

	// how strongly the errors depend on an unknown
	double Influence( size_t unknown ) const { return m_matrix[unknown * m_size + unknown]; }

	// the direction in which an unknown makes the errors smaller
	double Direction( size_t unknown ) const { return m_values[unknown]; }

	// takes an unknown that must not change out of the equations
	void Fix( size_t unknown );

	// damping makes the changes smaller. False when the equations contradict each other
	bool Solve( double damping, std::vector< double > &changes ) const { return Solve( m_values, damping, changes ); }

	// the vector that the errors change least, found from one that is not completely different
	bool FindFlattest( std::vector< double > &vector ) const;

private:
	bool Solve( const std::vector< double > &rightSide, double damping, std::vector< double > &result ) const;

	size_t m_size;
	std::vector< double > m_matrix;
	std::vector< double > m_values;
};

}

#endif
