/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#include "load_common.h"

void Load_weapType_t( bool atStreamStart )
{
	Load_Stream( atStreamStart, varweapType_t, sizeof( weapType_t ) );
}

void Load_weapClass_t( bool atStreamStart )
{
	Load_Stream( atStreamStart, varweapClass_t, sizeof( weapClass_t ) );
}

void Load_PenetrateType( bool atStreamStart )
{
	Load_Stream( atStreamStart, varPenetrateType, sizeof( PenetrateType ) );
}

void Load_ImpactType( bool atStreamStart )
{
	Load_Stream( atStreamStart, varImpactType, sizeof( ImpactType ) );
}

void Load_weapInventoryType_t( bool atStreamStart )
{
	Load_Stream( atStreamStart, varweapInventoryType_t, sizeof( weapInventoryType_t ) );
}

void Load_weapFireType_t( bool atStreamStart )
{
	Load_Stream( atStreamStart, varweapFireType_t, sizeof( weapFireType_t ) );
}

void Load_OffhandClass( bool atStreamStart )
{
	Load_Stream( atStreamStart, varOffhandClass, sizeof( OffhandClass ) );
}

void Load_weapStance_t( bool atStreamStart )
{
	Load_Stream( atStreamStart, varweapStance_t, sizeof( weapStance_t ) );
}

void Load_activeReticleType_t( bool atStreamStart )
{
	Load_Stream( atStreamStart, varactiveReticleType_t, sizeof( activeReticleType_t ) );
}

void Load_weaponIconRatioType_t( bool atStreamStart )
{
	Load_Stream( atStreamStart, varweaponIconRatioType_t, sizeof( weaponIconRatioType_t ) );
}

void Load_ammoCounterClipType_t( bool atStreamStart )
{
	Load_Stream( atStreamStart, varammoCounterClipType_t, sizeof( ammoCounterClipType_t ) );
}

void Load_weapOverlayReticle_t( bool atStreamStart )
{
	Load_Stream( atStreamStart, varweapOverlayReticle_t, sizeof( weapOverlayReticle_t ) );
}

void Load_WeapOverlayInteface_t( bool atStreamStart )
{
	Load_Stream( atStreamStart, varWeapOverlayInteface_t, sizeof( WeapOverlayInteface_t ) );
}

void Load_weapProjExposion_t( bool atStreamStart )
{
	Load_Stream( atStreamStart, varweapProjExposion_t, sizeof( weapProjExposion_t ) );
}

void Load_WeapStickinessType( bool atStreamStart )
{
	Load_Stream( atStreamStart, varWeapStickinessType, sizeof( WeapStickinessType ) );
}

void Load_guidedMissileType_t( bool atStreamStart )
{
	Load_Stream( atStreamStart, varguidedMissileType_t, sizeof( guidedMissileType_t ) );
}

