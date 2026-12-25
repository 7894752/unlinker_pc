/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#include "layered_material.h"
#include "binary_util.h"
#include "material_format.h"
#include "material_info.h"
#include "material_surface.h"
#include "state_map.h"
#include "technique_name.h"
#include "core/text.h"

#include <algorithm>
#include <cctype>
#include <cstring>

namespace
{
	constexpr uint8_t NO_TECHNIQUE = 255;	// in Material::stateBitsEntry

	// what the raw files of the mod tools have, by the first letter of the layer in the name of the technique set
	struct UsualLayer
	{
		char kind;
		StateBits reference;
		std::vector< uint8_t > sortKeys;	// the most frequent first
	};

	constexpr uint8_t DECAL_SORT_KEY = 12;

	const UsualLayer USUAL_LAYERS[] =
	{
		{ 'r', { 0x08128812, 0x0D }, { 4, DECAL_SORT_KEY } },
		{ 't', { 0x0812B012, 0x0D }, { 4, DECAL_SORT_KEY, 9, 31, 30, 29, 14, 10 } },
		{ 'b', { 0x08128965, 0x0C }, { 43, DECAL_SORT_KEY, 10, 13, 9, 31, 30, 29, 11, 14, 15, 17, 39, 38 } },
		{ 'a', { 0x08128922, 0x0C }, { 43, DECAL_SORT_KEY, 39 } },
		{ 'm', { 0x08128931, 0x0C }, { DECAL_SORT_KEY, 43, 10, 11, 32 } },
	};

	// Words in the names of the original materials and the two sort keys that most of these have. The first word that fits counts. When both
	// sort keys are the same, all of them have it.
	struct NamedSortKeys
	{
		std::string_view word;
		uint8_t sortKeys[2];
	};

	constexpr NamedSortKeys NAMED_SORT_KEYS[] =
	{
		{ "decal", { DECAL_SORT_KEY, 31 } },
		{ "dec_", { DECAL_SORT_KEY, 10 } },
		{ "_blend1", { 9, 10 } },
		{ "_blend2", { 10, 13 } },
		{ "_blend3", { 11, 29 } },
		{ "_blend4", { 13, 31 } },
		{ "_blend5", { 14, 13 } },
		{ "rubble_large_blend", { 29, 29 } },
		{ "rubble_small_blend", { 29, 29 } },
		{ "rubble_tiny_blend", { 29, 29 } },
		{ "_blend", { 43, 29 } },
	};

	const UsualLayer &UsualLayerOf( std::string_view techSet )
	{
		// "unlit_multiply" has no letters in its name
		const std::vector< std::string_view > layers = TextureLayers( techSet );
		const char kind = layers.empty() ? 'm' : layers[0][0];
		return *std::find_if( std::begin( USUAL_LAYERS ), std::end( USUAL_LAYERS ), [&]( const UsualLayer &layer ) { return layer.kind == kind; } );
	}

	// "*22n_23" has the places 22 and 23; none when the name has another form
	std::vector< unsigned int > MapMaterialPlaces( std::string_view name )
	{
		std::vector< unsigned int > places;
		size_t pos = 1;
		for ( ;; )
		{
			unsigned int place = 0;
			const size_t start = pos;
			for ( ; pos < name.size() && pos < start + 6 && std::isdigit( static_cast< unsigned char >( name[pos] ) ); ++pos )
				place = place * 10 + ( name[pos] - '0' );
			if ( pos == start )
				return {};
			places.push_back( place );
			if ( pos < name.size() && name[pos] == 'n' )
				++pos;
			if ( pos == name.size() )
				return places;
			if ( name[pos++] != '_' )
				return {};
		}
	}

	// "l_sm_r0c0n0_b1c1" was made from "l_sm_r0c0n0" and "l_sm_b0c0"
	std::vector< std::string > TechniqueSetsOfLayers( std::string_view techSet )
	{
		std::vector< std::string > techSets;
		for ( std::string_view layer : TextureLayers( techSet ) )
		{
			std::string name = "l_sm_" + std::string( layer );
			std::replace( name.begin(), name.end(), static_cast< char >( '0' + techSets.size() ), '0' );
			if ( BehindLayer( techSet, layer ).starts_with( "_sco" ) )
				name += "_sco";
			techSets.push_back( layer[0] == 'm' ? "unlit_multiply" : name );
		}
		return techSets;
	}

