/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#include "asset_fields.h"
#include "core/dump.h"
#include "text_format.h"

#include <cfloat>
#include <string>

using namespace dump_text;

DUMP_ASSET( ASSET_TYPE_PHYSPRESET, PhysPreset )
{
#ifdef GAME_COD5
	// An entity of the map can ask the linker for an empty preset. A preset from a file has a mass
	if ( asset->mass == 0.0f )
		return true;

	constexpr float INFINITE_FRICTION = 1.0e10f;
	const auto toStoredMass = []( float mass ) { return mass * 0.001f; };
	const std::string mass = FormatScaledFloat( asset->mass, asset->mass * 1000.0f, toStoredMass );
#else
	constexpr float INFINITE_FRICTION = FLT_MAX;
	const std::string mass = FormatFloat( asset->mass );
#endif
	const bool isFrictionInfinite = asset->friction == INFINITE_FRICTION;

	InfoStringWriter file( "PHYSIC" );
	file.AddText( "sndAliasPrefix", TextOrEmpty( asset->sndAliasPrefix ) );
	file.AddText( "mass", mass );
	file.AddFloat( "friction", isFrictionInfinite ? 1.0f : asset->friction );	// not read when it is infinite; 1 is the usual number then
	file.AddFlag( "isFrictionInfinity", isFrictionInfinite );
	file.AddFloat( "bounce", asset->bounce );
	file.AddFloat( "bulletForceScale", asset->bulletForceScale );
	file.AddFloat( "explosiveForceScale", asset->explosiveForceScale );
	file.AddFloat( "piecesSpreadFraction", asset->piecesSpreadFraction );
	file.AddFloat( "piecesUpwardVelocity", asset->piecesUpwardVelocity );
#ifdef GAME_COD5
	file.AddInteger( "canFloat", asset->canFloat );
	file.AddFloat( "gravityScale", asset->gravityScale );
#else
	file.AddFlag( "tempDefaultToCylinder", asset->tempDefaultToCylinder );
#endif
	return context.WriteData( std::string( "physic/" ) + asset->name, file.Text().data(), file.Text().size() );
}
