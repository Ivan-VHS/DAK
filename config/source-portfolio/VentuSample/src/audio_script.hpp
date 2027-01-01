#pragma once

#include "quantum_audio.hpp"
#include "audio_workstation.hpp"

#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

namespace ventu {

inline constexpr std::size_t kAudioScriptMaxSourceBytes = 64u * 1024u;
inline constexpr std::size_t kAudioScriptMaxTokens = 4096u;
inline constexpr std::size_t kAudioScriptMaxSteps = 512u;

struct AudioScriptDiagnostic {
    std::string code;
    std::string message;
    std::size_t offset{0u};
    std::size_t line{1u};
    std::size_t column{1u};
};

struct AudioScriptProgram {
    std::string name;
    std::vector<QuantumAudioChainStep> chain; // Quantum v1 compatibility view.
    std::vector<AudioWorkstationStep> workstationChain;
};

/* Compile a bounded .vas document into a validated, offline DSP-chain plan.
 * This function does not process audio or access files/devices. */
bool compileAudioScript(std::string_view source,
                        AudioScriptProgram& output,
                        AudioScriptDiagnostic& diagnostic);

/* Apply a compiled plan through the transactional, offline Quantum Audio API. */
QuantumAudioChainReport executeAudioScript(const AudioScriptProgram& program,
                                            AudioBuffer& audio);

// Unified .vas execution path. Supports namespaced Quantum, Audio Suite and
// Live Humanizer modules in one chain while preserving executeAudioScript().
AudioWorkstationReport executeUnifiedAudioScript(const AudioScriptProgram& program,
                                                  AudioBuffer& audio,
                                                  const AudioWorkstationOptions& options = {});

} // namespace ventu
