/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#include "core/struct_table.h"
#include "core/zone_stream.h"

namespace
{
	bool HasEditField( const itemDef_s &item )
	{
		switch ( item.type )
		{
		case ITEM_TYPE_TEXT:
		case ITEM_TYPE_EDITFIELD:
		case ITEM_TYPE_NUMERICFIELD:
		case ITEM_TYPE_SLIDER:
		case ITEM_TYPE_YESNO:
		case ITEM_TYPE_BIND:
		case ITEM_TYPE_VALIDFILEFIELD:
		case ITEM_TYPE_DECIMALFIELD:
		case ITEM_TYPE_UPREDITFIELD:
			return true;
		default:
			return false;
		}
	}
}

DECLARE_MEMBERS( GfxCell );
DECLARE_MEMBERS( ItemKeyHandler );
DECLARE_MEMBERS( pathnode_tree_t );

MEMBERS( SndCurve )
{
	MEMBER( filename ),
	MEMBER( knotCount ),
	MEMBER( knots ),
};

MEMBERS( XModelPiece )
{
	MEMBER( model ),
	MEMBER( offset ),
};

MEMBERS( XModelPieces )
{
	MEMBER( name ),
	MEMBER( numpieces ),
	ARRAY( pieces, object.numpieces ),
};

MEMBERS( PhysPreset )
{
	MEMBER( name ),
	MEMBER( type ),
	MEMBER( mass ),
	MEMBER( bounce ),
	MEMBER( friction ),
	MEMBER( bulletForceScale ),
	MEMBER( explosiveForceScale ),
	MEMBER( sndAliasPrefix ),
	MEMBER( piecesSpreadFraction ),
	MEMBER( piecesUpwardVelocity ),
	MEMBER( tempDefaultToCylinder ),
};

MEMBERS( XAnimIndices )
{
	WHEN( OUTER( XAnimParts ).numframes < 256, ARRAY( _1, OUTER( XAnimParts ).indexCount ) ),
	OTHERWISE( ARRAY( _2, OUTER( XAnimParts ).indexCount ) ),
};

MEMBERS( XAnimNotifyInfo )
{
	SCRIPT_STRING( name ),
	MEMBER( time ),
};

MEMBERS( XAnimDynamicFrames )
{
	WHEN( OUTER( XAnimPartTrans ).smallTrans, ARRAY( _1, OUTER( XAnimPartTrans ).size ? OUTER( XAnimPartTrans ).size + 1 : 0 ) ),
	OTHERWISE( ARRAY( _2, OUTER( XAnimPartTrans ).size ? OUTER( XAnimPartTrans ).size + 1 : 0 ) ),
};

MEMBERS( XAnimDynamicIndices )
{
	WHEN( OUTER( XAnimParts ).numframes < 256, OPEN_ARRAY( _1, ( IS_INSIDE( XAnimPartTrans ) ? OUTER( XAnimPartTrans ).size : OUTER( XAnimDeltaPartQuat ).size ) + 1 ) ),
	OTHERWISE( OPEN_ARRAY( _2, ( IS_INSIDE( XAnimPartTrans ) ? OUTER( XAnimPartTrans ).size : OUTER( XAnimDeltaPartQuat ).size ) + 1 ) ),
};

MEMBERS( XAnimPartTransFrames )
{
	MEMBER( mins ),
	MEMBER( size ),
	MEMBER( frames ),
	MEMBER( indices ),
};

MEMBERS( XAnimPartTransData )
{
	WHEN( OUTER( XAnimPartTrans ).size, MEMBER( frames ) ),
	OTHERWISE( MEMBER( frame0 ) ),
};

MEMBERS( XAnimPartTrans )
{
	MEMBER( size ),
	MEMBER( smallTrans ),
	MEMBER( u ),
};

MEMBERS( XAnimDeltaPartQuatDataFrames )
{
	ARRAY( frames, OUTER( XAnimDeltaPartQuat ).size ? OUTER( XAnimDeltaPartQuat ).size + 1 : 0 ),
	MEMBER( indices ),
};

MEMBERS( XAnimDeltaPartQuatData )
{
	WHEN( OUTER( XAnimDeltaPartQuat ).size, MEMBER( frames ) ),
	OTHERWISE( MEMBER( frame0 ) ),
};

MEMBERS( XAnimDeltaPartQuat )
{
	MEMBER( size ),
	MEMBER( u ),
};

MEMBERS( XAnimDeltaPart )
{
	MEMBER( trans ),
	MEMBER( quat ),
};

MEMBERS( XAnimParts )
{
	MEMBER( name ),
	MEMBER( dataByteCount ),
	MEMBER( dataShortCount ),
	MEMBER( dataIntCount ),
	MEMBER( randomDataByteCount ),
	MEMBER( randomDataIntCount ),
	MEMBER( numframes ),
	MEMBER( bLoop ),
	MEMBER( bDelta ),
	MEMBER( boneCount ),
	MEMBER( notifyCount ),
	MEMBER( assetType ),
	MEMBER( randomDataShortCount ),
	MEMBER( indexCount ),
	MEMBER( framerate ),
	MEMBER( frequency ),
	SCRIPT_STRINGS( names, object.boneCount[9] ),
	ARRAY( dataByte, object.dataByteCount ),
	ARRAY( dataShort, object.dataShortCount ),
	ARRAY( dataInt, object.dataIntCount ),
	ARRAY( randomDataShort, object.randomDataShortCount ),
	ARRAY( randomDataByte, object.randomDataByteCount ),
	ARRAY( randomDataInt, object.randomDataIntCount ),
	MEMBER( indices ),
	ARRAY( notify, object.notifyCount ),
	MEMBER( deltaPart ),
};

MEMBERS( DObjAnimMat )
{
	MEMBER( quat ),
	MEMBER( trans ),
	MEMBER( transWeight ),
};

MEMBERS( XSurfaceVertexInfo )
{
	MEMBER( vertCount ),
	ARRAY( vertsBlend, object.vertCount[0] + 3 * object.vertCount[1] + 5 * object.vertCount[2] + 7 * object.vertCount[3] ),
};

MEMBERS( XVertexColor )
{
	MEMBER( packed ),
};

MEMBERS( PackedTexCoords )
{
	MEMBER( packed ),
};

MEMBERS( PackedUnitVec )
{
	MEMBER( packed ),
};

MEMBERS( GfxPackedVertex )
{
	MEMBER( xyz ),
	MEMBER( binormalSign ),
	MEMBER( color ),
	MEMBER( texCoord ),
	MEMBER( normal ),
	MEMBER( tangent ),
};

MEMBERS( XSurfaceCollisionAabb )
{
	MEMBER( mins ),
	MEMBER( maxs ),
};

MEMBERS( XSurfaceCollisionNode )
{
	MEMBER( aabb ),
	MEMBER( childBeginIndex ),
	MEMBER( childCount ),
};

MEMBERS( XSurfaceCollisionLeaf )
{
	MEMBER( triangleBeginIndex ),
};

MEMBERS( XSurfaceCollisionTree )
{
	MEMBER( trans ),
	MEMBER( scale ),
	MEMBER( nodeCount ),
	ARRAY( nodes, object.nodeCount ),
	MEMBER( leafCount ),
	ARRAY( leafs, object.leafCount ),
};

MEMBERS( XRigidVertList )
{
	MEMBER( boneOffset ),
	MEMBER( vertCount ),
	MEMBER( triOffset ),
	MEMBER( triCount ),
	MEMBER_AS( XSurfaceCollisionTree *, collisionTree ),
};

MEMBERS( XSurface )
{
	MEMBER( tileMode ),
	MEMBER( deformed ),
	MEMBER( vertCount ),
	MEMBER( triCount ),
	MEMBER( zoneHandle ),
	MEMBER( baseTriIndex ),
	MEMBER( baseVertIndex ),
	ARRAY( triIndices, object.triCount * 3 ),
	MEMBER( vertInfo ),
	ARRAY( verts0, object.vertCount ),
	MEMBER( vertListCount ),
	ARRAY( vertList, object.vertListCount ),
	MEMBER( partBits ),
};

MEMBERS( XModelLodInfo )
{
	MEMBER( dist ),
	MEMBER( numsurfs ),
	MEMBER( surfIndex ),
	MEMBER( partBits ),
	MEMBER( lod ),
	MEMBER( smcIndexPlusOne ),
	MEMBER( smcAllocBits ),
	MEMBER( unused ),
};

MEMBERS( XModelCollTri_s )
{
	MEMBER( plane ),
	MEMBER( svec ),
	MEMBER( tvec ),
};

MEMBERS( XModelCollSurf_s )
{
	ARRAY( collTris, object.numCollTris ),
	MEMBER( numCollTris ),
	MEMBER( mins ),
	MEMBER( maxs ),
	MEMBER( boneIdx ),
	MEMBER( contents ),
	MEMBER( surfFlags ),
};

MEMBERS( XBoneInfo )
{
	MEMBER( bounds ),
	MEMBER( offset ),
	MEMBER( radiusSquared ),
};

MEMBERS( cplane_s )
{
	MEMBER( normal ),
	MEMBER( dist ),
	MEMBER( type ),
	MEMBER( signbits ),
	MEMBER( pad ),
};

