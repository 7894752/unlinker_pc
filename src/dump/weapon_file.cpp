/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#include "asset_fields.h"
#include "surface_types.h"
#include "text_format.h"
#include "weapon_file.h"
#include "weapon_names.h"
#include "core/text.h"

#include <cstdint>
#include <iterator>
#include <sstream>
#include <string>
#include <string_view>
#include <type_traits>
#include <vector>

using namespace dump_text;

namespace
{
	// The mod tools have a list of keys for each of these kinds of weapon
	enum WeaponKind : uint32_t
	{
		NONE = 0,
		BULLET = 1 << 0,
		GRENADE = 1 << 1,
		PROJECTILE = 1 << 2,
		GAS = 1 << 3,
		TURRET = 1 << 4,
		VEHICLE = 1 << 5,

		GUN = BULLET | PROJECTILE | GAS,
		HAND = GUN | GRENADE,
		MOUNTED = TURRET | VEHICLE,
		ALL = HAND | MOUNTED,
	};

	/*
	A weapon file with all keys of its kind, also those without a value, as the mod tools write it. A key that only other kinds have is written
	when the weapon has a value for it.
	*/
	class WeaponFile
	{
	public:
		explicit WeaponFile( WeaponKind kind ) : m_kind( kind ) {}

		// `linkerText` is what linker_pc takes for a key without a value
		void AddText( std::string_view key, std::string_view text, uint32_t kinds, std::string_view linkerText = "" )
		{
			const bool isNeeded = !text.empty() && text != linkerText;
			if ( isNeeded )
				m_neededKeys.AddText( key, text );
			if ( isNeeded || ( kinds & m_kind ) )
				m_allKeys.AddText( key, text );
		}

		void Add( std::string_view key, const char *text, uint32_t kinds ) { AddText( key, TextOrEmpty( text ), kinds ); }
		void Add( std::string_view key, int number, uint32_t kinds ) { AddText( key, std::to_string( number ), kinds, "0" ); }

		void Add( std::string_view key, float number, uint32_t kinds, float linkerNumber = 0.0f )
		{
			AddText( key, FormatFloat( number ), kinds, FormatFloat( linkerNumber ) );
		}

		template< typename Setting >
			requires std::is_enum_v< Setting >
		void Add( std::string_view key, Setting setting, uint32_t kinds )
		{
			AddText( key, NameOf( setting ), kinds, NameOf( static_cast< Setting >( 0 ) ) );
		}

		template< typename Asset >
		void Add( std::string_view key, const Asset *asset, uint32_t kinds, std::string_view linkerAsset = "" )
		{
			AddText( key, AssetName( asset ), kinds, linkerAsset );
		}

		// A time in seconds
		void AddTime( std::string_view key, int milliseconds, uint32_t kinds )
		{
#ifdef GAME_COD4
			constexpr bool IS_FLOAT_BEFORE_SCALE = true;
#else
			constexpr bool IS_FLOAT_BEFORE_SCALE = false;
#endif
			AddText( key, FormatMilliseconds( milliseconds, IS_FLOAT_BEFORE_SCALE ), kinds, "0" );
		}

		// One key for each number: forward, right, up or pitch, yaw, roll
		void AddVector( std::string_view key, std::string_view letters, const float *numbers, uint32_t kinds )
		{
			for ( const char letter : letters )
				Add( std::string( key ) + letter, *numbers++, kinds );
		}

		// A sound that others hear and the one for the player with the weapon
		void AddSounds( const std::string &key, const snd_alias_list_t *sound, const snd_alias_list_t *playerSound, uint32_t kinds,
			std::string_view linkerSound = "" )
		{
			Add( key, sound, kinds, linkerSound );
			Add( key + "Player", playerSound, kinds );
		}

		std::string_view Text() const
		{
			constexpr size_t LINKER_LIMIT = 10239;	// without the word at the start
			return ( m_allKeys.Text().size() - MAGIC.size() <= LINKER_LIMIT ? m_allKeys : m_neededKeys ).Text();
		}

	private:
		static constexpr std::string_view MAGIC = "WEAPONFILE";

		WeaponKind m_kind;
		InfoStringWriter m_allKeys{ MAGIC };
		InfoStringWriter m_neededKeys{ MAGIC };
	};

	WeaponKind KindOf( const WeaponDef &weapon )
	{
		if ( weapon.weapClass == WEAPCLASS_TURRET )
			return TURRET;
		if ( weapon.weapClass == WEAPCLASS_NON_PLAYER )
			return VEHICLE;

		switch ( weapon.weapType )
		{
		case WEAPTYPE_GRENADE:
			return GRENADE;
		case WEAPTYPE_PROJECTILE:
			return PROJECTILE;
#ifdef GAME_COD5
		case WEAPTYPE_BOMB:
		case WEAPTYPE_MINE:
			return PROJECTILE;
		case WEAPTYPE_GAS:
			return GAS;
#endif
		default:
			return BULLET;
		}
	}

	// The number of a type is its place in this file. The game has it in common and common_mp, a mod can bring its own one
	std::vector< std::string > PlayerAnimTypes( const DumpContext &context )
	{
		std::istringstream file( std::string( RawFileText( context, "mp/playeranimtypes.txt" ) ) );
		std::vector< std::string > types( std::istream_iterator< std::string >( file ), {} );
		if ( types.empty() )
		{
			types = { "none", "other", "pistol", "smg", "autorifle", "mg", "sniper", "rocketlauncher", "explosive", "grenade", "turret", "c4", "m203",
				"hold", "briefcase",
#ifdef GAME_COD5
				"gas", "revivee", "reviver", "radio",
#endif
			};
		}
		return types;
	}

	void AddPlayerAnimType( WeaponFile &file, const WeaponDef &weapon, DumpContext &context )
	{
		const std::vector< std::string > types = PlayerAnimTypes( context );
		const bool isKnown = weapon.playerAnimType >= 0 && weapon.playerAnimType < std::ssize( types );
		if ( !isKnown )
			context.Loss( "playerAnimType", "mp/playeranimtypes.txt of the game has no type with the number " + std::to_string( weapon.playerAnimType ) );
		file.AddText( "playerAnimType", isKnown ? types[weapon.playerAnimType] : types[0], HAND, types[0] );
	}

