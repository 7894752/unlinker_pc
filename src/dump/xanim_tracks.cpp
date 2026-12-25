/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#include "xanim_tracks.h"

#include "engine.h"

#include <algorithm>
#include <cstring>

namespace
{
	// the linker has no room for more
	constexpr int MAX_BONES = 128;

	// the files have the number of keys in 16 bits
	constexpr int MAX_KEYS = 0xFFFF;

	// frame numbers of longer animations have 16 bits
	constexpr int MAX_FRAMES_OF_BYTES = 256;

	// Reads one of the arrays of the animation from the start to the end.
	template< typename Value >
	class ValueReader
	{
	public:
		ValueReader( const Value *values, size_t count ) : m_values( values ), m_left( count ) {}

		// returns a null pointer if there are not so many values left
		const Value *Take( size_t count )
		{
			if ( count > m_left )
				return nullptr;
			const Value *taken = m_values;
			m_values += count;
			m_left -= count;
			return taken;
		}

		template< typename Target >
		bool Copy( size_t count, std::vector< Target > &target )
		{
			const Value *taken = Take( count );
			if ( !taken )
				return false;
			target.assign( taken, taken + count );
			return true;
		}

	private:
		const Value *m_values;
		size_t m_left;
	};

	class TrackReader
	{
	public:
		explicit TrackReader( const XAnimParts &anim );

		bool Read( std::vector< BoneTracks > &bones );

	private:
		bool ReadQuat( int type, QuatTrack &track );
		bool ReadTrans( int type, std::vector< BoneTracks > &bones );
		bool ReadKeyCount( int &keyCount );
		bool ReadFrames( int keyCount, std::vector< uint16_t > &frames );

		const XAnimParts &m_anim;
		ValueReader< unsigned char > m_bytes;
		ValueReader< short > m_shorts;
		ValueReader< int > m_ints;
		ValueReader< unsigned char > m_keyBytes;
		ValueReader< short > m_keyShorts;
		ValueReader< unsigned short > m_longFrames;
		std::vector< bool > m_hasTrans;		// the bones whose translation has been read
	};

	TrackReader::TrackReader( const XAnimParts &anim )
		: m_anim( anim ), m_bytes( anim.dataByte, anim.dataByteCount ), m_shorts( anim.dataShort, anim.dataShortCount ),
		m_ints( anim.dataInt, anim.dataIntCount ), m_keyBytes( anim.randomDataByte, anim.randomDataByteCount ),
		m_keyShorts( anim.randomDataShort, anim.randomDataShortCount ),
		m_longFrames( anim.indices._2, anim.numframes < MAX_FRAMES_OF_BYTES ? 0 : anim.indexCount )
	{
	}

	// Only tracks with several keys have a number of keys.
	bool TrackReader::ReadKeyCount( int &keyCount )
	{
		const short *lastKey = m_shorts.Take( 1 );
		if ( !lastKey )
			return false;
		keyCount = static_cast< uint16_t >( *lastKey ) + 1;
		return keyCount > 1 && keyCount <= MAX_KEYS;
	}

	bool TrackReader::ReadFrames( int keyCount, std::vector< uint16_t > &frames )
	{
		if ( m_anim.numframes < MAX_FRAMES_OF_BYTES )
			return m_bytes.Copy( keyCount, frames );

		constexpr int MAX_SHORT_TABLE = 64;
		if ( keyCount <= MAX_SHORT_TABLE )
			return m_shorts.Copy( keyCount, frames );

		// long tables have their own array; a list with every 256th entry and the last one is left behind in the other
		const size_t listSize = ( keyCount - 2 ) / 256 + 2;
		return m_shorts.Take( listSize ) && m_longFrames.Copy( keyCount, frames );
	}

	bool TrackReader::ReadQuat( int type, QuatTrack &track )
	{
		track.isSimple = type != TRACK_FULL_QUAT && type != TRACK_FULL_QUAT_SINGLE_KEY;
		const int width = track.isSimple ? 2 : 4;
		switch ( type )
		{
		case TRACK_HALF_QUAT:
		case TRACK_FULL_QUAT:
			return ReadKeyCount( track.keyCount ) && m_keyShorts.Copy( track.keyCount * width, track.keys ) && ReadFrames( track.keyCount, track.frames );
		case TRACK_HALF_QUAT_SINGLE_KEY:
		case TRACK_FULL_QUAT_SINGLE_KEY:
			track.keyCount = 1;
			return m_shorts.Copy( width, track.keys );
		default:
			return true;
		}
	}

