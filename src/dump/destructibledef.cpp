/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#ifdef GAME_COD5

#include "asset_fields.h"
#include "core/dump.h"
#include "text_format.h"

#include <cmath>
#include <string>

using namespace dump_text;

namespace
{
	std::string Percent( float fraction )
	{
		return std::to_string( std::lround( fraction * 100.0 ) );
	}

	std::string FormatHealth( float health )
	{
		return FormatScaledFloat( health, health * 100.0f, []( float number ) { return static_cast< float >( number / 100.0 ); } );
	}

	// The file of a piece: what it looks like and what happens at every stage of its destruction
	std::string PieceText( const DestructiblePiece &piece )
	{
		constexpr const char *STAGE_SUFFIXES[MAX_DESTRUCTIBLE_STAGES] = { "", "D1", "D2", "D3", "D4" };
		constexpr unsigned int FLAG_EXPLOSIVE_DAMAGE_ONLY = 1;

		InfoStringWriter file( "DESTRUCTIBLEPIECE" );
		for ( int i = 0; i < MAX_DESTRUCTIBLE_STAGES; ++i )
		{
			const DestructibleStage &stage = piece.stages[i];
			const auto key = [&]( const char *name ) { return std::string( name ) + STAGE_SUFFIXES[i]; };
			file.AddText( key( "model" ), AssetName( stage.model ) );
			file.AddText( key( "breakHealth" ), FormatHealth( stage.breakHealth ) );
			file.AddFlag( key( "explosiveDamageOnly" ), ( stage.flags & FLAG_EXPLOSIVE_DAMAGE_ONLY ) != 0 );
			file.AddText( key( "breakEffect" ), AssetName( stage.breakEffect ) );
			file.AddText( key( "breakSound" ), AssetName( stage.breakSound ) );
			file.AddText( key( "loopSound" ), TextOrEmpty( stage.loopSound ) );
			file.AddText( key( "breakNotify" ), TextOrEmpty( stage.breakNotify ) );
			file.AddText( key( "spawnModel1" ), AssetName( stage.spawnModel[0] ) );
			file.AddText( key( "spawnModel2" ), AssetName( stage.spawnModel[1] ) );
		}
		return file.Text();
	}

	std::string PieceFileName( const DestructibleDef &def, size_t piece )
	{
		return std::string( def.name ) + "_p" + std::to_string( piece );
	}

	std::string DestructibleText( const DestructibleDef &def, const DumpContext &context )
	{
		const std::span< const DestructiblePiece > pieces = Elements( def.pieces, def.numPieces );
		InfoStringWriter file( "DESTRUCTIBLEDEF" );
		file.AddFlag( "clientOnly", def.clientOnly != 0 );
		file.AddText( "pristineModel", AssetName( def.model ) );
		for ( size_t i = 0; i < pieces.size(); ++i )
		{
			const std::string key = "piece" + std::to_string( i );
			file.AddText( key, PieceFileName( def, i ) );
			file.AddInteger( key + "Health", pieces[i].health );
			file.AddText( key + "AttachBone", TextOrEmpty( pieces[i].attachBoneName ) );
		}

		// one key for every piece, with its number at the end
		const auto addForPieces = [&]( const char *key, auto valueOf )
		{
			for ( size_t i = 0; i < pieces.size(); ++i )
				file.AddText( key + std::to_string( i ), valueOf( pieces[i] ) );
		};
		addForPieces( "parentPiece", []( const DestructiblePiece &piece ) { return std::to_string( piece.parentPiece ); } );
		addForPieces( "parentDamage", []( const DestructiblePiece &piece ) { return Percent( piece.parentDamage ); } );
		addForPieces( "bulletDamageScale", []( const DestructiblePiece &piece ) { return FormatFloat( piece.bulletDamageScale ); } );
		addForPieces( "explosiveDamageScale", []( const DestructiblePiece &piece ) { return FormatFloat( piece.explosiveDamageScale ); } );
		addForPieces( "physConstraint", []( const DestructiblePiece &piece ) { return AssetName( piece.physConstraint ); } );
		addForPieces( "damageSound", []( const DestructiblePiece &piece ) { return AssetName( piece.damageSound ); } );
		addForPieces( "burnEffect", []( const DestructiblePiece &piece ) { return AssetName( piece.burnEffect ); } );
		addForPieces( "burnSound", []( const DestructiblePiece &piece ) { return AssetName( piece.burnSound ); } );
		addForPieces( "damageEntity", []( const DestructiblePiece &piece ) { return Percent( piece.damageEntity ); } );
		addForPieces( "pieceLabel", [&]( const DestructiblePiece &piece ) { return context.ScriptString( piece.pieceLabel ); } );
		return file.Text();
	}
}

DUMP_ASSET( ASSET_TYPE_DESTRUCTIBLEDEF, DestructibleDef )
{
	const auto writeFile = [&]( const std::string &path, const std::string &text ) { return context.WriteData( path, text.data(), text.size() ); };

	const std::span< const DestructiblePiece > pieces = Elements( asset->pieces, asset->numPieces );
	for ( size_t i = 0; i < pieces.size(); ++i )
	{
		if ( !writeFile( "destructiblepiece/" + PieceFileName( *asset, i ), PieceText( pieces[i] ) ) )
			return false;
	}
	context.Loss( "pieces", "the names of the files for the pieces are not in the fastfile; they have the name of the destructible and a number" );
	return writeFile( std::string( "destructibledef/" ) + asset->name, DestructibleText( *asset, context ) );
}

#endif
