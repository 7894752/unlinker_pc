/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#include "material_zone.h"
#include "binary_util.h"
#include "material_format.h"
#include "material_order.h"
#include "shader_code.h"
#include "technique_name.h"
#include "core/dump.h"
#include "core/text.h"

#include <algorithm>

namespace
{
	ShaderModel ShaderModelOf( const MaterialTechnique &technique )
	{
		const MaterialVertexShader *shader = technique.passCount ? technique.passArray[0].vertexShader : nullptr;
		return shader && shader->prog.loadDef.loadForRenderer == SHADER_MODEL_2 ? SHADER_MODEL_2 : SHADER_MODEL_3;
	}

	// Shaders and materials use the same names, but a sampler has the additional word "Sampler" or "_Sampler"
	std::string MaterialParameterName( std::string name )
	{
		for ( std::string_view word : { "_Sampler", "Sampler" } )
		{
			const size_t pos = name.find( word );
			if ( pos != std::string::npos )
				name.erase( pos, word.size() );
		}
		return name;
	}
}

MaterialZone &ZoneMaterials( const DumpContext &context )
{
	static MaterialZone zone( context );
	return zone;
}

MaterialZone::MaterialZone( const DumpContext &context )
{
	for ( size_t i = 0; i < context.AssetCount( ASSET_TYPE_TECHNIQUE_SET ); ++i )
	{
		const auto *techSet = static_cast< const MaterialTechniqueSet * >( context.AssetAt( ASSET_TYPE_TECHNIQUE_SET, i ) );
		for ( const MaterialTechnique *technique : techSet->techniques )
		{
			if ( technique && technique->name )
				AddTechnique( *technique );
		}
	}
	AddMap( context );

	std::vector< const Material * > materials;
	for ( size_t i = 0; i < context.AssetCount( ASSET_TYPE_MATERIAL ); ++i )
		materials.push_back( static_cast< const Material * >( context.AssetAt( ASSET_TYPE_MATERIAL, i ) ) );
	AddMaterialsOfZone( materials );
	AddLayers( materials );
	m_states.Solve();
}

void MaterialZone::AddMap( const DumpContext &context )
{
	for ( const int type : { ASSET_TYPE_CLIPMAP, ASSET_TYPE_CLIPMAP_PVS } )
	{
		if ( !m_map )
			m_map = static_cast< const clipMap_t * >( context.FindFirstAsset( type ) );
	}
	for ( const dmaterial_t &mapMaterial : MaterialListOfMap( m_map ) )
		m_mapMaterials.emplace( MapMaterialName( mapMaterial ), &mapMaterial );
}

void MaterialZone::AddMaterialsOfZone( const std::vector< const Material * > &materials )
{
	std::vector< std::string > names;	// in the order of the zone
	std::unordered_map< std::string, std::vector< const Material * > > variantsOfName;
	for ( const Material *material : materials )
	{
		if ( IsLayeredMaterial( *material ) )
			continue;
		AddNames( *material );
		const std::string name( RawMaterialName( *material ) );
		std::vector< const Material * > &variants = variantsOfName[name];
		if ( variants.empty() )
			names.push_back( name );
		const std::string_view fullName = WithoutStubMark( material->info.name );
		if ( std::none_of( variants.begin(), variants.end(), [&]( const Material *variant ) { return fullName == WithoutStubMark( variant->info.name ); } ) )
			variants.push_back( material );
	}
	for ( const std::string &name : names )
		AddVariants( name, variantsOfName[name] );
}

void MaterialZone::AddLayerUses( const std::vector< MaterialLayer > &layers )
{
	const auto findLayerMaterial = [this]( const MaterialLayer &layer ) {
		return std::find_if( m_layerMaterials.begin(), m_layerMaterials.end(),
			[&]( const LayerMaterial &entry ) { return RawMaterialName( entry.Get() ) == MapMaterialName( *layer.mapMaterial ); } );
	};
	for ( unsigned int number = 0; number < layers.size(); ++number )
	{
		const auto layerMaterial = findLayerMaterial( layers[number] );
		if ( layerMaterial == m_layerMaterials.end() )
			continue;
		uint8_t sortKeyBelow = 0;
		uint8_t sortKeyAbove = UINT8_MAX;
		for ( unsigned int other = 0; other < layers.size(); ++other )
		{
			const auto otherMaterial = m_materials.find( std::string( MapMaterialName( *layers[other].mapMaterial ) ) );
			if ( otherMaterial == m_materials.end() )
				continue;
			const uint8_t sortKey = otherMaterial->second.materials.front()->info.sortKey;
			if ( other < number )
				sortKeyBelow = std::max( sortKeyBelow, sortKey );
			else
				sortKeyAbove = std::min( sortKeyAbove, sortKey );
		}
		layerMaterial->AddUse( number, sortKeyBelow, sortKeyAbove );
	}
}

// The best source for a material is the layered material in which it is the lowest layer.
void MaterialZone::AddLayers( const std::vector< const Material * > &materials )
{
	std::map< std::string, MaterialLayer > missing;
	std::vector< std::vector< MaterialLayer > > layersOfMaterials;
	for ( const Material *material : materials )
	{
		if ( !IsLayeredMaterial( *material ) )
			continue;
		layersOfMaterials.push_back( LayersOfMaterial( *material, m_map ) );
		for ( const MaterialLayer &layer : layersOfMaterials.back() )
		{
			const std::string name( MapMaterialName( *layer.mapMaterial ) );
			if ( m_materials.count( name ) )
				continue;
			const auto [entry, isNew] = missing.emplace( name, layer );
			if ( !isNew && layer.number < entry->second.number )
				entry->second = layer;
		}
	}
	for ( const auto &[name, layer] : missing )
		m_layerMaterials.emplace_back( layer, m_names );
	for ( const std::vector< MaterialLayer > &layers : layersOfMaterials )
		AddLayerUses( layers );
	MaterialOrder( materials ).FindSortKeys( m_layerMaterials );
	for ( const LayerMaterial &layer : m_layerMaterials )
	{
		AddNames( layer.Get() );
		AddVariants( std::string( RawMaterialName( layer.Get() ) ), { &layer.Get() } );
	}
}