	// The names of textures and constants in an upper layer have the number of the layer at the end. lastCharacter: 0 when it is not known.
	unsigned int LayerOfName( uint32_t hash, char lastCharacter, unsigned int layerCount, const MaterialNames &names )
	{
		for ( unsigned int layer = 1; layer < layerCount; ++layer )
		{
			const char digit = static_cast< char >( '0' + layer );
			const bool isPossible = lastCharacter == digit || !lastCharacter;
			if ( isPossible && ( names.IsKnown( RemoveLayerFromHash( hash, digit ) ) || ( lastCharacter && !names.IsKnown( hash ) ) ) )
				return layer;
		}
		return 0;
	}

	bool IsFadeTechnique( int techniqueType )
	{
#ifdef GAME_COD5
		switch ( techniqueType )
		{
		case TECHNIQUE_LIT_FADE:
		case TECHNIQUE_LIT_SUN_FADE:
		case TECHNIQUE_LIT_SUN_SHADOW_FADE:
		case TECHNIQUE_LIT_SPOT_FADE:
		case TECHNIQUE_LIT_SPOT_SHADOW_FADE:
		case TECHNIQUE_LIT_OMNI_FADE:
		case TECHNIQUE_LIT_OMNI_SHADOW_FADE:
		case TECHNIQUE_LIT_FADE_CHARRED:
		case TECHNIQUE_LIT_SUN_FADE_CHARRED:
		case TECHNIQUE_LIT_SUN_SHADOW_FADE_CHARRED:
		case TECHNIQUE_LIT_SPOT_FADE_CHARRED:
		case TECHNIQUE_LIT_SPOT_SHADOW_FADE_CHARRED:
		case TECHNIQUE_LIT_OMNI_FADE_CHARRED:
		case TECHNIQUE_LIT_OMNI_SHADOW_FADE_CHARRED:
			return true;
		}
#endif
		return false;
	}

	/*
	The shader of a layered material multiplies the colors with the alpha of the layer, so the linker replaces the source factor of the lowest
	layer with "One". An alpha test gives way to the blending of an upper layer; then the render state does not show the one of this layer
	and the function returns false. usual: the state that the usual layer of this kind would have.
	*/
	bool RestoreBlend( const StateBits &usual, StateBits &bits )
	{
		const auto isOpaque = []( const StateBits &state ) { return ( state[0] & GFXS0_DSTBLEND_RGB_MASK ) == GFXS_BLEND_ZERO << 4; };
		if ( isOpaque( bits ) )
			return true;
		if ( isOpaque( usual ) )
			return false;
		const uint32_t changed = ( usual[0] & GFXS0_BLEND_RGB_MASK & ~GFXS0_SRCBLEND_RGB_MASK ) | GFXS_BLEND_ONE;
		if ( ( usual[0] & GFXS0_SRCBLEND_RGB_MASK ) != GFXS_BLEND_ZERO && ( bits[0] & GFXS0_BLEND_RGB_MASK ) == changed )
			bits[0] = ( bits[0] & ~GFXS0_BLEND_RGB_MASK ) | ( usual[0] & GFXS0_BLEND_RGB_MASK );
		return true;
	}
}

bool IsLayeredMaterial( const Material &material )
{
	return WithoutStubMark( material.info.name ).starts_with( '*' );
}

std::span< const dmaterial_t > MaterialListOfMap( const clipMap_t *map )
{
	return map ? std::span< const dmaterial_t >( map->materials, map->numMaterials ) : std::span< const dmaterial_t >();
}

std::string_view MapMaterialName( const dmaterial_t &mapMaterial )
{
	const std::string_view field( mapMaterial.material, sizeof( mapMaterial.material ) );
	return field.substr( 0, field.find( '\0' ) );
}