void Load_WeaponDef( bool atStreamStart )
{
	DB_RecursionGuard recursionGuard;
	DB_AssetScope assetScope( ASSET_TYPE_WEAPON, varWeaponDef );
	Load_Stream( atStreamStart, varWeaponDef, sizeof( WeaponDef ) );
	DB_PushStreamPos( XFILE_BLOCK_VIRTUAL );
	varXString = &varWeaponDef->szInternalName;
	Load_XString( false );
	varXString = &varWeaponDef->szDisplayName;
	Load_XString( false );
	varXString = &varWeaponDef->szOverlayName;
	Load_XString( false );
	varXModelPtr = varWeaponDef->gunXModel;
	Load_XModelPtrArray( false, 16 );
	varXModelPtr = &varWeaponDef->handXModel;
	Load_XModelPtr( false );
	varXString = varWeaponDef->szXAnims;
	Load_XStringArray( false, 33 );
	varXString = &varWeaponDef->szModeName;
	Load_XString( false );
	varScriptString = varWeaponDef->hideTags;
	Load_ScriptStringArray( false, 8 );
	varScriptString = varWeaponDef->notetrackSoundMapKeys;
	Load_ScriptStringArray( false, 16 );
	varScriptString = varWeaponDef->notetrackSoundMapValues;
	Load_ScriptStringArray( false, 16 );
	varint = &varWeaponDef->playerAnimType;
	Load_int( false );
	varweapType_t = &varWeaponDef->weapType;
	Load_weapType_t( false );
	varweapClass_t = &varWeaponDef->weapClass;
	Load_weapClass_t( false );
	varPenetrateType = &varWeaponDef->penetrateType;
	Load_PenetrateType( false );
	varImpactType = &varWeaponDef->impactType;
	Load_ImpactType( false );
	varweapInventoryType_t = &varWeaponDef->inventoryType;
	Load_weapInventoryType_t( false );
	varweapFireType_t = &varWeaponDef->fireType;
	Load_weapFireType_t( false );
	varOffhandClass = &varWeaponDef->offhandClass;
	Load_OffhandClass( false );
	varweapStance_t = &varWeaponDef->stance;
	Load_weapStance_t( false );
	varFxEffectDefHandle = &varWeaponDef->viewFlashEffect;
	Load_FxEffectDefHandle( false );
	varFxEffectDefHandle = &varWeaponDef->worldFlashEffect;
	Load_FxEffectDefHandle( false );
	varsnd_alias_list_name = &varWeaponDef->pickupSound;
	Load_snd_alias_list_name( false );
	varsnd_alias_list_name = &varWeaponDef->pickupSoundPlayer;
	Load_snd_alias_list_name( false );
	varsnd_alias_list_name = &varWeaponDef->ammoPickupSound;
	Load_snd_alias_list_name( false );
	varsnd_alias_list_name = &varWeaponDef->ammoPickupSoundPlayer;
	Load_snd_alias_list_name( false );
	varsnd_alias_list_name = &varWeaponDef->projectileSound;
	Load_snd_alias_list_name( false );
	varsnd_alias_list_name = &varWeaponDef->pullbackSound;
	Load_snd_alias_list_name( false );
	varsnd_alias_list_name = &varWeaponDef->pullbackSoundPlayer;
	Load_snd_alias_list_name( false );
	varsnd_alias_list_name = &varWeaponDef->fireSound;
	Load_snd_alias_list_name( false );
	varsnd_alias_list_name = &varWeaponDef->fireSoundPlayer;
	Load_snd_alias_list_name( false );
	varsnd_alias_list_name = &varWeaponDef->fireLoopSound;
	Load_snd_alias_list_name( false );
	varsnd_alias_list_name = &varWeaponDef->fireLoopSoundPlayer;
	Load_snd_alias_list_name( false );
	varsnd_alias_list_name = &varWeaponDef->fireStopSound;
	Load_snd_alias_list_name( false );
	varsnd_alias_list_name = &varWeaponDef->fireStopSoundPlayer;
	Load_snd_alias_list_name( false );
	varsnd_alias_list_name = &varWeaponDef->fireLastSound;
	Load_snd_alias_list_name( false );
	varsnd_alias_list_name = &varWeaponDef->fireLastSoundPlayer;
	Load_snd_alias_list_name( false );
	varsnd_alias_list_name = &varWeaponDef->emptyFireSound;
	Load_snd_alias_list_name( false );
	varsnd_alias_list_name = &varWeaponDef->emptyFireSoundPlayer;
	Load_snd_alias_list_name( false );
	varsnd_alias_list_name = &varWeaponDef->meleeSwipeSound;
	Load_snd_alias_list_name( false );
	varsnd_alias_list_name = &varWeaponDef->meleeSwipeSoundPlayer;
	Load_snd_alias_list_name( false );
	varsnd_alias_list_name = &varWeaponDef->meleeHitSound;
	Load_snd_alias_list_name( false );
	varsnd_alias_list_name = &varWeaponDef->meleeMissSound;
	Load_snd_alias_list_name( false );
	varsnd_alias_list_name = &varWeaponDef->rechamberSound;
	Load_snd_alias_list_name( false );
	varsnd_alias_list_name = &varWeaponDef->rechamberSoundPlayer;
	Load_snd_alias_list_name( false );
	varsnd_alias_list_name = &varWeaponDef->reloadSound;
	Load_snd_alias_list_name( false );
	varsnd_alias_list_name = &varWeaponDef->reloadSoundPlayer;
	Load_snd_alias_list_name( false );
	varsnd_alias_list_name = &varWeaponDef->reloadEmptySound;
	Load_snd_alias_list_name( false );
	varsnd_alias_list_name = &varWeaponDef->reloadEmptySoundPlayer;
	Load_snd_alias_list_name( false );
	varsnd_alias_list_name = &varWeaponDef->reloadStartSound;
	Load_snd_alias_list_name( false );
	varsnd_alias_list_name = &varWeaponDef->reloadStartSoundPlayer;
	Load_snd_alias_list_name( false );
	varsnd_alias_list_name = &varWeaponDef->reloadEndSound;
	Load_snd_alias_list_name( false );
	varsnd_alias_list_name = &varWeaponDef->reloadEndSoundPlayer;
	Load_snd_alias_list_name( false );
	varsnd_alias_list_name = &varWeaponDef->detonateSound;
	Load_snd_alias_list_name( false );
	varsnd_alias_list_name = &varWeaponDef->detonateSoundPlayer;
	Load_snd_alias_list_name( false );
	varsnd_alias_list_name = &varWeaponDef->nightVisionWearSound;
	Load_snd_alias_list_name( false );
	varsnd_alias_list_name = &varWeaponDef->nightVisionWearSoundPlayer;
	Load_snd_alias_list_name( false );
	varsnd_alias_list_name = &varWeaponDef->nightVisionRemoveSound;
	Load_snd_alias_list_name( false );
	varsnd_alias_list_name = &varWeaponDef->nightVisionRemoveSoundPlayer;
	Load_snd_alias_list_name( false );
	varsnd_alias_list_name = &varWeaponDef->altSwitchSound;
	Load_snd_alias_list_name( false );
	varsnd_alias_list_name = &varWeaponDef->altSwitchSoundPlayer;
	Load_snd_alias_list_name( false );
	varsnd_alias_list_name = &varWeaponDef->raiseSound;
	Load_snd_alias_list_name( false );
	varsnd_alias_list_name = &varWeaponDef->raiseSoundPlayer;
	Load_snd_alias_list_name( false );
	varsnd_alias_list_name = &varWeaponDef->firstRaiseSound;
	Load_snd_alias_list_name( false );
	varsnd_alias_list_name = &varWeaponDef->firstRaiseSoundPlayer;
	Load_snd_alias_list_name( false );
	varsnd_alias_list_name = &varWeaponDef->putawaySound;
	Load_snd_alias_list_name( false );
	varsnd_alias_list_name = &varWeaponDef->putawaySoundPlayer;
	Load_snd_alias_list_name( false );
	if ( varWeaponDef->bounceSound )
	{
		if ( DB_IsFollowingPtr( varWeaponDef->bounceSound ) )
		{
			varWeaponDef->bounceSound = AllocLoad_snd_alias_list_name();
			DB_RegisterPointerTarget( varWeaponDef->bounceSound, "snd_alias_list_name" );
			varsnd_alias_list_name = varWeaponDef->bounceSound;
			Load_snd_alias_list_nameArray( true, 29 );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varWeaponDef->bounceSound, "snd_alias_list_name", 29 );
		}
	}
	varFxEffectDefHandle = &varWeaponDef->viewShellEjectEffect;
	Load_FxEffectDefHandle( false );
	varFxEffectDefHandle = &varWeaponDef->worldShellEjectEffect;
	Load_FxEffectDefHandle( false );
	varFxEffectDefHandle = &varWeaponDef->viewLastShotEjectEffect;
	Load_FxEffectDefHandle( false );
	varFxEffectDefHandle = &varWeaponDef->worldLastShotEjectEffect;
	Load_FxEffectDefHandle( false );
	varMaterialHandle = &varWeaponDef->reticleCenter;
	Load_MaterialHandle( false );
	varMaterialHandle = &varWeaponDef->reticleSide;
	Load_MaterialHandle( false );
	varint = &varWeaponDef->iReticleCenterSize;
	Load_int( false );
	varint = &varWeaponDef->iReticleSideSize;
	Load_int( false );
	varint = &varWeaponDef->iReticleMinOfs;
	Load_int( false );
	varactiveReticleType_t = &varWeaponDef->activeReticleType;
	Load_activeReticleType_t( false );
	varvec3_t = &varWeaponDef->vStandMove;
	Load_vec3_t( false );
	varvec3_t = &varWeaponDef->vStandRot;
	Load_vec3_t( false );
	varvec3_t = &varWeaponDef->vDuckedOfs;
	Load_vec3_t( false );
	varvec3_t = &varWeaponDef->vDuckedMove;
	Load_vec3_t( false );
	varvec3_t = &varWeaponDef->vDuckedRot;
	Load_vec3_t( false );
	varvec3_t = &varWeaponDef->vProneOfs;
	Load_vec3_t( false );
	varvec3_t = &varWeaponDef->vProneMove;
	Load_vec3_t( false );
	varvec3_t = &varWeaponDef->vProneRot;
	Load_vec3_t( false );
	varfloat = &varWeaponDef->fPosMoveRate;
	Load_float( false );
	varfloat = &varWeaponDef->fPosProneMoveRate;
	Load_float( false );
	varfloat = &varWeaponDef->fStandMoveMinSpeed;
	Load_float( false );
	varfloat = &varWeaponDef->fDuckedMoveMinSpeed;
	Load_float( false );
	varfloat = &varWeaponDef->fProneMoveMinSpeed;
	Load_float( false );
	varfloat = &varWeaponDef->fPosRotRate;
	Load_float( false );
	varfloat = &varWeaponDef->fPosProneRotRate;
	Load_float( false );
	varfloat = &varWeaponDef->fStandRotMinSpeed;
	Load_float( false );
	varfloat = &varWeaponDef->fDuckedRotMinSpeed;
	Load_float( false );
	varfloat = &varWeaponDef->fProneRotMinSpeed;
	Load_float( false );
	varXModelPtr = varWeaponDef->worldModel;
	Load_XModelPtrArray( false, 16 );
	varXModelPtr = &varWeaponDef->worldClipModel;
	Load_XModelPtr( false );
	varXModelPtr = &varWeaponDef->rocketModel;
	Load_XModelPtr( false );
	varXModelPtr = &varWeaponDef->knifeModel;
	Load_XModelPtr( false );
	varXModelPtr = &varWeaponDef->worldKnifeModel;
	Load_XModelPtr( false );
	varMaterialHandle = &varWeaponDef->hudIcon;
	Load_MaterialHandle( false );
	varweaponIconRatioType_t = &varWeaponDef->hudIconRatio;
	Load_weaponIconRatioType_t( false );
	varMaterialHandle = &varWeaponDef->ammoCounterIcon;
	Load_MaterialHandle( false );
	varweaponIconRatioType_t = &varWeaponDef->ammoCounterIconRatio;
	Load_weaponIconRatioType_t( false );
	varammoCounterClipType_t = &varWeaponDef->ammoCounterClip;
	Load_ammoCounterClipType_t( false );
	varint = &varWeaponDef->iStartAmmo;
	Load_int( false );
	varXString = &varWeaponDef->szAmmoName;
	Load_XString( false );
	varint = &varWeaponDef->iAmmoIndex;
	Load_int( false );
	varXString = &varWeaponDef->szClipName;
	Load_XString( false );
	varint = &varWeaponDef->iClipIndex;
	Load_int( false );
	varint = &varWeaponDef->iMaxAmmo;
	Load_int( false );
	varint = &varWeaponDef->iClipSize;
	Load_int( false );
	varint = &varWeaponDef->shotCount;
	Load_int( false );
	varXString = &varWeaponDef->szSharedAmmoCapName;
	Load_XString( false );
	varint = &varWeaponDef->iSharedAmmoCapIndex;
	Load_int( false );
	varint = &varWeaponDef->iSharedAmmoCap;
	Load_int( false );
	varint = &varWeaponDef->damage;
	Load_int( false );
	varint = &varWeaponDef->playerDamage;
	Load_int( false );
	varint = &varWeaponDef->iMeleeDamage;
	Load_int( false );
	varint = &varWeaponDef->iDamageType;
	Load_int( false );
	varint = &varWeaponDef->iFireDelay;
	Load_int( false );
	varint = &varWeaponDef->iMeleeDelay;
	Load_int( false );
	varint = &varWeaponDef->meleeChargeDelay;
	Load_int( false );
	varint = &varWeaponDef->iDetonateDelay;
	Load_int( false );
	varint = &varWeaponDef->iFireTime;
	Load_int( false );
	varint = &varWeaponDef->iRechamberTime;
	Load_int( false );
	varint = &varWeaponDef->iRechamberBoltTime;
	Load_int( false );
	varint = &varWeaponDef->iHoldFireTime;
	Load_int( false );
	varint = &varWeaponDef->iDetonateTime;
	Load_int( false );
	varint = &varWeaponDef->iMeleeTime;
	Load_int( false );
	varint = &varWeaponDef->meleeChargeTime;
	Load_int( false );
	varint = &varWeaponDef->iReloadTime;
	Load_int( false );
	varint = &varWeaponDef->reloadShowRocketTime;
	Load_int( false );
	varint = &varWeaponDef->iReloadEmptyTime;
	Load_int( false );
	varint = &varWeaponDef->iReloadAddTime;
	Load_int( false );
	varint = &varWeaponDef->iReloadStartTime;
	Load_int( false );
	varint = &varWeaponDef->iReloadStartAddTime;
	Load_int( false );
	varint = &varWeaponDef->iReloadEndTime;
	Load_int( false );
	varint = &varWeaponDef->iDropTime;
	Load_int( false );
	varint = &varWeaponDef->iRaiseTime;
	Load_int( false );
	varint = &varWeaponDef->iAltDropTime;
	Load_int( false );
	varint = &varWeaponDef->iAltRaiseTime;
	Load_int( false );
	varint = &varWeaponDef->quickDropTime;
	Load_int( false );
	varint = &varWeaponDef->quickRaiseTime;
	Load_int( false );
	varint = &varWeaponDef->iFirstRaiseTime;
	Load_int( false );
	varint = &varWeaponDef->iEmptyRaiseTime;
	Load_int( false );
	varint = &varWeaponDef->iEmptyDropTime;
	Load_int( false );
	varint = &varWeaponDef->sprintInTime;
	Load_int( false );
	varint = &varWeaponDef->sprintLoopTime;
	Load_int( false );
	varint = &varWeaponDef->sprintOutTime;
	Load_int( false );
	varint = &varWeaponDef->nightVisionWearTime;
	Load_int( false );
	varint = &varWeaponDef->nightVisionWearTimeFadeOutEnd;
	Load_int( false );
	varint = &varWeaponDef->nightVisionWearTimePowerUp;
	Load_int( false );
	varint = &varWeaponDef->nightVisionRemoveTime;
	Load_int( false );
	varint = &varWeaponDef->nightVisionRemoveTimePowerDown;
	Load_int( false );
	varint = &varWeaponDef->nightVisionRemoveTimeFadeInStart;
	Load_int( false );
	varint = &varWeaponDef->fuseTime;
	Load_int( false );
	varint = &varWeaponDef->aiFuseTime;
	Load_int( false );
	varqboolean = reinterpret_cast< qboolean * >( &varWeaponDef->requireLockonToFire );
	Load_qboolean( false );
	varqboolean = reinterpret_cast< qboolean * >( &varWeaponDef->noAdsWhenMagEmpty );
	Load_qboolean( false );
	varqboolean = reinterpret_cast< qboolean * >( &varWeaponDef->avoidDropCleanup );
	Load_qboolean( false );
	varfloat = &varWeaponDef->autoAimRange;
	Load_float( false );
	varfloat = &varWeaponDef->aimAssistRange;
	Load_float( false );
	varfloat = &varWeaponDef->aimAssistRangeAds;
	Load_float( false );
	varfloat = &varWeaponDef->aimPadding;
	Load_float( false );
	varfloat = &varWeaponDef->enemyCrosshairRange;
	Load_float( false );
	varqboolean = reinterpret_cast< qboolean * >( &varWeaponDef->crosshairColorChange );
	Load_qboolean( false );
	varfloat = &varWeaponDef->moveSpeedScale;
	Load_float( false );
	varfloat = &varWeaponDef->adsMoveSpeedScale;
	Load_float( false );
	varfloat = &varWeaponDef->sprintDurationScale;
	Load_float( false );
	varfloat = &varWeaponDef->fAdsZoomFov;
	Load_float( false );
	varfloat = &varWeaponDef->fAdsZoomInFrac;
	Load_float( false );
	varfloat = &varWeaponDef->fAdsZoomOutFrac;
	Load_float( false );
	varMaterialHandle = &varWeaponDef->overlayMaterial;
	Load_MaterialHandle( false );
	varMaterialHandle = &varWeaponDef->overlayMaterialLowRes;
	Load_MaterialHandle( false );
	varweapOverlayReticle_t = &varWeaponDef->overlayReticle;
	Load_weapOverlayReticle_t( false );
	varWeapOverlayInteface_t = &varWeaponDef->overlayInterface;
	Load_WeapOverlayInteface_t( false );
	varfloat = &varWeaponDef->overlayWidth;
	Load_float( false );
	varfloat = &varWeaponDef->overlayHeight;
	Load_float( false );
	varfloat = &varWeaponDef->fAdsBobFactor;
	Load_float( false );
	varfloat = &varWeaponDef->fAdsViewBobMult;
	Load_float( false );
	varfloat = &varWeaponDef->fHipSpreadStandMin;
	Load_float( false );
	varfloat = &varWeaponDef->fHipSpreadDuckedMin;
	Load_float( false );
	varfloat = &varWeaponDef->fHipSpreadProneMin;
	Load_float( false );
	varfloat = &varWeaponDef->hipSpreadStandMax;
	Load_float( false );
	varfloat = &varWeaponDef->hipSpreadDuckedMax;
	Load_float( false );
	varfloat = &varWeaponDef->hipSpreadProneMax;
	Load_float( false );
	varfloat = &varWeaponDef->fHipSpreadDecayRate;
	Load_float( false );
	varfloat = &varWeaponDef->fHipSpreadFireAdd;
	Load_float( false );
	varfloat = &varWeaponDef->fHipSpreadTurnAdd;
	Load_float( false );
	varfloat = &varWeaponDef->fHipSpreadMoveAdd;
	Load_float( false );
	varfloat = &varWeaponDef->fHipSpreadDuckedDecay;
	Load_float( false );
	varfloat = &varWeaponDef->fHipSpreadProneDecay;
	Load_float( false );
	varfloat = &varWeaponDef->fHipReticleSidePos;
	Load_float( false );
	varint = &varWeaponDef->iAdsTransInTime;
	Load_int( false );
	varint = &varWeaponDef->iAdsTransOutTime;
	Load_int( false );
	varfloat = &varWeaponDef->fAdsIdleAmount;
	Load_float( false );
	varfloat = &varWeaponDef->fHipIdleAmount;
	Load_float( false );
	varfloat = &varWeaponDef->adsIdleSpeed;
	Load_float( false );
	varfloat = &varWeaponDef->hipIdleSpeed;
	Load_float( false );
	varfloat = &varWeaponDef->fIdleCrouchFactor;
	Load_float( false );
	varfloat = &varWeaponDef->fIdleProneFactor;
	Load_float( false );
	varfloat = &varWeaponDef->fGunMaxPitch;
	Load_float( false );
	varfloat = &varWeaponDef->fGunMaxYaw;
	Load_float( false );
	varfloat = &varWeaponDef->swayMaxAngle;
	Load_float( false );
	varfloat = &varWeaponDef->swayLerpSpeed;
	Load_float( false );
	varfloat = &varWeaponDef->swayPitchScale;
	Load_float( false );
	varfloat = &varWeaponDef->swayYawScale;
	Load_float( false );
	varfloat = &varWeaponDef->swayHorizScale;
	Load_float( false );
	varfloat = &varWeaponDef->swayVertScale;
	Load_float( false );
	varfloat = &varWeaponDef->swayShellShockScale;
	Load_float( false );
	varfloat = &varWeaponDef->adsSwayMaxAngle;
	Load_float( false );
	varfloat = &varWeaponDef->adsSwayLerpSpeed;
	Load_float( false );
	varfloat = &varWeaponDef->adsSwayPitchScale;
	Load_float( false );
	varfloat = &varWeaponDef->adsSwayYawScale;
	Load_float( false );
	varfloat = &varWeaponDef->adsSwayHorizScale;
	Load_float( false );
	varfloat = &varWeaponDef->adsSwayVertScale;
	Load_float( false );
	varqboolean = reinterpret_cast< qboolean * >( &varWeaponDef->bRifleBullet );
	Load_qboolean( false );
	varqboolean = reinterpret_cast< qboolean * >( &varWeaponDef->armorPiercing );
	Load_qboolean( false );
	varqboolean = reinterpret_cast< qboolean * >( &varWeaponDef->bBoltAction );
	Load_qboolean( false );
	varqboolean = reinterpret_cast< qboolean * >( &varWeaponDef->aimDownSight );
	Load_qboolean( false );
	varqboolean = reinterpret_cast< qboolean * >( &varWeaponDef->bRechamberWhileAds );
	Load_qboolean( false );
	varfloat = &varWeaponDef->adsViewErrorMin;
	Load_float( false );
	varfloat = &varWeaponDef->adsViewErrorMax;
	Load_float( false );
	varqboolean = reinterpret_cast< qboolean * >( &varWeaponDef->bCookOffHold );
	Load_qboolean( false );
	varqboolean = reinterpret_cast< qboolean * >( &varWeaponDef->bClipOnly );
	Load_qboolean( false );
	varqboolean = reinterpret_cast< qboolean * >( &varWeaponDef->adsFireOnly );
	Load_qboolean( false );
	varqboolean = reinterpret_cast< qboolean * >( &varWeaponDef->cancelAutoHolsterWhenEmpty );
	Load_qboolean( false );
	varqboolean = reinterpret_cast< qboolean * >( &varWeaponDef->suppressAmmoReserveDisplay );
	Load_qboolean( false );
	varqboolean = reinterpret_cast< qboolean * >( &varWeaponDef->enhanced );
	Load_qboolean( false );
	varqboolean = reinterpret_cast< qboolean * >( &varWeaponDef->laserSightDuringNightvision );
	Load_qboolean( false );
	varMaterialHandle = &varWeaponDef->killIcon;
	Load_MaterialHandle( false );
	varweaponIconRatioType_t = &varWeaponDef->killIconRatio;
	Load_weaponIconRatioType_t( false );
	varqboolean = reinterpret_cast< qboolean * >( &varWeaponDef->flipKillIcon );
	Load_qboolean( false );
	varMaterialHandle = &varWeaponDef->dpadIcon;
	Load_MaterialHandle( false );
	varweaponIconRatioType_t = &varWeaponDef->dpadIconRatio;
	Load_weaponIconRatioType_t( false );
	varqboolean = reinterpret_cast< qboolean * >( &varWeaponDef->bNoPartialReload );
	Load_qboolean( false );
	varqboolean = reinterpret_cast< qboolean * >( &varWeaponDef->bSegmentedReload );
	Load_qboolean( false );
	varint = &varWeaponDef->iReloadAmmoAdd;
	Load_int( false );
	varint = &varWeaponDef->iReloadStartAdd;
	Load_int( false );
	varXString = &varWeaponDef->szAltWeaponName;
	Load_XString( false );
	varuint = &varWeaponDef->altWeaponIndex;
	Load_uint( false );
	varint = &varWeaponDef->iDropAmmoMin;
	Load_int( false );
	varint = &varWeaponDef->iDropAmmoMax;
	Load_int( false );
	varqboolean = reinterpret_cast< qboolean * >( &varWeaponDef->blocksProne );
	Load_qboolean( false );
	varqboolean = reinterpret_cast< qboolean * >( &varWeaponDef->silenced );
	Load_qboolean( false );
	varint = &varWeaponDef->iExplosionRadius;
	Load_int( false );
	varint = &varWeaponDef->iExplosionRadiusMin;
	Load_int( false );
	varint = &varWeaponDef->iExplosionInnerDamage;
	Load_int( false );
	varint = &varWeaponDef->iExplosionOuterDamage;
	Load_int( false );
	varfloat = &varWeaponDef->damageConeAngle;
	Load_float( false );
	varint = &varWeaponDef->iProjectileSpeed;
	Load_int( false );
	varint = &varWeaponDef->iProjectileSpeedUp;
	Load_int( false );
	varint = &varWeaponDef->iProjectileSpeedForward;
	Load_int( false );
	varint = &varWeaponDef->iProjectileActivateDist;
	Load_int( false );
	varfloat = &varWeaponDef->projLifetime;
	Load_float( false );
	varfloat = &varWeaponDef->timeToAccelerate;
	Load_float( false );
	varfloat = &varWeaponDef->projectileCurvature;
	Load_float( false );
	varXModelPtr = &varWeaponDef->projectileModel;
	Load_XModelPtr( false );
	varweapProjExposion_t = &varWeaponDef->projExplosion;
	Load_weapProjExposion_t( false );
	varFxEffectDefHandle = &varWeaponDef->projExplosionEffect;
	Load_FxEffectDefHandle( false );
	varqboolean = reinterpret_cast< qboolean * >( &varWeaponDef->projExplosionEffectForceNormalUp );
	Load_qboolean( false );
	varFxEffectDefHandle = &varWeaponDef->projDudEffect;
	Load_FxEffectDefHandle( false );
	varsnd_alias_list_name = &varWeaponDef->projExplosionSound;
	Load_snd_alias_list_name( false );
	varsnd_alias_list_name = &varWeaponDef->projDudSound;
	Load_snd_alias_list_name( false );
	varqboolean = reinterpret_cast< qboolean * >( &varWeaponDef->bProjImpactExplode );
	Load_qboolean( false );
	varWeapStickinessType = &varWeaponDef->stickiness;
	Load_WeapStickinessType( false );
	varqboolean = reinterpret_cast< qboolean * >( &varWeaponDef->hasDetonator );
	Load_qboolean( false );
	varqboolean = reinterpret_cast< qboolean * >( &varWeaponDef->timedDetonation );
	Load_qboolean( false );
	varqboolean = reinterpret_cast< qboolean * >( &varWeaponDef->rotate );
	Load_qboolean( false );
	varqboolean = reinterpret_cast< qboolean * >( &varWeaponDef->holdButtonToThrow );
	Load_qboolean( false );
	varqboolean = reinterpret_cast< qboolean * >( &varWeaponDef->freezeMovementWhenFiring );
	Load_qboolean( false );
	varfloat = &varWeaponDef->lowAmmoWarningThreshold;
	Load_float( false );
	varfloat = varWeaponDef->parallelBounce;
	Load_floatArray( false, 29 );
	varfloat = varWeaponDef->perpendicularBounce;
	Load_floatArray( false, 29 );
	varFxEffectDefHandle = &varWeaponDef->projTrailEffect;
	Load_FxEffectDefHandle( false );
	varvec3_t = &varWeaponDef->vProjectileColor;
	Load_vec3_t( false );
	varguidedMissileType_t = &varWeaponDef->guidedMissileType;
	Load_guidedMissileType_t( false );
	varfloat = &varWeaponDef->maxSteeringAccel;
	Load_float( false );
	varint = &varWeaponDef->projIgnitionDelay;
	Load_int( false );
	varFxEffectDefHandle = &varWeaponDef->projIgnitionEffect;
	Load_FxEffectDefHandle( false );
	varsnd_alias_list_name = &varWeaponDef->projIgnitionSound;
	Load_snd_alias_list_name( false );
	varfloat = &varWeaponDef->fAdsAimPitch;
	Load_float( false );
	varfloat = &varWeaponDef->fAdsCrosshairInFrac;
	Load_float( false );
	varfloat = &varWeaponDef->fAdsCrosshairOutFrac;
	Load_float( false );
	varint = &varWeaponDef->adsGunKickReducedKickBullets;
	Load_int( false );
	varfloat = &varWeaponDef->adsGunKickReducedKickPercent;
	Load_float( false );
	varfloat = &varWeaponDef->fAdsGunKickPitchMin;
	Load_float( false );
	varfloat = &varWeaponDef->fAdsGunKickPitchMax;
	Load_float( false );
	varfloat = &varWeaponDef->fAdsGunKickYawMin;
	Load_float( false );
	varfloat = &varWeaponDef->fAdsGunKickYawMax;
	Load_float( false );
	varfloat = &varWeaponDef->fAdsGunKickAccel;
	Load_float( false );
	varfloat = &varWeaponDef->fAdsGunKickSpeedMax;
	Load_float( false );
	varfloat = &varWeaponDef->fAdsGunKickSpeedDecay;
	Load_float( false );
	varfloat = &varWeaponDef->fAdsGunKickStaticDecay;
	Load_float( false );
	varfloat = &varWeaponDef->fAdsViewKickPitchMin;
	Load_float( false );
	varfloat = &varWeaponDef->fAdsViewKickPitchMax;
	Load_float( false );
	varfloat = &varWeaponDef->fAdsViewKickYawMin;
	Load_float( false );
	varfloat = &varWeaponDef->fAdsViewKickYawMax;
	Load_float( false );
	varfloat = &varWeaponDef->fAdsViewKickCenterSpeed;
	Load_float( false );
	varfloat = &varWeaponDef->fAdsViewScatterMin;
	Load_float( false );
	varfloat = &varWeaponDef->fAdsViewScatterMax;
	Load_float( false );
	varfloat = &varWeaponDef->fAdsSpread;
	Load_float( false );
	varint = &varWeaponDef->hipGunKickReducedKickBullets;
	Load_int( false );
	varfloat = &varWeaponDef->hipGunKickReducedKickPercent;
	Load_float( false );
	varfloat = &varWeaponDef->fHipGunKickPitchMin;
	Load_float( false );
	varfloat = &varWeaponDef->fHipGunKickPitchMax;
	Load_float( false );
	varfloat = &varWeaponDef->fHipGunKickYawMin;
	Load_float( false );
	varfloat = &varWeaponDef->fHipGunKickYawMax;
	Load_float( false );
	varfloat = &varWeaponDef->fHipGunKickAccel;
	Load_float( false );
	varfloat = &varWeaponDef->fHipGunKickSpeedMax;
	Load_float( false );
	varfloat = &varWeaponDef->fHipGunKickSpeedDecay;
	Load_float( false );
	varfloat = &varWeaponDef->fHipGunKickStaticDecay;
	Load_float( false );
	varfloat = &varWeaponDef->fHipViewKickPitchMin;
	Load_float( false );
	varfloat = &varWeaponDef->fHipViewKickPitchMax;
	Load_float( false );
	varfloat = &varWeaponDef->fHipViewKickYawMin;
	Load_float( false );
	varfloat = &varWeaponDef->fHipViewKickYawMax;
	Load_float( false );
	varfloat = &varWeaponDef->fHipViewKickCenterSpeed;
	Load_float( false );
	varfloat = &varWeaponDef->fHipViewScatterMin;
	Load_float( false );
	varfloat = &varWeaponDef->fHipViewScatterMax;
	Load_float( false );
	varfloat = &varWeaponDef->fightDist;
	Load_float( false );
	varfloat = &varWeaponDef->maxDist;
	Load_float( false );
	varXString = &varWeaponDef->accuracyGraphName[WEAP_ACCURACY_AI_VS_AI];
	Load_XString( false );
	if ( varWeaponDef->accuracyGraphKnots[WEAP_ACCURACY_AI_VS_AI] )
	{
		if ( DB_IsFollowingPtr( varWeaponDef->accuracyGraphKnots[WEAP_ACCURACY_AI_VS_AI] ) )
		{
			varWeaponDef->accuracyGraphKnots[WEAP_ACCURACY_AI_VS_AI] = AllocLoad_vec2_t();
			DB_RegisterPointerTarget( varWeaponDef->accuracyGraphKnots[WEAP_ACCURACY_AI_VS_AI], "vec2_t" );
			varvec2_t = varWeaponDef->accuracyGraphKnots[WEAP_ACCURACY_AI_VS_AI];
			Load_vec2_tArray( true, varWeaponDef->accuracyGraphKnotCount[WEAP_ACCURACY_AI_VS_AI] );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varWeaponDef->accuracyGraphKnots[WEAP_ACCURACY_AI_VS_AI], "vec2_t", varWeaponDef->accuracyGraphKnotCount[WEAP_ACCURACY_AI_VS_AI] );
		}
	}
	else if ( varWeaponDef->accuracyGraphKnotCount[WEAP_ACCURACY_AI_VS_AI] )
	{
		DB_Fail( "WeaponDef->accuracyGraphKnots[WEAP_ACCURACY_AI_VS_AI] is missing" );
	}
	if ( varWeaponDef->originalAccuracyGraphKnots[WEAP_ACCURACY_AI_VS_AI] )
	{
		if ( DB_IsFollowingPtr( varWeaponDef->originalAccuracyGraphKnots[WEAP_ACCURACY_AI_VS_AI] ) )
		{
			varWeaponDef->originalAccuracyGraphKnots[WEAP_ACCURACY_AI_VS_AI] = AllocLoad_vec2_t();
			DB_RegisterPointerTarget( varWeaponDef->originalAccuracyGraphKnots[WEAP_ACCURACY_AI_VS_AI], "vec2_t" );
			varvec2_t = varWeaponDef->originalAccuracyGraphKnots[WEAP_ACCURACY_AI_VS_AI];
			Load_vec2_tArray( true, varWeaponDef->accuracyGraphKnotCount[WEAP_ACCURACY_AI_VS_AI] );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varWeaponDef->originalAccuracyGraphKnots[WEAP_ACCURACY_AI_VS_AI], "vec2_t", varWeaponDef->accuracyGraphKnotCount[WEAP_ACCURACY_AI_VS_AI] );
		}
	}
	else if ( varWeaponDef->accuracyGraphKnotCount[WEAP_ACCURACY_AI_VS_AI] )
	{
		DB_Fail( "WeaponDef->originalAccuracyGraphKnots[WEAP_ACCURACY_AI_VS_AI] is missing" );
	}
	varint = &varWeaponDef->accuracyGraphKnotCount[WEAP_ACCURACY_AI_VS_AI];
	Load_int( false );
	varint = &varWeaponDef->originalAccuracyGraphKnotCount[WEAP_ACCURACY_AI_VS_AI];
	Load_int( false );
	varXString = &varWeaponDef->accuracyGraphName[WEAP_ACCURACY_AI_VS_PLAYER];
	Load_XString( false );
	if ( varWeaponDef->accuracyGraphKnots[WEAP_ACCURACY_AI_VS_PLAYER] )
	{
		if ( DB_IsFollowingPtr( varWeaponDef->accuracyGraphKnots[WEAP_ACCURACY_AI_VS_PLAYER] ) )
		{
			varWeaponDef->accuracyGraphKnots[WEAP_ACCURACY_AI_VS_PLAYER] = AllocLoad_vec2_t();
			DB_RegisterPointerTarget( varWeaponDef->accuracyGraphKnots[WEAP_ACCURACY_AI_VS_PLAYER], "vec2_t" );
			varvec2_t = varWeaponDef->accuracyGraphKnots[WEAP_ACCURACY_AI_VS_PLAYER];
			Load_vec2_tArray( true, varWeaponDef->accuracyGraphKnotCount[WEAP_ACCURACY_AI_VS_PLAYER] );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varWeaponDef->accuracyGraphKnots[WEAP_ACCURACY_AI_VS_PLAYER], "vec2_t", varWeaponDef->accuracyGraphKnotCount[WEAP_ACCURACY_AI_VS_PLAYER] );
		}
	}
	else if ( varWeaponDef->accuracyGraphKnotCount[WEAP_ACCURACY_AI_VS_PLAYER] )
	{
		DB_Fail( "WeaponDef->accuracyGraphKnots[WEAP_ACCURACY_AI_VS_PLAYER] is missing" );
	}
	if ( varWeaponDef->originalAccuracyGraphKnots[WEAP_ACCURACY_AI_VS_PLAYER] )
	{
		if ( DB_IsFollowingPtr( varWeaponDef->originalAccuracyGraphKnots[WEAP_ACCURACY_AI_VS_PLAYER] ) )
		{
			varWeaponDef->originalAccuracyGraphKnots[WEAP_ACCURACY_AI_VS_PLAYER] = AllocLoad_vec2_t();
			DB_RegisterPointerTarget( varWeaponDef->originalAccuracyGraphKnots[WEAP_ACCURACY_AI_VS_PLAYER], "vec2_t" );
			varvec2_t = varWeaponDef->originalAccuracyGraphKnots[WEAP_ACCURACY_AI_VS_PLAYER];
			Load_vec2_tArray( true, varWeaponDef->accuracyGraphKnotCount[WEAP_ACCURACY_AI_VS_PLAYER] );
		}
		else
		{
			DB_ConvertOffsetToPointerT( varWeaponDef->originalAccuracyGraphKnots[WEAP_ACCURACY_AI_VS_PLAYER], "vec2_t", varWeaponDef->accuracyGraphKnotCount[WEAP_ACCURACY_AI_VS_PLAYER] );
		}
	}
	else if ( varWeaponDef->accuracyGraphKnotCount[WEAP_ACCURACY_AI_VS_PLAYER] )
	{
		DB_Fail( "WeaponDef->originalAccuracyGraphKnots[WEAP_ACCURACY_AI_VS_PLAYER] is missing" );
	}
	varint = &varWeaponDef->accuracyGraphKnotCount[WEAP_ACCURACY_AI_VS_PLAYER];
	Load_int( false );
	varint = &varWeaponDef->originalAccuracyGraphKnotCount[WEAP_ACCURACY_AI_VS_PLAYER];
	Load_int( false );
	varint = &varWeaponDef->iPositionReloadTransTime;
	Load_int( false );
	varfloat = &varWeaponDef->leftArc;
	Load_float( false );
	varfloat = &varWeaponDef->rightArc;
	Load_float( false );
	varfloat = &varWeaponDef->topArc;
	Load_float( false );
	varfloat = &varWeaponDef->bottomArc;
	Load_float( false );
	varfloat = &varWeaponDef->accuracy;
	Load_float( false );
	varfloat = &varWeaponDef->aiSpread;
	Load_float( false );
	varfloat = &varWeaponDef->playerSpread;
	Load_float( false );
	varfloat = varWeaponDef->minTurnSpeed;
	Load_floatArray( false, 2 );
	varfloat = varWeaponDef->maxTurnSpeed;
	Load_floatArray( false, 2 );
	varfloat = &varWeaponDef->pitchConvergenceTime;
	Load_float( false );
	varfloat = &varWeaponDef->yawConvergenceTime;
	Load_float( false );
	varfloat = &varWeaponDef->suppressTime;
	Load_float( false );
	varfloat = &varWeaponDef->maxRange;
	Load_float( false );
	varfloat = &varWeaponDef->fAnimHorRotateInc;
	Load_float( false );
	varfloat = &varWeaponDef->fPlayerPositionDist;
	Load_float( false );
	varXString = &varWeaponDef->szUseHintString;
	Load_XString( false );
	varXString = &varWeaponDef->dropHintString;
	Load_XString( false );
	varint = &varWeaponDef->iUseHintStringIndex;
	Load_int( false );
	varfloat = &varWeaponDef->horizViewJitter;
	Load_float( false );
	varfloat = &varWeaponDef->vertViewJitter;
	Load_float( false );
	varXString = &varWeaponDef->szScript;
	Load_XString( false );
	varfloat = varWeaponDef->fOOPosAnimLength;
	Load_floatArray( false, 2 );
	varint = &varWeaponDef->minDamage;
	Load_int( false );
	varint = &varWeaponDef->minPlayerDamage;
	Load_int( false );
	varfloat = &varWeaponDef->fMaxDamageRange;
	Load_float( false );
	varfloat = &varWeaponDef->fMinDamageRange;
	Load_float( false );
	varfloat = &varWeaponDef->destabilizationRateTime;
	Load_float( false );
	varfloat = &varWeaponDef->destabilizationCurvatureMax;
	Load_float( false );
	varint = &varWeaponDef->destabilizeDistance;
	Load_int( false );
	varfloat = varWeaponDef->locationDamageMultipliers;
	Load_floatArray( false, 19 );
	varXString = &varWeaponDef->fireRumble;
	Load_XString( false );
	varXString = &varWeaponDef->meleeImpactRumble;
	Load_XString( false );
	varfloat = &varWeaponDef->adsDofStart;
	Load_float( false );
	varfloat = &varWeaponDef->adsDofEnd;
	Load_float( false );
	DB_PopStreamPos();
}