	// The translations are sorted on their own; every one of them begins with the number of its bone.
	bool TrackReader::ReadTrans( int type, std::vector< BoneTracks > &bones )
	{
		const unsigned char *bone = m_bytes.Take( 1 );
		if ( !bone || *bone >= bones.size() || m_hasTrans[*bone] )
			return false;
		m_hasTrans[*bone] = true;
		if ( type == TRACK_NO_TRANS )
			return true;

		TransTrack &track = bones[*bone].trans;
		const int *mins = m_ints.Take( 3 );
		if ( !mins )
			return false;
		std::memcpy( track.mins, mins, sizeof( track.mins ) );
		track.keyCount = 1;
		if ( type == TRACK_TRANS_SINGLE_KEY )
			return true;

		const int *size = m_ints.Take( 3 );
		if ( !size || !ReadKeyCount( track.keyCount ) )
			return false;
		std::memcpy( track.size, size, sizeof( track.size ) );
		track.isSmall = type == TRACK_SMALL_TRANS;
		const size_t valueCount = track.keyCount * 3;
		const bool hasKeys = track.isSmall ? m_keyBytes.Copy( valueCount, track.keys ) : m_keyShorts.Copy( valueCount, track.keys );
		return hasKeys && ReadFrames( track.keyCount, track.frames );
	}

	bool TrackReader::Read( std::vector< BoneTracks > &bones )
	{
		const int boneCount = m_anim.boneCount[TRACK_ALL];
		if ( boneCount > MAX_BONES )
			return false;
		bones.assign( boneCount, {} );
		m_hasTrans.assign( boneCount, false );

		int bone = 0;
		for ( int type = TRACK_NO_QUAT; type <= TRACK_FULL_QUAT_SINGLE_KEY; ++type )
		{
			for ( int i = 0; i < m_anim.boneCount[type]; ++i, ++bone )
			{
				if ( bone >= boneCount || !ReadQuat( type, bones[bone].quat ) )
					return false;
			}
		}
		for ( int type = TRACK_SMALL_TRANS; type <= TRACK_NO_TRANS; ++type )
		{
			for ( int i = 0; i < m_anim.boneCount[type]; ++i )
			{
				if ( !ReadTrans( type, bones ) )
					return false;
			}
		}
		return bone == boneCount && std::find( m_hasTrans.begin(), m_hasTrans.end(), false ) == m_hasTrans.end();
	}

	// Copies the frame numbers behind a track of the whole model.
	template< typename Indices >
	void CopyFrames( const XAnimParts &anim, const Indices &indices, int keyCount, std::vector< uint16_t > &frames )
	{
		if ( anim.numframes < MAX_FRAMES_OF_BYTES )
			frames.assign( indices._1, indices._1 + keyCount );
		else
			frames.assign( indices._2, indices._2 + keyCount );
	}

	bool ReadDeltaQuat( const XAnimParts &anim, const XAnimDeltaPartQuat &quat, QuatTrack &track )
	{
		track.keyCount = quat.size + 1;
		if ( track.keyCount == 1 )
		{
			track.keys.assign( quat.u.frame0, quat.u.frame0 + 2 );
			return true;
		}
		if ( track.keyCount > MAX_KEYS )
			return false;
		const short *keys = quat.u.frames.frames[0];
		track.keys.assign( keys, keys + track.keyCount * 2 );
		CopyFrames( anim, quat.u.frames.indices, track.keyCount, track.frames );
		return true;
	}

	bool ReadDeltaTrans( const XAnimParts &anim, const XAnimPartTrans &trans, TransTrack &track )
	{
		track.keyCount = trans.size + 1;
		if ( track.keyCount == 1 )
		{
			std::copy_n( trans.u.frame0, 3, track.mins );
			return true;
		}
		const XAnimPartTransFrames &data = trans.u.frames;
		if ( track.keyCount > MAX_KEYS )
			return false;
		std::copy_n( data.mins, 3, track.mins );
		std::copy_n( data.size, 3, track.size );
		track.isSmall = trans.smallTrans != 0;
		if ( track.isSmall )
			track.keys.assign( data.frames._1[0], data.frames._1[0] + track.keyCount * 3 );
		else
			track.keys.assign( data.frames._2[0], data.frames._2[0] + track.keyCount * 3 );
		CopyFrames( anim, data.indices, track.keyCount, track.frames );
		return true;
	}
}

bool ReadBoneTracks( const XAnimParts &anim, std::vector< BoneTracks > &bones )
{
	return TrackReader( anim ).Read( bones );
}

bool ReadDeltaTracks( const XAnimParts &anim, BoneTracks &delta )
{
	const XAnimDeltaPart *part = anim.deltaPart;
	if ( !part )
		return false;
	return ( !part->quat || ReadDeltaQuat( anim, *part->quat, delta.quat ) ) && ( !part->trans || ReadDeltaTrans( anim, *part->trans, delta.trans ) );
}
