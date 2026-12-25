/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#ifndef ZONE_COMPARE_H
#define ZONE_COMPARE_H

#include "compare_report.h"

CompareReport CompareZones( const LoadedZone &a, const LoadedZone &b, const std::array< bool, ASSET_TYPE_COUNT > &types, const CompareOptions &options );

#endif
