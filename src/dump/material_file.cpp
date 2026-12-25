/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#include "material_file.h"
#include "material_names.h"

#include <algorithm>

namespace
{
	// The preview that the level editor shows: image, blend mode, clamping
	const RawTexture *FindColorMap( const RawMaterial &material )
	{
		const auto found = std::find_if( material.textures.begin(), material.textures.end(), []( const RawTexture &texture ) { return texture.name == "colorMap"; } );
		return found == material.textures.end() ? nullptr : &*found;
	}

	uint16_t BlendToolFlag( const RawMaterial &material )
	{
		const uint32_t blend = material.refStateBits[0] & GFXS0_BLEND_RGB_MASK;
		const bool isOpaque = ( blend & GFXS0_BLENDOP_RGB_MASK ) == 0;
		const bool isMultiplied = blend == BlendRgb( GFXS_BLENDOP_ADD, GFXS_BLEND_ZERO, GFXS_BLEND_SRCCOLOR );
#ifdef GAME_COD5
		if ( material.techSet.starts_with( "sky" ) )
			return MTL_TOOLFLAG_BLEND_OPAQUE;
#endif
		if ( blend == BlendRgb( GFXS_BLENDOP_ADD, GFXS_BLEND_ONE, GFXS_BLEND_ONE ) || blend == BlendRgb( GFXS_BLENDOP_ADD, GFXS_BLEND_INVDESTCOLOR, GFXS_BLEND_ONE ) )
			return MTL_TOOLFLAG_BLEND_ADD;
		if ( !isOpaque && !isMultiplied )
			return MTL_TOOLFLAG_BLEND_ALPHA;
		switch ( material.refStateBits[0] & GFXS0_ATEST_MASK )
		{
		case GFXS0_ATEST_GT_0:
			return MTL_TOOLFLAG_BLEND_GT0;
		case GFXS0_ATEST_GE_128:
			return MTL_TOOLFLAG_BLEND_GE128;
		case GFXS0_ATEST_LT_128:
			return MTL_TOOLFLAG_BLEND_LT128;
		}
		return isMultiplied ? MTL_TOOLFLAG_BLEND_MULTIPLY : MTL_TOOLFLAG_BLEND_OPAQUE;
	}

	bool IsClamped( const RawMaterial &material )
	{
		if ( material.techSet == "water" )
			return true;
		if ( material.techSet == "sky" || material.techSet.starts_with( "projected_decal" ) )
			return false;
		return std::any_of( material.textures.begin(), material.textures.end(), []( const RawTexture &texture ) {
			const bool isMainMap = texture.name == "colorMap" || texture.name == "normalMap" || texture.name == "specularMap";
			return isMainMap && !texture.water && texture.samplerState & SAMPLER_CLAMP_MASK; } );
	}

	void SortInConverterOrder( RawMaterial &material )
	{
		std::sort( material.textures.begin(), material.textures.end(), []( const RawTexture &a, const RawTexture &b ) {
			return std::make_pair( MaterialTexturePlace( a.name ), a.name ) < std::make_pair( MaterialTexturePlace( b.name ), b.name ); } );
		std::sort( material.constants.begin(), material.constants.end(), []( const RawConstant &a, const RawConstant &b ) {
			return std::make_pair( MaterialConstantPlace( a.name ), a.name ) < std::make_pair( MaterialConstantPlace( b.name ), b.name ); } );
	}

	// the strings at the end of the file, each of them once
	class StringPool
	{
	public:
		explicit StringPool( size_t fileOffset ) : m_fileOffset( fileOffset ) {}

		uint32_t Append( const std::string &text )
		{
			const size_t offset = m_fileOffset + m_data.size();
			m_data.append( text.c_str(), text.size() + 1 );
			return static_cast< uint32_t >( offset );
		}

		uint32_t Offset( const std::string &text )
		{
			for ( const auto &[known, offset] : m_shared )
			{
				if ( known == text )
					return offset;
			}
			m_shared.emplace_back( text, Append( text ) );
			return m_shared.back().second;
		}

		const std::string &Data() const { return m_data; }

	private:
		size_t m_fileOffset;
		std::string m_data;
		std::vector< std::pair< std::string, uint32_t > > m_shared;
	};

	template< class T >
	void AppendRecord( std::string &file, const T &record )
	{
		file.append( reinterpret_cast< const char * >( &record ), sizeof( T ) );
	}
}

std::string MaterialFile( RawMaterial material )
{
	SortInConverterOrder( material );

	const size_t waterCount = std::count_if( material.textures.begin(), material.textures.end(), []( const RawTexture &texture ) { return texture.water.has_value(); } );
	const size_t waterOffset = sizeof( MaterialRaw ) + material.textures.size() * sizeof( MaterialTextureDefRaw );
	const size_t constantOffset = waterOffset + waterCount * sizeof( MaterialWaterDef );
	const size_t stringOffset = constantOffset + material.constants.size() * sizeof( MaterialConstantDefRaw );
	StringPool strings( stringOffset );

	const RawTexture *colorMap = FindColorMap( material );
	MaterialRaw header = {};
	header.techSetNameOffset = strings.Append( material.techSet );
	header.nameOffset = strings.Append( material.name );
	header.refImageNameOffset = strings.Offset( colorMap ? colorMap->image : "$white" );
	header.gameFlags = material.gameFlags;
	header.sortKey = material.sortKey;
	header.textureAtlasRowCount = material.textureAtlasRowCount;
	header.textureAtlasColumnCount = material.textureAtlasColumnCount;
	header.usage = material.usage;
	header.locale = material.locale;
	header.toolFlags = BlendToolFlag( material ) | ( IsClamped( material ) ? MTL_TOOLFLAG_CLAMP : 0 ) | ( material.forModel ? MTL_TOOLFLAG_FOR_MODEL : 0 )
		| ( material.forWorld ? MTL_TOOLFLAG_FOR_WORLD : 0 ) | ( material.hasEditorMaterial ? MTL_TOOLFLAG_HAS_EDITOR_MATERIAL : 0 );
	header.autoTexScaleWidth = colorMap ? material.imageWidth : 4;
	header.autoTexScaleHeight = colorMap ? material.imageHeight : 4;
	header.surfaceFlags = material.surfaceFlags;
	header.contents = material.contents;
	header.refStateBits[0] = material.refStateBits[0];
	header.refStateBits[1] = material.refStateBits[1];
	header.textureCount = static_cast< uint16_t >( material.textures.size() );
	header.constantCount = static_cast< uint16_t >( material.constants.size() );
	header.textureTableOffset = sizeof( MaterialRaw );
	header.constantTableOffset = static_cast< uint32_t >( constantOffset );

	std::string file, waterDefs;
	AppendRecord( file, header );
	for ( const RawTexture &texture : material.textures )
	{
		MaterialTextureDefRaw record = {};
		record.nameOffset = strings.Offset( texture.name );
		record.samplerState = texture.samplerState;
		record.semantic = texture.semantic;
		if ( texture.water )
		{
			record.imageOffset = static_cast< uint32_t >( waterOffset + waterDefs.size() );
			AppendRecord( waterDefs, *texture.water );
		}
		else
			record.imageOffset = strings.Offset( texture.image );
		AppendRecord( file, record );
	}
	file += waterDefs;
	for ( const RawConstant &constant : material.constants )
	{
		MaterialConstantDefRaw record = {};
		record.nameOffset = strings.Offset( constant.name );
		std::copy( constant.literal.begin(), constant.literal.end(), record.literal );
		AppendRecord( file, record );
	}
	return file + strings.Data();
}