MEMBERS( cbrushside_t )
{
	MEMBER( plane ),
	MEMBER( materialNum ),
	MEMBER( firstAdjacentSideOffset ),
	MEMBER( edgeCount ),
};

MEMBERS( BrushWrapper )
{
	MEMBER( mins ),
	MEMBER( contents ),
	MEMBER( maxs ),
	MEMBER( numsides ),
	ARRAY( sides, object.numsides ),
	MEMBER( axialMaterialNum ),
	ARRAY( baseAdjacentSide, object.totalEdgeCount ),
	MEMBER( firstAdjacentSideOffsets ),
	MEMBER( edgeCount ),
	MEMBER( totalEdgeCount ),
	ARRAY( planes, object.numsides ),
};

MEMBERS( PhysGeomInfo )
{
	MEMBER( brush ),
	MEMBER( type ),
	MEMBER( orientation ),
	MEMBER( offset ),
	MEMBER( halfLengths ),
};

MEMBERS( PhysMass )
{
	MEMBER( centerOfMass ),
	MEMBER( momentsOfInertia ),
	MEMBER( productsOfInertia ),
};

MEMBERS( PhysGeomList )
{
	MEMBER( count ),
	ARRAY( geoms, object.count ),
	MEMBER( mass ),
};

MEMBERS( XModel )
{
	MEMBER( name ),
	MEMBER( numBones ),
	MEMBER( numRootBones ),
	MEMBER( numsurfs ),
	MEMBER( lodRampType ),
	SCRIPT_STRINGS( boneNames, object.numBones ),
	ARRAY( parentList, object.numBones - object.numRootBones ),
	ARRAY( quats, ( object.numBones - object.numRootBones ) * 4 ),
	ARRAY( trans, ( object.numBones - object.numRootBones ) * 4 ),
	ARRAY( partClassification, object.numBones ),
	ARRAY( baseMat, object.numBones ),
	ARRAY( surfs, object.numsurfs ),
	ARRAY( materialHandles, object.numsurfs ),
	MEMBER( lodInfo ),
	ARRAY( collSurfs, object.numCollSurfs ),
	MEMBER( numCollSurfs ),
	MEMBER( contents ),
	ARRAY( boneInfo, object.numBones ),
	MEMBER( radius ),
	MEMBER( mins ),
	MEMBER( maxs ),
	MEMBER( numLods ),
	MEMBER( collLod ),
	BYTES( streamInfo ),
	MEMBER( memUsage ),
	MEMBER( flags ),
	MEMBER( bad ),
	MEMBER( physPreset ),
	MEMBER( physGeoms ),
};

MEMBERS( GfxDrawSurf )
{
	MEMBER( packed ),
};

MEMBERS( MaterialInfo )
{
	MEMBER( name ),
	MEMBER( gameFlags ),
	MEMBER( sortKey ),
	MEMBER( textureAtlasRowCount ),
	MEMBER( textureAtlasColumnCount ),
	MEMBER( drawSurf ),
	MEMBER( surfaceTypeBits ),
	MEMBER( hashIndex ),
};

MEMBERS( complex_s )
{
	MEMBER( real ),
	MEMBER( imag ),
};

MEMBERS( water_t )
{
	UNDEFINED( writable, "whatever was on the stack of the linker" ),
	ARRAY( H0, object.M * object.N ),
	ARRAY( wTerm, object.M * object.N ),
	MEMBER( M ),
	MEMBER( N ),
	MEMBER( Lx ),
	MEMBER( Lz ),
	MEMBER( gravity ),
	MEMBER( windvel ),
	MEMBER( winddir ),
	MEMBER( amplitude ),
	UNDEFINED( codeConstant, "whatever was on the stack of the linker" ),
	MEMBER( image ),
};

MEMBERS( MaterialTextureDefInfo )
{
	WHEN( OUTER( MaterialTextureDef ).semantic == TS_WATER_MAP, MEMBER( water ) ),
	OTHERWISE( MEMBER( image ) ),
};

MEMBERS( MaterialTextureDef )
{
	MEMBER( nameHash ),
	MEMBER( nameStart ),
	MEMBER( nameEnd ),
	MEMBER( samplerState ),
	MEMBER( semantic ),
	MEMBER( u ),
};

MEMBERS( MaterialConstantDef )
{
	MEMBER( nameHash ),
	MEMBER( name ),
	MEMBER( literal ),
};

MEMBERS( GfxStateBits )
{
	MEMBER( loadBits ),
};

MEMBERS( Material )
{
	MEMBER( info ),
	MEMBER( stateBitsEntry ),
	MEMBER( textureCount ),
	MEMBER( constantCount ),
	MEMBER( stateBitsCount ),
	MEMBER( stateFlags ),
	MEMBER( cameraRegion ),
	MEMBER( techniqueSet ),
	ARRAY( textureTable, object.textureCount ),
	ARRAY( constantTable, object.constantCount ),
	ARRAY( stateBitsTable, object.stateBitsCount ),
};

MEMBERS( MaterialStreamRouting )
{
	MEMBER( source ),
	MEMBER( dest ),
};

MEMBERS( MaterialVertexStreamRouting )
{
	MEMBER( data ),
	BYTES( decl ),
};

MEMBERS( MaterialVertexDeclaration )
{
	MEMBER( streamCount ),
	MEMBER( hasOptionalSource ),
	MEMBER( isLoaded ),
	MEMBER( routing ),
};

MEMBERS( GfxVertexShaderLoadDef )
{
	ARRAY( program, object.programSize ),
	MEMBER( programSize ),
	MEMBER( loadForRenderer ),
};

MEMBERS( MaterialVertexShaderProgram )
{
	BYTES( vs ),
	MEMBER( loadDef ),
};

MEMBERS( MaterialVertexShader )
{
	MEMBER( name ),
	MEMBER( prog ),
};

MEMBERS( GfxPixelShaderLoadDef )
{
	ARRAY( program, object.programSize ),
	MEMBER( programSize ),
	MEMBER( loadForRenderer ),
};

MEMBERS( MaterialPixelShaderProgram )
{
	BYTES( ps ),
	MEMBER( loadDef ),
};

MEMBERS( MaterialPixelShader )
{
	MEMBER( name ),
	MEMBER( prog ),
};

MEMBERS( MaterialArgumentCodeConst )
{
	MEMBER( index ),
	MEMBER( firstRow ),
	MEMBER( rowCount ),
};

MEMBERS( MaterialArgumentDef )
{
	WHEN( OUTER( MaterialShaderArgument ).type == 1 || OUTER( MaterialShaderArgument ).type == 7, ARRAY( literalConst, 4 ) ),
	WHEN( OUTER( MaterialShaderArgument ).type == 3 || OUTER( MaterialShaderArgument ).type == 5, MEMBER( codeConst ) ),
	WHEN( OUTER( MaterialShaderArgument ).type == 4, MEMBER( codeSampler ) ),
	OTHERWISE( MEMBER( nameHash ) ),
};

MEMBERS( MaterialShaderArgument )
{
	MEMBER( type ),
	MEMBER( dest ),
	MEMBER( u ),
};

MEMBERS( MaterialPass )
{
	MEMBER( vertexDecl ),
	MEMBER( vertexShader ),
	MEMBER( pixelShader ),
	MEMBER( perPrimArgCount ),
	MEMBER( perObjArgCount ),
	MEMBER( stableArgCount ),
	MEMBER( customSamplerFlags ),
	ARRAY( args, object.perPrimArgCount + object.perObjArgCount + object.stableArgCount ),
};

MEMBERS( MaterialTechnique )
{
	MEMBER( name ),
	MEMBER( flags ),
	MEMBER( passCount ),
	OPEN_ARRAY( passArray, object.passCount ),
};

MEMBERS( MaterialTechniqueSet )
{
	MEMBER( name ),
	MEMBER( worldVertFormat ),
	MEMBER( unused ),
	BYTES( remappedTechniqueSet ),
	MEMBER( techniques ),
};

MEMBERS( GfxImageLoadDef )
{
	MEMBER( levelCount ),
	MEMBER( flags ),
	MEMBER( dimensions ),
	MEMBER( format ),
	MEMBER( resourceSize ),
	OPEN_ARRAY( data, object.resourceSize ),
};

MEMBERS( GfxTexture )
{
	MEMBER( loadDef ),
};

MEMBERS( Picmip )
{
	MEMBER( platform ),
};

MEMBERS( CardMemory )
{
	MEMBER( platform ),
};

MEMBERS( GfxImage )
{
	MEMBER( mapType ),
	MEMBER( texture ),
	MEMBER( picmip ),
	MEMBER( noPicmip ),
	MEMBER( semantic ),
	MEMBER( track ),
	MEMBER( cardMemory ),
	MEMBER( width ),
	MEMBER( height ),
	MEMBER( depth ),
	MEMBER( category ),
	MEMBER( delayLoadPixels ),
	MEMBER( name ),
};

MEMBERS( StreamFileNameRaw )
{
	MEMBER( dir ),
	MEMBER( name ),
};

MEMBERS( StreamFileInfo )
{
	MEMBER( raw ),
};

MEMBERS( StreamFileName )
{
	MEMBER( info ),
};

MEMBERS( StreamedSound )
{
	MEMBER( filename ),
};

MEMBERS( SoundFileRef )
{
	WHEN( OUTER( SoundFile ).type == 1, MEMBER( loadSnd ) ),
	OTHERWISE( MEMBER( streamSnd ) ),
};

