/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#include "dump/fx_least_squares.h"

#include <algorithm>
#include <cmath>

namespace fx_curve
{

void LeastSquares::AddError( const Derivative *derivatives, size_t count, double error, double weight )
{
	for ( size_t row = 0; row < count; ++row )
	{
		const double factor = derivatives[row].second * weight;
		m_values[derivatives[row].first] -= factor * error;
		for ( size_t column = 0; column < count; ++column )
			m_matrix[derivatives[row].first * m_size + derivatives[column].first] += factor * derivatives[column].second;
	}
}

void LeastSquares::Fix( size_t unknown )
{
	for ( size_t i = 0; i < m_size; ++i )
		m_matrix[unknown * m_size + i] = m_matrix[i * m_size + unknown] = 0.0;
	m_matrix[unknown * m_size + unknown] = 1.0;
	m_values[unknown] = 0.0;
}

/*
Cholesky's method; the zeros at the start of a row stay zeros. A tiny number on the diagonal keeps unknowns without any influence
where they are.
*/
bool LeastSquares::Solve( const std::vector< double > &rightSide, double damping, std::vector< double > &result ) const
{
	constexpr double TINY = 1e-9;
	std::vector< double > lower = m_matrix;
	std::vector< size_t > start( m_size );
	result = rightSide;
	for ( size_t row = 0; row < m_size; ++row )
	{
		double *const rowValues = &lower[row * m_size];
		rowValues[row] += damping * rowValues[row] + TINY;
		start[row] = std::find_if( rowValues, rowValues + row, []( double value ) { return value != 0.0; } ) - rowValues;
		for ( size_t column = start[row]; column <= row; ++column )
		{
			const double *const columnValues = &lower[column * m_size];
			const size_t first = std::max( start[row], start[column] );
			double rest = rowValues[column];
			for ( size_t i = first; i < column; ++i )
				rest -= rowValues[i] * columnValues[i];
			if ( row != column )
				rowValues[column] = rest / columnValues[column];
			else if ( rest > 0.0 )
				rowValues[row] = std::sqrt( rest );
			else
				return false;
		}
		for ( size_t i = start[row]; i < row; ++i )
			result[row] -= rowValues[i] * result[i];
		result[row] /= rowValues[row];
	}
	for ( size_t row = m_size; row-- > 0; )
	{
		result[row] /= lower[row * m_size + row];
		for ( size_t i = start[row]; i < row; ++i )
			result[i] -= lower[row * m_size + i] * result[row];
	}
	return true;
}

/*
Inverse iteration.
*/
bool LeastSquares::FindFlattest( std::vector< double > &vector ) const
{
	constexpr int ROUNDS = 3;
	for ( int round = 0; round < ROUNDS; ++round )
	{
		std::vector< double > next;
		if ( !Solve( vector, 0.0, next ) )
			return false;
		double largest = 0.0;
		for ( const double value : next )
			largest = std::max( largest, std::fabs( value ) );
		if ( largest == 0.0 )
			return false;
		for ( double &value : next )
			value /= largest;
		vector = std::move( next );
	}
	return true;
}

}
