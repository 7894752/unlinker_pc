/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#include "map_sun.h"
#include "map_angles.h"
#include "map_assets.h"
#include "map_numbers.h"

#include <algorithm>
#include <cmath>
#include <string>

namespace map_dump
{

namespace
{
	constexpr double PI = 3.14159265358979323846;

	class SunText
	{
	public:
		void Add( std::string_view setting, std::string_view value )
		{
			m_text.append( setting ).append( " \"" ).append( value ).append( "\"\n" );
		}

		void Add( std::string_view setting, float value )
		{
			Add( setting, FormatNumber( value ) );
		}

		// The linker keeps the cosine of an angle between 0 and 90 degrees.
		void AddAngle( std::string_view setting, float cosine )
		{
			const auto hasThisCosine = [cosine]( float degrees )
			{
				return static_cast< float >( std::cos( static_cast< double >( degrees ) * static_cast< float >( PI / 180.0 ) ) ) == cosine;
			};
			const double degrees = std::acos( std::clamp( static_cast< double >( cosine ), 0.0, 1.0 ) ) * 180.0 / PI;
			Add( setting, ShortestDecimal( degrees, hasThisCosine ) );
		}

		void AddSeconds( std::string_view setting, int milliseconds )
		{
			Add( setting, static_cast< float >( milliseconds / 1000.0 ) );
		}

		const std::string &Text() const { return m_text; }

	private:
		std::string m_text;
	};
}

bool WriteSunFile( const GfxWorld &world, DumpContext &context )
{
	const sunflare_t &sun = world.sun;
	if ( !sun.hasValidData || !world.baseName || !world.baseName[0] )
		return true;
	const std::string path = "sun/" + std::string( world.baseName ) + ".sun";
	if ( context.FindAsset( ASSET_TYPE_RAWFILE, path ) )
		return true;

	float position[3];
	AnglesFromForward( sun.sunFxPosition, position );

	SunText text;
	text.Add( "r_sunsprite_shader", AssetName( sun.spriteMaterial ) );
	text.Add( "r_sunsprite_size", sun.spriteSize );
	text.Add( "r_sunflare_shader", AssetName( sun.flareMaterial ) );
	text.Add( "r_sunflare_min_size", sun.flareMinSize * 2.0f );
	text.AddAngle( "r_sunflare_min_angle", sun.flareMinDot );
	text.Add( "r_sunflare_max_size", sun.flareMaxSize * 2.0f );
	text.AddAngle( "r_sunflare_max_angle", sun.flareMaxDot );
	text.Add( "r_sunflare_max_alpha", sun.flareMaxAlpha );
	text.AddSeconds( "r_sunflare_fadein", sun.flareFadeInTime );
	text.AddSeconds( "r_sunflare_fadeout", sun.flareFadeOutTime );
	text.AddAngle( "r_sunblind_min_angle", sun.blindMinDot );
	text.AddAngle( "r_sunblind_max_angle", sun.blindMaxDot );
	text.Add( "r_sunblind_max_darken", sun.blindMaxDarken );
	text.AddSeconds( "r_sunblind_fadein", sun.blindFadeInTime );
	text.AddSeconds( "r_sunblind_fadeout", sun.blindFadeOutTime );
	text.AddAngle( "r_sunglare_min_angle", sun.glareMinDot );
	text.AddAngle( "r_sunglare_max_angle", sun.glareMaxDot );
	text.Add( "r_sunglare_max_lighten", sun.glareMaxLighten );
	text.AddSeconds( "r_sunglare_fadein", sun.glareFadeInTime );
	text.AddSeconds( "r_sunglare_fadeout", sun.glareFadeOutTime );
	text.Add( "r_sun_fx_position", FormatVector( position ) );
	return context.WriteText( path, text.Text() );
}

}