MEMBERS( SoundFile )
{
	MEMBER( type ),
	MEMBER( exists ),
	MEMBER( u ),
};

MEMBERS( SpeakerLevels )
{
	MEMBER( speaker ),
	MEMBER( numLevels ),
	MEMBER( levels ),
};

MEMBERS( ChannelMap )
{
	MEMBER( entryCount ),
	OPEN_ARRAY( speakers, object.entryCount ),
};

MEMBERS( SpeakerMap )
{
	MEMBER( isDefault ),
	MEMBER( name ),
	MEMBER( channelMaps ),
};

MEMBERS( snd_alias_t )
{
	MEMBER( aliasName ),
	MEMBER( subtitle ),
	MEMBER( secondaryAliasName ),
	MEMBER( chainAliasName ),
	MEMBER( soundFile ),
	MEMBER( sequence ),
	MEMBER( volMin ),
	MEMBER( volMax ),
	MEMBER( pitchMin ),
	MEMBER( pitchMax ),
	MEMBER( distMin ),
	MEMBER( distMax ),
	MEMBER( flags ),
	MEMBER( slavePercentage ),
	MEMBER( probability ),
	MEMBER( lfePercentage ),
	MEMBER( centerPercentage ),
	MEMBER( startDelay ),
	MEMBER( volumeFalloffCurve ),
	MEMBER( envelopMin ),
	MEMBER( envelopMax ),
	MEMBER( envelopPercentage ),
	MEMBER( speakerMap ),
};

MEMBERS( snd_alias_list_t )
{
	MEMBER( aliasName ),
	ARRAY( head, object.count ),
	MEMBER( count ),
};

MEMBERS( AilSoundInfo )
{
	MEMBER( format ),
	LINKER_ADDRESS( data_ptr, "an address in the memory of the linker" ),
	MEMBER( data_len ),
	MEMBER( rate ),
	MEMBER( bits ),
	MEMBER( channels ),
	MEMBER( samples ),
	MEMBER( block_size ),
	LINKER_ADDRESS( initial_ptr, "an address in the memory of the linker" ),
};

MEMBERS( MssSound )
{
	MEMBER( info ),
	ARRAY( data, object.info.data_len ),
};

MEMBERS( LoadedSound )
{
	MEMBER( name ),
	MEMBER( sound ),
};

MEMBERS( cStaticModelWritable )
{
	MEMBER( nextModelInWorldSector ),
};

MEMBERS( cStaticModel_s )
{
	MEMBER( writable ),
	MEMBER( xmodel ),
	MEMBER( origin ),
	MEMBER( invScaledAxis ),
	MEMBER( absmin ),
	MEMBER( absmax ),
};

MEMBERS( dmaterial_t )
{
	MEMBER( material ),
	MEMBER( surfaceFlags ),
	MEMBER( contentFlags ),
};

MEMBERS( cNode_t )
{
	MEMBER( plane ),
	MEMBER( children ),
};

MEMBERS( cLeaf_t )
{
	MEMBER( firstCollAabbIndex ),
	MEMBER( collAabbCount ),
	MEMBER( brushContents ),
	MEMBER( terrainContents ),
	MEMBER( mins ),
	MEMBER( maxs ),
	MEMBER( leafBrushNode ),
	MEMBER( cluster ),
};

MEMBERS( cLeafBrushNodeLeaf_t )
{
	ARRAY( brushes, OUTER( cLeafBrushNode_s ).leafBrushCount ),
};

MEMBERS( cLeafBrushNodeChildren_t )
{
	MEMBER( dist ),
	MEMBER( range ),
	MEMBER( childOffset ),
};

MEMBERS( cLeafBrushNodeData_t )
{
	WHEN( OUTER( cLeafBrushNode_s ).leafBrushCount > 0, MEMBER( leaf ) ),
	OTHERWISE( MEMBER( children ) ),
};

MEMBERS( cLeafBrushNode_s )
{
	MEMBER( axis ),
	MEMBER( leafBrushCount ),
	MEMBER( contents ),
	MEMBER( data ),
};

MEMBERS( CollisionBorder )
{
	MEMBER( distEq ),
	MEMBER( zBase ),
	MEMBER( zSlope ),
	MEMBER( start ),
	MEMBER( length ),
};

MEMBERS( CollisionPartition )
{
	MEMBER( triCount ),
	MEMBER( borderCount ),
	MEMBER( firstTri ),
	ARRAY( borders, object.borderCount ),
};

MEMBERS( CollisionAabbTreeIndex )
{
	MEMBER( firstChildIndex ),
};

MEMBERS( CollisionAabbTree )
{
	MEMBER( origin ),
	MEMBER( halfSize ),
	MEMBER( materialIndex ),
	MEMBER( childCount ),
	MEMBER( u ),
};

MEMBERS( cmodel_t )
{
	MEMBER( mins ),
	MEMBER( maxs ),
	MEMBER( radius ),
	MEMBER( leaf ),
};

MEMBERS( cbrush_t )
{
	MEMBER( mins ),
	MEMBER( contents ),
	MEMBER( maxs ),
	MEMBER( numsides ),
	ARRAY( sides, object.numsides ),
	MEMBER( axialMaterialNum ),
	ARRAY( baseAdjacentSide, DB_CountBrushEdges( &object ) ),
	MEMBER( firstAdjacentSideOffsets ),
	MEMBER( edgeCount ),
};

MEMBERS( GfxPlacement )
{
	MEMBER( quat ),
	MEMBER( origin ),
};

MEMBERS( DynEntityDef )
{
	MEMBER( type ),
	MEMBER( pose ),
	MEMBER( xModel ),
	MEMBER( brushModel ),
	MEMBER( physicsBrushModel ),
	MEMBER( destroyFx ),
	MEMBER( destroyPieces ),
	MEMBER( physPreset ),
	MEMBER( health ),
	MEMBER( mass ),
	MEMBER( contents ),
};

MEMBERS( clipMap_t )
{
	MEMBER( name ),
	MEMBER( isInUse ),
	MEMBER( planeCount ),
	ARRAY( planes, object.planeCount ),
	MEMBER( numStaticModels ),
	ARRAY( staticModelList, object.numStaticModels ),
	MEMBER( numMaterials ),
	ARRAY( materials, object.numMaterials ),
	MEMBER( numBrushSides ),
	ARRAY( brushsides, object.numBrushSides ),
	MEMBER( numBrushEdges ),
	ARRAY( brushEdges, object.numBrushEdges ),
	MEMBER( numNodes ),
	ARRAY( nodes, object.numNodes ),
	MEMBER( numLeafs ),
	ARRAY( leafs, object.numLeafs ),
	MEMBER( leafbrushNodesCount ),
	ARRAY( leafbrushNodes, object.leafbrushNodesCount ),
	MEMBER( numLeafBrushes ),
	ARRAY( leafbrushes, object.numLeafBrushes ),
	MEMBER( numLeafSurfaces ),
	ARRAY( leafsurfaces, object.numLeafSurfaces ),
	MEMBER( vertCount ),
	ARRAY( verts, object.vertCount ),
	MEMBER( triCount ),
	ARRAY( triIndices, object.triCount * 3 ),
	ARRAY( triEdgeIsWalkable, ((object.triCount * 3 + 31) >> 3) & ~3 ),
	MEMBER( borderCount ),
	ARRAY( borders, object.borderCount ),
	MEMBER( partitionCount ),
	ARRAY( partitions, object.partitionCount ),
	MEMBER( aabbTreeCount ),
	ARRAY( aabbTrees, object.aabbTreeCount ),
	MEMBER( numSubModels ),
	ARRAY( cmodels, object.numSubModels ),
	MEMBER( numBrushes ),
	ARRAY( brushes, object.numBrushes ),
	MEMBER( numClusters ),
	MEMBER( clusterBytes ),
	ARRAY( visibility, object.numClusters * object.clusterBytes ),
	MEMBER( vised ),
	MEMBER( mapEnts ),
	MEMBER( box_brush ),
	MEMBER( box_model ),
	MEMBER( dynEntCount ),
	ARRAY( dynEntDefList[DYNENT_DRAW_MODEL], object.dynEntCount[DYNENT_DRAW_MODEL] ),
	ARRAY( dynEntDefList[DYNENT_DRAW_BRUSH], object.dynEntCount[DYNENT_DRAW_BRUSH] ),
	RUNTIME( dynEntPoseList ),
	RUNTIME( dynEntClientList ),
	RUNTIME( dynEntCollList ),
	MEMBER( checksum ),
};

MEMBERS( ComPrimaryLight )
{
	MEMBER( type ),
	MEMBER( canUseShadowMap ),
	MEMBER( exponent ),
	MEMBER( unused ),
	MEMBER( color ),
	MEMBER( dir ),
	MEMBER( origin ),
	MEMBER( radius ),
	MEMBER( cosHalfFovOuter ),
	MEMBER( cosHalfFovInner ),
	MEMBER( cosHalfFovExpanded ),
	MEMBER( rotationLimit ),
	MEMBER( translationLimit ),
	MEMBER( defName ),
};

MEMBERS( ComWorld )
{
	MEMBER( name ),
	MEMBER( isInUse ),
	MEMBER( primaryLightCount ),
	ARRAY( primaryLights, object.primaryLightCount ),
};

