/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#ifndef MATERIAL_INFO_H
#define MATERIAL_INFO_H

#include "engine.h"

#include <span>
#include <string_view>

// What can be read from a single material of a fastfile. Names that are missing in a damaged file are empty.

std::span< const MaterialTextureDef > TexturesOf( const Material &material );
std::span< const MaterialConstantDef > ConstantsOf( const Material &material );
std::span< const GfxStateBits > StateBitsOf( const Material &material );

// The folder in the name of a material tells the geometry it is used on: "m/" and "mc/" models, "w/" and "wc/" the world
bool IsModelMaterial( const Material *material );
bool IsWorldMaterial( const Material *material );

// name of the raw file: without the folder of the geometry, and without the "," of a material in another fastfile
std::string_view RawMaterialName( std::string_view name );
std::string_view RawMaterialName( const Material &material );

// Name of the technique set in the raw file. The linker puts the kind of geometry in front: "mc/x" has "mc_" and the name in the file x.
std::string_view RawTechniqueSetName( const Material &material );

// The kind of geometry that the material is made for; the tool flags of the raw file have one bit for models and one for the world
struct GeometryFlags
{
	bool forModel;
	bool forWorld;
};
GeometryFlags UsualGeometry( const Material &material, bool hasWorldVariant );

// What a fastfile still has of a name besides its hash: the first and the last character of a texture, the first twelve of a constant. The
// texture of an upper layer has lost the last character.
std::string_view TextureNameStart( const MaterialTextureDef &texture );
std::string_view TextureNameEnd( const MaterialTextureDef &texture );
std::string_view ConstantNameStart( const MaterialConstantDef &constant );

#endif