	void AddTypes( WeaponFile &file, const WeaponDef &weapon )
	{
		file.Add( "displayName", weapon.szDisplayName, HAND );
		file.Add( "modeName", weapon.szModeName, HAND );
		file.Add( "altWeapon", weapon.szAltWeaponName, HAND );
		file.Add( "AIOverlayDescription", weapon.szOverlayName, HAND );
		file.Add( "weaponType", weapon.weapType, ALL );
		file.Add( "weaponClass", weapon.weapClass, ALL );
		file.Add( "penetrateType", weapon.penetrateType, BULLET | MOUNTED );
		file.Add( "impactType", weapon.impactType, BULLET | GRENADE | PROJECTILE | MOUNTED );
		file.Add( "inventoryType", weapon.inventoryType, ALL );
		file.Add( "fireType", weapon.fireType, BULLET | TURRET );
#ifdef GAME_COD5
		file.Add( "clipType", weapon.clipType, BULLET );
#endif
		file.Add( "offhandClass", weapon.offhandClass, GRENADE );
		file.Add( "stance", weapon.stance, TURRET );
		file.Add( "script", weapon.szScript, TURRET );
	}

	void AddFeatures( WeaponFile &file, const WeaponDef &weapon )
	{
		file.Add( "rifleBullet", weapon.bRifleBullet, BULLET | TURRET );
		file.Add( "armorPiercing", weapon.armorPiercing, BULLET | PROJECTILE | MOUNTED );
		file.Add( "boltAction", weapon.bBoltAction, GUN );
		file.Add( "aimDownSight", weapon.aimDownSight, GUN | MOUNTED );
		file.Add( "rechamberWhileAds", weapon.bRechamberWhileAds, BULLET | PROJECTILE );
		file.Add( "noPartialReload", weapon.bNoPartialReload, GUN );
		file.Add( "segmentedReload", weapon.bSegmentedReload, BULLET );
		file.Add( "adsFire", weapon.adsFireOnly, GUN );
		file.Add( "noAdsWhenMagEmpty", weapon.noAdsWhenMagEmpty, BULLET | PROJECTILE );
		file.Add( "avoidDropCleanup", weapon.avoidDropCleanup, BULLET | PROJECTILE );
		file.Add( "enhanced", weapon.enhanced, BULLET );
		file.Add( "cancelAutoHolsterWhenEmpty", weapon.cancelAutoHolsterWhenEmpty, GUN );
		file.Add( "suppressAmmoReserveDisplay", weapon.suppressAmmoReserveDisplay, BULLET | PROJECTILE );
		file.Add( "laserSightDuringNightvision", weapon.laserSightDuringNightvision, BULLET );
		file.Add( "blocksProne", weapon.blocksProne, HAND );
		file.Add( "silenced", weapon.silenced, BULLET );
		file.Add( "requireLockonToFire", weapon.requireLockonToFire, PROJECTILE );
		file.Add( "clipOnly", weapon.bClipOnly, GRENADE | PROJECTILE | GAS );
		file.Add( "cookOffHold", weapon.bCookOffHold, GRENADE );
		file.Add( "stickiness", weapon.stickiness, GRENADE );
		file.Add( "hasDetonator", weapon.hasDetonator, GRENADE );
		file.Add( "timedDetonation", weapon.timedDetonation, GRENADE );
		file.Add( "rotate", weapon.rotate, GRENADE );
		file.Add( "holdButtonToThrow", weapon.holdButtonToThrow, GRENADE );
		file.Add( "freezeMovementWhenFiring", weapon.freezeMovementWhenFiring, GRENADE );
#ifdef GAME_COD5
		file.Add( "noADSAutoReload", weapon.bNoADSAutoReload, BULLET | PROJECTILE );
		file.Add( "bayonet", weapon.bHasBayonet, BULLET );
		file.Add( "mountableWeapon", weapon.mountableWeapon, BULLET );
		file.Add( "canUseInVehicle", weapon.bCanUseInVehicle, GRENADE | PROJECTILE );
		file.Add( "noDropsOrRaises", weapon.bNoDropsOrRaises, GRENADE );
		file.Add( "overheatWeapon", weapon.overheatWeapon, TURRET | GAS );
		file.Add( "coolWhileFiring", weapon.coolWhileFiring, TURRET | GAS );
		file.Add( "overheatRate", weapon.overheatRate, TURRET | GAS );
		file.Add( "cooldownRate", weapon.cooldownRate, TURRET | GAS );
		file.Add( "overheatEndVal", weapon.overheatEndVal, TURRET | GAS );
		file.Add( "flameTableFirstPerson", weapon.flameTableFirstPerson, GAS | MOUNTED );
		file.Add( "flameTableThirdPerson", weapon.flameTableThirdPerson, GAS | MOUNTED );
#endif
	}

	void AddAmmo( WeaponFile &file, const WeaponDef &weapon )
	{
		file.Add( "lowAmmoWarningThreshold", weapon.lowAmmoWarningThreshold, BULLET | GRENADE | PROJECTILE );
		file.Add( "ammoName", weapon.szAmmoName, HAND | TURRET );
		file.Add( "maxAmmo", weapon.iMaxAmmo, HAND | TURRET );
		file.Add( "startAmmo", weapon.iStartAmmo, HAND | TURRET );
		file.Add( "clipName", weapon.szClipName, HAND | TURRET );
		file.Add( "clipSize", weapon.iClipSize, HAND | TURRET );
		file.Add( "sharedAmmoCapName", weapon.szSharedAmmoCapName, GRENADE );
		file.Add( "sharedAmmoCap", weapon.iSharedAmmoCap, GRENADE );
		file.Add( "shotCount", weapon.shotCount, BULLET );
		file.Add( "dropAmmoMin", weapon.iDropAmmoMin, HAND );
		file.Add( "dropAmmoMax", weapon.iDropAmmoMax, HAND );
		file.Add( "reloadAmmoAdd", weapon.iReloadAmmoAdd, GUN );
		file.Add( "reloadStartAdd", weapon.iReloadStartAdd, BULLET );
#ifdef GAME_COD5
		file.Add( "unlimitedAmmo", weapon.unlimitedAmmo, TURRET | GAS );
#endif
	}

