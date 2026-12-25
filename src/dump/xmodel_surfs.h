/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#ifndef XMODEL_SURFS_H
#define XMODEL_SURFS_H

#include "binary_util.h"

#include <string_view>

struct GfxPackedVertex;
struct XModel;
struct XSurface;
class DumpContext;

// A file of xmodelsurfs: the surfaces of one LOD of a model.
class XModelSurfsFile
{
public:
	// makes the content, false when the surfaces are damaged
	bool Make( const XModel &model, int lod );
	std::string_view Content() const { return m_out.Content(); }
	bool Write( std::string_view surfsName, DumpContext &context ) const;

private:
	bool WriteSurface( const XSurface &surf );
	void WriteVertex( const GfxPackedVertex &vert );

	BinaryWriter m_out;
	bool m_isExact = true;			// the linker makes the same values of the file
	bool m_keepsOrder = true;
};

#endif
