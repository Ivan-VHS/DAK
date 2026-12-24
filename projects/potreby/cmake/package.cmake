find_package(Python3 COMPONENTS Interpreter REQUIRED)
foreach(required_var IN ITEMS LIBRARY HYR_ENGINE_LIBRARY STAGING_DIR OUTPUT_DIR APP_MANIFEST ASSET_MANIFEST ROSTER ROUND_PROFILE ROUND_PROFILE_SCHEMA HYR_ADAPTER_PROFILE HYR_ADAPTER_SCHEMA HYR_LICENSE HYR_PROVENANCE)
    if(NOT DEFINED ${required_var})
        message(FATAL_ERROR "Missing Potreby package variable: ${required_var}")
    endif()
endforeach()
foreach(input IN ITEMS "${LIBRARY}" "${HYR_ENGINE_LIBRARY}" "${APP_MANIFEST}" "${ASSET_MANIFEST}" "${ROSTER}" "${ROUND_PROFILE}" "${ROUND_PROFILE_SCHEMA}" "${HYR_ADAPTER_PROFILE}" "${HYR_ADAPTER_SCHEMA}" "${HYR_LICENSE}" "${HYR_PROVENANCE}")
    if(NOT EXISTS "${input}")
        message(FATAL_ERROR "Missing Potreby package input: ${input}")
    endif()
endforeach()
file(REMOVE_RECURSE "${STAGING_DIR}")
file(MAKE_DIRECTORY "${STAGING_DIR}/lib" "${STAGING_DIR}/metadata" "${STAGING_DIR}/metadata/third_party/hope_you_rise" "${OUTPUT_DIR}")
file(COPY "${LIBRARY}" "${HYR_ENGINE_LIBRARY}" DESTINATION "${STAGING_DIR}/lib")
file(COPY "${APP_MANIFEST}" "${ASSET_MANIFEST}" "${ROSTER}" "${ROUND_PROFILE}" "${ROUND_PROFILE_SCHEMA}" "${HYR_ADAPTER_PROFILE}" "${HYR_ADAPTER_SCHEMA}" DESTINATION "${STAGING_DIR}/metadata")
file(COPY "${HYR_LICENSE}" "${HYR_PROVENANCE}" DESTINATION "${STAGING_DIR}/metadata/third_party/hope_you_rise")

get_filename_component(POTREBY_ROOT "${APP_MANIFEST}" DIRECTORY)
get_filename_component(POTREBY_ROOT "${POTREBY_ROOT}" DIRECTORY)
file(COPY "${POTREBY_ROOT}/assets/fighters/" DESTINATION "${STAGING_DIR}/assets/fighters")
set(POTREBY_NATIVE_FIGHTER_ASSETS "${POTREBY_ROOT}/unpacked-source-v0.5.0/assets/fighters")
file(COPY
    "${POTREBY_NATIVE_FIGHTER_ASSETS}/fighter-fullbody-index.v1.json"
    DESTINATION "${STAGING_DIR}/assets/fighters")
execute_process(
    COMMAND "${Python3_EXECUTABLE}"
            "${POTREBY_ROOT}/unpacked-source-v0.5.0/tools/rasterize_fighter_atlas.py"
            --svg-dir "${POTREBY_ROOT}/assets/fighters"
            --roster "${POTREBY_ROOT}/unpacked-source-v0.5.0/data/fighters.v1.json"
            --output "${STAGING_DIR}/assets/fighters/fighter-sprite-atlas-1.png"
    RESULT_VARIABLE atlas_result
    ERROR_VARIABLE atlas_error
)
if(NOT atlas_result EQUAL 0)
    message(FATAL_ERROR "Potreby fighter atlas generation failed: ${atlas_error}")
endif()
file(COPY "${POTREBY_ROOT}/data/arsenal.v1.json" DESTINATION "${STAGING_DIR}/metadata")
set(package_file "${OUTPUT_DIR}/Potreby-v1.pak")
execute_process(
    COMMAND "${CMAKE_COMMAND}" -E tar cf "${package_file}" --format=zip .
    WORKING_DIRECTORY "${STAGING_DIR}"
    RESULT_VARIABLE pack_result
    ERROR_VARIABLE pack_error
)
if(NOT pack_result EQUAL 0)
    message(FATAL_ERROR "Potreby package creation failed: ${pack_error}")
endif()
file(SHA256 "${package_file}" package_sha256)
file(WRITE "${package_file}.sha256" "${package_sha256}  Potreby-v1.pak\n")
message(STATUS "Potreby package SHA-256: ${package_sha256}")
