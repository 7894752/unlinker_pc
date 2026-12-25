/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#ifndef DESTRUCTIBLEDEF_H
#define DESTRUCTIBLEDEF_H

struct FxEffectDef;
struct PhysConstraints;
struct snd_alias_list_t;
struct XModel;

#define MAX_DESTRUCTIBLE_STAGES 5

struct DestructibleStage
{
	XModel *model;
	float breakHealth;
	unsigned int flags;
	FxEffectDef *breakEffect;
	snd_alias_list_t *breakSound;
	const char *breakNotify;
	const char *loopSound;
	XModel *spawnModel[3];
};

struct DestructiblePiece
{
	DestructibleStage stages[MAX_DESTRUCTIBLE_STAGES];
	const char *attachBoneName;
	unsigned short attachBone;
	unsigned char parentPiece;
	unsigned char pad;
	float parentDamage;
	float bulletDamageScale;
	float explosiveDamageScale;
	float damageEntity;
	PhysConstraints *physConstraint;
	int health;
	snd_alias_list_t *damageSound;
	FxEffectDef *burnEffect;
	snd_alias_list_t *burnSound;
	unsigned short pieceLabel;
	unsigned short pad2;
};

struct DestructibleDef
{
	const char *name;
	XModel *model;
	int numPieces;
	DestructiblePiece *pieces;
	int clientOnly;
};

#endif
