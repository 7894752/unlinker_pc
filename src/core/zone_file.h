/*
===========================================================================
unlinker_pc (Call of Duty 4 / Call of Duty: World at War)
===========================================================================
*/

#ifndef ZONE_FILE_H
#define ZONE_FILE_H

#include "engine.h"

#include <cstdint>
#include <filesystem>
#include <stdexcept>
#include <vector>

// Something is wrong with a fastfile
struct DB_LoadError : public std::runtime_error
{
	using std::runtime_error::runtime_error;
};

[[noreturn]] void DB_Fail( const char *format, ... );

// A fastfile: a signature, a version, and packed the sizes of the zone and its data
struct ZoneFile
{
	uint64_t fileSize = 0;
	uint32_t version = 0;
	XFile header = {};
	std::vector< uint8_t > data;
};

ZoneFile DB_ReadZoneFile( const std::filesystem::path &path );

#endif
