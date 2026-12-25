/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#ifndef LAYERED_MATERIAL_H
#define LAYERED_MATERIAL_H

#include "engine.h"
#include "material_names.h"

#include <array>
#include <span>
#include <vector>

/*
Where a map blends several materials, the linker makes one layered material of them. Its name "*22n_23" has the places of the layers in the
material list of the map, an "n" stands behind a layer with a normal map. A fastfile has the material of a layer only when the map uses it
alone somewhere, but the linker needs the raw files of all layers.
*/

// layered materials have no raw file
bool IsLayeredMaterial( const Material &material );

struct MaterialLayer
{
	const Material *layered;
	unsigned int number;				// 0 is the lowest layer
	const dmaterial_t *mapMaterial;		// name, surface flags and contents
	std::string techSet;				// in the raw file of the layer
};

std::span< const dmaterial_t > MaterialListOfMap( const clipMap_t *map );
std::string_view MapMaterialName( const dmaterial_t &mapMaterial );

// The layers of a layered material, none when its name, its technique set and the map do not fit together.
std::vector< MaterialLayer > LayersOfMaterial( const Material &layered, const clipMap_t *map );

// The material of one layer as the linker had it before it put the layers together.
class LayerMaterial
{
public:
	LayerMaterial( const MaterialLayer &layer, const MaterialNames &names );
	LayerMaterial( const LayerMaterial & ) = delete;
	LayerMaterial &operator=( const LayerMaterial & ) = delete;

	const Material &Get() const { return m_material; }

	// A layered material has the sort key and the render states of its lowest layer. An upper layer gets those that its kind usually has.
	bool HasUsualStates() const { return m_layer.number > 0; }

	// A layered material has this layer between others. The map compiler sorts the layers by their sort keys, so the ones of its
	// neighbors are limits.
	void AddUse( unsigned int number, uint8_t sortKeyBelow, uint8_t sortKeyAbove );
	// the average place of the layer, ten times
	unsigned int Height() const { return m_useCount ? 10 * m_numberSum / m_useCount : 0; }

	// The sort keys of an upper layer, the most usual first. The lowest layer has only one.
	std::vector< uint8_t > PossibleSortKeys() const;
	void SetSortKey( uint8_t sortKey );

private:
	void TakeTextures( const MaterialNames &names );
	void TakeConstants( const MaterialNames &names );
	void TakeRenderStates();

	MaterialLayer m_layer;
	unsigned int m_useCount = 0;
	unsigned int m_numberSum = 0;
	uint8_t m_lowestSortKey = 0;
	uint8_t m_highestSortKey = UINT8_MAX;
	std::string m_name;
	std::string m_techSetName;
	MaterialTechniqueSet m_techSet = {};
	std::vector< MaterialTextureDef > m_textures;
	std::vector< MaterialConstantDef > m_constants;
	std::array< GfxStateBits, TECHNIQUE_COUNT > m_stateBits = {};
	Material m_material = {};
};

#endif