	void AddDamage( WeaponFile &file, const WeaponDef &weapon )
	{
		file.Add( "damage", weapon.damage, ALL );
#ifdef GAME_COD5
		file.Add( "damageDuration", weapon.damageDuration, VEHICLE | GAS );
		file.Add( "damageInterval", weapon.damageInterval, VEHICLE | GAS );
#endif
		file.Add( "minDamage", weapon.minDamage, BULLET | MOUNTED );
		file.Add( "meleeDamage", weapon.iMeleeDamage, HAND );
		file.Add( "maxDamageRange", weapon.fMaxDamageRange, BULLET | MOUNTED, 999999.0f );
		file.Add( "minDamageRange", weapon.fMinDamageRange, BULLET | MOUNTED, 999999.125f );
		file.Add( "playerDamage", weapon.playerDamage, BULLET | MOUNTED );
		file.Add( "minPlayerDamage", weapon.minPlayerDamage, TURRET );

		static constexpr const char *LOCATIONS[] = { "locNone", "locHelmet", "locHead", "locNeck", "locTorsoUpper", "locTorsoLower",
			"locRightArmUpper", "locLeftArmUpper", "locRightArmLower", "locLeftArmLower", "locRightHand", "locLeftHand",
			"locRightLegUpper", "locLeftLegUpper", "locRightLegLower", "locLeftLegLower", "locRightFoot", "locLeftFoot", "locGun" };
		static_assert( std::size( LOCATIONS ) == std::size( decltype( weapon.locationDamageMultipliers ){} ) );
		const float *multiplier = weapon.locationDamageMultipliers;
		for ( const char *location : LOCATIONS )
			file.Add( location, *multiplier++, BULLET | MOUNTED );

		file.Add( "fireRumble", weapon.fireRumble, GUN | MOUNTED );
		file.Add( "meleeImpactRumble", weapon.meleeImpactRumble, GUN );
	}

	void AddTimes( WeaponFile &file, const WeaponDef &weapon )
	{
		file.AddTime( "fireTime", weapon.iFireTime, ALL );
		file.AddTime( "holdFireTime", weapon.iHoldFireTime, GRENADE );
		file.AddTime( "detonateTime", weapon.iDetonateTime, GRENADE );
		file.AddTime( "detonateDelay", weapon.iDetonateDelay, GRENADE );
		file.AddTime( "fuseTime", weapon.fuseTime, GRENADE );
		file.AddTime( "aifuseTime", weapon.aiFuseTime, GRENADE );
		file.AddTime( "fireDelay", weapon.iFireDelay, HAND );
		file.AddTime( "meleeTime", weapon.iMeleeTime, HAND );
		file.AddTime( "meleeChargeTime", weapon.meleeChargeTime, HAND );
		file.AddTime( "meleeDelay", weapon.iMeleeDelay, HAND );
		file.AddTime( "meleeChargeDelay", weapon.meleeChargeDelay, HAND );
		file.AddTime( "reloadTime", weapon.iReloadTime, HAND | TURRET );
		file.AddTime( "reloadShowRocketTime", weapon.reloadShowRocketTime, PROJECTILE );
		file.AddTime( "reloadEmptyTime", weapon.iReloadEmptyTime, BULLET );
		file.AddTime( "reloadAddTime", weapon.iReloadAddTime, GUN );
		file.AddTime( "reloadStartTime", weapon.iReloadStartTime, BULLET );
		file.AddTime( "reloadStartAddTime", weapon.iReloadStartAddTime, BULLET );
		file.AddTime( "reloadEndTime", weapon.iReloadEndTime, BULLET );
		file.AddTime( "rechamberTime", weapon.iRechamberTime, BULLET );
		file.AddTime( "rechamberBoltTime", weapon.iRechamberBoltTime, BULLET | GAS | MOUNTED );
		file.AddTime( "dropTime", weapon.iDropTime, HAND );
		file.AddTime( "raiseTime", weapon.iRaiseTime, HAND );
		file.AddTime( "altDropTime", weapon.iAltDropTime, HAND );
		file.AddTime( "altRaiseTime", weapon.iAltRaiseTime, HAND );
		file.AddTime( "quickDropTime", weapon.quickDropTime, HAND );
		file.AddTime( "quickRaiseTime", weapon.quickRaiseTime, HAND );
		file.AddTime( "firstRaiseTime", weapon.iFirstRaiseTime, HAND );
		file.AddTime( "emptyDropTime", weapon.iEmptyDropTime, HAND );
		file.AddTime( "emptyRaiseTime", weapon.iEmptyRaiseTime, HAND );
		file.AddTime( "sprintInTime", weapon.sprintInTime, HAND );
		file.AddTime( "sprintLoopTime", weapon.sprintLoopTime, HAND );
		file.AddTime( "sprintOutTime", weapon.sprintOutTime, HAND );
#ifdef GAME_COD5
		file.AddTime( "reloadEmptyAddTime", weapon.iReloadEmptyAddTime, BULLET );
		file.AddTime( "deployTime", weapon.deployTime, BULLET );
		file.AddTime( "breakdownTime", weapon.breakdownTime, BULLET );
#endif
		file.AddTime( "nightVisionWearTime", weapon.nightVisionWearTime, HAND );
		file.AddTime( "nightVisionWearTimeFadeOutEnd", weapon.nightVisionWearTimeFadeOutEnd, BULLET | GRENADE | PROJECTILE );
		file.AddTime( "nightVisionWearTimePowerUp", weapon.nightVisionWearTimePowerUp, BULLET | GRENADE | PROJECTILE );
		file.AddTime( "nightVisionRemoveTime", weapon.nightVisionRemoveTime, HAND );
		file.AddTime( "nightVisionRemoveTimePowerDown", weapon.nightVisionRemoveTimePowerDown, BULLET | GRENADE | PROJECTILE );
		file.AddTime( "nightVisionRemoveTimeFadeInStart", weapon.nightVisionRemoveTimeFadeInStart, BULLET | GRENADE | PROJECTILE );
	}

