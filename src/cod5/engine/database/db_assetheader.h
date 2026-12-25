/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#ifndef DB_ASSETHEADER_H
#define DB_ASSETHEADER_H

struct clipMap_t;
struct ComWorld;
struct DestructibleDef;
struct Font_s;
struct FxEffectDef;
struct FxImpactTable;
struct GameWorldMp;
struct GameWorldSp;
struct GfxImage;
struct GfxLightDef;
struct GfxWorld;
struct LoadedSound;
struct LocalizeEntry;
struct MapEnts;
struct Material;
struct MaterialTechniqueSet;
struct menuDef_t;
struct MenuList;
struct PackIndex;
struct PhysConstraints;
struct PhysPreset;
struct RawFile;
struct snd_alias_list_t;
struct SndDriverGlobals;
struct StringTable;
struct WeaponDef;
struct XAnimParts;
struct XModel;
struct XModelPieces;

union XAssetHeader
{
	XModelPieces *xmodelPieces;
	PhysPreset *physPreset;
	PhysConstraints *physConstraints;
	DestructibleDef *destructibleDef;
	XAnimParts *parts;
	XModel *model;
	Material *material;
	MaterialTechniqueSet *techniqueSet;
	GfxImage *image;
	snd_alias_list_t *sound;
	LoadedSound *loadSnd;
	clipMap_t *clipMap;
	ComWorld *comWorld;
	GameWorldSp *gameWorldSp;
	GameWorldMp *gameWorldMp;
	MapEnts *mapEnts;
	GfxWorld *world;
	GfxLightDef *lightDef;
	Font_s *font;
	MenuList *menuList;
	menuDef_t *menu;
	LocalizeEntry *localize;
	WeaponDef *weapon;
	SndDriverGlobals *sndDriverGlobals;
	FxEffectDef *fx;
	FxImpactTable *impactFx;
	RawFile *rawfile;
	StringTable *stringTable;
	PackIndex *packIndex;
	void *data;
};

#endif
