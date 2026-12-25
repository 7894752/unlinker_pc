/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#include "engine.h"
#include "binary_util.h"
#include "core/dump.h"
#include "core/text.h"
#include "packed_quat.h"
#include "xanim_bone_order.h"
#include "xanim_tracks.h"

#include <algorithm>
#include <bit>
#include <cmath>
#include <cstring>
#include <memory>
#include <string>

namespace
{
	constexpr int16_t ANIM_VERSION = 17;

	enum AnimFlag
	{
		ANIM_FLAG_LOOP = 1,
		ANIM_FLAG_DELTA = 2
	};

	// made for the first animation of a fastfile
	std::unique_ptr< XAnimBoneOrder > s_boneOrder;

	/*
	A rotation and its opposite are the same. The exporter made the last component (w) of the first key positive and gave every other key the sign
	that is closer to the key before. The linker turns the whole track if its first key does not have the direction of the bone without
	animation. The file tells it with one bit for each bone, and here the sign of w shows it. If the first w is 0, nobody can know; the next one
	that is not 0 mostly has the right sign.
	*/
	bool IsTurned( const QuatTrack &track )
	{
		const int width = track.isSimple ? 2 : 4;
		for ( int key = 0; key < track.keyCount; ++key )
		{
			const int w = track.keys[key * width + width - 1];
			if ( w != 0 )
				return w < 0;
		}
		return false;
	}

	// The inverse of XAnimLoadFile.
	class AnimWriter
	{
	public:
		AnimWriter( const XAnimParts &anim, DumpContext &context );

		void WriteHeader();
		void WriteDelta( const BoneTracks &delta );
		void WriteBones( const std::vector< BoneTracks > &bones, const std::vector< int > &order );
		void WriteNotes();
		bool Finish();

	private:
		void WriteBits( const std::vector< bool > &bits );
		void WriteFrames( const std::vector< uint16_t > &frames );
		void WriteQuatTrack( const QuatTrack &track, bool isTurned );
		void WriteTransTrack( const TransTrack &track );
		void WriteSize( float scaledSize, float scale );

		const XAnimParts &m_anim;
		DumpContext &m_context;
		BinaryWriter m_out;
		const uint16_t m_frameCount;	// one more than in the file for animations that are repeated: the first frame comes again at the end
		bool m_isExact = true;			// the linker makes the same values of the file
	};

	AnimWriter::AnimWriter( const XAnimParts &anim, DumpContext &context )
		: m_anim( anim ), m_context( context ), m_frameCount( anim.numframes + 1 )
	{
	}

	void AnimWriter::WriteHeader()
	{
		const float framerate = std::clamp( m_anim.framerate, -32768.0f, 32767.0f );
		const int16_t fileFramerate = framerate == framerate ? static_cast< int16_t >( framerate ) : 0;
		m_isExact &= static_cast< float >( fileFramerate ) == m_anim.framerate;

		m_out.WriteI16( ANIM_VERSION );
		m_out.WriteU16( m_anim.bLoop ? m_anim.numframes : m_frameCount );
		m_out.WriteI16( m_anim.boneCount[TRACK_ALL] );
		m_out.WriteU8( ( m_anim.bLoop ? ANIM_FLAG_LOOP : 0 ) | ( m_anim.bDelta ? ANIM_FLAG_DELTA : 0 ) );
		m_out.WriteU8( m_anim.assetType );
		m_out.WriteI16( fileFramerate );
	}

	void AnimWriter::WriteDelta( const BoneTracks &delta )
	{
		WriteQuatTrack( delta.quat, false );
		WriteTransTrack( delta.trans );
	}

	void AnimWriter::WriteBones( const std::vector< BoneTracks > &bones, const std::vector< int > &order )
	{
		std::vector< bool > isTurned;
		std::vector< bool > isSimple;
		for ( int bone : order )
		{
			isTurned.push_back( IsTurned( bones[bone].quat ) );
			isSimple.push_back( bones[bone].quat.isSimple );
		}
		WriteBits( isTurned );
		WriteBits( isSimple );
		for ( int bone : order )
			m_out.WriteCString( m_context.ScriptString( m_anim.names[bone] ) );
		for ( size_t i = 0; i < order.size(); ++i )
		{
			WriteQuatTrack( bones[order[i]].quat, isTurned[i] );
			WriteTransTrack( bones[order[i]].trans );
		}
	}

	void AnimWriter::WriteBits( const std::vector< bool > &bits )
	{
		for ( size_t first = 0; first < bits.size(); first += 8 )
		{
			int byte = 0;
			for ( size_t i = first; i < std::min( first + 8, bits.size() ); ++i )
				byte |= bits[i] << ( i - first );
			m_out.WriteU8( static_cast< uint8_t >( byte ) );
		}
	}

	// If every frame has a key, the frame numbers are not in the file.
	void AnimWriter::WriteFrames( const std::vector< uint16_t > &frames )
	{
		constexpr int MAX_FRAMES_OF_BYTES = 256;
		const bool hasAllFrames = frames.size() >= m_frameCount;
		for ( size_t i = 0; i < frames.size(); ++i )
		{
			if ( hasAllFrames )
				m_isExact &= frames[i] == i;
			else if ( m_frameCount <= MAX_FRAMES_OF_BYTES )
				m_out.WriteU8( static_cast< uint8_t >( frames[i] ) );
			else
				m_out.WriteU16( frames[i] );
		}
	}

