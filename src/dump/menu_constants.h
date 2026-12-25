/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#ifndef MENU_CONSTANTS_H
#define MENU_CONSTANTS_H

#include <string>
#include <string_view>
#include <vector>

/*
The names for the numbers of one setting, for example ITEM_TYPE_TEXT. The menus of the games have them as macros in ui/menudef.h.
*/
struct MenuConstants
{
	// names of numbers that follow each other
	struct Run
	{
		int first;
		std::vector< const char * > names;
	};

	std::vector< Run > runs;

	// the number itself when it has no name
	std::string NameOf( int value ) const;
};

extern const MenuConstants ITEM_TYPES;
extern const MenuConstants COLUMN_ALIGNMENTS;
extern const MenuConstants TEXT_ALIGNMENTS;
extern const MenuConstants TEXT_STYLES;
extern const MenuConstants WINDOW_BORDERS;
extern const MenuConstants WINDOW_STYLES;
extern const MenuConstants MESSAGE_WINDOW_MODES;
extern const MenuConstants LIST_ELEMENT_TYPES;
extern const MenuConstants FEEDERS;
extern const MenuConstants FONTS;
extern const MenuConstants OWNER_DRAWS;
extern const MenuConstants HORIZONTAL_ALIGNMENTS;
extern const MenuConstants VERTICAL_ALIGNMENTS;
extern const MenuConstants KEYS;

// Every menu file includes this file, which defines the names. It is not ui/menudef.h: the one of the mod tools has many more macros, and
// the menus of the game need them
constexpr const char *MENU_CONSTANTS_FILE = "ui/menu_constants.h";
std::string MenuConstantsText();

// True when the linker would replace the word by a number
bool IsMenuConstant( std::string_view word );

#endif
