# miniz 11.3.2 (github.com/richgel999/miniz, MIT, see LICENSE). Unmodified
# upstream sources, taken from Topaz; used by BackupArchive for backup ZIPs.
enable_language(C)
add_library(miniz STATIC miniz.c miniz.h)
target_include_directories(miniz SYSTEM PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
# Archives are read/written through Qt file callbacks (Unicode-safe paths);
# miniz's own fopen() based functions are not compiled in.
target_compile_definitions(miniz PUBLIC MINIZ_NO_STDIO MINIZ_NO_TIME)
set_target_properties(miniz PROPERTIES POSITION_INDEPENDENT_CODE ON)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(miniz PRIVATE -w)   # third-party code: no warnings
endif()
