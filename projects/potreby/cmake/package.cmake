foreach(required_var IN ITEMS LIBRARY HYR_ENGINE_LIBRARY STAGING_DIR OUTPUT_DIR APP_MANIFEST ASSET_MANIFEST ROSTER ROUND_PROFILE ROUND_PROFILE_SCHEMA HYR_ADAPTER_PROFILE HYR_ADAPTER_SCHEMA HYR_LICENSE HYR_PROVENANCE AUDIO_PROFILE AUDIO_BANK FIGHTER_SPRITE_INDEX FIGHTER_ATLAS_1)
    if(NOT DEFINED ${required_var})
        message(FATAL_ERROR "Missing Potreby package variable: ${required_var}")
    endif()
endforeach()
foreach(input IN ITEMS "${LIBRARY}" "${HYR_ENGINE_LIBRARY}" "${APP_MANIFEST}" "${ASSET_MANIFEST}" "${ROSTER}" "${ROUND_PROFILE}" "${ROUND_PROFILE_SCHEMA}" "${HYR_ADAPTER_PROFILE}" "${HYR_ADAPTER_SCHEMA}" "${HYR_LICENSE}" "${HYR_PROVENANCE}" "${AUDIO_PROFILE}" "${AUDIO_BANK}" "${FIGHTER_SPRITE_INDEX}" "${FIGHTER_ATLAS_1}")
    if(NOT EXISTS "${input}")
        message(FATAL_ERROR "Missing Potreby package input: ${input}")
    endif()
endforeach()
file(READ "${FIGHTER_SPRITE_INDEX}" fighter_sprite_index_json)
string(JSON expected_fighter_atlas_sha256 ERROR_VARIABLE fighter_index_error
    GET "${fighter_sprite_index_json}" atlases 0 sha256)
file(SHA256 "${FIGHTER_ATLAS_1}" actual_fighter_atlas_sha256)
if(fighter_index_error OR
   NOT actual_fighter_atlas_sha256 STREQUAL expected_fighter_atlas_sha256)
    message(FATAL_ERROR "Potreby fighter atlas SHA-256 does not match fighter-sprite-index.v1.json")
endif()

file(REMOVE_RECURSE "${STAGING_DIR}")
file(MAKE_DIRECTORY "${STAGING_DIR}/lib" "${STAGING_DIR}/metadata" "${STAGING_DIR}/metadata/third_party/hope_you_rise" "${STAGING_DIR}/assets/fighters" "${OUTPUT_DIR}")
file(COPY "${LIBRARY}" "${HYR_ENGINE_LIBRARY}" DESTINATION "${STAGING_DIR}/lib")
file(COPY "${APP_MANIFEST}" "${ASSET_MANIFEST}" "${ROSTER}" "${ROUND_PROFILE}" "${ROUND_PROFILE_SCHEMA}" "${HYR_ADAPTER_PROFILE}" "${HYR_ADAPTER_SCHEMA}" "${AUDIO_PROFILE}" DESTINATION "${STAGING_DIR}/metadata")
file(COPY "${VOICE_BANK}" "${EFFECT_BANK}" DESTINATION "${STAGING_DIR}/assets/audio")
file(COPY "${HYR_LICENSE}" "${HYR_PROVENANCE}" DESTINATION "${STAGING_DIR}/metadata/third_party/hope_you_rise")
file(COPY "${FIGHTER_SPRITE_INDEX}" DESTINATION "${STAGING_DIR}/assets/fighters")
file(COPY "${FIGHTER_ATLAS_1}" DESTINATION "${STAGING_DIR}/assets/fighters")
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