WeaponDef * AllocLoad_WeaponDef()
{
	return reinterpret_cast< WeaponDef * >( DB_AllocStreamPos( 3 ) );
}

void Load_WeaponDefPtr( bool atStreamStart )
{
	DB_RecursionGuard recursionGuard;
	Load_Stream( atStreamStart, varWeaponDefPtr, sizeof( WeaponDef * ) );
	DB_PushStreamPos( XFILE_BLOCK_TEMP );
	if ( *varWeaponDefPtr )
	{
		if ( DB_IsFollowingPtr( *varWeaponDefPtr ) || DB_IsInsertedPtr( *varWeaponDefPtr ) )
		{
			const bool isInserted = DB_IsInsertedPtr( *varWeaponDefPtr );
			*varWeaponDefPtr = AllocLoad_WeaponDef();
			varWeaponDef = *varWeaponDefPtr;
			if ( isInserted )
			{
				void **insertSlot = DB_InsertPointer();
				*insertSlot = const_cast< void * >( reinterpret_cast< const void * >( *varWeaponDefPtr ) );
				DB_RegisterAliasSlot( insertSlot, "WeaponDef" );
			}
			else
			{
				DB_RegisterAliasSlot( const_cast< void ** >( reinterpret_cast< const void *const * >( &*varWeaponDefPtr ) ), "WeaponDef" );
			}
			Load_WeaponDef( true );
		}
		else
		{
			DB_ConvertOffsetToAliasT( *varWeaponDefPtr, "WeaponDef" );
		}
	}
	DB_PopStreamPos();
}