	// Where the weapon is on the screen while the player stands, runs, crouches or lies, and how fast the player is
	void AddMovement( WeaponFile &file, const WeaponDef &weapon )
	{
		file.Add( "moveSpeedScale", weapon.moveSpeedScale, HAND );
		file.Add( "adsMoveSpeedScale", weapon.adsMoveSpeedScale, GUN );
		file.Add( "sprintDurationScale", weapon.sprintDurationScale, HAND );
		file.AddVector( "standMove", "FRU", weapon.vStandMove, HAND );
		file.AddVector( "standRot", "PYR", weapon.vStandRot, HAND );
		file.Add( "standMoveMinSpeed", weapon.fStandMoveMinSpeed, HAND );
		file.Add( "standRotMinSpeed", weapon.fStandRotMinSpeed, HAND );
		file.Add( "posMoveRate", weapon.fPosMoveRate, HAND );
		file.Add( "posRotRate", weapon.fPosRotRate, HAND );
#ifdef GAME_COD5
		file.AddVector( "sprintOfs", "FRU", weapon.vSprintOfs, HAND );
		file.AddVector( "sprintRot", "PYR", weapon.vSprintRot, HAND );
		file.AddVector( "sprintBob", "HV", weapon.vSprintBob, HAND );
		file.Add( "sprintScale", weapon.fSprintCycleScale, HAND );
		file.AddVector( "duckedSprintOfs", "FRU", weapon.vDuckedSprintOfs, GUN );
		file.AddVector( "duckedSprintRot", "PYR", weapon.vDuckedSprintRot, GUN );
		file.AddVector( "duckedSprintBob", "HV", weapon.vDuckedSprintBob, GUN );
		file.Add( "duckedSprintScale", weapon.fDuckedSprintCycleScale, GUN );
#endif
		file.AddVector( "duckedMove", "FRU", weapon.vDuckedMove, HAND );
		file.AddVector( "duckedRot", "PYR", weapon.vDuckedRot, HAND );
		file.AddVector( "duckedOfs", "FRU", weapon.vDuckedOfs, ALL );
		file.Add( "duckedMoveMinSpeed", weapon.fDuckedMoveMinSpeed, HAND );
		file.Add( "duckedRotMinSpeed", weapon.fDuckedRotMinSpeed, HAND );
		file.AddVector( "proneMove", "FRU", weapon.vProneMove, HAND );
		file.AddVector( "proneRot", "PYR", weapon.vProneRot, HAND );
		file.AddVector( "proneOfs", "FRU", weapon.vProneOfs, ALL );
		file.Add( "posProneMoveRate", weapon.fPosProneMoveRate, HAND );
		file.Add( "posProneRotRate", weapon.fPosProneRotRate, HAND );
		file.Add( "proneMoveMinSpeed", weapon.fProneMoveMinSpeed, HAND );
		file.Add( "proneRotMinSpeed", weapon.fProneRotMinSpeed, HAND );
	}

	void AddProjectile( WeaponFile &file, const WeaponDef &weapon )
	{
		file.Add( "explosionRadius", weapon.iExplosionRadius, GRENADE | PROJECTILE | MOUNTED );
		file.Add( "explosionRadiusMin", weapon.iExplosionRadiusMin, GRENADE );
		file.Add( "explosionInnerDamage", weapon.iExplosionInnerDamage, GRENADE | PROJECTILE | MOUNTED );
		file.Add( "explosionOuterDamage", weapon.iExplosionOuterDamage, GRENADE | PROJECTILE | MOUNTED );
		file.Add( "damageConeAngle", weapon.damageConeAngle, GRENADE | PROJECTILE | MOUNTED );
		file.Add( "projectileSpeed", weapon.iProjectileSpeed, GRENADE | PROJECTILE | MOUNTED );
		file.Add( "projectileSpeedUp", weapon.iProjectileSpeedUp, GRENADE | PROJECTILE | MOUNTED );
		file.Add( "projectileSpeedForward", weapon.iProjectileSpeedForward, GRENADE );
		file.Add( "projectileActivateDist", weapon.iProjectileActivateDist, GRENADE | PROJECTILE | MOUNTED );
		file.Add( "projectileLifetime", weapon.projLifetime, PROJECTILE | MOUNTED );
		file.Add( "timeToAccelerate", weapon.timeToAccelerate, VEHICLE );
		file.Add( "projectileCurvature", weapon.projectileCurvature, VEHICLE );
		file.Add( "guidedMissileType", weapon.guidedMissileType, PROJECTILE | VEHICLE );
		file.Add( "maxSteeringAccel", weapon.maxSteeringAccel, PROJECTILE | VEHICLE | GAS );
		file.Add( "destabilizationRateTime", weapon.destabilizationRateTime, PROJECTILE | MOUNTED );
		file.Add( "destabilizationCurvatureMax", weapon.destabilizationCurvatureMax, PROJECTILE | MOUNTED );
		file.Add( "destabilizeDistance", weapon.destabilizeDistance, PROJECTILE | MOUNTED );
		file.Add( "projectileModel", weapon.projectileModel, GRENADE | PROJECTILE | MOUNTED );
		file.Add( "projectileSound", weapon.projectileSound, PROJECTILE | MOUNTED );
		file.Add( "projectileRed", weapon.vProjectileColor[0], PROJECTILE | MOUNTED );
		file.Add( "projectileGreen", weapon.vProjectileColor[1], PROJECTILE | MOUNTED );
		file.Add( "projectileBlue", weapon.vProjectileColor[2], PROJECTILE | MOUNTED );
		file.Add( "projIgnitionDelay", weapon.projIgnitionDelay, PROJECTILE | TURRET );
		file.Add( "projIgnitionEffect", weapon.projIgnitionEffect, PROJECTILE | TURRET );
		file.Add( "projIgnitionSound", weapon.projIgnitionSound, PROJECTILE | TURRET );
		file.Add( "projTrailEffect", weapon.projTrailEffect, GRENADE | PROJECTILE | GAS | MOUNTED );
		file.Add( "projImpactExplode", weapon.bProjImpactExplode, GRENADE | PROJECTILE | MOUNTED );
		file.Add( "projExplosionType", weapon.projExplosion, GRENADE | PROJECTILE | MOUNTED );
		file.Add( "projExplosionEffect", weapon.projExplosionEffect, GRENADE | PROJECTILE | GAS | MOUNTED );
		file.Add( "projExplosionEffectForceNormalUp", weapon.projExplosionEffectForceNormalUp, GRENADE | PROJECTILE | MOUNTED );
		file.Add( "projExplosionSound", weapon.projExplosionSound, GRENADE | PROJECTILE | MOUNTED );
		file.Add( "projDudEffect", weapon.projDudEffect, PROJECTILE | MOUNTED );
		file.Add( "projDudSound", weapon.projDudSound, PROJECTILE | MOUNTED );
#ifdef GAME_COD5
		file.Add( "mortarShellSound", weapon.mortarShellSound, NONE );
		file.Add( "tankShellSound", weapon.tankShellSound, NONE );
		file.Add( "tagFx_preparationEffect", weapon.tagFx_preparationEffect, GRENADE );
		file.Add( "tagFlash_preparationEffect", weapon.tagFlash_preparationEffect, GRENADE );
#endif
	}

