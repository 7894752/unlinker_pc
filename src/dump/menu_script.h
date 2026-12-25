/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#ifndef MENU_SCRIPT_H
#define MENU_SCRIPT_H

#include <string>
#include <string_view>
#include <vector>

// The statements of a script ("play mouse_click;", "close self;") as they stand in a menu file. The linker stores a script as one text with
// all its words in quotes
std::vector< std::string > MenuScriptStatements( std::string_view script );

#endif
