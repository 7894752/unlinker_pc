/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#include "asset_uses.h"
#include "character_list.h"
#include "text.h"

#include <cctype>
#include <iterator>
#include <string>
#include <utility>

namespace
{
	constexpr std::string_view RUMBLE_HEADER = "RUMBLE";
	constexpr std::string_view LEGACY_XMODEL_PREFIX = "xmodel/";

	class UseList
	{
	public:
		void Add( XAssetType type, std::string_view name )
		{
			name = WithoutStubMark( name );
			if ( !name.empty() )
				m_uses.push_back( AssetName{ type, std::string( name ) } );
		}

		std::vector< AssetName > Take()
		{
			return std::move( m_uses );
		}

	private:
		std::vector< AssetName > m_uses;
	};

	// A rumble file names two graph files. They only come along when a weapon loads it, not when it is listed as a raw file
	void AddRumbleUses( const LoadedZone &zone, const AssetIndex &index, const std::string &rumbleFile, UseList &uses )
	{
		uses.Add( ASSET_TYPE_RAWFILE, rumbleFile );
		const int asset = index.Find( ASSET_TYPE_RAWFILE, rumbleFile );
		std::string_view content = asset >= 0 ? TextOfRawFile( *zone.allAssets[asset].header.rawfile ) : std::string_view();
		if ( !content.starts_with( RUMBLE_HEADER ) )
			return;
		content.remove_prefix( RUMBLE_HEADER.size() );
		for ( const char *key : { "highRumbleFile", "lowRumbleFile" } )
		{
			const std::string graph = InfoValue( content, key );
			if ( !graph.empty() )
				uses.Add( ASSET_TYPE_RAWFILE, "rumble/" + graph );
		}
	}

	void AddWeaponUses( const LoadedZone &zone, const AssetIndex &index, const WeaponDef *weapon, UseList &uses )
	{
		for ( size_t i = 1; i < std::size( weapon->szXAnims ); ++i )
			uses.Add( ASSET_TYPE_XANIMPARTS, View( weapon->szXAnims[i] ) );
		for ( const char *rumble : { weapon->fireRumble, weapon->meleeImpactRumble } )
		{
			if ( rumble && rumble[0] )
				AddRumbleUses( zone, index, std::string( "rumble/" ) + rumble, uses );
		}
	}

	void AddEffectUses( const FxEffectDef *effect, UseList &uses )
	{
		const int elemCount = effect->elemDefCountLooping + effect->elemDefCountOneShot + effect->elemDefCountEmission;
		for ( int i = 0; i < elemCount; ++i )
		{
			const FxElemDef &elem = effect->elemDefs[i];
			uses.Add( ASSET_TYPE_FX, View( elem.effectOnImpact.name ) );
			uses.Add( ASSET_TYPE_FX, View( elem.effectOnDeath.name ) );
			uses.Add( ASSET_TYPE_FX, View( elem.effectEmitted.name ) );
			if ( elem.elemType != FX_ELEM_TYPE_RUNNER )
				continue;
			for ( int visual = 0; visual < elem.visualCount; ++visual )
				uses.Add( ASSET_TYPE_FX, View( ( elem.visualCount == 1 ? elem.visuals.instance : elem.visuals.array[visual] ).effectDef.name ) );
		}
	}

