/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#include "xmodel_collision.h"

#include "engine.h"
#include "collision_brush.h"
#include "collision_cylinder.h"
#include "core/dump.h"
#include "text_format.h"

#include <algorithm>
#include <string>

namespace
{
	enum PhysGeomType
	{
		PHYS_GEOM_BOX = 1,
		PHYS_GEOM_CYLINDER = 4
	};

	// The material of a side is not in the fastfile and has no effect on the collision of a model.
	constexpr char SIDE_MATERIAL[] = "clip 64 64 0 0 0 0 lightmap_gray 16384 16384 0 0 0 0";

	void AppendNumbers( std::string &text, const float *numbers, int count )
	{
		for ( int i = 0; i < count; ++i )
			text.append( dump_text::FormatFloat( numbers[i] ) ).append( " " );
	}

	bool AppendBrush( std::string &text, const BrushWrapper &brush, bool &isExact )
	{
		if ( brush.numsides > MAX_BRUSH_SIDES - AXIAL_SIDE_COUNT )
			return false;

		CollisionBrush target;
		std::copy_n( brush.mins, 3, target.mins.begin() );
		std::copy_n( brush.maxs, 3, target.maxs.begin() );
		for ( unsigned int i = 0; i < brush.numsides; ++i )
		{
			const cplane_s &plane = brush.planes[i];
			target.planes.push_back( { { plane.normal[0], plane.normal[1], plane.normal[2] }, plane.dist } );
		}
#ifdef GAME_COD5
		for ( unsigned int i = 0; i < brush.numverts; ++i )
			target.verts.push_back( { brush.verts[i][0], brush.verts[i][1], brush.verts[i][2] } );
#endif

		// a side without edges was added by the linker
		std::array< bool, AXIAL_SIDE_COUNT > hasFace;
		for ( int side = 0; side < AXIAL_SIDE_COUNT; ++side )
			hasFace[side] = brush.edgeCount[side & 1][side / 2] > 0;

		std::vector< BrushSide > sides;
		isExact &= FindBrushSides( target, hasFace, sides );

		text += "{\n";
		for ( const BrushSide &side : sides )
		{
			for ( const BrushPoint &point : side )
			{
				text += " ( ";
				AppendNumbers( text, point.data(), 3 );
				text += ")";
			}
			text.append( " " ).append( SIDE_MATERIAL ).append( "\n" );
		}
		text += "}\n";
		return true;
	}

	void AppendShape( std::string &text, const char *type, const std::string &numbers )
	{
		text.append( "  {\n    " ).append( type ).append( "\n    {\n      " ).append( numbers ).append( "\n    }\n  }\n" );
	}

	void AppendBox( std::string &text, const PhysGeomInfo &geom )
	{
		std::string numbers;
		AppendNumbers( numbers, geom.orientation[0], 9 );
		AppendNumbers( numbers, geom.offset, 3 );
		AppendNumbers( numbers, geom.halfLengths, 3 );
		numbers.pop_back();
		AppendShape( text, "physics_box", numbers );
	}

	void AppendCylinder( std::string &text, const PhysGeomInfo &geom, bool &isExact )
	{
		float direction[3];
		if ( !FindCylinderDirection( geom.orientation, direction ) )
			isExact = false;

		const float lengths[2] = { geom.halfLengths[0] * 2.0f, geom.halfLengths[1] };
		std::string numbers;
		AppendNumbers( numbers, direction, 3 );
		AppendNumbers( numbers, geom.offset, 3 );
		AppendNumbers( numbers, lengths, 2 );
		numbers.pop_back();
		AppendShape( text, "physics_cylinder", numbers );
	}
}

// The inverse of XModel_LoadPhysicsCollMap.
bool DumpXModelCollision( const PhysGeomList &geomList, std::string_view folder, std::string_view modelName, DumpContext &context )
{
	std::string text = "iwmap 4\n\"000_Global\" flags  active\n\"The Map\" flags \n// entity 0\n{\n\"classname\" \"worldspawn\"\n";
	bool sameBrushes = true;
	bool sameCylinders = true;
	for ( unsigned int i = 0; i < geomList.count; ++i )
	{
		const PhysGeomInfo &geom = geomList.geoms[i];
		text.append( "// brush " ).append( std::to_string( i ) ).append( "\n" );
		if ( geom.brush )
		{
			if ( !AppendBrush( text, *geom.brush, sameBrushes ) )
				return false;
		}
		else if ( geom.type == PHYS_GEOM_BOX )
			AppendBox( text, geom );
		else if ( geom.type == PHYS_GEOM_CYLINDER )
			AppendCylinder( text, geom, sameCylinders );
		else
			return false;
	}
	// the level editor shows the model together with its collision
	text.append( "}\n// entity 1\n{\n\"origin\" \"0.0 0.0 0.0\"\n\"model\" \"" ).append( modelName ).append( "\"\n\"classname\" \"misc_model\"\n}\n" );

	if ( !sameBrushes )
		context.Loss( folder, "a side of a collision brush changes in the last digit: the points it was calculated from are not in the fastfile" );
	if ( !sameCylinders )
		context.Loss( folder, "the direction of a collision cylinder changes in the last digit: only the calculated matrix is in the fastfile" );
	return context.WriteText( std::string( folder ).append( "/" ).append( modelName ).append( ".map" ), text );
}