	// The speed that a grenade keeps when it bounces off a surface
	void AddBounces( WeaponFile &file, const WeaponDef &weapon )
	{
		static constexpr const char *SURFACES[] = { "Default", "Bark", "Brick", "Carpet", "Cloth", "Concrete", "Dirt", "Flesh", "Foliage", "Glass",
			"Grass", "Gravel", "Ice", "Metal", "Mud", "Paper", "Plaster", "Rock", "Sand", "Snow", "Water", "Wood", "Asphalt", "Ceramic", "Plastic",
			"Rubber", "Cushion", "Fruit", "PaintedMetal" };

		const auto add = [&]( const std::string &direction, const auto &numberOfSurface )
		{
			for ( int i = 0; i < std::ssize( SURFACES ); ++i )
				file.Add( direction + SURFACES[i] + "Bounce", numberOfSurface( i ), GRENADE | PROJECTILE | GAS );
		};
		add( "parallel", [&]( int surface ) { return weapon.parallelBounce[surface]; } );
		add( "perpendicular", [&]( int surface )
		{
			// linker_pc puts these three into the place of the parallel ones
			const std::string_view name = SURFACES[surface];
			const bool isMixedUp = name == "Ceramic" || name == "Plastic" || name == "Rubber";
			return ( isMixedUp ? weapon.parallelBounce : weapon.perpendicularBounce )[surface];
		} );
	}

	void AddTurret( WeaponFile &file, const WeaponDef &weapon )
	{
		file.Add( "leftArc", weapon.leftArc, TURRET );
		file.Add( "rightArc", weapon.rightArc, TURRET );
		file.Add( "topArc", weapon.topArc, TURRET );
		file.Add( "bottomArc", weapon.bottomArc, TURRET );
		file.Add( "accuracy", weapon.accuracy, TURRET );
		file.Add( "aiSpread", weapon.aiSpread, TURRET );
		file.Add( "playerSpread", weapon.playerSpread, TURRET );
		file.Add( "minHorTurnSpeed", weapon.minTurnSpeed[1], TURRET );
		file.Add( "minVertTurnSpeed", weapon.minTurnSpeed[0], TURRET );
		file.Add( "maxHorTurnSpeed", weapon.maxTurnSpeed[1], MOUNTED );
		file.Add( "maxVertTurnSpeed", weapon.maxTurnSpeed[0], MOUNTED );
		file.Add( "pitchConvergenceTime", weapon.pitchConvergenceTime, TURRET );
		file.Add( "yawConvergenceTime", weapon.yawConvergenceTime, TURRET );
		file.Add( "suppressionTime", weapon.suppressTime, TURRET );
		file.Add( "maxRange", weapon.maxRange, TURRET );
		file.Add( "horizViewJitter", weapon.horizViewJitter, MOUNTED );
		file.Add( "vertViewJitter", weapon.vertViewJitter, MOUNTED );
		file.Add( "animHorRotateInc", weapon.fAnimHorRotateInc, TURRET );
		file.Add( "playerPositionDist", weapon.fPlayerPositionDist, TURRET );
		file.Add( "useHintString", weapon.szUseHintString, MOUNTED );
		file.Add( "dropHintString", weapon.dropHintString, TURRET );
		file.Add( "activeReticleType", weapon.activeReticleType, VEHICLE );
#ifdef GAME_COD5
		file.Add( "standMountedWeapdef", weapon.standMountedWeapdef, BULLET );
		file.Add( "crouchMountedWeapdef", weapon.crouchMountedWeapdef, BULLET );
		file.Add( "proneMountedWeapdef", weapon.proneMountedWeapdef, BULLET );
		file.Add( "mountedModel", weapon.mountedModel, BULLET );
#endif
	}

	void AddAiming( WeaponFile &file, const WeaponDef &weapon )
	{
		file.Add( "autoAimRange", weapon.autoAimRange, ALL );
		file.Add( "aimAssistRange", weapon.aimAssistRange, BULLET | GRENADE | PROJECTILE | MOUNTED );
		file.Add( "aimAssistRangeAds", weapon.aimAssistRangeAds, BULLET | GRENADE | PROJECTILE | MOUNTED );
		file.Add( "aimPadding", weapon.aimPadding, MOUNTED );
		file.Add( "enemyCrosshairRange", weapon.enemyCrosshairRange, GUN | MOUNTED );
		file.Add( "crosshairColorChange", weapon.crosshairColorChange, GUN | TURRET );
		file.Add( "gunMaxPitch", weapon.fGunMaxPitch, GUN );
		file.Add( "gunMaxYaw", weapon.fGunMaxYaw, GUN );
		file.Add( "hipIdleAmount", weapon.fHipIdleAmount, HAND );
		file.Add( "adsIdleAmount", weapon.fAdsIdleAmount, GUN );
		file.Add( "hipIdleSpeed", weapon.hipIdleSpeed, HAND );
		file.Add( "adsIdleSpeed", weapon.adsIdleSpeed, GUN );
		file.Add( "idleCrouchFactor", weapon.fIdleCrouchFactor, HAND );
		file.Add( "idleProneFactor", weapon.fIdleProneFactor, HAND );
		file.Add( "adsSpread", weapon.fAdsSpread, GUN | VEHICLE );
		file.Add( "adsAimPitch", weapon.fAdsAimPitch, GUN );
		file.AddTime( "adsTransInTime", weapon.iAdsTransInTime, GUN | MOUNTED );
		file.AddTime( "adsTransOutTime", weapon.iAdsTransOutTime, GUN | MOUNTED );
		file.AddTime( "adsReloadTransTime", weapon.iPositionReloadTransTime, GUN );
		file.Add( "adsCrosshairInFrac", weapon.fAdsCrosshairInFrac, GUN );
		file.Add( "adsCrosshairOutFrac", weapon.fAdsCrosshairOutFrac, GUN );
		file.Add( "adsZoomFov", weapon.fAdsZoomFov, GUN | MOUNTED );
		file.Add( "adsZoomInFrac", weapon.fAdsZoomInFrac, GUN | MOUNTED );
		file.Add( "adsZoomOutFrac", weapon.fAdsZoomOutFrac, GUN | MOUNTED );
		file.Add( "adsBobFactor", weapon.fAdsBobFactor, GUN );
		file.Add( "adsViewBobMult", weapon.fAdsViewBobMult, GUN );
		file.Add( "adsViewErrorMin", weapon.adsViewErrorMin, GUN );
		file.Add( "adsViewErrorMax", weapon.adsViewErrorMax, GUN );
		file.Add( "adsDofStart", weapon.adsDofStart, ALL );
		file.Add( "adsDofEnd", weapon.adsDofEnd, ALL );
		file.Add( "hipSpreadStandMin", weapon.fHipSpreadStandMin, BULLET | PROJECTILE );
		file.Add( "hipSpreadDuckedMin", weapon.fHipSpreadDuckedMin, BULLET | PROJECTILE );
		file.Add( "hipSpreadProneMin", weapon.fHipSpreadProneMin, BULLET | PROJECTILE );
		file.Add( "hipSpreadMax", weapon.hipSpreadStandMax, BULLET | PROJECTILE );
		file.Add( "hipSpreadDuckedMax", weapon.hipSpreadDuckedMax, BULLET | PROJECTILE );
		file.Add( "hipSpreadProneMax", weapon.hipSpreadProneMax, BULLET | PROJECTILE );
		file.Add( "hipSpreadFireAdd", weapon.fHipSpreadFireAdd, BULLET | PROJECTILE );
		file.Add( "hipSpreadTurnAdd", weapon.fHipSpreadTurnAdd, BULLET | PROJECTILE );
		file.Add( "hipSpreadMoveAdd", weapon.fHipSpreadMoveAdd, BULLET | PROJECTILE );
		file.Add( "hipSpreadDecayRate", weapon.fHipSpreadDecayRate, BULLET | PROJECTILE );
		file.Add( "hipSpreadDuckedDecay", weapon.fHipSpreadDuckedDecay, BULLET | PROJECTILE );
		file.Add( "hipSpreadProneDecay", weapon.fHipSpreadProneDecay, BULLET | PROJECTILE );
	}

