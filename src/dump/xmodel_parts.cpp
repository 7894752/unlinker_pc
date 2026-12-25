/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#include "xmodel_parts.h"

#include "engine.h"
#include "core/dump.h"
#include "packed_quat.h"

#include <algorithm>
#include <cfloat>
#include <cmath>
#include <string>
#include <vector>

namespace
{
	constexpr int16_t PARTS_VERSION = 25;

	// the linker refuses a model with more bones
	constexpr int MAX_BONES = 127;

	/*
	LocalConvertQuatToMat of the linker. It keeps every product and every element of the matrix as a float; only the sums in between have
	double precision.
	*/
	void GetAxis( const DObjAnimMat &bone, float axis[3][3] )
	{
		const float x = bone.quat[0] * bone.transWeight;
		const float y = bone.quat[1] * bone.transWeight;
		const float z = bone.quat[2] * bone.transWeight;

		const double xx = x * bone.quat[0];
		const double xy = x * bone.quat[1];
		const double xz = x * bone.quat[2];
		const double xw = x * bone.quat[3];
		const double yy = y * bone.quat[1];
		const double yz = y * bone.quat[2];
		const double yw = y * bone.quat[3];
		const double zz = z * bone.quat[2];
		const double zw = z * bone.quat[3];

		axis[0][0] = static_cast< float >( 1.0 - ( yy + zz ) );
		axis[0][1] = static_cast< float >( xy + zw );
		axis[0][2] = static_cast< float >( xz - yw );
		axis[1][0] = static_cast< float >( xy - zw );
		axis[1][1] = static_cast< float >( 1.0 - ( xx + zz ) );
		axis[1][2] = static_cast< float >( yz + xw );
		axis[2][0] = static_cast< float >( xz + yw );
		axis[2][1] = static_cast< float >( yz - xw );
		axis[2][2] = static_cast< float >( 1.0 - ( xx + yy ) );
	}

	// MatrixTransformVectorQuatTrans of the linker: position of a bone from its translation relative to the parent
	void GetPosition( const float local[3], const float axis[3][3], const float parent[3], float position[3] )
	{
		for ( int i = 0; i < 3; ++i )
		{
			position[i] = static_cast< float >( static_cast< double >( local[0] ) * axis[0][i] + static_cast< double >( local[1] ) * axis[1][i]
				+ static_cast< double >( local[2] ) * axis[2][i] + parent[i] );
		}
	}

	bool SamePosition( const float a[3], const float b[3] )
	{
		return std::equal( a, a + 3, b, HasSameBits );
	}

	double FloatSpacing( double value )
	{
		const float nearest = std::fabs( static_cast< float >( value ) );
		return static_cast< double >( std::nextafter( nearest, FLT_MAX ) ) - nearest;
	}

	// Floats within the distance of a value, the nearest first; only a sample of them if there are many.
	std::vector< float > FloatsAround( double value, double distance )
	{
		constexpr double MAX_STEPS = 16.0;
		const double step = std::max( FloatSpacing( value ), distance / MAX_STEPS );
		std::vector< float > floats{ static_cast< float >( value ) };
		for ( double offset = step; offset <= distance + step * 0.5; offset += step )
		{
			floats.push_back( static_cast< float >( value + offset ) );
			floats.push_back( static_cast< float >( value - offset ) );
		}
		return floats;
	}