weapType_t * AllocLoad_weapType_t()
{
	return reinterpret_cast< weapType_t * >( DB_AllocStreamPos( 3 ) );
}

void Load_weapType_tArray( bool atStreamStart, int count )
{
	weapType_t *var;
	int i;
	Load_StreamArray( atStreamStart, varweapType_t, count, sizeof( weapType_t ) );
	var = varweapType_t;
	for ( i = 0; i < count; ++i )
	{
		varweapType_t = var;
		Load_weapType_t( false );
		++var;
	}
}

weapClass_t * AllocLoad_weapClass_t()
{
	return reinterpret_cast< weapClass_t * >( DB_AllocStreamPos( 3 ) );
}

void Load_weapClass_tArray( bool atStreamStart, int count )
{
	weapClass_t *var;
	int i;
	Load_StreamArray( atStreamStart, varweapClass_t, count, sizeof( weapClass_t ) );
	var = varweapClass_t;
	for ( i = 0; i < count; ++i )
	{
		varweapClass_t = var;
		Load_weapClass_t( false );
		++var;
	}
}

PenetrateType * AllocLoad_PenetrateType()
{
	return reinterpret_cast< PenetrateType * >( DB_AllocStreamPos( 3 ) );
}

void Load_PenetrateTypeArray( bool atStreamStart, int count )
{
	PenetrateType *var;
	int i;
	Load_StreamArray( atStreamStart, varPenetrateType, count, sizeof( PenetrateType ) );
	var = varPenetrateType;
	for ( i = 0; i < count; ++i )
	{
		varPenetrateType = var;
		Load_PenetrateType( false );
		++var;
	}
}

