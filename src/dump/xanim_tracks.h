/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#ifndef XANIM_TRACKS_H
#define XANIM_TRACKS_H

#include <cstdint>
#include <vector>

struct XAnimParts;

// The linker sorts the bones by the kind of their keys. XAnimParts::boneCount has one number for each kind and the number of all bones behind.
enum TrackType
{
	TRACK_NO_QUAT,
	TRACK_HALF_QUAT,
	TRACK_FULL_QUAT,
	TRACK_HALF_QUAT_SINGLE_KEY,
	TRACK_FULL_QUAT_SINGLE_KEY,
	TRACK_SMALL_TRANS,
	TRACK_TRANS,
	TRACK_TRANS_SINGLE_KEY,
	TRACK_NO_TRANS,
	TRACK_ALL
};

struct QuatTrack
{
	int keyCount = 0;
	bool isSimple = true;				// only turns around the z axis: a key has 2 values, not 4
	std::vector< int16_t > keys;
	std::vector< uint16_t > frames;		// one for each key, empty if there is only one key
};

struct TransTrack
{
	int keyCount = 0;
	bool isSmall = false;				// the values of the keys have 8 bits, not 16
	float mins[3] = {};					// the translation itself if there is only one key
	float size[3] = {};
	std::vector< uint16_t > keys;		// 3 values for each key, empty if there is only one key
	std::vector< uint16_t > frames;
};

struct BoneTracks
{
	QuatTrack quat;
	TransTrack trans;
};

/*
The linker sorts the values of all bones by type into a few arrays. These functions put them together again: the bones in the order of
their names in the fastfile, and the movement of the whole model. They return false if a count or an index is wrong.
*/
bool ReadBoneTracks( const XAnimParts &anim, std::vector< BoneTracks > &bones );
bool ReadDeltaTracks( const XAnimParts &anim, BoneTracks &delta );

#endif
