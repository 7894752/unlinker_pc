/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#ifndef DUMP_FX_EDITOR_NUMBERS_H
#define DUMP_FX_EDITOR_NUMBERS_H

#include "dump/fx_decimals.h"

#include <initializer_list>
#include <vector>

/*
Most keys were set with the mouse, so they lie on the pixels of the curve windows of the effects editor. Such a number is more
probable than any other one that gives the same samples.
*/
namespace fx_curve
{

class EditorNumbers
{
public:
	EditorNumbers() = default;

	// the numbers from lowest to lowest + height for windows with these numbers of pixels between 0 and 1
	EditorNumbers( std::initializer_list< int > sizes, float lowest = 0.0f, int height = 1 );

	// rising numbers
	explicit EditorNumbers( std::vector< float > numbers ) : m_numbers( std::move( numbers ) ) {}

	bool Contains( float number ) const;

	// the number next to the middle of an interval; null when there is none inside
	const float *FindNearest( const Interval &interval ) const;

	std::vector< float > List( const Interval &interval ) const;
	const std::vector< float > &All() const { return m_numbers; }

private:
	size_t FindPlace( double value ) const;

	std::vector< float > m_numbers;		// rising
};

struct EditorWindow
{
	EditorNumbers times;
	EditorNumbers values;

	static const EditorWindow &None();
	static const EditorWindow &Color();
	static const EditorWindow &Alpha();
	static const EditorWindow &Size();
	static const EditorWindow &Rotation();
	static const EditorWindow &Velocity();

	// the values as differences to one of them
	static const EditorWindow &VelocityChanges();

	// with the values that people typed in older effects
	static const EditorWindow &TypedVelocity();
};

constexpr int HEIGHT_OF_VELOCITIES = 418;		// pixels of the window for velocities, whose values go from -0.5 to 0.5

/*
The scales that somebody types mostly have one or two digits.
*/
const std::vector< float > &CommonScales();

}

#endif
