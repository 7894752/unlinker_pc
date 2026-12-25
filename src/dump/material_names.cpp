/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#include "material_names.h"

#include <algorithm>

namespace
{
	constexpr std::string_view TEXTURE_NAMES[] = {
		"colorMap", "colorDetailMap", "detailMap", "normalMap", "specularMap", "specularDetailMap", "clothcharrMaskMap", "clothcharrColorMap", "clothcharrNormalMap",
		"cwWetnessMap", "cwWetCosineMap", "eyeballGlossMap", "eyeballSphereMap", "subLayerBaseTexture", "subLayerMultiplyTexture", "colorMap01",
	};

	constexpr std::string_view CONSTANT_NAMES[] = {
		"colorDetailScale", "detailScale", "falloffParms", "falloffBeginColor", "falloffEndColor", "featherParms", "waterColor", "waterParams", "waterScroll0",
		"waterScroll1", "waterScroll2", "waterSkyColor", "waterGroundColor", "waterSunValues",
#ifdef GAME_COD5
		"eyeOffsetParms", "distortionScale",
#endif
		"cloudLightColor", "cloudDarkColor", "cloudLiningColor", "cloudLiningSize", "oceanFoamValues", "oceanShoreValues", "oceanBumpValues", "envMapParms",
#ifdef GAME_COD4
		"eyeOffsetParms",
#endif
		"specDetailScale", "colorTint",
#ifdef GAME_COD4
		"distortionScale",
#endif
		"clothcharrMaskMapScale", "clothcharrColorMapScale", "clothcharrEmberColorAndBrightness", "uvScroll", "dynamicFoliageFlexibility",
		"dynamicFoliageSunDiffuseMinMax", "cwWetColor", "cwWaterLevelHeight", "cwWetSpecularity", "cwEnvMapParms", "cwWetnessInvert", "eyeballGlossScale",
		"eyeballEyeScale", "eyeballEyeCenter", "treeCanopyMinimumSway", "treeCanopyScaleRotationAngles", "treeCanopyAmbientOcclusion", "treeCanopyScatterColor",
		"treeCanopyLightingAmount", "subLayerBaseScroll", "subLayerMultiplyScroll",
	};

	constexpr uint32_t HASH_FACTOR = 33;
	constexpr uint32_t INVERSE_HASH_FACTOR = 0x3E0F83E1;
	static_assert( HASH_FACTOR * INVERSE_HASH_FACTOR == 1 );

	uint32_t AppendToHash( uint32_t hash, char c )
	{
		return ( static_cast< uint8_t >( c ) | 0x20u ) ^ HASH_FACTOR * hash;
	}

	uint32_t RemoveFromHash( uint32_t hash, char c )
	{
		return ( hash ^ ( static_cast< uint8_t >( c ) | 0x20u ) ) * INVERSE_HASH_FACTOR;
	}

	uint32_t HashMaterialName( std::string_view name )
	{
		uint32_t hash = 0;
		for ( char c : name )
			hash = AppendToHash( hash, c );
		return hash;
	}

	constexpr std::string_view FREE_CHARACTERS = "abcdefghijklmnopqrstuvwxyz0123456789";

	// Calls visit( hash, characters ) for all texts of this length behind (or, with RemoveFromHash, in front of) a hash.
	template< class Step, class Visit >
	bool ForAllTexts( uint32_t hash, std::string &characters, size_t length, Step step, Visit visit )
	{
		if ( characters.size() == length )
			return visit( hash, characters );
		for ( char c : FREE_CHARACTERS )
		{
			characters.push_back( c );
			const bool found = ForAllTexts( step( hash, c ), characters, length, step, visit );
			characters.pop_back();
			if ( found )
				return true;
		}
		return false;
	}

	/*
	A name with a certain hash, start and end. Seven free characters are enough: 36 to the power of 7 texts for 2 to the power of 32 hashes.
	Three of them are tried from the start, four from the end; the name is found where both meet.
	*/
	std::string MakeUpName( uint32_t hash, std::string_view start, std::string_view end )
	{
		const uint32_t first = HashMaterialName( start );
		uint32_t last = hash;
		for ( size_t i = end.size(); i > 0; --i )
			last = RemoveFromHash( last, end[i - 1] );
		if ( first == last )
			return std::string( start ) + std::string( end );

		std::unordered_map< uint32_t, std::string > fromStart;
		std::string characters;
		ForAllTexts( first, characters, 3, AppendToHash, [&]( uint32_t reached, const std::string &text ) {
			fromStart.emplace( reached, text );
			return false; } );

		std::string name;
		ForAllTexts( last, characters, 4, RemoveFromHash, [&]( uint32_t reached, const std::string &text ) {
			const auto match = fromStart.find( reached );
			if ( match == fromStart.end() )
				return false;
			name = std::string( start ) + match->second + std::string( text.rbegin(), text.rend() ) + std::string( end );
			return true; } );
		return name;
	}
}

uint32_t RemoveLayerFromHash( uint32_t hash, char layerDigit )
{
	return RemoveFromHash( hash, layerDigit );
}

size_t MaterialTexturePlace( std::string_view name )
{
	return std::find( std::begin( TEXTURE_NAMES ), std::end( TEXTURE_NAMES ), name ) - std::begin( TEXTURE_NAMES );
}

size_t MaterialConstantPlace( std::string_view name )
{
	return std::find( std::begin( CONSTANT_NAMES ), std::end( CONSTANT_NAMES ), name ) - std::begin( CONSTANT_NAMES );
}

MaterialNames::MaterialNames()
{
	for ( std::string_view name : TEXTURE_NAMES )
		Add( name );
	for ( std::string_view name : CONSTANT_NAMES )
		Add( name );
}

void MaterialNames::Add( std::string_view name )
{
	m_names.emplace( HashMaterialName( name ), name );
}

const std::string &MaterialNames::Find( uint32_t hash, std::string_view start, std::string_view end )
{
	auto known = m_names.find( hash );
	if ( known == m_names.end() )
	{
		known = m_names.emplace( hash, MakeUpName( hash, start, end ) ).first;
		m_madeUp.insert( hash );
	}
	return known->second;
}
