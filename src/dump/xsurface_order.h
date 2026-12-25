/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#ifndef XSURFACE_ORDER_H
#define XSURFACE_ORDER_H

#include <cstdint>
#include <vector>

/*
The World at War linker changes the order of the triangles and vertices of a surface that hangs on a single bone. This function finds
vertex numbers for the xmodelsurfs file with which the linker leaves the triangles in the order of the fastfile and numbers the
vertices as in the fastfile: vertex v of the fastfile becomes vertex fileNumber[v] of the file.

Returns false if no numbers were found.
*/
bool FindXSurfaceVertexNumbers( const uint16_t *triIndices, int triCount, int vertCount, std::vector< uint16_t > &fileNumber );

#endif