	// Technique set names are made of parts such as "l_sm_r0c0n0s0". A material brings along the sets in which its optional parts are left
	// out, each of them with both kinds of shadow maps
	std::vector< std::string > TechniqueSetVariants( std::string_view name )
	{
		struct Part
		{
			std::string text;
			bool afterUnderscore;
			int group;	// bit of the optional part, 0 when the part is always there
		};
		constexpr int GROUP_SHADOW = 1 << 6;

		auto partGroup = []( const std::string &text )
		{
			if ( text == "sm" || text == "hsm" )
				return GROUP_SHADOW;
			if ( text.size() == 2 && text[1] >= '0' && text[1] <= '4' )
				return text[0] == 's' ? 1 : text[0] == 'd' ? 2 : text[0] == 'n' ? 4 : 0;
			return text == "zfeather" ? 8 : text == "outdoor" ? 16 : text == "twk" ? 32 : 0;
		};

		std::vector< Part > parts;
		int groups = 0;
		for ( size_t pos = 0; pos < name.size(); )
		{
			const bool afterUnderscore = pos > 0 && name[pos - 1] == '_';
			size_t end = pos;
			while ( end < name.size() && name[end] != '_'
				&& !( end > pos && std::isdigit( static_cast< unsigned char >( name[end - 1] ) ) && !std::isdigit( static_cast< unsigned char >( name[end] ) ) ) )
				++end;
			std::string text( name.substr( pos, end - pos ) );
			const int group = partGroup( text );
			groups |= group;
			parts.push_back( Part{ std::move( text ), afterUnderscore, group } );
			pos = ( end < name.size() && name[end] == '_' ) ? end + 1 : end;
		}

		const int optional = groups & ~GROUP_SHADOW;
		std::vector< std::string > names;
		for ( const char *shadow : { "sm", "hsm" } )
		{
			for ( int kept = optional; ; kept = ( kept - 1 ) & optional )
			{
				std::string variant;
				for ( const Part &part : parts )
				{
					if ( part.group && part.group != GROUP_SHADOW && !( part.group & kept ) )
						continue;
					if ( part.afterUnderscore && !variant.empty() )
						variant += '_';
					variant += part.group == GROUP_SHADOW ? std::string( shadow ) : part.text;
				}
				names.push_back( std::move( variant ) );
				if ( kept == 0 )
					break;
			}
			if ( !( groups & GROUP_SHADOW ) )
				break;
		}
		return names;
	}

	void AddMaterialUses( const Material *material, UseList &uses )
	{
		if ( !material->techniqueSet )
			return;
		for ( const AssetName &use : TechniqueSetsOfMaterial( WithoutStubMark( View( material->techniqueSet->name ) ) ) )
			uses.Add( use.type, use.name );
	}

	void AddMapUses( const clipMap_t *map, XAssetType gameMapType, UseList &uses )
	{
		const std::string_view name = View( map->name );
		uses.Add( ASSET_TYPE_COMWORLD, name );
		uses.Add( ASSET_TYPE_GFXWORLD, name );
		uses.Add( ASSET_TYPE_MAP_ENTS, name );
		uses.Add( gameMapType, name );
#ifdef GAME_COD5
		if ( gameMapType == ASSET_TYPE_GAMEWORLD_SP )
		{
			std::string_view stem = name.substr( name.find_last_of( "/\\" ) + 1 );
			uses.Add( ASSET_TYPE_RAWFILE, "clouds/" + std::string( stem.substr( 0, stem.find( '.' ) ) ) + ".cloud" );
		}
#endif
	}

	void AddModelUse( std::string_view model, UseList &uses )
	{
		if ( StartsWithNoCase( model, LEGACY_XMODEL_PREFIX ) )
			model.remove_prefix( LEGACY_XMODEL_PREFIX.size() );
		if ( !model.starts_with( '*' ) )
			uses.Add( ASSET_TYPE_XMODEL, model );
	}

