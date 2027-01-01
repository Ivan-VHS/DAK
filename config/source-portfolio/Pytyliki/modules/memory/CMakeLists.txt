add_library(pytyliki_memory STATIC
    src/memory.c
    include/pytyliki/memory.h
)

target_include_directories(pytyliki_memory
    PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_compile_features(pytyliki_memory PUBLIC c_std_11)
set_target_properties(pytyliki_memory PROPERTIES
    C_STANDARD 11
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
    POSITION_INDEPENDENT_CODE ON
)