	/*
	The file has the keys without w, which has to be positive there: a key with a negative w is written as its opposite. The linker puts every
	key back on the side of the key before. A key whose w is 0 has the sign that it had for the exporter.
	*/
	void AnimWriter::WriteQuatTrack( const QuatTrack &track, bool isTurned )
	{
		m_out.WriteU16( static_cast< uint16_t >( track.keyCount ) );
		WriteFrames( track.frames );

		const int width = track.isSimple ? 2 : 4;
		for ( int i = 0; i < track.keyCount; ++i )
		{
			const int16_t *key = &track.keys[i * width];
			const int w = key[width - 1];
			const int sign = w < 0 || ( w == 0 && isTurned ) ? -1 : 1;
			m_isExact &= w * sign == ( track.isSimple ? GetQuatW( 0, 0, key[0] ) : GetQuatW( key[0], key[1], key[2] ) );
			if ( i == 0 )
				m_isExact &= sign == ( isTurned ? -1 : 1 );
			else
			{
				int64_t dot = 0;
				for ( int k = 0; k < width; ++k )
					dot += static_cast< int64_t >( key[k] ) * key[k - width];
				m_isExact &= dot > 0 || ( dot == 0 && sign > 0 );
			}
			for ( int k = 0; k < width - 1; ++k )
				m_out.WriteI16( static_cast< int16_t >( key[k] * sign ) );
		}
	}

	void AnimWriter::WriteTransTrack( const TransTrack &track )
	{
		m_out.WriteU16( static_cast< uint16_t >( track.keyCount ) );
		WriteFrames( track.frames );
		if ( track.keyCount > 1 )
			m_out.WriteU8( track.isSmall );
		if ( track.keyCount > 0 )
		{
			for ( float coordinate : track.mins )
				m_out.WriteFloat( coordinate );
		}
		if ( track.keyCount > 1 )
		{
			for ( float size : track.size )
				WriteSize( size, track.isSmall ? 1.0f / 255.0f : 1.0f / 65535.0f );
		}
		for ( uint16_t value : track.keys )
		{
			if ( track.isSmall )
				m_out.WriteU8( static_cast< uint8_t >( value ) );
			else
				m_out.WriteU16( value );
		}
	}

	/*
	The linker divides the size of the range of the keys by the largest value of a key. Sometimes two floats lead to the same result. The
	exporter calculated the size as the difference of two coordinates, so it is most likely the one with more zeros at the end.
	*/
	void AnimWriter::WriteSize( float scaledSize, float scale )
	{
		constexpr int MAX_STEPS = 2;
		const float middle = scaledSize / scale;
		float best = middle;
		int bestZeros = -1;
		for ( int step = -MAX_STEPS; step <= MAX_STEPS; ++step )
		{
			const uint32_t bits = std::bit_cast< uint32_t >( middle ) + step;
			const float size = std::bit_cast< float >( bits );
			if ( HasSameBits( size * scale, scaledSize ) && std::countr_zero( bits ) > bestZeros )
			{
				best = size;
				bestZeros = std::countr_zero( bits );
			}
		}
		m_isExact &= bestZeros >= 0;
		m_out.WriteFloat( best );
	}

	// The linker divides the frame of a note by the number of frames and adds the note "end" to every animation.
	void AnimWriter::WriteNotes()
	{
		constexpr int MAX_NOTES = 254;
		int noteCount = m_anim.notifyCount;
		const bool hasEnd = noteCount > 0 && m_anim.notify[noteCount - 1].time == 1.0f
			&& std::strcmp( m_context.ScriptString( m_anim.notify[noteCount - 1].name ), "end" ) == 0;
		m_isExact &= hasEnd;
		if ( hasEnd )
			--noteCount;
		noteCount = std::min( noteCount, MAX_NOTES );

		m_out.WriteU8( static_cast< uint8_t >( noteCount ) );
		for ( int i = 0; i < noteCount; ++i )
		{
			const XAnimNotifyInfo &note = m_anim.notify[i];
			const double exactFrame = std::round( static_cast< double >( note.time ) * m_anim.numframes );
			const uint16_t frame = exactFrame >= 0.0 && exactFrame <= 65535.0 ? static_cast< uint16_t >( exactFrame ) : 0;
			const float time = m_anim.numframes ? static_cast< float >( frame ) / static_cast< float >( m_anim.numframes ) : 0.0f;
			m_isExact &= HasSameBits( time, note.time );
			m_out.WriteCString( m_context.ScriptString( note.name ) );
			m_out.WriteU16( frame );
		}
	}

	bool AnimWriter::Finish()
	{
		if ( !m_isExact )
			m_context.Loss( "keys", "the animation was not made by linker_pc and changes a little when it is built again" );
		return m_context.WriteData( "xanim/" + std::string( WithoutStubMark( m_anim.name ) ), m_out.Data(), m_out.Size() );
	}
}

DUMP_ASSET( ASSET_TYPE_XANIMPARTS, XAnimParts )
{
	std::vector< BoneTracks > bones;
	BoneTracks delta;
	if ( !ReadBoneTracks( *asset, bones ) || ( asset->bDelta && !ReadDeltaTracks( *asset, delta ) ) )
		return false;
	if ( !s_boneOrder )
		s_boneOrder = std::make_unique< XAnimBoneOrder >( context );

	AnimWriter writer( *asset, context );
	writer.WriteHeader();
	if ( asset->bDelta )
		writer.WriteDelta( delta );
	writer.WriteBones( bones, s_boneOrder->Find( *asset ) );
	writer.WriteNotes();
	return writer.Finish();
}

DUMP_FLUSH( ASSET_TYPE_XANIMPARTS, XAnimParts )
{
	(void)context;
	s_boneOrder.reset();
	return true;
}
