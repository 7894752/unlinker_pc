/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#ifndef MATERIAL_FILE_H
#define MATERIAL_FILE_H

#include "material_format.h"

#include <array>
#include <optional>
#include <string>
#include <vector>

struct RawTexture
{
	std::string name;
	uint8_t samplerState;
	uint8_t semantic;
	std::string image;
	std::optional< MaterialWaterDef > water;	// a water map has this in place of the image
};

struct RawConstant
{
	std::string name;
	std::array< float, 4 > literal;
};

// what a file in raw/materials says, without the fields that follow from others
struct RawMaterial
{
	std::string name;
	std::string techSet;
	uint8_t gameFlags = 0;
	uint8_t sortKey = 0;
	uint8_t textureAtlasRowCount = 1;
	uint8_t textureAtlasColumnCount = 1;
	uint8_t usage = 0;				// see EditorGroups
	uint32_t locale = 0;
	bool forModel = false;
	bool forWorld = false;
	bool hasEditorMaterial = false;
	uint32_t surfaceFlags = 0;
	uint32_t contents = 0;
	std::array< uint32_t, 2 > refStateBits = {};
	uint16_t imageWidth = 0;		// of the color map
	uint16_t imageHeight = 0;
	std::vector< RawTexture > textures;
	std::vector< RawConstant > constants;
};

// The bytes of the file as the asset converter writes them: textures, constants and strings in its order
std::string MaterialFile( RawMaterial material );

#endif
