/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#ifndef WEAPON_FILE_H
#define WEAPON_FILE_H

#include "core/dump.h"
#include "engine.h"

#include <string>

// The content of the file raw/weapons/<sp|mp>/<name of the weapon>
std::string WeaponFileText( const WeaponDef &weapon, DumpContext &context );

#ifdef GAME_COD5
// The content of a file in the same folder that describes the flames of a flamethrower
std::string FlameTableText( const flameTable &table );
#endif

#endif
