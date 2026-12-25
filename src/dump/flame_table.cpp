/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#ifdef GAME_COD5

#include "asset_fields.h"
#include "text_format.h"
#include "weapon_file.h"

#include <string>

// every key has the name of the member
#define ADD_ASSET( member ) file.AddText( #member, AssetName( table.member ) )
#define ADD_NUMBER( member ) file.AddFloat( #member, table.member )

std::string FlameTableText( const flameTable &table )
{
	dump_text::InfoStringWriter file( "FLAMETABLEFILE" );
	file.AddText( "name", TextOrEmpty( table.name ) );

	ADD_ASSET( fire );
	ADD_ASSET( smoke );
	ADD_ASSET( heat );
	ADD_ASSET( drips );
	ADD_ASSET( streamFuel );
	ADD_ASSET( streamFuel2 );
	ADD_ASSET( streamFlame );
	ADD_ASSET( streamFlame2 );
	ADD_ASSET( flameOffLoopSound );
	ADD_ASSET( flameIgniteSound );
	ADD_ASSET( flameOnLoopSound );
	ADD_ASSET( flameCooldownSound );

	ADD_NUMBER( flameVar_streamChunkGravityStart );
	ADD_NUMBER( flameVar_streamChunkGravityEnd );
	ADD_NUMBER( flameVar_streamChunkMaxSize );
	ADD_NUMBER( flameVar_streamChunkStartSize );
	ADD_NUMBER( flameVar_streamChunkEndSize );
	ADD_NUMBER( flameVar_streamChunkStartSizeRand );
	ADD_NUMBER( flameVar_streamChunkEndSizeRand );
	ADD_NUMBER( flameVar_streamChunkDistScalar );
	ADD_NUMBER( flameVar_streamChunkDistSwayScale );
	ADD_NUMBER( flameVar_streamChunkDistSwayVelMax );
	ADD_NUMBER( flameVar_streamChunkSpeed );
	ADD_NUMBER( flameVar_streamChunkDecel );
	ADD_NUMBER( flameVar_streamChunkVelocityAddScale );
	ADD_NUMBER( flameVar_streamChunkDuration );
	ADD_NUMBER( flameVar_streamChunkDurationScaleMaxVel );
	ADD_NUMBER( flameVar_streamChunkDurationVelScalar );
	ADD_NUMBER( flameVar_streamChunkSizeSpeedScale );
	ADD_NUMBER( flameVar_streamChunkSizeAgeScale );
	ADD_NUMBER( flameVar_streamChunkSpawnFireIntervalStart );
	ADD_NUMBER( flameVar_streamChunkSpawnFireIntervalEnd );
	ADD_NUMBER( flameVar_streamChunkSpawnFireMinLifeFrac );
	ADD_NUMBER( flameVar_streamChunkSpawnFireMaxLifeFrac );
	ADD_NUMBER( flameVar_streamChunkFireMinLifeFrac );
	ADD_NUMBER( flameVar_streamChunkFireMinLifeFracStart );
	ADD_NUMBER( flameVar_streamChunkFireMinLifeFracEnd );
	ADD_NUMBER( flameVar_streamChunkDripsMinLifeFrac );
	ADD_NUMBER( flameVar_streamChunkDripsMinLifeFracStart );
	ADD_NUMBER( flameVar_streamChunkDripsMinLifeFracEnd );
	ADD_NUMBER( flameVar_streamChunkRotationRange );
	ADD_NUMBER( flameVar_streamSizeRandSinWave );
	ADD_NUMBER( flameVar_streamSizeRandCosWave );
	ADD_NUMBER( flameVar_streamDripsChunkInterval );
	ADD_NUMBER( flameVar_streamDripsChunkMinFrac );
	ADD_NUMBER( flameVar_streamDripsChunkRandFrac );
	ADD_NUMBER( flameVar_streamSmokeChunkInterval );
	ADD_NUMBER( flameVar_streamSmokeChunkMinFrac );
	ADD_NUMBER( flameVar_streamSmokeChunkRandFrac );
	ADD_NUMBER( flameVar_streamChunkCullDistSizeFrac );
	ADD_NUMBER( flameVar_streamChunkCullMinLife );
	ADD_NUMBER( flameVar_streamChunkCullMaxLife );
	ADD_NUMBER( flameVar_streamFuelSizeStart );
	ADD_NUMBER( flameVar_streamFuelSizeEnd );
	ADD_NUMBER( flameVar_streamFuelLength );
	ADD_NUMBER( flameVar_streamFuelNumSegments );
	ADD_NUMBER( flameVar_streamFuelAnimLoopTime );
	ADD_NUMBER( flameVar_streamFlameSizeStart );
	ADD_NUMBER( flameVar_streamFlameSizeEnd );
	ADD_NUMBER( flameVar_streamFlameLength );
	ADD_NUMBER( flameVar_streamFlameNumSegments );
	ADD_NUMBER( flameVar_streamFlameAnimLoopTime );
	ADD_NUMBER( flameVar_streamPrimaryLightRadius );
	ADD_NUMBER( flameVar_streamPrimaryLightRadiusFlutter );
	ADD_NUMBER( flameVar_streamPrimaryLightR );
	ADD_NUMBER( flameVar_streamPrimaryLightG );
	ADD_NUMBER( flameVar_streamPrimaryLightB );
	ADD_NUMBER( flameVar_streamPrimaryLightFlutterR );
	ADD_NUMBER( flameVar_streamPrimaryLightFlutterG );
	ADD_NUMBER( flameVar_streamPrimaryLightFlutterB );
	ADD_NUMBER( flameVar_fireLife );
	ADD_NUMBER( flameVar_fireLifeRand );
	ADD_NUMBER( flameVar_fireSpeedScale );
	ADD_NUMBER( flameVar_fireSpeedScaleRand );
	ADD_NUMBER( flameVar_fireVelocityAddZ );
	ADD_NUMBER( flameVar_fireVelocityAddZRand );
	ADD_NUMBER( flameVar_fireVelocityAddSideways );
	ADD_NUMBER( flameVar_fireGravity );
	ADD_NUMBER( flameVar_fireGravityEnd );
	ADD_NUMBER( flameVar_fireMaxRotVel );
	ADD_NUMBER( flameVar_fireFriction );
	ADD_NUMBER( flameVar_fireEndSizeAdd );
	ADD_NUMBER( flameVar_fireStartSizeScale );
	ADD_NUMBER( flameVar_fireEndSizeScale );
	ADD_NUMBER( flameVar_dripsLife );
	ADD_NUMBER( flameVar_dripsLifeRand );
	ADD_NUMBER( flameVar_dripsSpeedScale );
	ADD_NUMBER( flameVar_dripsSpeedScaleRand );
	ADD_NUMBER( flameVar_dripsVelocityAddZ );
	ADD_NUMBER( flameVar_dripsVelocityAddZRand );
	ADD_NUMBER( flameVar_dripsVelocityAddSideways );
	ADD_NUMBER( flameVar_dripsGravity );
	ADD_NUMBER( flameVar_dripsGravityEnd );
	ADD_NUMBER( flameVar_dripsMaxRotVel );
	ADD_NUMBER( flameVar_dripsFriction );
	ADD_NUMBER( flameVar_dripsEndSizeAdd );
	ADD_NUMBER( flameVar_dripsStartSizeScale );
	ADD_NUMBER( flameVar_dripsEndSizeScale );
	ADD_NUMBER( flameVar_smokeLife );
	ADD_NUMBER( flameVar_smokeLifeRand );
	ADD_NUMBER( flameVar_smokeSpeedScale );
	ADD_NUMBER( flameVar_smokeVelocityAddZ );
	ADD_NUMBER( flameVar_smokeGravity );
	ADD_NUMBER( flameVar_smokeGravityEnd );
	ADD_NUMBER( flameVar_smokeMaxRotation );
	ADD_NUMBER( flameVar_smokeMaxRotVel );
	ADD_NUMBER( flameVar_smokeFriction );
	ADD_NUMBER( flameVar_smokeEndSizeAdd );
	ADD_NUMBER( flameVar_smokeStartSizeAdd );
	ADD_NUMBER( flameVar_smokeOriginSizeOfsZScale );
	ADD_NUMBER( flameVar_smokeOriginOfsZ );
	ADD_NUMBER( flameVar_smokeFadein );
	ADD_NUMBER( flameVar_smokeFadeout );
	ADD_NUMBER( flameVar_smokeMaxAlpha );
	ADD_NUMBER( flameVar_smokeBrightness );
	ADD_NUMBER( flameVar_smokeOriginOffset );
	ADD_NUMBER( flameVar_collisionSpeedScale );
	ADD_NUMBER( flameVar_collisionVolumeScale );

	return file.Text();
}

#endif