ImpactType * AllocLoad_ImpactType()
{
	return reinterpret_cast< ImpactType * >( DB_AllocStreamPos( 3 ) );
}

void Load_ImpactTypeArray( bool atStreamStart, int count )
{
	ImpactType *var;
	int i;
	Load_StreamArray( atStreamStart, varImpactType, count, sizeof( ImpactType ) );
	var = varImpactType;
	for ( i = 0; i < count; ++i )
	{
		varImpactType = var;
		Load_ImpactType( false );
		++var;
	}
}

weapInventoryType_t * AllocLoad_weapInventoryType_t()
{
	return reinterpret_cast< weapInventoryType_t * >( DB_AllocStreamPos( 3 ) );
}

void Load_weapInventoryType_tArray( bool atStreamStart, int count )
{
	weapInventoryType_t *var;
	int i;
	Load_StreamArray( atStreamStart, varweapInventoryType_t, count, sizeof( weapInventoryType_t ) );
	var = varweapInventoryType_t;
	for ( i = 0; i < count; ++i )
	{
		varweapInventoryType_t = var;
		Load_weapInventoryType_t( false );
		++var;
	}
}

weapFireType_t * AllocLoad_weapFireType_t()
{
	return reinterpret_cast< weapFireType_t * >( DB_AllocStreamPos( 3 ) );
}