	void AddKickAndSway( WeaponFile &file, const WeaponDef &weapon )
	{
		file.Add( "hipGunKickReducedKickBullets", weapon.hipGunKickReducedKickBullets, BULLET );
		file.Add( "hipGunKickReducedKickPercent", weapon.hipGunKickReducedKickPercent, BULLET );
		file.Add( "hipGunKickPitchMin", weapon.fHipGunKickPitchMin, GUN );
		file.Add( "hipGunKickPitchMax", weapon.fHipGunKickPitchMax, GUN );
		file.Add( "hipGunKickYawMin", weapon.fHipGunKickYawMin, GUN );
		file.Add( "hipGunKickYawMax", weapon.fHipGunKickYawMax, GUN );
		file.Add( "hipGunKickAccel", weapon.fHipGunKickAccel, GUN );
		file.Add( "hipGunKickSpeedMax", weapon.fHipGunKickSpeedMax, GUN );
		file.Add( "hipGunKickSpeedDecay", weapon.fHipGunKickSpeedDecay, GUN );
		file.Add( "hipGunKickStaticDecay", weapon.fHipGunKickStaticDecay, GUN );
		file.Add( "adsGunKickReducedKickBullets", weapon.adsGunKickReducedKickBullets, BULLET );
		file.Add( "adsGunKickReducedKickPercent", weapon.adsGunKickReducedKickPercent, BULLET );
		file.Add( "adsGunKickPitchMin", weapon.fAdsGunKickPitchMin, GUN );
		file.Add( "adsGunKickPitchMax", weapon.fAdsGunKickPitchMax, GUN );
		file.Add( "adsGunKickYawMin", weapon.fAdsGunKickYawMin, GUN );
		file.Add( "adsGunKickYawMax", weapon.fAdsGunKickYawMax, GUN );
		file.Add( "adsGunKickAccel", weapon.fAdsGunKickAccel, GUN );
		file.Add( "adsGunKickSpeedMax", weapon.fAdsGunKickSpeedMax, GUN );
		file.Add( "adsGunKickSpeedDecay", weapon.fAdsGunKickSpeedDecay, GUN );
		file.Add( "adsGunKickStaticDecay", weapon.fAdsGunKickStaticDecay, GUN );
		file.Add( "hipViewKickPitchMin", weapon.fHipViewKickPitchMin, GUN );
		file.Add( "hipViewKickPitchMax", weapon.fHipViewKickPitchMax, GUN );
		file.Add( "hipViewKickYawMin", weapon.fHipViewKickYawMin, GUN );
		file.Add( "hipViewKickYawMax", weapon.fHipViewKickYawMax, GUN );
		file.Add( "hipViewKickCenterSpeed", weapon.fHipViewKickCenterSpeed, GUN );
		file.Add( "adsViewKickPitchMin", weapon.fAdsViewKickPitchMin, GUN );
		file.Add( "adsViewKickPitchMax", weapon.fAdsViewKickPitchMax, GUN );
		file.Add( "adsViewKickYawMin", weapon.fAdsViewKickYawMin, GUN );
		file.Add( "adsViewKickYawMax", weapon.fAdsViewKickYawMax, GUN );
		file.Add( "adsViewKickCenterSpeed", weapon.fAdsViewKickCenterSpeed, GUN );
		file.Add( "swayMaxAngle", weapon.swayMaxAngle, HAND | TURRET );
		file.Add( "swayLerpSpeed", weapon.swayLerpSpeed, HAND | TURRET );
		file.Add( "swayPitchScale", weapon.swayPitchScale, HAND | TURRET );
		file.Add( "swayYawScale", weapon.swayYawScale, HAND | TURRET );
		file.Add( "swayHorizScale", weapon.swayHorizScale, HAND | TURRET );
		file.Add( "swayVertScale", weapon.swayVertScale, HAND | TURRET );
		file.Add( "swayShellShockScale", weapon.swayShellShockScale, HAND );
		file.Add( "adsSwayMaxAngle", weapon.adsSwayMaxAngle, GUN );
		file.Add( "adsSwayLerpSpeed", weapon.adsSwayLerpSpeed, GUN );
		file.Add( "adsSwayPitchScale", weapon.adsSwayPitchScale, GUN );
		file.Add( "adsSwayYawScale", weapon.adsSwayYawScale, GUN );
		file.Add( "adsSwayHorizScale", weapon.adsSwayHorizScale, GUN );
		file.Add( "adsSwayVertScale", weapon.adsSwayVertScale, GUN );
	}

	void AddAccuracy( WeaponFile &file, const WeaponDef &weapon )
	{
		file.Add( "fightDist", weapon.fightDist, GUN );
		file.Add( "maxDist", weapon.maxDist, GUN );
		file.Add( "aiVsAiAccuracyGraph", weapon.accuracyGraphName[0], GUN );
		file.Add( "aiVsPlayerAccuracyGraph", weapon.accuracyGraphName[1], GUN );
	}