	/*
	Finds the translation relative to the parent from which the linker calculates exactly this position. There is one, the value of the
	original file, and often there are many. Two of the coordinates are tried out near the solution of the equations; the third has to lie in
	the interval in which all three results are rounded to the right floats.
	*/
	bool FindLocalTranslation( const float axis[3][3], const float parent[3], const float position[3], float local[3] )
	{
		double halfSpacing[3];
		for ( int i = 0; i < 3; ++i )
			halfSpacing[i] = FloatSpacing( position[i] ) * 0.5;

		// the axes are perpendicular to each other apart from rounding errors, which the repetitions remove
		double center[3] = {};
		for ( int repetition = 0; repetition < 3; ++repetition )
		{
			double error[3];
			for ( int i = 0; i < 3; ++i )
				error[i] = position[i] - ( center[0] * axis[0][i] + center[1] * axis[1][i] + center[2] * axis[2][i] + parent[i] );
			for ( int k = 0; k < 3; ++k )
				center[k] += error[0] * axis[k][0] + error[1] * axis[k][1] + error[2] * axis[k][2];
		}
		for ( int k = 0; k < 3; ++k )
			local[k] = static_cast< float >( center[k] );

		float result[3];
		GetPosition( local, axis, parent, result );
		if ( SamePosition( result, position ) )
			return true;

		// the coordinate with the closest floats is the one that can be adjusted best
		int last = 0;
		for ( int k = 1; k < 3; ++k )
		{
			if ( std::fabs( center[k] ) < std::fabs( center[last] ) )
				last = k;
		}
		const int first = ( last + 1 ) % 3;
		const int second = ( last + 2 ) % 3;
		const auto distance = [&]( int k ) {
			return ( std::fabs( axis[k][0] ) * halfSpacing[0] + std::fabs( axis[k][1] ) * halfSpacing[1] + std::fabs( axis[k][2] ) * halfSpacing[2] ) * 1.01;
		};
		const std::vector< float > secondFloats = FloatsAround( center[second], distance( second ) );
		for ( float firstValue : FloatsAround( center[first], distance( first ) ) )
		{
			for ( float secondValue : secondFloats )
			{
				double low = center[last] - distance( last );
				double high = center[last] + distance( last );
				for ( int i = 0; i < 3; ++i )
				{
					const double factor = axis[last][i];
					if ( std::fabs( factor ) < 1e-9 )
						continue;
					const double missing = position[i] - ( static_cast< double >( firstValue ) * axis[first][i] + static_cast< double >( secondValue ) * axis[second][i] + parent[i] );
					low = std::max( low, ( missing - std::copysign( halfSpacing[i], factor ) ) / factor );
					high = std::min( high, ( missing + std::copysign( halfSpacing[i], factor ) ) / factor );
				}
				if ( low > high )
					continue;

				float candidate[3];
				candidate[first] = firstValue;
				candidate[second] = secondValue;
				candidate[last] = static_cast< float >( ( low + high ) * 0.5 );
				GetPosition( candidate, axis, parent, result );
				if ( SamePosition( result, position ) )
				{
					std::copy_n( candidate, 3, local );
					return true;
				}
			}
		}
		return false;
	}

	// The last byte of the file tells the linker to forget the translations of the bones after it has calculated the positions from them.
	bool HasForgottenTranslations( const XModel &model )
	{
		const auto isZero = []( float value ) { return value == 0.0f; };
		const int childCount = model.numBones - model.numRootBones;
		if ( !std::all_of( model.trans, model.trans + childCount * 3, isZero ) )
			return false;
		return std::any_of( model.baseMat + model.numRootBones, model.baseMat + model.numBones, [&]( const DObjAnimMat &bone ) {
			return !std::all_of( bone.trans, bone.trans + 3, isZero );
		} );
	}
}

// The inverse of XModelPartsLoadFile.
bool XModelPartsFile::Make( const XModel &model, const DumpContext &context )
{
	const int boneCount = model.numBones;
	const int rootCount = model.numRootBones;
	const int childCount = boneCount - rootCount;
	if ( boneCount > MAX_BONES )
		return false;

	const bool forgotten = childCount > 0 && HasForgottenTranslations( model );
	m_out.WriteI16( PARTS_VERSION );
	m_out.WriteI16( static_cast< int16_t >( childCount ) );
	m_out.WriteI16( static_cast< int16_t >( rootCount ) );

	std::vector< DObjAnimMat > bones( model.baseMat, model.baseMat + boneCount );
	for ( int child = 0; child < childCount; ++child )
	{
		const int bone = rootCount + child;
		const int parent = bone - model.parentList[child];
		if ( parent < 0 || parent >= bone )
			return false;

		float translation[3];
		std::copy_n( &model.trans[child * 3], 3, translation );
		if ( forgotten )
		{
			float axis[3][3];
			GetAxis( bones[parent], axis );
			if ( !FindLocalTranslation( axis, bones[parent].trans, model.baseMat[bone].trans, translation ) )
				m_samePositions = false;
			GetPosition( translation, axis, bones[parent].trans, bones[bone].trans );
		}

		const int16_t *quat = &model.quats[child * 4];
		m_sameRotations &= GetQuatW( quat[0], quat[1], quat[2] ) == quat[3];

		m_out.WriteU8( static_cast< uint8_t >( parent ) );
		for ( float coordinate : translation )
			m_out.WriteFloat( coordinate );
		for ( int i = 0; i < 3; ++i )
			m_out.WriteI16( quat[i] );
	}

	for ( int bone = 0; bone < boneCount; ++bone )
		m_out.WriteCString( context.ScriptString( model.boneNames[bone] ) );
	m_out.WriteBytes( model.partClassification, boneCount );
	m_out.WriteU8( forgotten ? 0 : 1 );
	return true;
}

bool XModelPartsFile::Write( std::string_view partsName, DumpContext &context ) const
{
	if ( !m_sameRotations )
		context.Loss( "quats", "the rotation of a bone was not made by linker_pc and changes a little when the model is built again" );
	if ( !m_samePositions )
		context.Loss( "baseMat", "the position of a bone changes in the last digit: the translation it was calculated from is not in the fastfile" );
	return context.WriteData( "xmodelparts/" + std::string( partsName ), m_out.Data(), m_out.Size() );
}