void Load_weapFireType_tArray( bool atStreamStart, int count )
{
	weapFireType_t *var;
	int i;
	Load_StreamArray( atStreamStart, varweapFireType_t, count, sizeof( weapFireType_t ) );
	var = varweapFireType_t;
	for ( i = 0; i < count; ++i )
	{
		varweapFireType_t = var;
		Load_weapFireType_t( false );
		++var;
	}
}

OffhandClass * AllocLoad_OffhandClass()
{
	return reinterpret_cast< OffhandClass * >( DB_AllocStreamPos( 3 ) );
}

void Load_OffhandClassArray( bool atStreamStart, int count )
{
	OffhandClass *var;
	int i;
	Load_StreamArray( atStreamStart, varOffhandClass, count, sizeof( OffhandClass ) );
	var = varOffhandClass;
	for ( i = 0; i < count; ++i )
	{
		varOffhandClass = var;
		Load_OffhandClass( false );
		++var;
	}
}

weapStance_t * AllocLoad_weapStance_t()
{
	return reinterpret_cast< weapStance_t * >( DB_AllocStreamPos( 3 ) );
}

void Load_weapStance_tArray( bool atStreamStart, int count )
{
	weapStance_t *var;
	int i;
	Load_StreamArray( atStreamStart, varweapStance_t, count, sizeof( weapStance_t ) );
	var = varweapStance_t;
	for ( i = 0; i < count; ++i )
	{
		varweapStance_t = var;
		Load_weapStance_t( false );
		++var;
	}
}

