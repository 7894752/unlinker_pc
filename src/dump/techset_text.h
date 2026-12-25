/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#ifndef TECHSET_TEXT_H
#define TECHSET_TEXT_H

#include <functional>
#include <map>
#include <string>
#include <string_view>

// the technique for each technique type of a technique set, by the name of the type
using TechniquesByType = std::map< std::string, std::string, std::less<> >;

// Name of a technique type in a technique set file; null for an unknown number.
const char *TechniqueTypeName( int techniqueType );

/*
The linker leaves out the technique types that only the level editor uses. Their techniques follow from the others by the naming rules of the
original files.
*/
void RestoreEditorTechniques( std::string_view techSet, TechniquesByType &techniques );

// The text of a file in raw/techsets, with the order and the empty lines of the generator that made the original files.
std::string TechniqueSetText( std::string_view techSet, const TechniquesByType &techniques );

#endif
