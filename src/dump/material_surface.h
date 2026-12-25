/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#ifndef MATERIAL_SURFACE_H
#define MATERIAL_SURFACE_H

#include "engine.h"

#include <string_view>
#include <vector>

// what the raw file of a material says about its surface, for the game and for the map compiler
struct MaterialSurface
{
	uint32_t surfaceFlags;
	uint32_t contents;
};

/*
The linker keeps only the type of the surface and the flags that the renderer needs. A map has a list with the surface flags and contents of
its own materials (mapMaterial, null when the material is not in it), which tells the others. Without it they are what the asset converter
writes for the type of the surface. variants: the materials made from this raw file. techSet: name of the technique set in the raw file.
*/
MaterialSurface RestoreSurface( const std::vector< const Material * > &variants, std::string_view techSet, const dmaterial_t *mapMaterial );

// the game flags that the asset converter and the linker give a material with these surface flags
uint8_t GameFlagsOfSurface( uint32_t surfaceFlags );

// The groups in the texture window of the map editor, which does not offer a material without them. usage is the number of a line in
// deffiles/materials/usage.txt, locale has a bit for each line of locale.txt.
struct EditorGroups
{
	uint8_t usage = 0;
	uint32_t locale = 0;
};
EditorGroups UsualEditorGroups( uint32_t surfaceFlags, uint8_t sortKey, std::string_view techSet );

#endif