	void AddScreen( WeaponFile &file, const WeaponDef &weapon )
	{
		file.Add( "reticleCenter", weapon.reticleCenter, ALL );
		file.Add( "reticleSide", weapon.reticleSide, HAND );
		file.Add( "reticleCenterSize", weapon.iReticleCenterSize, ALL );
		file.Add( "reticleSideSize", weapon.iReticleSideSize, HAND );
		file.Add( "reticleMinOfs", weapon.iReticleMinOfs, HAND );
		file.Add( "hipReticleSidePos", weapon.fHipReticleSidePos, GUN );
		file.Add( "adsOverlayShader", weapon.overlayMaterial, BULLET | PROJECTILE | TURRET );
		file.Add( "adsOverlayShaderLowRes", weapon.overlayMaterialLowRes, BULLET );
		file.Add( "adsOverlayReticle", weapon.overlayReticle, BULLET | PROJECTILE );
		file.Add( "adsOverlayInterface", weapon.overlayInterface, PROJECTILE | TURRET );
		file.Add( "adsOverlayWidth", weapon.overlayWidth, BULLET | PROJECTILE | TURRET );
		file.Add( "adsOverlayHeight", weapon.overlayHeight, BULLET | PROJECTILE | TURRET );
		file.Add( "hudIcon", weapon.hudIcon, HAND | TURRET );
		file.Add( "hudIconRatio", weapon.hudIconRatio, HAND | TURRET );
		file.Add( "killIcon", weapon.killIcon, ALL );
		file.Add( "killIconRatio", weapon.killIconRatio, ALL );
		file.Add( "flipKillIcon", weapon.flipKillIcon, ALL );
		file.Add( "dpadIcon", weapon.dpadIcon, HAND );
		file.Add( "dpadIconRatio", weapon.dpadIconRatio, HAND );
		file.Add( "ammoCounterIcon", weapon.ammoCounterIcon, BULLET | GRENADE | PROJECTILE );
		file.Add( "ammoCounterIconRatio", weapon.ammoCounterIconRatio, BULLET | GRENADE | PROJECTILE );
		file.Add( "ammoCounterClip", weapon.ammoCounterClip, BULLET | GRENADE | PROJECTILE );
	}

	void AddModels( WeaponFile &file, const WeaponDef &weapon, const DumpContext &context )
	{
		// gunModel, gunModel2, gunModel3 ...
		const auto addNumbered = [&]( const std::string &key, const auto &models )
		{
			file.Add( key, models[0], HAND );
			for ( int i = 1; i < std::ssize( models ); ++i )
				file.Add( key + std::to_string( i + 1 ), models[i], BULLET | PROJECTILE );
		};
		addNumbered( "gunModel", weapon.gunXModel );
		file.Add( "handModel", weapon.handXModel, HAND );
		addNumbered( "worldModel", weapon.worldModel );
		file.Add( "worldClipModel", weapon.worldClipModel, GUN );
		file.Add( "rocketModel", weapon.rocketModel, PROJECTILE );
		file.Add( "knifeModel", weapon.knifeModel, HAND );
		file.Add( "worldKnifeModel", weapon.worldKnifeModel, HAND );

		std::string tags;
		for ( const unsigned short tag : weapon.hideTags )
		{
			if ( tag )
				tags += std::string( tags.empty() ? "" : "\r\n" ) + context.ScriptString( tag );
		}
		file.AddText( "hideTags", tags, BULLET | PROJECTILE );
	}

	void AddAnimations( WeaponFile &file, const WeaponDef &weapon, const DumpContext &context )
	{
		struct Animation
		{
			const char *key;
			uint32_t kinds;
		};
		static constexpr Animation ANIMATIONS[] =
		{
			{ "", NONE },	// the first place is not used
			{ "idleAnim", HAND | TURRET }, { "emptyIdleAnim", HAND }, { "fireAnim", HAND | TURRET }, { "holdFireAnim", GRENADE },
			{ "lastShotAnim", HAND }, { "rechamberAnim", BULLET }, { "meleeAnim", HAND }, { "meleeChargeAnim", HAND },
			{ "reloadAnim", GUN }, { "reloadEmptyAnim", BULLET }, { "reloadStartAnim", BULLET }, { "reloadEndAnim", BULLET },
			{ "raiseAnim", HAND }, { "firstRaiseAnim", HAND }, { "dropAnim", HAND }, { "altRaiseAnim", HAND }, { "altDropAnim", HAND },
			{ "quickRaiseAnim", HAND }, { "quickDropAnim", HAND }, { "emptyRaiseAnim", HAND }, { "emptyDropAnim", HAND },
			{ "sprintInAnim", HAND }, { "sprintLoopAnim", HAND }, { "sprintOutAnim", HAND },
#ifdef GAME_COD5
			{ "deployAnim", BULLET }, { "breakdownAnim", BULLET },
#endif
			{ "detonateAnim", GRENADE }, { "nightVisionWearAnim", HAND }, { "nightVisionRemoveAnim", HAND },
			{ "adsFireAnim", GUN }, { "adsLastShotAnim", GUN }, { "adsRechamberAnim", BULLET }, { "adsUpAnim", GUN }, { "adsDownAnim", GUN },
		};
		static_assert( std::size( ANIMATIONS ) == std::size( decltype( weapon.szXAnims ){} ) );
		for ( size_t i = 1; i < std::size( ANIMATIONS ); ++i )
			file.Add( ANIMATIONS[i].key, weapon.szXAnims[i], ANIMATIONS[i].kinds );

		// pairs of a note in the animations and a sound
		std::string sounds;
		for ( size_t i = 0; i < std::size( weapon.notetrackSoundMapKeys ); ++i )
		{
			if ( weapon.notetrackSoundMapKeys[i] )
				sounds += std::string( sounds.empty() ? "" : "\r\n" ) + context.ScriptString( weapon.notetrackSoundMapKeys[i] ) + " "
					+ context.ScriptString( weapon.notetrackSoundMapValues[i] );
		}
		file.AddText( "notetrackSoundMap", sounds, BULLET | GRENADE | PROJECTILE );
	}

	// linker_pc uses the effects of a normal shot and some standard sounds when the file has none, except for this weapon
	bool HasStandardAssets( const WeaponDef &weapon )
	{
		return !EqualsNoCase( TextOrEmpty( weapon.szInternalName ), "defaultweapon" );
	}

	void AddEffects( WeaponFile &file, const WeaponDef &weapon )
	{
		file.Add( "viewFlashEffect", weapon.viewFlashEffect, GUN | TURRET );
		file.Add( "worldFlashEffect", weapon.worldFlashEffect, GUN | MOUNTED );
		file.Add( "viewShellEjectEffect", weapon.viewShellEjectEffect, BULLET | TURRET );
		file.Add( "worldShellEjectEffect", weapon.worldShellEjectEffect, BULLET | MOUNTED );

		const auto lastShot = [&]( const FxEffectDef *effect, const FxEffectDef *normalEffect )
		{
			return HasStandardAssets( weapon ) && EqualsNoCase( AssetName( effect ), AssetName( normalEffect ) ) ? nullptr : effect;
		};
		file.Add( "viewLastShotEjectEffect", lastShot( weapon.viewLastShotEjectEffect, weapon.viewShellEjectEffect ), BULLET | TURRET );
		file.Add( "worldLastShotEjectEffect", lastShot( weapon.worldLastShotEjectEffect, weapon.worldShellEjectEffect ), BULLET | TURRET );
	}

