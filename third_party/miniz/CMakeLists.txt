# miniz 3.1.2 (MIT, see LICENSE): reads the zips themes and plugins are
# downloaded as (app/Catalog.cpp); Qt has no public zip reader. The release's
# amalgamated miniz.c and miniz.h, unchanged. Built as a static library, for
# reading only: no zip writing, no stdio, and none of zlib's names, which
# would clash with the system zlib that Qt and FFmpeg link.
enable_language(C)
add_library(musica_miniz STATIC miniz.c)
target_include_directories(musica_miniz PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_compile_definitions(musica_miniz PUBLIC
    MINIZ_NO_ZLIB_COMPATIBLE_NAMES
    MINIZ_NO_ARCHIVE_WRITING_APIS
    MINIZ_NO_STDIO
    MINIZ_NO_TIME
)
set_target_properties(musica_miniz PROPERTIES POSITION_INDEPENDENT_CODE ON)
if(MSVC)
    target_compile_definitions(musica_miniz PRIVATE _CRT_SECURE_NO_WARNINGS)
endif()
