#ifndef DAK_REAPER_QUANTUM_SIMULATOR_H
#define DAK_REAPER_QUANTUM_SIMULATOR_H
#include <stddef.h>
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
#define DAK_QUANTUM_ABI_VERSION 1U
#define DAK_QUANTUM_MAX_QUBITS 10U
#define DAK_QUANTUM_NORM_TOLERANCE 1.0e-9

typedef enum {
    DAK_QUANTUM_OK = 0,
    DAK_QUANTUM_INVALID_ARGUMENT,
    DAK_QUANTUM_CAPACITY,
    DAK_QUANTUM_INVALID_STATE,
    DAK_QUANTUM_NON_UNITARY_GATE
} DakQuantumStatus;

typedef struct {
    double real;
    double imaginary;
} DakComplex64;

typedef struct {
    DakComplex64 *amplitudes;
    size_t capacity;
    size_t amplitude_count;
    uint32_t qubit_count;
} DakQuantumState;

/* State-vector storage is caller-owned; no allocation or hidden RNG is used. */
DakQuantumStatus dak_quantum_state_init(
    DakQuantumState *state, DakComplex64 *storage, size_t capacity,
    uint32_t qubit_count, size_t basis_state
);
DakQuantumStatus dak_quantum_state_validate(const DakQuantumState *state);

/* Matrix is row-major [[u00,u01],[u10,u11]] and must be unitary. */
DakQuantumStatus dak_quantum_apply_single_qubit(
    DakQuantumState *state, uint32_t qubit_index, const DakComplex64 matrix[4]
);
DakQuantumStatus dak_quantum_hadamard(DakQuantumState *state, uint32_t qubit_index);
DakQuantumStatus dak_quantum_cnot(
    DakQuantumState *state, uint32_t control_qubit, uint32_t target_qubit
);

/* sample is a caller-supplied deterministic value in [0,1). */
DakQuantumStatus dak_quantum_measure(
    DakQuantumState *state, uint32_t qubit_index, double sample, uint8_t *outcome
);
DakQuantumStatus dak_quantum_probability(
    const DakQuantumState *state, uint32_t qubit_index, uint8_t outcome, double *probability
);
const char *dak_quantum_status_name(DakQuantumStatus status);

#ifdef __cplusplus
}
#endif
#endif