activeReticleType_t * AllocLoad_activeReticleType_t()
{
	return reinterpret_cast< activeReticleType_t * >( DB_AllocStreamPos( 3 ) );
}

void Load_activeReticleType_tArray( bool atStreamStart, int count )
{
	activeReticleType_t *var;
	int i;
	Load_StreamArray( atStreamStart, varactiveReticleType_t, count, sizeof( activeReticleType_t ) );
	var = varactiveReticleType_t;
	for ( i = 0; i < count; ++i )
	{
		varactiveReticleType_t = var;
		Load_activeReticleType_t( false );
		++var;
	}
}

weaponIconRatioType_t * AllocLoad_weaponIconRatioType_t()
{
	return reinterpret_cast< weaponIconRatioType_t * >( DB_AllocStreamPos( 3 ) );
}

void Load_weaponIconRatioType_tArray( bool atStreamStart, int count )
{
	weaponIconRatioType_t *var;
	int i;
	Load_StreamArray( atStreamStart, varweaponIconRatioType_t, count, sizeof( weaponIconRatioType_t ) );
	var = varweaponIconRatioType_t;
	for ( i = 0; i < count; ++i )
	{
		varweaponIconRatioType_t = var;
		Load_weaponIconRatioType_t( false );
		++var;
	}
}