MEMBERS( pathlink_s )
{
	MEMBER( fDist ),
	MEMBER( nodeNum ),
	MEMBER( disconnectCount ),
	MEMBER( negotiationLink ),
	MEMBER( ubBadPlaceCount ),
};

MEMBERS( pathnode_constant_t )
{
	MEMBER( type ),
	MEMBER( spawnflags ),
	SCRIPT_STRING( targetname ),
	SCRIPT_STRING( script_linkName ),
	SCRIPT_STRING( script_noteworthy ),
	SCRIPT_STRING( target ),
	SCRIPT_STRING( animscript ),
	MEMBER( animscriptfunc ),
	MEMBER( vOrigin ),
	MEMBER( fAngle ),
	MEMBER( forward ),
	MEMBER( fRadius ),
	MEMBER( minUseDistSq ),
	MEMBER( wOverlapNode ),
	MEMBER( wChainId ),
	MEMBER( wChainDepth ),
	MEMBER( wChainParent ),
	MEMBER( totalLinkCount ),
	ARRAY( Links, object.totalLinkCount ),
};

MEMBERS( pathnode_t )
{
	MEMBER( constant ),
	BYTES( dynamic ),
	BYTES( transient ),
};

MEMBERS( pathnode_tree_nodes_t )
{
	MEMBER( nodeCount ),
	ARRAY( nodes, object.nodeCount ),
};

MEMBERS( pathnode_tree_info_t )
{
	WHEN( OUTER( pathnode_tree_t ).axis >= 0, MEMBER( child ) ),
	OTHERWISE( MEMBER( s ) ),
};

MEMBERS( pathnode_tree_t )
{
	MEMBER( axis ),
	MEMBER( dist ),
	MEMBER( u ),
};

MEMBERS( PathData )
{
	MEMBER( nodeCount ),
	ARRAY( nodes, object.nodeCount ),
	RUNTIME( basenodes ),
	MEMBER( chainNodeCount ),
	ARRAY( chainNodeForNode, object.nodeCount ),
	ARRAY( nodeForChainNode, object.nodeCount ),
	MEMBER( visBytes ),
	ARRAY( pathVis, object.visBytes ),
	MEMBER( nodeTreeCount ),
	ARRAY( nodeTree, object.nodeTreeCount ),
};

MEMBERS( GameWorldSp )
{
	MEMBER( name ),
	MEMBER( path ),
};

MEMBERS( GameWorldMp )
{
	MEMBER( name ),
};

MEMBERS( MapEnts )
{
	MEMBER( name ),
	ARRAY( entityString, object.numEntityChars ),
	MEMBER( numEntityChars ),
};

MEMBERS( GfxWorldStreamInfo )
{
	MEMBER( aabbTreeCount ),
};

MEMBERS( GfxWorldVertex )
{
	MEMBER( xyz ),
	MEMBER( binormalSign ),
	MEMBER( color ),
	MEMBER( texCoord ),
	MEMBER( lmapCoord ),
	MEMBER( normal ),
	MEMBER( tangent ),
};

MEMBERS( GfxWorldVertexData )
{
	ARRAY( vertices, OUTER( GfxWorld ).vertexCount ),
	BYTES( worldVb ),
};

MEMBERS( GfxWorldVertexLayerData )
{
	WHEN( OUTER( GfxWorld ).vertexLayerDataSize == 4, UNDEFINED_ARRAY( data, 4, "the map has no layers, whatever was on the stack of the linker" ) ),
	OTHERWISE( ARRAY( data, OUTER( GfxWorld ).vertexLayerDataSize ) ),
};

MEMBERS( SunLightParseParams )
{
	MEMBER( name ),
	MEMBER( ambientScale ),
	MEMBER( ambientColor ),
	MEMBER( diffuseFraction ),
	MEMBER( sunLight ),
	MEMBER( sunColor ),
	MEMBER( diffuseColor ),
	MEMBER( diffuseColorHasBeenSet ),
	MEMBER( angles ),
};

MEMBERS( GfxLight )
{
	MEMBER( type ),
	MEMBER( canUseShadowMap ),
	MEMBER( unused ),
	MEMBER( color ),
	MEMBER( dir ),
	MEMBER( origin ),
	MEMBER( radius ),
	MEMBER( cosHalfFovOuter ),
	MEMBER( cosHalfFovInner ),
	MEMBER( exponent ),
	MEMBER( spotShadowIndex ),
	MEMBER( def ),
};

MEMBERS( GfxReflectionProbe )
{
	MEMBER( origin ),
	MEMBER( reflectionImage ),
};

MEMBERS( GfxWorldDpvsPlanes )
{
	MEMBER( cellCount ),
	ARRAY( planes, OUTER( GfxWorld ).planeCount ),
	ARRAY( nodes, OUTER( GfxWorld ).nodeCount ),
	RUNTIME( sceneEntCellBits ),
};

MEMBERS( GfxAabbTree )
{
	MEMBER( mins ),
	MEMBER( maxs ),
	MEMBER( childCount ),
	MEMBER( surfaceCount ),
	MEMBER( startSurfIndex ),
	MEMBER( surfaceCountNoDecal ),
	MEMBER( startSurfIndexNoDecal ),
	MEMBER( smodelIndexCount ),
	ARRAY( smodelIndexes, object.smodelIndexCount ),
	MEMBER( childrenOffset ),
};

MEMBERS( GfxPortalWritable )
{
	MEMBER( isQueued ),
	MEMBER( isAncestor ),
	MEMBER( recursionDepth ),
	MEMBER( hullPointCount ),
	BYTES( hullPoints ),
	BYTES( queuedParent ),
};

MEMBERS( DpvsPlane )
{
	MEMBER( coeffs ),
	MEMBER( side ),
	MEMBER( pad ),
};

MEMBERS( GfxPortal )
{
	MEMBER( writable ),
	MEMBER( plane ),
	LINK( cell ),
	ARRAY( vertices, object.vertexCount ),
	MEMBER( vertexCount ),
	MEMBER( hullAxis ),
};

MEMBERS( GfxCell )
{
	MEMBER( mins ),
	MEMBER( maxs ),
	MEMBER( aabbTreeCount ),
	ARRAY( aabbTree, object.aabbTreeCount ),
	MEMBER( portalCount ),
	ARRAY( portals, object.portalCount ),
	MEMBER( cullGroupCount ),
	ARRAY( cullGroups, object.cullGroupCount ),
	MEMBER( reflectionProbeCount ),
	ARRAY( reflectionProbes, object.reflectionProbeCount ),
};

MEMBERS( GfxLightmapArray )
{
	MEMBER( primary ),
	MEMBER( secondary ),
};

MEMBERS( GfxLightGridEntry )
{
	MEMBER( colorsIndex ),
	MEMBER( primaryLightIndex ),
	MEMBER( needsTrace ),
};

MEMBERS( GfxLightGridColors )
{
	MEMBER( rgb ),
};

MEMBERS( GfxLightGrid )
{
	MEMBER( hasLightRegions ),
	MEMBER( sunPrimaryLightIndex ),
	MEMBER( mins ),
	MEMBER( maxs ),
	MEMBER( rowAxis ),
	MEMBER( colAxis ),
	ARRAY( rowDataStart, object.maxs[object.rowAxis] - object.mins[object.rowAxis] + 1 ),
	MEMBER( rawRowDataSize ),
	ARRAY( rawRowData, object.rawRowDataSize ),
	MEMBER( entryCount ),
	ARRAY( entries, object.entryCount ),
	MEMBER( colorCount ),
	ARRAY( colors, object.colorCount ),
};

MEMBERS( GfxBrushModelWritable )
{
	MEMBER( mins ),
	MEMBER( maxs ),
};

MEMBERS( GfxBrushModel )
{
	MEMBER( writable ),
	MEMBER( bounds ),
	MEMBER( surfaceCount ),
	MEMBER( startSurfIndex ),
	MEMBER( surfaceCountNoDecal ),
};

MEMBERS( MaterialMemory )
{
	MEMBER( material ),
	MEMBER( memory ),
};

MEMBERS( sunflare_t )
{
	MEMBER( hasValidData ),
	MEMBER( spriteMaterial ),
	MEMBER( flareMaterial ),
	MEMBER( spriteSize ),
	MEMBER( flareMinSize ),
	MEMBER( flareMinDot ),
	MEMBER( flareMaxSize ),
	MEMBER( flareMaxDot ),
	MEMBER( flareMaxAlpha ),
	MEMBER( flareFadeInTime ),
	MEMBER( flareFadeOutTime ),
	MEMBER( blindMinDot ),
	MEMBER( blindMaxDot ),
	MEMBER( blindMaxDarken ),
	MEMBER( blindFadeInTime ),
	MEMBER( blindFadeOutTime ),
	MEMBER( glareMinDot ),
	MEMBER( glareMaxDot ),
	MEMBER( glareMaxLighten ),
	MEMBER( glareFadeInTime ),
	MEMBER( glareFadeOutTime ),
	MEMBER( sunFxPosition ),
};

MEMBERS( GfxShadowGeometry )
{
	MEMBER( surfaceCount ),
	MEMBER( smodelCount ),
	ARRAY( sortedSurfIndex, object.surfaceCount ),
	ARRAY( smodelIndex, object.smodelCount ),
};