void MaterialZone::AddTechnique( const MaterialTechnique &technique )
{
	TechniqueVariants &variants = m_techniques.try_emplace( technique.name, TechniqueVariants{} ).first->second;
	const MaterialTechnique *&variant = variants[ShaderModelOf( technique )];
	if ( variant )
		return;
	variant = &technique;
	for ( unsigned int i = 0; i < technique.passCount; ++i )
	{
		AddNames( VertexShaderOf( technique.passArray[i] ) );
		AddNames( PixelShaderOf( technique.passArray[i] ) );
	}
}

void MaterialZone::AddNames( const ShaderProgram &shader )
{
	ShaderCode code;
	if ( !ReadShaderCode( shader, code ) )
		return;
	for ( const ShaderUniform &uniform : code.uniforms )
		m_names.Add( MaterialParameterName( uniform.name ) );
}

void MaterialZone::AddNames( const Material &material )
{
	for ( const MaterialTextureDef &texture : TexturesOf( material ) )
		m_names.Find( texture.nameHash, TextureNameStart( texture ), TextureNameEnd( texture ) );
	for ( const MaterialConstantDef &constant : ConstantsOf( material ) )
	{
		const std::string_view start = ConstantNameStart( constant );
		if ( start.size() < sizeof( constant.name ) )
			m_names.Add( start );
		m_names.Find( constant.nameHash, start, {} );
	}
}

void MaterialZone::AddVariants( const std::string &name, const std::vector< const Material * > &materials )
{
	std::vector< MaterialStates::RenderState > states;
	for ( const Material *material : materials )
	{
		const std::vector< MaterialStates::RenderState > statesOfVariant = RenderStates( *material );
		states.insert( states.end(), statesOfVariant.begin(), statesOfVariant.end() );
	}
	const Material &first = *materials.front();
	const bool isDecal = IsDecalSortKey( first.info.sortKey ) || IsTechniqueSetKind( RawTechniqueSetName( first ), "projected" );
	const GeometryFlags geometry = UsualGeometry( first, std::any_of( materials.begin(), materials.end(), IsWorldMaterial ) );
	m_materials[name] = { materials, geometry, m_states.AddMaterial( states, geometry.forModel, isDecal ) };
}

std::vector< MaterialStates::RenderState > MaterialZone::RenderStates( const Material &material )
{
	std::vector< MaterialStates::RenderState > states;
	const MaterialTechniqueSet *techSet = material.techniqueSet;
	if ( !techSet || !techSet->name )
		return states;
	const std::span< const GfxStateBits > stateBits = StateBitsOf( material );
	const bool isInFile = techSet->name[0] != ',';
	const std::string_view techSetName = WithoutStubMark( techSet->name );
	const bool isModel = GeometryPrefix( techSetName ).starts_with( 'm' );
	for ( int type = 0; type < TECHNIQUE_COUNT; ++type )
	{
		const MaterialTechnique *technique = techSet->techniques[type];
		if ( technique && !technique->name )
			continue;
		// 255 in stateBitsEntry says that there is no such technique
		const unsigned int first = material.stateBitsEntry[type];
		const unsigned int passCount = !isInFile ? 1 : technique ? technique->passCount : 0;
		for ( unsigned int pass = 0; pass < passCount && first + pass < stateBits.size(); ++pass )
		{
			const int number = isInFile ? m_states.NumberOfPass( technique->name, pass ) : m_states.NumberOfUnknownPass( BaseTechniqueSetName( techSetName ), isModel, type );
			const GfxStateBits &bits = stateBits[first + pass];
			states.push_back( { number, { bits.loadBits[0], bits.loadBits[1] } } );
		}
	}
	return states;
}

const TechniqueVariants &MaterialZone::VariantsOfTechnique( const MaterialTechnique *technique ) const
{
	return m_techniques.find( technique->name )->second;
}

const StateMap &MaterialZone::StateMapOfPass( std::string_view technique, unsigned int pass )
{
	return m_states.StateMapOfPass( m_states.NumberOfPass( technique, pass ) );
}

const dmaterial_t *MaterialZone::MapMaterial( std::string_view name ) const
{
	const auto found = m_mapMaterials.find( name );
	return found == m_mapMaterials.end() ? nullptr : found->second;
}

GeometryFlags MaterialZone::GeometryOfMaterial( const MaterialVariants &variants ) const
{
	// The linker takes the smallest polygon offset away from materials that are not for models. So the render states can prove that the usual
	// choice is wrong.
	const bool forModel = ReferenceOfMaterial( variants ).forModel;
	return forModel == variants.usualGeometry.forModel ? variants.usualGeometry : GeometryFlags{ forModel, !forModel };
}

const MaterialVariants &MaterialZone::VariantsOfMaterial( const Material *material )
{
	const std::string name( RawMaterialName( *material ) );
	if ( !m_materials.count( name ) )
	{
		// a material that got its old name back only now
		AddVariants( name, { material } );
		m_states.Solve();
	}
	return m_materials[name];
}
