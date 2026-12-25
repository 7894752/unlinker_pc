/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#ifndef TECHNIQUE_TEXT_H
#define TECHNIQUE_TEXT_H

#include "shader_arguments.h"

#include <string_view>

struct TechniqueShader
{
	std::string name;
	std::string version;
	std::vector< ShaderArgumentLine > arguments;
};

struct TechniqueStream
{
	uint8_t source;
	uint8_t destination;
};

struct TechniquePass
{
	std::string stateMap;
	TechniqueShader vertexShader;
	TechniqueShader pixelShader;
	std::vector< TechniqueStream > streams;
};

// names of the vertex data and of the shader inputs; null for an unknown number
const char *StreamSourceName( uint8_t source );
const char *StreamDestinationName( uint8_t destination );

// The text of a file in raw/techniques. The original files come from a generator, this follows its order and its empty lines.
std::string TechniqueText( std::string_view name, const std::vector< TechniquePass > &passes );

#endif