	void AddEntityUses( const MapEnts *mapEnts, bool isMultiplayer, UseList &uses )
	{
		const std::vector< MapEntity > entities = ParseMapEntities( View( mapEnts->entityString ) );
#ifdef GAME_COD5
		if ( !entities.empty() )
			AddModelUse( entities[0].Value( "skyboxmodel" ), uses );
#endif
		for ( size_t i = 1; i < entities.size(); ++i )
		{
			const MapEntity &entity = entities[i];
			const std::string_view className = entity.Value( "classname" );
			if ( StartsWithNoCase( className, "actor_" ) )
			{
				uses.Add( ASSET_TYPE_RAWFILE, "aitype/" + std::string( className.substr( 6 ) ) + ".gsc" );
			}
			else if ( EqualsNoCase( className, "misc_mg42" ) || EqualsNoCase( className, "misc_turret" ) )
			{
				if ( !entity.Value( "weaponinfo" ).empty() )
					uses.Add( ASSET_TYPE_WEAPON, ( isMultiplayer ? "mp/" : "sp/" ) + std::string( entity.Value( "weaponinfo" ) ) );
			}
#ifdef GAME_COD4
			else if ( EqualsNoCase( className, "script_model" ) )
			{
				AddModelUse( entity.Value( "model" ), uses );
			}
#else
			else if ( EqualsNoCase( className, "script_model" ) )
			{
				if ( entity.Value( "destructibledef" ).empty() )
					AddModelUse( entity.Value( "model" ), uses );
				else
					uses.Add( ASSET_TYPE_DESTRUCTIBLEDEF, entity.Value( "destructibledef" ) );
			}
			else if ( EqualsNoCase( className, "script_vehicle" ) )
			{
				AddModelUse( entity.Value( "model" ), uses );
				uses.Add( ASSET_TYPE_DESTRUCTIBLEDEF, entity.Value( "destructibledef" ) );
				if ( !entity.Value( "vehicletype" ).empty() )
					uses.Add( ASSET_TYPE_RAWFILE, "vehicles/" + std::string( entity.Value( "vehicletype" ) ) );
			}
#endif
		}
	}
}

std::vector< AssetName > TechniqueSetsOfMaterial( std::string_view techniqueSet )
{
	std::vector< AssetName > sets;
	for ( const std::string &name : TechniqueSetVariants( techniqueSet ) )
	{
		sets.push_back( AssetName{ ASSET_TYPE_TECHNIQUE_SET, name } );
#ifdef GAME_COD4
		sets.push_back( AssetName{ ASSET_TYPE_TECHNIQUE_SET, "sm2/" + name } );
#endif
	}
	return sets;
}

std::vector< AssetName > AssetsUsedByName( const LoadedZone &zone, const AssetIndex &index, const ZoneAsset &asset )
{
	UseList uses;
	CharacterList list;
	switch ( asset.type )
	{
	case ASSET_TYPE_WEAPON:
		AddWeaponUses( zone, index, asset.header.weapon, uses );
		break;
	case ASSET_TYPE_FX:
		AddEffectUses( asset.header.fx, uses );
		break;
	case ASSET_TYPE_MATERIAL:
		AddMaterialUses( asset.header.material, uses );
		break;
	case ASSET_TYPE_COMWORLD:
		for ( unsigned int i = 0; i < asset.header.comWorld->primaryLightCount; ++i )
			uses.Add( ASSET_TYPE_LIGHT_DEF, View( asset.header.comWorld->primaryLights[i].defName ) );
		break;
	case ASSET_TYPE_CLIPMAP:
		AddMapUses( asset.header.clipMap, ASSET_TYPE_GAMEWORLD_SP, uses );
		break;
	case ASSET_TYPE_CLIPMAP_PVS:
		AddMapUses( asset.header.clipMap, ASSET_TYPE_GAMEWORLD_MP, uses );
		break;
	case ASSET_TYPE_MAP_ENTS:
		AddEntityUses( asset.header.mapEnts, zone.isMultiplayer, uses );
		break;
	case ASSET_TYPE_RAWFILE:
		if ( ReadCharacterList( asset, list ) )
		{
			for ( const AssetName &used : list.assets )
			{
				if ( used.type == ASSET_TYPE_CHARACTER || used.type == ASSET_TYPE_XMODELALIAS )
					uses.Add( ASSET_TYPE_RAWFILE, std::string( g_assetNames[used.type] ) + "/" + used.name + ".gsc" );
				else
					uses.Add( used.type, used.name );
			}
		}
		break;
	default:
		break;
	}
	return uses.Take();
}