ammoCounterClipType_t * AllocLoad_ammoCounterClipType_t()
{
	return reinterpret_cast< ammoCounterClipType_t * >( DB_AllocStreamPos( 3 ) );
}

void Load_ammoCounterClipType_tArray( bool atStreamStart, int count )
{
	ammoCounterClipType_t *var;
	int i;
	Load_StreamArray( atStreamStart, varammoCounterClipType_t, count, sizeof( ammoCounterClipType_t ) );
	var = varammoCounterClipType_t;
	for ( i = 0; i < count; ++i )
	{
		varammoCounterClipType_t = var;
		Load_ammoCounterClipType_t( false );
		++var;
	}
}

weapOverlayReticle_t * AllocLoad_weapOverlayReticle_t()
{
	return reinterpret_cast< weapOverlayReticle_t * >( DB_AllocStreamPos( 3 ) );
}

void Load_weapOverlayReticle_tArray( bool atStreamStart, int count )
{
	weapOverlayReticle_t *var;
	int i;
	Load_StreamArray( atStreamStart, varweapOverlayReticle_t, count, sizeof( weapOverlayReticle_t ) );
	var = varweapOverlayReticle_t;
	for ( i = 0; i < count; ++i )
	{
		varweapOverlayReticle_t = var;
		Load_weapOverlayReticle_t( false );
		++var;
	}
}

WeapOverlayInteface_t * AllocLoad_WeapOverlayInteface_t()
{
	return reinterpret_cast< WeapOverlayInteface_t * >( DB_AllocStreamPos( 3 ) );
}

void Load_WeapOverlayInteface_tArray( bool atStreamStart, int count )
{
	WeapOverlayInteface_t *var;
	int i;
	Load_StreamArray( atStreamStart, varWeapOverlayInteface_t, count, sizeof( WeapOverlayInteface_t ) );
	var = varWeapOverlayInteface_t;
	for ( i = 0; i < count; ++i )
	{
		varWeapOverlayInteface_t = var;
		Load_WeapOverlayInteface_t( false );
		++var;
	}
}

weapProjExposion_t * AllocLoad_weapProjExposion_t()
{
	return reinterpret_cast< weapProjExposion_t * >( DB_AllocStreamPos( 3 ) );
}

void Load_weapProjExposion_tArray( bool atStreamStart, int count )
{
	weapProjExposion_t *var;
	int i;
	Load_StreamArray( atStreamStart, varweapProjExposion_t, count, sizeof( weapProjExposion_t ) );
	var = varweapProjExposion_t;
	for ( i = 0; i < count; ++i )
	{
		varweapProjExposion_t = var;
		Load_weapProjExposion_t( false );
		++var;
	}
}

WeapStickinessType * AllocLoad_WeapStickinessType()
{
	return reinterpret_cast< WeapStickinessType * >( DB_AllocStreamPos( 3 ) );
}

void Load_WeapStickinessTypeArray( bool atStreamStart, int count )
{
	WeapStickinessType *var;
	int i;
	Load_StreamArray( atStreamStart, varWeapStickinessType, count, sizeof( WeapStickinessType ) );
	var = varWeapStickinessType;
	for ( i = 0; i < count; ++i )
	{
		varWeapStickinessType = var;
		Load_WeapStickinessType( false );
		++var;
	}
}

guidedMissileType_t * AllocLoad_guidedMissileType_t()
{
	return reinterpret_cast< guidedMissileType_t * >( DB_AllocStreamPos( 3 ) );
}

void Load_guidedMissileType_tArray( bool atStreamStart, int count )
{
	guidedMissileType_t *var;
	int i;
	Load_StreamArray( atStreamStart, varguidedMissileType_t, count, sizeof( guidedMissileType_t ) );
	var = varguidedMissileType_t;
	for ( i = 0; i < count; ++i )
	{
		varguidedMissileType_t = var;
		Load_guidedMissileType_t( false );
		++var;
	}
}

WeaponDef * * AllocLoad_WeaponDefPtr()
{
	return reinterpret_cast< WeaponDef * * >( DB_AllocStreamPos( 3 ) );
}