MEMBERS( GfxLightRegionAxis )
{
	MEMBER( dir ),
	MEMBER( midPoint ),
	MEMBER( halfSize ),
};

MEMBERS( GfxLightRegionHull )
{
	MEMBER( kdopMidPoint ),
	MEMBER( kdopHalfSize ),
	MEMBER( axisCount ),
	ARRAY( axis, object.axisCount ),
};

MEMBERS( GfxLightRegion )
{
	MEMBER( hullCount ),
	ARRAY( hulls, object.hullCount ),
};

MEMBERS( GfxColor )
{
	MEMBER( packed ),
};

MEMBERS( GfxStaticModelInst )
{
	MEMBER( mins ),
	MEMBER( maxs ),
	MEMBER( groundLighting ),
};

MEMBERS( srfTriangles_t )
{
	MEMBER( vertexLayerData ),
	MEMBER( firstVertex ),
	MEMBER( vertexCount ),
	MEMBER( triCount ),
	MEMBER( baseIndex ),
};

MEMBERS( GfxSurface )
{
	MEMBER( tris ),
	MEMBER( material ),
	MEMBER( lightmapIndex ),
	MEMBER( reflectionProbeIndex ),
	MEMBER( primaryLightIndex ),
	MEMBER( flags ),
	MEMBER( bounds ),
};

MEMBERS( GfxCullGroup )
{
	MEMBER( mins ),
	MEMBER( maxs ),
	MEMBER( surfaceCount ),
	MEMBER( startSurfIndex ),
};

MEMBERS( GfxScaledPlacement )
{
	MEMBER( origin ),
	MEMBER( axis ),
	MEMBER( scale ),
};

MEMBERS( GfxStaticModelDrawInst )
{
	MEMBER( cullDist ),
	MEMBER( placement ),
	MEMBER( model ),
	MEMBER( smodelCacheIndex ),
	MEMBER( reflectionProbeIndex ),
	MEMBER( primaryLightIndex ),
	MEMBER( lightingHandle ),
	MEMBER( flags ),
};

MEMBERS( GfxWorldDpvsStatic )
{
	MEMBER( smodelCount ),
	MEMBER( staticSurfaceCount ),
	MEMBER( staticSurfaceCountNoDecal ),
	MEMBER( litSurfsBegin ),
	MEMBER( litSurfsEnd ),
	MEMBER( decalSurfsBegin ),
	MEMBER( decalSurfsEnd ),
	MEMBER( emissiveSurfsBegin ),
	MEMBER( emissiveSurfsEnd ),
	MEMBER( smodelVisDataCount ),
	MEMBER( surfaceVisDataCount ),
	RUNTIME( smodelVisData ),
	RUNTIME( surfaceVisData ),
	RUNTIME( lodData ),
	ARRAY( sortedSurfIndex, object.staticSurfaceCountNoDecal + object.staticSurfaceCount ),
	ARRAY( smodelInsts, object.smodelCount ),
	ARRAY( surfaces, OUTER( GfxWorld ).surfaceCount ),
	ARRAY( cullGroups, OUTER( GfxWorld ).cullGroupCount ),
	ARRAY( smodelDrawInsts, object.smodelCount ),
	RUNTIME( surfaceMaterials ),
	RUNTIME( surfaceCastsSunShadow ),
	MEMBER( usageCount ),
};

MEMBERS( GfxWorldDpvsDynamic )
{
	MEMBER( dynEntClientWordCount ),
	MEMBER( dynEntClientCount ),
	RUNTIME( dynEntCellBits ),
	RUNTIME( dynEntVisData ),
};

MEMBERS( GfxWorld )
{
	MEMBER( name ),
	MEMBER( baseName ),
	MEMBER( planeCount ),
	MEMBER( nodeCount ),
	MEMBER( indexCount ),
	ARRAY( indices, object.indexCount ),
	MEMBER( surfaceCount ),
	MEMBER( streamInfo ),
	MEMBER( skySurfCount ),
	ARRAY( skyStartSurfs, object.skySurfCount ),
	MEMBER( skyImage ),
	MEMBER( skySamplerState ),
	MEMBER( vertexCount ),
	MEMBER( vd ),
	MEMBER( vertexLayerDataSize ),
	MEMBER( vld ),
	MEMBER( sunParse ),
	MEMBER( sunLight ),
	MEMBER( sunColorFromBsp ),
	MEMBER( sunPrimaryLightIndex ),
	MEMBER( primaryLightCount ),
	MEMBER( cullGroupCount ),
	MEMBER( reflectionProbeCount ),
	ARRAY( reflectionProbes, object.reflectionProbeCount ),
	RUNTIME( reflectionProbeTextures ),
	MEMBER( dpvsPlanes ),
	MEMBER( cellBitsCount ),
	ARRAY( cells, object.dpvsPlanes.cellCount ),
	MEMBER( lightmapCount ),
	ARRAY( lightmaps, object.lightmapCount ),
	MEMBER( lightGrid ),
	RUNTIME( lightmapPrimaryTextures ),
	RUNTIME( lightmapSecondaryTextures ),
	MEMBER( modelCount ),
	ARRAY( models, object.modelCount ),
	MEMBER( mins ),
	MEMBER( maxs ),
	MEMBER( checksum ),
	MEMBER( materialMemoryCount ),
	ARRAY( materialMemory, object.materialMemoryCount ),
	MEMBER( sun ),
	MEMBER( outdoorLookupMatrix ),
	MEMBER( outdoorImage ),
	RUNTIME( cellCasterBits ),
	RUNTIME( sceneDynModel ),
	RUNTIME( sceneDynBrush ),
	RUNTIME( primaryLightEntityShadowVis ),
	RUNTIME( primaryLightDynEntShadowVis ),
	RUNTIME( nonSunPrimaryLightForModelDynEnt ),
	ARRAY( shadowGeom, object.primaryLightCount ),
	ARRAY( lightRegion, object.primaryLightCount ),
	MEMBER( dpvs ),
	MEMBER( dpvsDyn ),
};

MEMBERS( GfxLightImage )
{
	MEMBER( image ),
	MEMBER( samplerState ),
};

MEMBERS( GfxLightDef )
{
	MEMBER( name ),
	MEMBER( attenuation ),
	MEMBER( lmapLookupStart ),
};

MEMBERS( Glyph )
{
	MEMBER( letter ),
	MEMBER( x0 ),
	MEMBER( y0 ),
	MEMBER( dx ),
	MEMBER( pixelWidth ),
	MEMBER( pixelHeight ),
	MEMBER( s0 ),
	MEMBER( t0 ),
	MEMBER( s1 ),
	MEMBER( t1 ),
};

MEMBERS( Font_s )
{
	MEMBER( fontName ),
	MEMBER( pixelHeight ),
	MEMBER( glyphCount ),
	MEMBER( material ),
	MEMBER( glowMaterial ),
	ARRAY( glyphs, object.glyphCount ),
};

MEMBERS( MenuList )
{
	MEMBER( name ),
	MEMBER( menuCount ),
	ARRAY( menus, object.menuCount ),
};

MEMBERS( rectDef_s )
{
	MEMBER( x ),
	MEMBER( y ),
	MEMBER( w ),
	MEMBER( h ),
	MEMBER( horzAlign ),
	MEMBER( vertAlign ),
};

MEMBERS( windowDef_t )
{
	MEMBER( name ),
	MEMBER( rect ),
	MEMBER( rectClient ),
	MEMBER( group ),
	MEMBER( style ),
	MEMBER( border ),
	MEMBER( ownerDraw ),
	MEMBER( ownerDrawFlags ),
	MEMBER( borderSize ),
	MEMBER( staticFlags ),
	MEMBER( dynamicFlags ),
	MEMBER( nextTime ),
	MEMBER( foreColor ),
	MEMBER( backColor ),
	MEMBER( borderColor ),
	MEMBER( outlineColor ),
	MEMBER( background ),
};

MEMBERS( ItemKeyHandler )
{
	MEMBER( key ),
	MEMBER( action ),
	MEMBER( next ),
};

MEMBERS( operandInternalDataUnion )
{
	WHEN( OUTER( Operand ).dataType == VAL_INT, MEMBER( intVal ) ),
	WHEN( OUTER( Operand ).dataType == VAL_FLOAT, MEMBER( floatVal ) ),
	WHEN( OUTER( Operand ).dataType == VAL_STRING, MEMBER( string ) ),
};

MEMBERS( Operand )
{
	MEMBER( dataType ),
	MEMBER( internals ),
};

MEMBERS( entryInternalData )
{
	WHEN( OUTER( expressionEntry ).type == 0, MEMBER( op ) ),
	OTHERWISE( MEMBER( operand ) ),
};

MEMBERS( expressionEntry )
{
	MEMBER( type ),
	MEMBER( data ),
};

MEMBERS( statement_s )
{
	MEMBER( numEntries ),
	ARRAY( entries, object.numEntries ),
};

MEMBERS( columnInfo_s )
{
	MEMBER( pos ),
	MEMBER( width ),
	MEMBER( maxChars ),
	MEMBER( alignment ),
};

