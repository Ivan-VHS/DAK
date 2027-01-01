add_library(pytyliki_physics2d STATIC
    src/physics2d.c
    include/pytyliki/physics2d.h
)

target_include_directories(pytyliki_physics2d
    PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include
)
target_compile_features(pytyliki_physics2d PUBLIC c_std_11)
set_target_properties(pytyliki_physics2d PROPERTIES
    C_STANDARD 11
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
    POSITION_INDEPENDENT_CODE ON
)

include(CTest)
if(BUILD_TESTING)
    add_executable(test_pytyliki_physics2d tests/test_physics2d.c)
    target_link_libraries(test_pytyliki_physics2d PRIVATE pytyliki_physics2d)
    target_compile_features(test_pytyliki_physics2d PRIVATE c_std_11)
    add_test(NAME pytyliki_physics2d_contracts COMMAND test_pytyliki_physics2d)
endif()
