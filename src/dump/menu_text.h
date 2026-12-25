/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#ifndef MENU_TEXT_H
#define MENU_TEXT_H

#include "engine.h"
#include "menu_constants.h"

#include <span>
#include <string>
#include <string_view>

// The shortest text that the linker reads as exactly this number, a division of two whole numbers when no decimal number is exact
std::string MenuNumber( float value );

// The same for several numbers, with a space between them
std::string MenuNumbers( std::span< const float > values );

// A text in quotes
std::string MenuString( std::string_view text );

// Two texts with tabs between them. The second one starts at the column when the first one is not too long
std::string InColumns( std::string_view first, size_t column, std::string_view second );

/*
Builds the text of a menu file, one setting on each line. A setting that has its start value in the linker is left out.
*/
class MenuWriter
{
public:
	void AddLine( std::string_view line );

	// a block in braces, with its keyword on the line before
	void Open( std::string_view keyword = {} );
	void Close();

	void Add( std::string_view keyword, std::string_view value );
	void AddFlag( std::string_view keyword, bool isSet );
	void AddString( std::string_view keyword, const char *text );
	void AddMaterial( std::string_view keyword, const Material *material );
	void AddInteger( std::string_view keyword, int value, int startValue = 0 );
	void AddNumber( std::string_view keyword, float value, float startValue = 0.0f );
	void AddConstant( std::string_view keyword, const MenuConstants &names, int value );
	void AddColor( std::string_view keyword, const vec4_t &color );
	void AddRect( const rectDef_s &rect );
	void AddScript( std::string_view keyword, const char *script );
	void AddKeys( const ItemKeyHandler *first );

	// "exp rect X( ... );" has the keyword "exp" and the target "rect X"
	void AddExpression( std::string_view keyword, std::string_view target, const statement_s &expression );

	const std::string &Text() const { return m_text; }

private:
	std::string m_text;
	int m_depth = 0;
};

#endif