std::vector< MaterialLayer > LayersOfMaterial( const Material &layered, const clipMap_t *map )
{
	if ( !layered.techniqueSet )
		return {};
	const std::span< const dmaterial_t > mapMaterials = MaterialListOfMap( map );
	const std::vector< unsigned int > places = MapMaterialPlaces( WithoutStubMark( layered.info.name ) );
	const std::vector< std::string > techSets = TechniqueSetsOfLayers( WithoutStubMark( layered.techniqueSet->name ) );
	const bool isInMap = std::all_of( places.begin(), places.end(), [&]( unsigned int place ) { return place < mapMaterials.size(); } );
	if ( places.size() != techSets.size() || !isInMap )
		return {};

	std::vector< MaterialLayer > layers;
	for ( unsigned int i = 0; i < places.size(); ++i )
		layers.push_back( { &layered, i, &mapMaterials[places[i]], techSets[i] } );
	return layers;
}

LayerMaterial::LayerMaterial( const MaterialLayer &layer, const MaterialNames &names ) : m_layer( layer )
{
	const Material &layered = *layer.layered;
	const uint32_t surfaceFlags = layer.mapMaterial->surfaceFlags;
	const uint32_t surfaceType = SURF_TYPEINDEX( surfaceFlags );
	m_name = "wc/" + std::string( MapMaterialName( *layer.mapMaterial ) );
	// the technique set itself can be in another fastfile
	m_techSetName = ",wc_" + layer.techSet;
	m_techSet.name = m_techSetName.c_str();

	m_material.info.name = m_name.c_str();
	m_material.techniqueSet = &m_techSet;
	m_material.info.textureAtlasRowCount = 1;
	m_material.info.textureAtlasColumnCount = 1;
	m_material.info.surfaceTypeBits = surfaceType ? 1 << ( surfaceType - 1 ) : 0;
	m_material.info.gameFlags = GameFlagsOfSurface( surfaceFlags );
	if ( IsTechniqueSetKind( layer.techSet, "l" ) )
		m_material.info.gameFlags |= layered.info.gameFlags & ( MTL_GAMEFLAG_LIGHTMAP | MTL_GAMEFLAG_REFLECTION_PROBE );
	TakeTextures( names );
	TakeConstants( names );
	SetSortKey( PossibleSortKeys().front() );
}

void LayerMaterial::AddUse( unsigned int number, uint8_t sortKeyBelow, uint8_t sortKeyAbove )
{
	++m_useCount;
	m_numberSum += number;
	m_lowestSortKey = std::max( m_lowestSortKey, sortKeyBelow );
	m_highestSortKey = std::min( m_highestSortKey, sortKeyAbove );
}

std::vector< uint8_t > LayerMaterial::PossibleSortKeys() const
{
	if ( !HasUsualStates() )
		return { m_layer.layered->info.sortKey };

	std::vector< uint8_t > sortKeys = UsualLayerOf( m_layer.techSet ).sortKeys;
	const auto named = std::find_if( std::begin( NAMED_SORT_KEYS ), std::end( NAMED_SORT_KEYS ),
		[this]( const NamedSortKeys &entry ) { return Contains( m_name, entry.word ); } );
	if ( named != std::end( NAMED_SORT_KEYS ) )
	{
		// then the sort key of the others is the last choice
		std::rotate( sortKeys.begin(), sortKeys.begin() + 1, sortKeys.end() );
		sortKeys.insert( sortKeys.begin(), std::begin( named->sortKeys ), std::end( named->sortKeys ) );
		if ( named->sortKeys[0] == named->sortKeys[1] )
			sortKeys.resize( 1 );
	}
	std::erase_if( sortKeys, [this]( uint8_t sortKey ) { return sortKey < m_lowestSortKey || sortKey > m_highestSortKey; } );
	if ( sortKeys.empty() )
		sortKeys.push_back( m_lowestSortKey );
	return sortKeys;
}