MEMBERS( listBoxDef_s )
{
	MEMBER( mousePos ),
	MEMBER( startPos ),
	MEMBER( endPos ),
	MEMBER( drawPadding ),
	MEMBER( elementWidth ),
	MEMBER( elementHeight ),
	MEMBER( elementStyle ),
	MEMBER( numColumns ),
	MEMBER( columnInfo ),
	MEMBER( doubleClick ),
	MEMBER( notselectable ),
	MEMBER( noScrollBars ),
	MEMBER( usePaging ),
	MEMBER( selectBorder ),
	MEMBER( disableColor ),
	MEMBER( selectIcon ),
};

MEMBERS( editFieldDef_s )
{
	MEMBER( minVal ),
	MEMBER( maxVal ),
	MEMBER( defVal ),
	MEMBER( range ),
	MEMBER( maxChars ),
	MEMBER( maxCharsGotoNext ),
	MEMBER( maxPaintChars ),
	MEMBER( paintOffset ),
};

MEMBERS( multiDef_s )
{
	MEMBER( dvarList ),
	MEMBER( dvarStr ),
	MEMBER( dvarValue ),
	MEMBER( count ),
	MEMBER( strDef ),
};

MEMBERS( itemDefData_t )
{
	WHEN( OUTER( itemDef_s ).type == ITEM_TYPE_LISTBOX, MEMBER( listBox ) ),
	WHEN( HasEditField( OUTER( itemDef_s ) ), MEMBER( editField ) ),
	WHEN( OUTER( itemDef_s ).type == ITEM_TYPE_MULTI, MEMBER( multi ) ),
	WHEN( OUTER( itemDef_s ).type == ITEM_TYPE_DVARENUM, MEMBER( enumDvarName ) ),
	OTHERWISE( LINKER_ADDRESS( data, "an address in the memory of the linker" ) ),
};

MEMBERS( itemDef_s )
{
	MEMBER( window ),
	MEMBER( textRect ),
	MEMBER( type ),
	MEMBER( dataType ),
	MEMBER( alignment ),
	MEMBER( fontEnum ),
	MEMBER( textAlignMode ),
	MEMBER( textalignx ),
	MEMBER( textaligny ),
	MEMBER( textscale ),
	MEMBER( textStyle ),
	MEMBER( gameMsgWindowIndex ),
	MEMBER( gameMsgWindowMode ),
	MEMBER( text ),
	MEMBER( itemFlags ),
	LINKER_ADDRESS( parent, "an address in the memory of the linker" ),
	MEMBER( mouseEnterText ),
	MEMBER( mouseExitText ),
	MEMBER( mouseEnter ),
	MEMBER( mouseExit ),
	MEMBER( action ),
	MEMBER( onAccept ),
	MEMBER( onFocus ),
	MEMBER( leaveFocus ),
	MEMBER( dvar ),
	MEMBER( dvarTest ),
	MEMBER( onKey ),
	MEMBER( enableDvar ),
	MEMBER( dvarFlags ),
	MEMBER( focusSound ),
	MEMBER( special ),
	MEMBER( cursorPos ),
	MEMBER( typeData ),
	MEMBER( imageTrack ),
	MEMBER( visibleExp ),
	MEMBER( textExp ),
	MEMBER( materialExp ),
	MEMBER( rectXExp ),
	MEMBER( rectYExp ),
	MEMBER( rectWExp ),
	MEMBER( rectHExp ),
	MEMBER( forecolorAExp ),
};

MEMBERS( menuDef_t )
{
	MEMBER( window ),
	MEMBER( font ),
	MEMBER( fullScreen ),
	MEMBER( itemCount ),
	MEMBER( fontIndex ),
	MEMBER( cursorItem ),
	MEMBER( fadeCycle ),
	MEMBER( fadeClamp ),
	MEMBER( fadeAmount ),
	MEMBER( fadeInAmount ),
	MEMBER( blurRadius ),
	MEMBER( onOpen ),
	MEMBER( onClose ),
	MEMBER( onESC ),
	MEMBER( onKey ),
	MEMBER( visibleExp ),
	MEMBER( allowedBinding ),
	MEMBER( soundName ),
	MEMBER( imageTrack ),
	MEMBER( focusColor ),
	MEMBER( disableColor ),
	MEMBER( rectXExp ),
	MEMBER( rectYExp ),
	ARRAY( items, object.itemCount ),
};

MEMBERS( LocalizeEntry )
{
	MEMBER( value ),
	MEMBER( name ),
};

