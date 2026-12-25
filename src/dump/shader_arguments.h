/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#ifndef SHADER_ARGUMENTS_H
#define SHADER_ARGUMENTS_H

#include "shader_code.h"

#include <functional>

struct MaterialPass;

// a line "parameter = source;" in the shader block of a technique file
struct ShaderArgumentLine
{
	std::string parameter;
	std::string source;
};

// gives the name of a texture or constant of the materials from its hash and the shader parameter that uses it
using MaterialParameterNamer = std::function< std::string( uint32_t nameHash, std::string_view parameter ) >;

/*
Finds the lines that a technique file needs for one shader of a pass. The linker connects a parameter with the engine value of the same name
by itself, so the original files name only the parameters that get something else. problems: what cannot be written in a technique file.
*/
void ExplicitShaderArguments( const MaterialPass &pass, const ShaderCode &code, const MaterialParameterNamer &materialName,
	std::vector< ShaderArgumentLine > &lines, std::vector< std::string > &problems );

#ifdef GAME_COD5
/*
The original pixel shader blocks have lines for all maps and constants that the name of the technique speaks of, also when the compiled shader
does not use them. The linker skips such a line, so it is not in the fastfile. Adds the ones that are missing in lines.
*/
void AddUnusedShaderArguments( std::string_view technique, std::vector< ShaderArgumentLine > &lines );
#endif

#endif