void LayerMaterial::SetSortKey( uint8_t sortKey )
{
	m_material.info.sortKey = sortKey;
	TakeRenderStates();
}

void LayerMaterial::TakeTextures( const MaterialNames &names )
{
	const Material &layered = *m_layer.layered;
	const unsigned int layerCount = static_cast< unsigned int >( TextureLayers( layered.techniqueSet->name ).size() );
	const char digit = static_cast< char >( '0' + m_layer.number );
	for ( MaterialTextureDef texture : TexturesOf( layered ) )
	{
		if ( LayerOfName( texture.nameHash, texture.nameEnd, layerCount, names ) != m_layer.number )
			continue;
		if ( m_layer.number > 0 )
		{
			texture.nameHash = RemoveLayerFromHash( texture.nameHash, digit );
			texture.nameEnd = '\0';
		}
		// The linker makes the mip maps of all layers smooth; the original files have NEAREST
		const bool isChanged = texture.semantic == TS_COLOR_MAP || texture.semantic == TS_NORMAL_MAP;
		if ( isChanged && ( texture.samplerState & SAMPLER_MIPMAP_MASK ) == SAMPLER_MIPMAP_LINEAR )
			texture.samplerState = ( texture.samplerState & ~SAMPLER_MIPMAP_MASK ) | SAMPLER_MIPMAP_NEAREST;
		m_textures.push_back( texture );
	}
	m_material.textureTable = m_textures.data();
	m_material.textureCount = static_cast< unsigned char >( m_textures.size() );
}

void LayerMaterial::TakeConstants( const MaterialNames &names )
{
	const Material &layered = *m_layer.layered;
	const unsigned int layerCount = static_cast< unsigned int >( TextureLayers( layered.techniqueSet->name ).size() );
	const char digit = static_cast< char >( '0' + m_layer.number );
	for ( MaterialConstantDef constant : ConstantsOf( layered ) )
	{
		const size_t length = strnlen( constant.name, sizeof( constant.name ) );
		// a longer name is cut, with the number behind it
		const char lastCharacter = length > 0 && length < sizeof( constant.name ) ? constant.name[length - 1] : '\0';
		if ( LayerOfName( constant.nameHash, lastCharacter, layerCount, names ) != m_layer.number )
			continue;
		if ( m_layer.number > 0 )
		{
			constant.nameHash = RemoveLayerFromHash( constant.nameHash, digit );
			if ( length > 0 && constant.name[length - 1] == digit )
				constant.name[length - 1] = '\0';
		}
		m_constants.push_back( constant );
	}
	m_material.constantTable = m_constants.data();
	m_material.constantCount = static_cast< unsigned char >( m_constants.size() );
}

void LayerMaterial::TakeRenderStates()
{
	const Material &layered = *m_layer.layered;
	const std::span< const GfxStateBits > layeredStates = StateBitsOf( layered );
	StateBits usualReference = UsualLayerOf( m_layer.techSet ).reference;
	if ( IsDecalSortKey( m_material.info.sortKey ) )
		usualReference[1] |= GFXS1_POLYGON_OFFSET_1;
	unsigned char count = 0;
	for ( int type = 0; type < TECHNIQUE_COUNT; ++type )
	{
		m_material.stateBitsEntry[type] = NO_TECHNIQUE;
		if ( layered.stateBitsEntry[type] >= layeredStates.size() )
			continue;
		const GfxStateBits &layeredBits = layeredStates[layered.stateBitsEntry[type]];
		const StateBits usual = ApplyStateMap( *StockStateMapOfType( m_layer.techSet, false, type ), usualReference, false );
		StateBits bits = { layeredBits.loadBits[0], layeredBits.loadBits[1] };
		if ( HasUsualStates() )
			bits = usual;
		else if ( !IsFadeTechnique( type ) && !RestoreBlend( usual, bits ) )
			continue;
		m_stateBits[count] = { { bits[0], bits[1] } };
		m_material.stateBitsEntry[type] = count++;
	}
	m_material.stateBitsTable = m_stateBits.data();
	m_material.stateBitsCount = count;
}