MEMBERS( WeaponDef )
{
	MEMBER( szInternalName ),
	MEMBER( szDisplayName ),
	MEMBER( szOverlayName ),
	MEMBER( gunXModel ),
	MEMBER( handXModel ),
	MEMBER( szXAnims ),
	MEMBER( szModeName ),
	SCRIPT_STRING( hideTags ),
	SCRIPT_STRING( notetrackSoundMapKeys ),
	SCRIPT_STRING( notetrackSoundMapValues ),
	MEMBER( playerAnimType ),
	MEMBER( weapType ),
	MEMBER( weapClass ),
	MEMBER( penetrateType ),
	MEMBER( impactType ),
	MEMBER( inventoryType ),
	MEMBER( fireType ),
	MEMBER( offhandClass ),
	MEMBER( stance ),
	MEMBER( viewFlashEffect ),
	MEMBER( worldFlashEffect ),
	MEMBER( pickupSound ),
	MEMBER( pickupSoundPlayer ),
	MEMBER( ammoPickupSound ),
	MEMBER( ammoPickupSoundPlayer ),
	MEMBER( projectileSound ),
	MEMBER( pullbackSound ),
	MEMBER( pullbackSoundPlayer ),
	MEMBER( fireSound ),
	MEMBER( fireSoundPlayer ),
	MEMBER( fireLoopSound ),
	MEMBER( fireLoopSoundPlayer ),
	MEMBER( fireStopSound ),
	MEMBER( fireStopSoundPlayer ),
	MEMBER( fireLastSound ),
	MEMBER( fireLastSoundPlayer ),
	MEMBER( emptyFireSound ),
	MEMBER( emptyFireSoundPlayer ),
	MEMBER( meleeSwipeSound ),
	MEMBER( meleeSwipeSoundPlayer ),
	MEMBER( meleeHitSound ),
	MEMBER( meleeMissSound ),
	MEMBER( rechamberSound ),
	MEMBER( rechamberSoundPlayer ),
	MEMBER( reloadSound ),
	MEMBER( reloadSoundPlayer ),
	MEMBER( reloadEmptySound ),
	MEMBER( reloadEmptySoundPlayer ),
	MEMBER( reloadStartSound ),
	MEMBER( reloadStartSoundPlayer ),
	MEMBER( reloadEndSound ),
	MEMBER( reloadEndSoundPlayer ),
	MEMBER( detonateSound ),
	MEMBER( detonateSoundPlayer ),
	MEMBER( nightVisionWearSound ),
	MEMBER( nightVisionWearSoundPlayer ),
	MEMBER( nightVisionRemoveSound ),
	MEMBER( nightVisionRemoveSoundPlayer ),
	MEMBER( altSwitchSound ),
	MEMBER( altSwitchSoundPlayer ),
	MEMBER( raiseSound ),
	MEMBER( raiseSoundPlayer ),
	MEMBER( firstRaiseSound ),
	MEMBER( firstRaiseSoundPlayer ),
	MEMBER( putawaySound ),
	MEMBER( putawaySoundPlayer ),
	ARRAY( bounceSound, 29 ),
	MEMBER( viewShellEjectEffect ),
	MEMBER( worldShellEjectEffect ),
	MEMBER( viewLastShotEjectEffect ),
	MEMBER( worldLastShotEjectEffect ),
	MEMBER( reticleCenter ),
	MEMBER( reticleSide ),
	MEMBER( iReticleCenterSize ),
	MEMBER( iReticleSideSize ),
	MEMBER( iReticleMinOfs ),
	MEMBER( activeReticleType ),
	MEMBER( vStandMove ),
	MEMBER( vStandRot ),
	MEMBER( vDuckedOfs ),
	MEMBER( vDuckedMove ),
	MEMBER( vDuckedRot ),
	MEMBER( vProneOfs ),
	MEMBER( vProneMove ),
	MEMBER( vProneRot ),
	MEMBER( fPosMoveRate ),
	MEMBER( fPosProneMoveRate ),
	MEMBER( fStandMoveMinSpeed ),
	MEMBER( fDuckedMoveMinSpeed ),
	MEMBER( fProneMoveMinSpeed ),
	MEMBER( fPosRotRate ),
	MEMBER( fPosProneRotRate ),
	MEMBER( fStandRotMinSpeed ),
	MEMBER( fDuckedRotMinSpeed ),
	MEMBER( fProneRotMinSpeed ),
	MEMBER( worldModel ),
	MEMBER( worldClipModel ),
	MEMBER( rocketModel ),
	MEMBER( knifeModel ),
	MEMBER( worldKnifeModel ),
	MEMBER( hudIcon ),
	MEMBER( hudIconRatio ),
	MEMBER( ammoCounterIcon ),
	MEMBER( ammoCounterIconRatio ),
	MEMBER( ammoCounterClip ),
	MEMBER( iStartAmmo ),
	MEMBER( szAmmoName ),
	MEMBER( iAmmoIndex ),
	MEMBER( szClipName ),
	MEMBER( iClipIndex ),
	MEMBER( iMaxAmmo ),
	MEMBER( iClipSize ),
	MEMBER( shotCount ),
	MEMBER( szSharedAmmoCapName ),
	MEMBER( iSharedAmmoCapIndex ),
	MEMBER( iSharedAmmoCap ),
	MEMBER( damage ),
	MEMBER( playerDamage ),
	MEMBER( iMeleeDamage ),
	MEMBER( iDamageType ),
	MEMBER( iFireDelay ),
	MEMBER( iMeleeDelay ),
	MEMBER( meleeChargeDelay ),
	MEMBER( iDetonateDelay ),
	MEMBER( iFireTime ),
	MEMBER( iRechamberTime ),
	MEMBER( iRechamberBoltTime ),
	MEMBER( iHoldFireTime ),
	MEMBER( iDetonateTime ),
	MEMBER( iMeleeTime ),
	MEMBER( meleeChargeTime ),
	MEMBER( iReloadTime ),
	MEMBER( reloadShowRocketTime ),
	MEMBER( iReloadEmptyTime ),
	MEMBER( iReloadAddTime ),
	MEMBER( iReloadStartTime ),
	MEMBER( iReloadStartAddTime ),
	MEMBER( iReloadEndTime ),
	MEMBER( iDropTime ),
	MEMBER( iRaiseTime ),
	MEMBER( iAltDropTime ),
	MEMBER( iAltRaiseTime ),
	MEMBER( quickDropTime ),
	MEMBER( quickRaiseTime ),
	MEMBER( iFirstRaiseTime ),
	MEMBER( iEmptyRaiseTime ),
	MEMBER( iEmptyDropTime ),
	MEMBER( sprintInTime ),
	MEMBER( sprintLoopTime ),
	MEMBER( sprintOutTime ),
	MEMBER( nightVisionWearTime ),
	MEMBER( nightVisionWearTimeFadeOutEnd ),
	MEMBER( nightVisionWearTimePowerUp ),
	MEMBER( nightVisionRemoveTime ),
	MEMBER( nightVisionRemoveTimePowerDown ),
	MEMBER( nightVisionRemoveTimeFadeInStart ),
	MEMBER( fuseTime ),
	MEMBER( aiFuseTime ),
	MEMBER( requireLockonToFire ),
	MEMBER( noAdsWhenMagEmpty ),
	MEMBER( avoidDropCleanup ),
	MEMBER( autoAimRange ),
	MEMBER( aimAssistRange ),
	MEMBER( aimAssistRangeAds ),
	MEMBER( aimPadding ),
	MEMBER( enemyCrosshairRange ),
	MEMBER( crosshairColorChange ),
	MEMBER( moveSpeedScale ),
	MEMBER( adsMoveSpeedScale ),
	MEMBER( sprintDurationScale ),
	MEMBER( fAdsZoomFov ),
	MEMBER( fAdsZoomInFrac ),
	MEMBER( fAdsZoomOutFrac ),
	MEMBER( overlayMaterial ),
	MEMBER( overlayMaterialLowRes ),
	MEMBER( overlayReticle ),
	MEMBER( overlayInterface ),
	MEMBER( overlayWidth ),
	MEMBER( overlayHeight ),
	MEMBER( fAdsBobFactor ),
	MEMBER( fAdsViewBobMult ),
	MEMBER( fHipSpreadStandMin ),
	MEMBER( fHipSpreadDuckedMin ),
	MEMBER( fHipSpreadProneMin ),
	MEMBER( hipSpreadStandMax ),
	MEMBER( hipSpreadDuckedMax ),
	MEMBER( hipSpreadProneMax ),
	MEMBER( fHipSpreadDecayRate ),
	MEMBER( fHipSpreadFireAdd ),
	MEMBER( fHipSpreadTurnAdd ),
	MEMBER( fHipSpreadMoveAdd ),
	MEMBER( fHipSpreadDuckedDecay ),
	MEMBER( fHipSpreadProneDecay ),
	MEMBER( fHipReticleSidePos ),
	MEMBER( iAdsTransInTime ),
	MEMBER( iAdsTransOutTime ),
	MEMBER( fAdsIdleAmount ),
	MEMBER( fHipIdleAmount ),
	MEMBER( adsIdleSpeed ),
	MEMBER( hipIdleSpeed ),
	MEMBER( fIdleCrouchFactor ),
	MEMBER( fIdleProneFactor ),
	MEMBER( fGunMaxPitch ),
	MEMBER( fGunMaxYaw ),
	MEMBER( swayMaxAngle ),
	MEMBER( swayLerpSpeed ),
	MEMBER( swayPitchScale ),
	MEMBER( swayYawScale ),
	MEMBER( swayHorizScale ),
	MEMBER( swayVertScale ),
	MEMBER( swayShellShockScale ),
	MEMBER( adsSwayMaxAngle ),
	MEMBER( adsSwayLerpSpeed ),
	MEMBER( adsSwayPitchScale ),
	MEMBER( adsSwayYawScale ),
	MEMBER( adsSwayHorizScale ),
	MEMBER( adsSwayVertScale ),
	MEMBER( bRifleBullet ),
	MEMBER( armorPiercing ),
	MEMBER( bBoltAction ),
	MEMBER( aimDownSight ),
	MEMBER( bRechamberWhileAds ),
	MEMBER( adsViewErrorMin ),
	MEMBER( adsViewErrorMax ),
	MEMBER( bCookOffHold ),
	MEMBER( bClipOnly ),
	MEMBER( adsFireOnly ),
	MEMBER( cancelAutoHolsterWhenEmpty ),
	MEMBER( suppressAmmoReserveDisplay ),
	MEMBER( enhanced ),
	MEMBER( laserSightDuringNightvision ),
	MEMBER( killIcon ),
	MEMBER( killIconRatio ),
	MEMBER( flipKillIcon ),
	MEMBER( dpadIcon ),
	MEMBER( dpadIconRatio ),
	MEMBER( bNoPartialReload ),
	MEMBER( bSegmentedReload ),
	MEMBER( iReloadAmmoAdd ),
	MEMBER( iReloadStartAdd ),
	MEMBER( szAltWeaponName ),
	MEMBER( altWeaponIndex ),
	MEMBER( iDropAmmoMin ),
	MEMBER( iDropAmmoMax ),
	MEMBER( blocksProne ),
	MEMBER( silenced ),
	MEMBER( iExplosionRadius ),
	MEMBER( iExplosionRadiusMin ),
	MEMBER( iExplosionInnerDamage ),
	MEMBER( iExplosionOuterDamage ),
	MEMBER( damageConeAngle ),
	MEMBER( iProjectileSpeed ),
	MEMBER( iProjectileSpeedUp ),
	MEMBER( iProjectileSpeedForward ),
	MEMBER( iProjectileActivateDist ),
	MEMBER( projLifetime ),
	MEMBER( timeToAccelerate ),
	MEMBER( projectileCurvature ),
	MEMBER( projectileModel ),
	MEMBER( projExplosion ),
	MEMBER( projExplosionEffect ),
	MEMBER( projExplosionEffectForceNormalUp ),
	MEMBER( projDudEffect ),
	MEMBER( projExplosionSound ),
	MEMBER( projDudSound ),
	MEMBER( bProjImpactExplode ),
	MEMBER( stickiness ),
	MEMBER( hasDetonator ),
	MEMBER( timedDetonation ),
	MEMBER( rotate ),
	MEMBER( holdButtonToThrow ),
	MEMBER( freezeMovementWhenFiring ),
	MEMBER( lowAmmoWarningThreshold ),
	MEMBER( parallelBounce ),
	MEMBER( perpendicularBounce ),
	MEMBER( projTrailEffect ),
	MEMBER( vProjectileColor ),
	MEMBER( guidedMissileType ),
	MEMBER( maxSteeringAccel ),
	MEMBER( projIgnitionDelay ),
	MEMBER( projIgnitionEffect ),
	MEMBER( projIgnitionSound ),
	MEMBER( fAdsAimPitch ),
	MEMBER( fAdsCrosshairInFrac ),
	MEMBER( fAdsCrosshairOutFrac ),
	MEMBER( adsGunKickReducedKickBullets ),
	MEMBER( adsGunKickReducedKickPercent ),
	MEMBER( fAdsGunKickPitchMin ),
	MEMBER( fAdsGunKickPitchMax ),
	MEMBER( fAdsGunKickYawMin ),
	MEMBER( fAdsGunKickYawMax ),
	MEMBER( fAdsGunKickAccel ),
	MEMBER( fAdsGunKickSpeedMax ),
	MEMBER( fAdsGunKickSpeedDecay ),
	MEMBER( fAdsGunKickStaticDecay ),
	MEMBER( fAdsViewKickPitchMin ),
	MEMBER( fAdsViewKickPitchMax ),
	MEMBER( fAdsViewKickYawMin ),
	MEMBER( fAdsViewKickYawMax ),
	MEMBER( fAdsViewKickCenterSpeed ),
	MEMBER( fAdsViewScatterMin ),
	MEMBER( fAdsViewScatterMax ),
	MEMBER( fAdsSpread ),
	MEMBER( hipGunKickReducedKickBullets ),
	MEMBER( hipGunKickReducedKickPercent ),
	MEMBER( fHipGunKickPitchMin ),
	MEMBER( fHipGunKickPitchMax ),
	MEMBER( fHipGunKickYawMin ),
	MEMBER( fHipGunKickYawMax ),
	MEMBER( fHipGunKickAccel ),
	MEMBER( fHipGunKickSpeedMax ),
	MEMBER( fHipGunKickSpeedDecay ),
	MEMBER( fHipGunKickStaticDecay ),
	MEMBER( fHipViewKickPitchMin ),
	MEMBER( fHipViewKickPitchMax ),
	MEMBER( fHipViewKickYawMin ),
	MEMBER( fHipViewKickYawMax ),
	MEMBER( fHipViewKickCenterSpeed ),
	MEMBER( fHipViewScatterMin ),
	MEMBER( fHipViewScatterMax ),
	MEMBER( fightDist ),
	MEMBER( maxDist ),
	MEMBER( accuracyGraphName ),
	ARRAY( accuracyGraphKnots[WEAP_ACCURACY_AI_VS_AI], object.accuracyGraphKnotCount[WEAP_ACCURACY_AI_VS_AI] ),
	ARRAY( accuracyGraphKnots[WEAP_ACCURACY_AI_VS_PLAYER], object.accuracyGraphKnotCount[WEAP_ACCURACY_AI_VS_PLAYER] ),
	ARRAY( originalAccuracyGraphKnots[WEAP_ACCURACY_AI_VS_AI], object.accuracyGraphKnotCount[WEAP_ACCURACY_AI_VS_AI] ),
	ARRAY( originalAccuracyGraphKnots[WEAP_ACCURACY_AI_VS_PLAYER], object.accuracyGraphKnotCount[WEAP_ACCURACY_AI_VS_PLAYER] ),
	MEMBER( accuracyGraphKnotCount ),
	MEMBER( originalAccuracyGraphKnotCount ),
	MEMBER( iPositionReloadTransTime ),
	MEMBER( leftArc ),
	MEMBER( rightArc ),
	MEMBER( topArc ),
	MEMBER( bottomArc ),
	MEMBER( accuracy ),
	MEMBER( aiSpread ),
	MEMBER( playerSpread ),
	MEMBER( minTurnSpeed ),
	MEMBER( maxTurnSpeed ),
	MEMBER( pitchConvergenceTime ),
	MEMBER( yawConvergenceTime ),
	MEMBER( suppressTime ),
	MEMBER( maxRange ),
	MEMBER( fAnimHorRotateInc ),
	MEMBER( fPlayerPositionDist ),
	MEMBER( szUseHintString ),
	MEMBER( dropHintString ),
	MEMBER( iUseHintStringIndex ),
	MEMBER( dropHintStringIndex ),
	MEMBER( horizViewJitter ),
	MEMBER( vertViewJitter ),
	MEMBER( szScript ),
	MEMBER( fOOPosAnimLength ),
	MEMBER( minDamage ),
	MEMBER( minPlayerDamage ),
	MEMBER( fMaxDamageRange ),
	MEMBER( fMinDamageRange ),
	MEMBER( destabilizationRateTime ),
	MEMBER( destabilizationCurvatureMax ),
	MEMBER( destabilizeDistance ),
	MEMBER( locationDamageMultipliers ),
	MEMBER( fireRumble ),
	MEMBER( meleeImpactRumble ),
	MEMBER( adsDofStart ),
	MEMBER( adsDofEnd ),
};

