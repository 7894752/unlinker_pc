/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#ifndef MATERIAL_ZONE_H
#define MATERIAL_ZONE_H

#include "layered_material.h"
#include "material_info.h"
#include "material_states.h"

#include <list>
#include <unordered_map>
#include <unordered_set>

class DumpContext;
struct ShaderProgram;

// GfxVertexShaderLoadDef::loadForRenderer. Call of Duty 4 loads a technique file once for each shader model, World at War only for shader model 3.
enum ShaderModel
{
	SHADER_MODEL_2 = 0,
	SHADER_MODEL_3 = 1,
	SHADER_MODEL_COUNT,
};
using TechniqueVariants = std::array< const MaterialTechnique *, SHADER_MODEL_COUNT >;

// The linker makes the materials x, m/x, mc/x, w/x and wc/x from the file x, each for another kind of geometry
struct MaterialVariants
{
	std::vector< const Material * > materials;
	GeometryFlags usualGeometry;
	int state;		// number in MaterialStates
};

// The techniques and materials of a zone, arranged by the raw files that they came from
class MaterialZone
{
public:
	explicit MaterialZone( const DumpContext &context );

	const TechniqueVariants &VariantsOfTechnique( const MaterialTechnique *technique ) const;
	const StateMap &StateMapOfPass( std::string_view technique, unsigned int pass );

	const MaterialVariants &VariantsOfMaterial( const Material *material );
	// null when the fastfile has no map
	const clipMap_t *Map() const { return m_map; }
	// the entry of a material in the material list of the map; null when there is no map or it does not use the material
	const dmaterial_t *MapMaterial( std::string_view name ) const;

	// materials that the fastfile has only as a layer of others
	const std::list< LayerMaterial > &LayerMaterials() const { return m_layerMaterials; }
	GeometryFlags GeometryOfMaterial( const MaterialVariants &variants ) const;
	const ReferenceState &ReferenceOfMaterial( const MaterialVariants &variants ) const { return m_states.ReferenceOfMaterial( variants.state ); }
	bool HasExactStates( const MaterialVariants &variants ) const { return m_states.IsSolved( variants.state ); }

	MaterialNames &Names() { return m_names; }

	// true at the first call for a file that several assets refer to
	bool IsFirstUse( const std::string &path ) { return m_usedFiles.insert( path ).second; }

private:
	void AddMap( const DumpContext &context );
	void AddTechnique( const MaterialTechnique &technique );
	void AddNames( const ShaderProgram &shader );
	void AddNames( const Material &material );
	void AddMaterialsOfZone( const std::vector< const Material * > &materials );
	void AddVariants( const std::string &name, const std::vector< const Material * > &materials );
	void AddLayers( const std::vector< const Material * > &materials );
	void AddLayerUses( const std::vector< MaterialLayer > &layers );
	std::vector< MaterialStates::RenderState > RenderStates( const Material &material );

	std::unordered_map< std::string, TechniqueVariants > m_techniques;
	std::unordered_map< std::string, MaterialVariants > m_materials;
	std::list< LayerMaterial > m_layerMaterials;
	const clipMap_t *m_map = nullptr;
	std::unordered_map< std::string_view, const dmaterial_t * > m_mapMaterials;
	MaterialStates m_states;
	MaterialNames m_names;
	std::unordered_set< std::string > m_usedFiles;
};

// the index of the zone, made at the first call
MaterialZone &ZoneMaterials( const DumpContext &context );

#endif