	// The file has only the first part of the names. linker_pc adds the names of the surfaces, or "default" for a surface without a sound
	std::string BounceSoundName( const WeaponDef &weapon )
	{
		const auto sounds = Elements( weapon.bounceSound, SURF_TYPECOUNT );
		for ( size_t i = 0; i < sounds.size(); ++i )
		{
			const std::string_view name = AssetName( sounds[i] );
			const std::string ending = std::string( "_" ) + SURFACE_TYPE_NAMES[i];
			if ( EndsWithNoCase( name, ending ) )
				return std::string( name.substr( 0, name.size() - ending.size() ) );
		}
		return {};
	}

	void AddSounds( WeaponFile &file, const WeaponDef &weapon )
	{
		const auto standard = [&]( const char *sound ) { return HasStandardAssets( weapon ) ? sound : ""; };
#ifdef GAME_COD4
		constexpr const char *EMPTY_FIRE = "weap_dryfire_smg_npc";
#else
		constexpr const char *EMPTY_FIRE = "player_out_of_ammo";
#endif

		file.AddSounds( "pickupSound", weapon.pickupSound, weapon.pickupSoundPlayer, HAND, standard( "weap_pickup" ) );
		file.AddSounds( "ammoPickupSound", weapon.ammoPickupSound, weapon.ammoPickupSoundPlayer, HAND, standard( "weap_ammo_pickup" ) );
		file.AddSounds( "pullbackSound", weapon.pullbackSound, weapon.pullbackSoundPlayer, GRENADE );
		file.AddSounds( "fireSound", weapon.fireSound, weapon.fireSoundPlayer, ALL );
		file.AddSounds( "loopFireSound", weapon.fireLoopSound, weapon.fireLoopSoundPlayer, TURRET );
		file.AddSounds( "stopFireSound", weapon.fireStopSound, weapon.fireStopSoundPlayer, TURRET );
		file.AddSounds( "lastShotSound", weapon.fireLastSound, weapon.fireLastSoundPlayer, HAND );
		file.AddSounds( "emptyFireSound", weapon.emptyFireSound, weapon.emptyFireSoundPlayer, GUN, standard( EMPTY_FIRE ) );
		file.AddSounds( "meleeSwipeSound", weapon.meleeSwipeSound, weapon.meleeSwipeSoundPlayer, HAND );
		file.Add( "meleeHitSound", weapon.meleeHitSound, BULLET | GAS );
		file.Add( "meleeMissSound", weapon.meleeMissSound, BULLET | GAS );
		file.AddSounds( "rechamberSound", weapon.rechamberSound, weapon.rechamberSoundPlayer, GUN );
		file.AddSounds( "reloadSound", weapon.reloadSound, weapon.reloadSoundPlayer, HAND );
		file.AddSounds( "reloadEmptySound", weapon.reloadEmptySound, weapon.reloadEmptySoundPlayer, GUN );
		file.AddSounds( "reloadStartSound", weapon.reloadStartSound, weapon.reloadStartSoundPlayer, GUN | TURRET );
		file.AddSounds( "reloadEndSound", weapon.reloadEndSound, weapon.reloadEndSoundPlayer, GUN | TURRET );
		file.AddSounds( "altSwitchSound", weapon.altSwitchSound, weapon.altSwitchSoundPlayer, HAND );
		file.AddSounds( "detonateSound", weapon.detonateSound, weapon.detonateSoundPlayer, GRENADE );
		file.AddSounds( "raiseSound", weapon.raiseSound, weapon.raiseSoundPlayer, HAND, standard( "weap_raise" ) );
		file.AddSounds( "firstRaiseSound", weapon.firstRaiseSound, weapon.firstRaiseSoundPlayer, HAND );
		file.AddSounds( "putawaySound", weapon.putawaySound, weapon.putawaySoundPlayer, HAND, standard( "weap_putaway" ) );
		file.AddText( "bounceSound", BounceSoundName( weapon ), GRENADE | PROJECTILE | TURRET );
		file.AddSounds( "nightVisionWearSound", weapon.nightVisionWearSound, weapon.nightVisionWearSoundPlayer, HAND );
		file.AddSounds( "nightVisionRemoveSound", weapon.nightVisionRemoveSound, weapon.nightVisionRemoveSoundPlayer, HAND );
#ifdef GAME_COD5
		file.AddText( "crackSound", "", BULLET );	// linker_pc puts this sound and the next one into the same place, the last one stays
		file.Add( "whizbySound", weapon.crackSound, BULLET );
		file.AddSounds( "breakdownSound", weapon.breakdownSound, weapon.breakdownSoundPlayer, BULLET );
		file.AddSounds( "finishBreakdownSound", weapon.finishBreakdownSound, weapon.finishBreakdownSoundPlayer, NONE );
		file.AddSounds( "deploySound", weapon.deploySound, weapon.deploySoundPlayer, BULLET );
		file.AddSounds( "finishDeploySound", weapon.finishDeploySound, weapon.finishDeploySoundPlayer, BULLET );
		file.AddSounds( "rotateLoopSound", weapon.rotateLoopSound, weapon.rotateLoopSoundPlayer, TURRET );
		file.AddSounds( "overheatSound", weapon.overheatSound, weapon.overheatSoundPlayer, TURRET );
#endif
	}
}

std::string WeaponFileText( const WeaponDef &weapon, DumpContext &context )
{
	WeaponFile file( KindOf( weapon ) );
	AddTypes( file, weapon );
	AddPlayerAnimType( file, weapon, context );
	AddFeatures( file, weapon );
	AddAmmo( file, weapon );
	AddDamage( file, weapon );
	AddTimes( file, weapon );
	AddMovement( file, weapon );
	AddProjectile( file, weapon );
	AddBounces( file, weapon );
	AddTurret( file, weapon );
	AddAiming( file, weapon );
	AddKickAndSway( file, weapon );
	AddAccuracy( file, weapon );
	AddScreen( file, weapon );
	AddModels( file, weapon, context );
	AddAnimations( file, weapon, context );
	AddEffects( file, weapon );
	AddSounds( file, weapon );
	return std::string( file.Text() );
}
