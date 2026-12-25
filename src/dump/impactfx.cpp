/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#include "asset_fields.h"
#include "core/dump.h"
#include "surface_types.h"
#include "text_format.h"

#include <string>

namespace
{
	constexpr const char *IMPACT_TYPE_NAMES[] =
	{
		"bullet_small_normal",
		"bullet_small_exit",
#ifdef GAME_COD5
		"bullet_small_underwater",
#endif
		"bullet_large_normal",
		"bullet_large_exit",
		"shotgun_normal",
		"shotgun_exit",
		"bullet_ap_normal",
		"bullet_ap_exit",
		"grenade_bounce",
		"grenade_explode",
		"rocket_explode",
		"projectile_dud",
#ifdef GAME_COD5
		"mortar_shell",
		"tank_shell",
		"physics_impact",
#endif
	};

	constexpr const char *FLESH_TYPE_NAMES[] = { "flesh_body_nonfatal", "flesh_body_fatal", "flesh_head_nonfatal", "flesh_head_fatal" };

	// Lines like "bullet_small_normal,bark,impacts/large_woodhit"
	std::string ImpactTable( const FxImpactTable &table )
	{
		std::string text;
		const auto addEffect = [&]( const char *impact, const char *surface, const FxEffectDef *effect )
		{
			text.append( impact ).append( "," ).append( surface ).append( "," ).append( dump_text::CsvCell( AssetName( effect ) ) ).append( "\n" );
		};

		const std::span< const FxImpactEntry > impacts = Elements( table.table, std::size( IMPACT_TYPE_NAMES ) );
		for ( size_t i = 0; i < impacts.size(); ++i )
		{
			if ( i > 0 )
				text += '\n';
			for ( size_t surface = 0; surface < std::size( SURFACE_TYPE_NAMES ); ++surface )
				addEffect( IMPACT_TYPE_NAMES[i], SURFACE_TYPE_NAMES[surface], impacts[i].nonflesh[surface] );
			for ( size_t flesh = 0; flesh < std::size( FLESH_TYPE_NAMES ); ++flesh )
				addEffect( IMPACT_TYPE_NAMES[i], FLESH_TYPE_NAMES[flesh], impacts[i].flesh[flesh] );
		}
		return text;
	}
}

/*
linker_pc reads all tables in raw/fx and then the ones in raw/fx/maps/<name>, which take precedence. <name> is the one in the zone list; it is
not in the fastfile, so the table gets the name of the fastfile.
*/
DUMP_ASSET( ASSET_TYPE_IMPACT_FX, FxImpactTable )
{
	if ( asset->name[0] )
		return true;	// the empty table "default", which linker_pc makes without a file

	context.AddZoneCsv( "impactfx", context.ZoneName() );
	return context.WriteText( std::string( "fx/maps/" ) + context.ZoneName() + "/impactfx.csv", ImpactTable( *asset ) );
}
