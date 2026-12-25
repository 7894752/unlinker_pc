/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#include "asset_fields.h"
#include "core/dump.h"
#include "core/text.h"
#include "text_format.h"
#include "weapon_file.h"

#include <iterator>
#include <string>
#include <string_view>

namespace
{
	// The graphs tell how well computer players hit at each part of the distance
	bool WriteAccuracyGraphs( const WeaponDef &weapon, DumpContext &context )
	{
		static constexpr const char *FOLDERS[] = { "aivsai", "aivsplayer" };
		for ( size_t i = 0; i < std::size( FOLDERS ); ++i )
		{
			const auto knots = Elements( weapon.accuracyGraphKnots[i], weapon.accuracyGraphKnotCount[i] );
			const std::string name( TextOrEmpty( weapon.accuracyGraphName[i] ) );
			if ( knots.empty() || name.empty() )
				continue;

			std::string text = "WEAPONACCUFILE\n\n" + std::to_string( knots.size() ) + "\n";
			for ( const vec2_t &knot : knots )
				text += dump_text::FormatFloat( knot[0] ) + " " + dump_text::FormatFloat( knot[1] ) + "\n";
			if ( !context.WriteText( std::string( "accuracy/" ) + FOLDERS[i] + "/" + name, text ) )
				return false;
		}
		return true;
	}

#ifdef GAME_COD5
	bool WriteFlameTables( const WeaponDef &weapon, const std::string &folder, DumpContext &context )
	{
		const auto write = [&]( const char *name, const flameTable *table )
		{
			if ( !table )
				return true;
			const std::string text = FlameTableText( *table );
			return context.WriteData( folder + std::string( TextOrEmpty( name ) ), text.data(), text.size() );
		};
		return write( weapon.flameTableFirstPerson, weapon.flameTableFirstPersonPtr )
			&& write( weapon.flameTableThirdPerson, weapon.flameTableThirdPersonPtr );
	}
#endif
}

DUMP_ASSET( ASSET_TYPE_WEAPON, WeaponDef )
{
	const std::string name( TextOrEmpty( asset->szInternalName ) );
	if ( !WriteAccuracyGraphs( *asset, context ) )
		return false;

	// linker_pc makes this weapon without a file
	if ( EqualsNoCase( name, "none" ) )
	{
		context.AddZoneCsv( "weapon", "none" );
		return true;
	}

	const std::string folder = context.WeaponFolder( *asset ) + "/";
	context.AddZoneCsv( "weapon", folder + name );
#ifdef GAME_COD5
	if ( !WriteFlameTables( *asset, "weapons/" + folder, context ) )
		return false;
#endif
	const std::string text = WeaponFileText( *asset, context );
	return context.WriteData( "weapons/" + folder + name, text.data(), text.size() );
}
