cmake_minimum_required( VERSION 3.20 )
project( unlinker_pc LANGUAGES C CXX )

# The structures of a fastfile are read as they are in memory, so pointers must have 32 bits. The angles of a map need the x87
# instruction that linker_pc uses, which only the inline assembler of the x86 compiler can write.
if( NOT MSVC OR NOT CMAKE_SIZEOF_VOID_P EQUAL 4 )
	message( FATAL_ERROR "unlinker_pc needs Visual C++ for x86: cmake -A Win32" )
endif()

set( CMAKE_CXX_STANDARD 20 )
set( CMAKE_CXX_STANDARD_REQUIRED ON )
set( CMAKE_CXX_EXTENSIONS OFF )
set( CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>" )
if( NOT CMAKE_CONFIGURATION_TYPES AND NOT CMAKE_BUILD_TYPE )
	set( CMAKE_BUILD_TYPE Release )
endif()

file( GLOB ZLIB_SOURCES CONFIGURE_DEPENDS src/zlib/*.c )
add_library( zlib STATIC ${ZLIB_SOURCES} )
target_include_directories( zlib PUBLIC src/zlib )
target_compile_options( zlib PRIVATE /W0 )

file( GLOB COMMON_SOURCES CONFIGURE_DEPENDS src/core/*.cpp src/dump/*.cpp )
foreach( game cod4 cod5 )
	file( GLOB GAME_SOURCES CONFIGURE_DEPENDS src/${game}/*.cpp src/${game}/load/*.cpp )
	string( TOUPPER ${game} GAME )
	add_executable( unlinker_${game} ${COMMON_SOURCES} ${GAME_SOURCES} )
	target_compile_definitions( unlinker_${game} PRIVATE GAME_${GAME} NOMINMAX WIN32_LEAN_AND_MEAN _CRT_SECURE_NO_WARNINGS )
	target_include_directories( unlinker_${game} PRIVATE src src/${game}/engine src/${game} )
	target_compile_options( unlinker_${game} PRIVATE /W3 /MP )
	target_link_options( unlinker_${game} PRIVATE /LARGEADDRESSAWARE )
	target_link_libraries( unlinker_${game} PRIVATE zlib )
endforeach()
