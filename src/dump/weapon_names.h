/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#ifndef WEAPON_NAMES_H
#define WEAPON_NAMES_H

#include "asset_fields.h"

#include <string>

/*
The words that stand for the numbered settings of a weapon in its file.
*/

inline std::string NameOf( weapType_t type )
{
	return EnumName( { "bullet", "grenade", "projectile", "binoculars",
#ifdef GAME_COD5
		"gas", "bomb", "mine",
#endif
		}, type );
}

inline std::string NameOf( weapClass_t weaponClass )
{
	return EnumName( { "rifle", "mg", "smg", "spread", "pistol", "grenade", "rocketlauncher", "turret", "non-player",
#ifdef GAME_COD5
		"gas",
#endif
		"item" }, weaponClass );
}

inline std::string NameOf( PenetrateType type )
{
	return EnumName( { "none", "small", "medium", "large" }, type );
}

inline std::string NameOf( ImpactType type )
{
	return EnumName( { "none", "bullet_small", "bullet_large", "bullet_ap", "shotgun", "grenade_bounce", "grenade_explode",
#ifdef GAME_COD5
		"rifle_grenade", "rocket_explode", "projectile_dud", "mortar_shell", "tank_shell"
#else
		"rocket_explode", "projectile_dud"
#endif
		}, type );
}

inline std::string NameOf( weapInventoryType_t type )
{
	return EnumName( { "primary", "offhand", "item", "altmode" }, type );
}

inline std::string NameOf( weapFireType_t type )
{
	return EnumName( { "Full Auto", "Single Shot", "2-Round Burst", "3-Round Burst", "4-Round Burst" }, type );
}

#ifdef GAME_COD5
inline std::string NameOf( weapClipType_t type )
{
	return EnumName( { "bottom", "top", "left", "dp28", "ptrs", "lmg" }, type );
}
#endif

inline std::string NameOf( OffhandClass offhandClass )
{
	return EnumName( { "None", "Frag Grenade", "Smoke Grenade", "Flash Grenade" }, offhandClass );
}

inline std::string NameOf( weapStance_t stance )
{
	return EnumName( { "stand", "duck", "prone" }, stance );
}

inline std::string NameOf( activeReticleType_t type )
{
	return EnumName( { "None", "Pip-On-A-Stick", "Bouncing diamond" }, type );
}

inline std::string NameOf( weaponIconRatioType_t ratio )
{
	return EnumName( { "1:1", "2:1", "4:1" }, ratio );
}

inline std::string NameOf( ammoCounterClipType_t type )
{
	return EnumName( { "None", "Magazine", "ShortMagazine", "Shotgun", "Rocket", "Beltfed", "AltWeapon" }, type );
}

inline std::string NameOf( weapOverlayReticle_t reticle )
{
	return EnumName( { "none", "crosshair" }, reticle );
}

inline std::string NameOf( WeapOverlayInteface_t overlay )
{
	return EnumName( { "none", "Javelin", "Turret Scope" }, overlay );
}

inline std::string NameOf( weapProjExposion_t explosion )
{
	return EnumName( { "grenade", "rocket", "flashbang", "none", "dud", "smoke", "heavy explosive",
#ifdef GAME_COD5
		"fire", "napalmblob",
#endif
		}, explosion );
}

inline std::string NameOf( WeapStickinessType type )
{
	return EnumName( { "Don't stick", "Stick to all", "Stick to ground", "Stick to ground, maintain yaw" }, type );
}

inline std::string NameOf( guidedMissileType_t type )
{
	return EnumName( { "None", "Sidewinder", "Hellfire", "Javelin",
#ifdef GAME_COD5
		"Ballistic",
#endif
		}, type );
}

#endif
