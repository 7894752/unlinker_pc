/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#include "dump/fx_editor_numbers.h"

namespace fx_curve
{

/*
The editor calculates with floats and writes six digits, so differences of close numbers show its rounding errors.
*/
EditorNumbers::EditorNumbers( std::initializer_list< int > sizes, float lowest, int height )
{
	for ( const int size : sizes )
	{
		for ( int pixel = 0; pixel <= size * height; ++pixel )
		{
			const float part = static_cast< float >( static_cast< double >( pixel ) / size );
			m_numbers.push_back( EditorNumber( part + lowest ) );
		}
	}
	std::sort( m_numbers.begin(), m_numbers.end() );
	m_numbers.erase( std::unique( m_numbers.begin(), m_numbers.end() ), m_numbers.end() );
}

bool EditorNumbers::Contains( float number ) const
{
	return std::binary_search( m_numbers.begin(), m_numbers.end(), number );
}

/*
The place of the first number that is not below a value. The distances of the numbers are nearly equal, so a guess is close to it.
*/
size_t EditorNumbers::FindPlace( double value ) const
{
	if ( m_numbers.empty() || !( value > m_numbers.front() ) )
		return 0;
	if ( value > m_numbers.back() )
		return m_numbers.size();
	const double part = ( value - m_numbers.front() ) / ( static_cast< double >( m_numbers.back() ) - m_numbers.front() );
	size_t place = static_cast< size_t >( part * ( m_numbers.size() - 1 ) );
	while ( m_numbers[place] < value )
		++place;
	while ( place > 0 && m_numbers[place - 1] >= value )
		--place;
	return place;
}

const float *EditorNumbers::FindNearest( const Interval &interval ) const
{
	const double middle = interval.Middle();
	const auto above = m_numbers.begin() + FindPlace( middle );
	const float *nearest = nullptr;
	const auto consider = [&]( const float &number )
	{
		if ( number >= interval.low && number <= interval.high && ( !nearest || std::fabs( number - middle ) < std::fabs( *nearest - middle ) ) )
			nearest = &number;
	};
	if ( above != m_numbers.end() )
		consider( *above );
	if ( above != m_numbers.begin() )
		consider( *( above - 1 ) );
	return nearest;
}

std::vector< float > EditorNumbers::List( const Interval &interval ) const
{
	if ( interval.IsEmpty() )
		return {};
	return { std::lower_bound( m_numbers.begin(), m_numbers.end(), interval.low ), std::upper_bound( m_numbers.begin(), m_numbers.end(), interval.high ) };
}

/*
The sizes of the windows follow from the numbers in the shipped effect files. The multiples of 1 / 15 come from curves that the
editor made itself.
*/
static constexpr int WIDTH = 344;
static constexpr int WIDTH_OF_SIZES = 340;
static constexpr int MADE_BY_EDITOR = 15;

const EditorWindow &EditorWindow::None()
{
	static const EditorWindow window;
	return window;
}

const EditorWindow &EditorWindow::Color()
{
	static const EditorWindow window = { { WIDTH, MADE_BY_EDITOR }, { 255 } };
	return window;
}

const EditorWindow &EditorWindow::Alpha()
{
	static const EditorWindow window = { { WIDTH, MADE_BY_EDITOR }, { 209 } };
	return window;
}

const EditorWindow &EditorWindow::Size()
{
	static const EditorWindow window = { { WIDTH_OF_SIZES, MADE_BY_EDITOR }, { 154 } };
	return window;
}

const EditorWindow &EditorWindow::Rotation()
{
	static const EditorWindow window = { { WIDTH, MADE_BY_EDITOR }, EditorNumbers( { 216 }, -0.5f ) };
	return window;
}

const EditorWindow &EditorWindow::Velocity()
{
	static const EditorWindow window = { { WIDTH, MADE_BY_EDITOR }, EditorNumbers( { HEIGHT_OF_VELOCITIES }, -0.5f ) };
	return window;
}

const EditorWindow &EditorWindow::VelocityChanges()
{
	static const EditorWindow window = { Velocity().times, EditorNumbers( { HEIGHT_OF_VELOCITIES }, -1.0f, 2 ) };
	return window;
}

const EditorWindow &EditorWindow::TypedVelocity()
{
	static const EditorWindow window = []
	{
		std::vector< float > values = Velocity().values.All();
		for ( const float typed : { 0.0625f, 0.08333f, 0.125f, 0.1667f, 0.1875f, 0.25f, 0.3125f, 0.3333f, 0.375f, 0.4167f, 0.4375f } )
			values.insert( values.end(), { typed, -typed } );
		std::sort( values.begin(), values.end() );
		return EditorWindow{ Velocity().times, EditorNumbers( std::move( values ) ) };
	}();
	return window;
}

const std::vector< float > &CommonScales()
{
	static const std::vector< float > scales = []
	{
		std::vector< float > list;
		VisitDecimals( { 0.1, 20000.0 }, 1, 2, [&]( float scale, int ) { list.push_back( scale ); return true; } );
		return list;
	}();
	return scales;
}

}
