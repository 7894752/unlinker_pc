/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#ifndef XMODEL_PARTS_H
#define XMODEL_PARTS_H

#include "binary_util.h"

#include <string_view>

struct XModel;
class DumpContext;

// A file of xmodelparts: the bones of a model.
class XModelPartsFile
{
public:
	// makes the content, false when the bones are damaged
	bool Make( const XModel &model, const DumpContext &context );
	std::string_view Content() const { return m_out.Content(); }
	bool Write( std::string_view partsName, DumpContext &context ) const;

private:
	BinaryWriter m_out;
	bool m_sameRotations = true;	// the linker makes the same values of the file
	bool m_samePositions = true;
};

#endif
