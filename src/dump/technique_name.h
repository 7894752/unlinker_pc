/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#ifndef TECHNIQUE_NAME_H
#define TECHNIQUE_NAME_H

#include <string>
#include <string_view>
#include <vector>

/*
Names of techniques and technique sets describe the texture layers: "l_sm_r0c0n0_b1c1" has the layers "r0c0n0" and "b1c1". The first letter
is the way a layer is drawn (r replace, t alpha test, b blend, a add, m multiply), the others are its maps (c color, d detail, n normal,
s specular), each with the number of the layer.
*/
std::vector< std::string_view > TextureLayers( std::string_view name );

// the part of name behind one of its layers, for example "_sco"
std::string_view BehindLayer( std::string_view name, std::string_view layer );

inline bool Contains( std::string_view name, std::string_view part )
{
	return name.find( part ) != std::string_view::npos;
}

// Technique sets exist once for every kind of geometry: the name starts with "m_", "mc_" (models), "w_" or "wc_" (world), and the
// materials that use them are in a folder of the same name. The original material files do not have this prefix.
std::string_view GeometryPrefix( std::string_view techSet );

// the name without the folder of shader model 2 and without the prefix of the geometry
std::string_view BaseTechniqueSetName( std::string_view techSet );

// The first word of a base name is the kind of material: "unlit" is the kind of "unlit" and "unlit_add".
bool IsTechniqueSetKind( std::string_view baseName, std::string_view kind );

// Pixel shader of the technique "lit" in a technique set that only its name tells about; empty when the name is of another kind.
std::string UsualLitShader( std::string_view techSet );

// The version of a shader in the original file of a technique, for example "2.0"
std::string UsualShaderVersion( std::string_view technique, bool isPixelShader );

#endif