MEMBERS( SndDriverGlobals )
{
	MEMBER( name ),
};

MEMBERS( FxSpawnDefLooping )
{
	MEMBER( intervalMsec ),
	MEMBER( count ),
};

MEMBERS( FxIntRange )
{
	MEMBER( base ),
	MEMBER( amplitude ),
};

MEMBERS( FxSpawnDefOneShot )
{
	MEMBER( count ),
};

MEMBERS( FxSpawnDef )
{
	WHEN( &OUTER( FxElemDef ) - OUTER( FxEffectDef ).elemDefs < OUTER( FxEffectDef ).elemDefCountLooping, MEMBER( looping ) ),
	OTHERWISE( MEMBER( oneShot ) ),
};

MEMBERS( FxFloatRange )
{
	MEMBER( base ),
	MEMBER( amplitude ),
};

MEMBERS( FxElemAtlas )
{
	MEMBER( behavior ),
	MEMBER( index ),
	MEMBER( fps ),
	MEMBER( loopCount ),
	MEMBER( colIndexBits ),
	MEMBER( rowIndexBits ),
	MEMBER( entryCount ),
};

MEMBERS( FxElemVec3Range )
{
	MEMBER( base ),
	MEMBER( amplitude ),
};

MEMBERS( FxElemVelStateInFrame )
{
	MEMBER( velocity ),
	MEMBER( totalDelta ),
};

MEMBERS( FxElemVelStateSample )
{
	MEMBER( local ),
	MEMBER( world ),
};

MEMBERS( FxElemVisualState )
{
	MEMBER( color ),
	MEMBER( rotationDelta ),
	MEMBER( rotationTotal ),
	MEMBER( size ),
	MEMBER( scale ),
};

MEMBERS( FxElemVisStateSample )
{
	MEMBER( base ),
	MEMBER( amplitude ),
};

MEMBERS( FxElemMarkVisuals )
{
	MEMBER( materials ),
};

MEMBERS( FxEffectDefRef )
{
	MEMBER( name ),
};

MEMBERS( FxElemVisuals )
{
	WHEN( OUTER( FxElemDef ).elemType == FX_ELEM_TYPE_MODEL, MEMBER( model ) ),
	WHEN( OUTER( FxElemDef ).elemType == FX_ELEM_TYPE_RUNNER, MEMBER( effectDef ) ),
	WHEN( OUTER( FxElemDef ).elemType == FX_ELEM_TYPE_SOUND, MEMBER( soundName ) ),
	WHEN( OUTER( FxElemDef ).elemType != FX_ELEM_TYPE_OMNI_LIGHT && OUTER( FxElemDef ).elemType != FX_ELEM_TYPE_SPOT_LIGHT, MEMBER( material ) ),
};

MEMBERS( FxElemDefVisuals )
{
	WHEN( OUTER( FxElemDef ).elemType == FX_ELEM_TYPE_DECAL, ARRAY( markArray, OUTER( FxElemDef ).visualCount ) ),
	WHEN( OUTER( FxElemDef ).visualCount <= 1, MEMBER( instance ) ),
	OTHERWISE( ARRAY( array, OUTER( FxElemDef ).visualCount ) ),
};

MEMBERS( FxTrailVertex )
{
	MEMBER( pos ),
	MEMBER( normal ),
	MEMBER( texCoord ),
};

MEMBERS( FxTrailDef )
{
	MEMBER( scrollTimeMsec ),
	MEMBER( repeatDist ),
	MEMBER( splitDist ),
	MEMBER( vertCount ),
	ARRAY( verts, object.vertCount ),
	MEMBER( indCount ),
	ARRAY( inds, object.indCount ),
};

MEMBERS( FxElemDef )
{
	MEMBER( flags ),
	MEMBER( spawn ),
	MEMBER( spawnRange ),
	MEMBER( fadeInRange ),
	MEMBER( fadeOutRange ),
	MEMBER( spawnFrustumCullRadius ),
	MEMBER( spawnDelayMsec ),
	MEMBER( lifeSpanMsec ),
	MEMBER( spawnOrigin ),
	MEMBER( spawnOffsetRadius ),
	MEMBER( spawnOffsetHeight ),
	MEMBER( spawnAngles ),
	MEMBER( angularVelocity ),
	MEMBER( initialRotation ),
	MEMBER( gravity ),
	MEMBER( reflectionFactor ),
	MEMBER( atlas ),
	MEMBER( elemType ),
	MEMBER( visualCount ),
	MEMBER( velIntervalCount ),
	MEMBER( visStateIntervalCount ),
	ARRAY( velSamples, object.velIntervalCount + 1 ),
	ARRAY( visSamples, object.visStateIntervalCount + 1 ),
	MEMBER( visuals ),
	MEMBER( collMins ),
	MEMBER( collMaxs ),
	MEMBER( effectOnImpact ),
	MEMBER( effectOnDeath ),
	MEMBER( effectEmitted ),
	MEMBER( emitDist ),
	MEMBER( emitDistVariance ),
	MEMBER( trailDef ),
	MEMBER( sortOrder ),
	MEMBER( lightingFrac ),
	MEMBER( useItemClip ),
	MEMBER( unused ),
};

MEMBERS( FxEffectDef )
{
	MEMBER( name ),
	MEMBER( flags ),
	MEMBER( totalSize ),
	MEMBER( msecLoopingLife ),
	MEMBER( elemDefCountLooping ),
	MEMBER( elemDefCountOneShot ),
	MEMBER( elemDefCountEmission ),
	ARRAY( elemDefs, object.elemDefCountLooping + object.elemDefCountOneShot + object.elemDefCountEmission ),
};

MEMBERS( FxImpactEntry )
{
	MEMBER( nonflesh ),
	MEMBER( flesh ),
};

MEMBERS( FxImpactTable )
{
	MEMBER( name ),
	ARRAY( table, 12 ),
};

MEMBERS( RawFile )
{
	MEMBER( name ),
	MEMBER( len ),
	ARRAY( buffer, object.len + 1 ),
};

MEMBERS( StringTable )
{
	MEMBER( name ),
	MEMBER( columnCount ),
	MEMBER( rowCount ),
	ARRAY( values, object.columnCount * object.rowCount ),
};
