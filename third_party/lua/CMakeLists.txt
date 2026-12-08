# Lua 5.4.9 (MIT, see LICENSE), the language of Musica's plugins
# (docs/steps/13-plugins.md). The library sources from lua.org, unchanged;
# the standalone `lua` and `luac` programs are left out. Built as a static
# library so every OS runs the same Lua, without a system package.
#
# Compiled as C++, which Lua supports: its errors are then C++ exceptions
# instead of longjmp, so they unwind through Musica's C++ functions (Qt
# objects included) safely. Include lua.h, lauxlib.h and lualib.h directly,
# not lua.hpp (whose extern "C" is for a Lua built as C).
set(MUSICA_LUA_SOURCES
    src/lapi.c src/lauxlib.c src/lbaselib.c src/lcode.c src/lcorolib.c
    src/lctype.c src/ldblib.c src/ldebug.c src/ldo.c src/ldump.c src/lfunc.c
    src/lgc.c src/linit.c src/liolib.c src/llex.c src/lmathlib.c src/lmem.c
    src/loadlib.c src/lobject.c src/lopcodes.c src/loslib.c src/lparser.c
    src/lstate.c src/lstring.c src/lstrlib.c src/ltable.c src/ltablib.c
    src/ltm.c src/lundump.c src/lutf8lib.c src/lvm.c src/lzio.c
)
set_source_files_properties(${MUSICA_LUA_SOURCES} PROPERTIES LANGUAGE CXX)
add_library(musica_lua STATIC ${MUSICA_LUA_SOURCES})
target_include_directories(musica_lua PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)
if(UNIX)
    # POSIX bits of os and io (mkstemp, popen); plugins never get those
    # libraries, but the sources still compile them.
    target_compile_definitions(musica_lua PRIVATE LUA_USE_POSIX)
    target_link_libraries(musica_lua PRIVATE m)
endif()
if(MSVC)
    target_compile_definitions(musica_lua PRIVATE _CRT_SECURE_NO_WARNINGS)
endif()
