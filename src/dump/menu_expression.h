/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#ifndef MENU_EXPRESSION_H
#define MENU_EXPRESSION_H

#include "engine.h"

#include <string>

// An expression ("( dvarInt( "ui_page" ) == 1 )") as it stands in a menu file, without the semicolon behind it. Empty when there is none
std::string MenuExpression( const statement_s &expression );

#endif
