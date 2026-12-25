/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#ifndef MENU_DEFINITION_H
#define MENU_DEFINITION_H

#include "engine.h"
#include "menu_text.h"
#include "core/dump.h"

// Adds the menuDef block of a menu with all its items. False when a text that needs a file of its own cannot be written
bool WriteMenuDefinition( DumpContext &context, MenuWriter &out, const menuDef_t &menu );

#endif
