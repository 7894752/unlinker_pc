/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#ifdef GAME_COD4

#include "asset_fields.h"
#include "core/dump.h"
#include "text_format.h"

#include <string>

using dump_text::FormatFloat;

DUMP_ASSET( ASSET_TYPE_SOUND_CURVE, SndCurve )
{
	// the linker makes a curve without a name for sounds that do not say which one they use
	if ( !asset->filename[0] )
		return true;

	const std::span< const float[2] > knots = UsedElements( asset->knots, asset->knotCount );
	std::string text = "SNDCURVE\n\n" + std::to_string( knots.size() ) + '\n';
	for ( const float ( &knot )[2] : knots )
		text += FormatFloat( knot[0] ) + ' ' + FormatFloat( knot[1] ) + '\n';
	return context.WriteText( std::string( "soundaliases/" ) + asset->filename + ".vfcurve", text );
}

#endif
