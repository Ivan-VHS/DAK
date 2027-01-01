set(policy_file "\${CMAKE_CURRENT_LIST_DIR}/../config/generation-provider-policy.v1.json")
if(NOT EXISTS "\${policy_file}")
    message(FATAL_ERROR "Generation provider policy is missing: \${policy_file}")
endif()

file(READ "\${policy_file}" policy_json)
string(JSON schema_id ERROR_VARIABLE json_error GET "\${policy_json}" schema)
if(json_error OR NOT schema_id STREQUAL "ventusample.generation-provider-policy.v1")
    message(FATAL_ERROR "Generation provider policy schema is invalid: \${json_error}")
endif()

foreach(field IN ITEMS
        remote_generation_enabled
        remote_model_inference_enabled
        remote_music_generation_enabled
        remote_sound_effect_generation_enabled
        credit_billed_requests_enabled
        network_fallback_enabled)
    string(JSON value ERROR_VARIABLE json_error GET "\${policy_json}" "\${field}")
    if(json_error OR NOT value STREQUAL "OFF")
        message(FATAL_ERROR "Generation policy must keep \${field}=false; got '\${value}' (\${json_error})")
    endif()
endforeach()

string(JSON mode GET "\${policy_json}" mode)
string(JSON backend GET "\${policy_json}" default_backend)
string(JSON local_enabled GET "\${policy_json}" local_procedural_generation_enabled)
string(JSON unknown_policy GET "\${policy_json}" unknown_provider_policy)
string(JSON remote_count LENGTH "\${policy_json}" allowed_remote_providers)

if(NOT mode STREQUAL "local_only")
    message(FATAL_ERROR "Generation policy mode must be local_only.")
endif()
if(NOT backend STREQUAL "local_procedural" OR NOT local_enabled STREQUAL "ON")
    message(FATAL_ERROR "Local procedural generation must remain enabled.")
endif()
if(NOT unknown_policy STREQUAL "deny" OR NOT remote_count EQUAL 0)
    message(FATAL_ERROR "Unknown and remote providers must be denied.")
endif()

message(STATUS "VentuSample generation provider policy: LOCAL ONLY; paid/remote providers disabled")
