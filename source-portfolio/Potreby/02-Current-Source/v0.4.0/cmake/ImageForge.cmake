# Optional asset-generation target using the local Reaper ImageForge service.
# Configure only when a fighter, local model id and prompt have been supplied.
set(POTREBY_IMAGEFORGE_API_URL "http://127.0.0.1:8765" CACHE STRING "Local Reaper ImageForge endpoint")
set(POTREBY_IMAGEFORGE_MODEL "" CACHE STRING "Installed ImageForge model id")
set(POTREBY_IMAGEFORGE_FIGHTER "" CACHE STRING "Stable Potreby fighter id")
set(POTREBY_IMAGEFORGE_PROMPT "" CACHE STRING "Fighter art prompt")
set(POTREBY_IMAGEFORGE_WIDTH "1024" CACHE STRING "Generated image width")
set(POTREBY_IMAGEFORGE_HEIGHT "1024" CACHE STRING "Generated image height")
set(POTREBY_IMAGEFORGE_STEPS "32" CACHE STRING "Diffusion inference steps")
set(POTREBY_IMAGEFORGE_IMAGES "1" CACHE STRING "Number of candidate images (1-8)")

if(POTREBY_IMAGEFORGE_MODEL AND POTREBY_IMAGEFORGE_FIGHTER AND POTREBY_IMAGEFORGE_PROMPT)
    set(POTREBY_IMAGEFORGE_SCRIPT
        "${CMAKE_CURRENT_LIST_DIR}/../../../tools/generate_fighter_art.py")
    if(NOT EXISTS "${POTREBY_IMAGEFORGE_SCRIPT}")
        message(FATAL_ERROR "Potreby ImageForge script not found: ${POTREBY_IMAGEFORGE_SCRIPT}")
    endif()
    add_custom_target(potreby-generate-fighter-art
        COMMAND "${Python3_EXECUTABLE}" "${POTREBY_IMAGEFORGE_SCRIPT}"
            --api "${POTREBY_IMAGEFORGE_API_URL}"
            --model "${POTREBY_IMAGEFORGE_MODEL}"
            --fighter "${POTREBY_IMAGEFORGE_FIGHTER}"
            --prompt "${POTREBY_IMAGEFORGE_PROMPT}"
            --width "${POTREBY_IMAGEFORGE_WIDTH}"
            --height "${POTREBY_IMAGEFORGE_HEIGHT}"
            --steps "${POTREBY_IMAGEFORGE_STEPS}"
            --images "${POTREBY_IMAGEFORGE_IMAGES}"
            --output-dir "${CMAKE_BINARY_DIR}/generated/fighters"
        WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
        COMMENT "Generating fighter concept art through local Reaper ImageForge"
        VERBATIM)
endif()
