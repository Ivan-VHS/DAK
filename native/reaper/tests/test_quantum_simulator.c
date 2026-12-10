#include "dak/reaper/quantum_simulator.h"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <math.h>
#include <stdio.h>

static void test_basis_hadamard_and_probability(void) {
    DakQuantumState state; DakComplex64 amplitudes[4];
    assert(dak_quantum_state_init(&state,amplitudes,4U,2U,0U)==DAK_QUANTUM_OK);
    assert(dak_quantum_state_validate(&state)==DAK_QUANTUM_OK);
    assert(dak_quantum_hadamard(&state,0U)==DAK_QUANTUM_OK);
    double probability=0.0;
    assert(dak_quantum_probability(&state,0U,0U,&probability)==DAK_QUANTUM_OK);
    assert(fabs(probability-0.5)<1.0e-9);
    assert(dak_quantum_probability(&state,0U,1U,&probability)==DAK_QUANTUM_OK);
    assert(fabs(probability-0.5)<1.0e-9);
}

static void test_bell_entanglement_and_deterministic_measurement(void) {
    DakQuantumState state; DakComplex64 amplitudes[4]; uint8_t outcome=9U;
    assert(dak_quantum_state_init(&state,amplitudes,4U,2U,0U)==DAK_QUANTUM_OK);
    assert(dak_quantum_hadamard(&state,0U)==DAK_QUANTUM_OK);
    assert(dak_quantum_cnot(&state,0U,1U)==DAK_QUANTUM_OK);
    double linked_probability=0.0;
    assert(dak_quantum_probability(&state,1U,1U,&linked_probability)==DAK_QUANTUM_OK);
    assert(fabs(linked_probability-0.5)<1.0e-9);
    assert(fabs(amplitudes[0].real-0.7071067811865475)<1.0e-9);
    assert(fabs(amplitudes[3].real-0.7071067811865475)<1.0e-9);
    assert(fabs(amplitudes[1].real)<1.0e-9 && fabs(amplitudes[2].real)<1.0e-9);
    assert(dak_quantum_measure(&state,0U,0.1,&outcome)==DAK_QUANTUM_OK);
    assert(outcome==0U && fabs(amplitudes[0].real-1.0)<1.0e-9);
    assert(fabs(amplitudes[3].real)<1.0e-9);
    assert(dak_quantum_state_validate(&state)==DAK_QUANTUM_OK);

    assert(dak_quantum_state_init(&state,amplitudes,4U,2U,0U)==DAK_QUANTUM_OK);
    assert(dak_quantum_hadamard(&state,0U)==DAK_QUANTUM_OK);
    assert(dak_quantum_cnot(&state,0U,1U)==DAK_QUANTUM_OK);
    assert(dak_quantum_measure(&state,0U,0.9,&outcome)==DAK_QUANTUM_OK);
    assert(outcome==1U && fabs(amplitudes[3].real-1.0)<1.0e-9);
    assert(fabs(amplitudes[0].real)<1.0e-9);
}

static void test_gate_and_state_validation(void) {
    DakQuantumState state; DakComplex64 amplitudes[2];
    const DakComplex64 invalid_gate[4]={{1.0,0.0},{0.0,0.0},{0.0,0.0},{0.0,0.0}};
    assert(dak_quantum_state_init(&state,amplitudes,2U,1U,0U)==DAK_QUANTUM_OK);
    assert(dak_quantum_apply_single_qubit(&state,0U,invalid_gate)==DAK_QUANTUM_NON_UNITARY_GATE);
    assert(amplitudes[0].real==1.0 && amplitudes[1].real==0.0);
    assert(dak_quantum_hadamard(&state,1U)==DAK_QUANTUM_INVALID_ARGUMENT);
    assert(dak_quantum_measure(&state,0U,1.0,(uint8_t[1]){0})==DAK_QUANTUM_INVALID_ARGUMENT);
    assert(dak_quantum_measure(&state,0U,-0.1,(uint8_t[1]){0})==DAK_QUANTUM_INVALID_ARGUMENT);
    amplitudes[0].real=2.0;
    assert(dak_quantum_state_validate(&state)==DAK_QUANTUM_INVALID_STATE);
}

static void test_capacity_and_basis_validation(void) {
    DakQuantumState state; DakComplex64 amplitudes[4];
    assert(dak_quantum_state_init(&state,amplitudes,3U,2U,0U)==DAK_QUANTUM_CAPACITY);
    assert(dak_quantum_state_init(&state,amplitudes,4U,2U,4U)==DAK_QUANTUM_INVALID_ARGUMENT);
    assert(dak_quantum_state_init(&state,amplitudes,4U,2U,2U)==DAK_QUANTUM_OK);
    assert(amplitudes[2].real==1.0 && amplitudes[0].real==0.0);
    assert(dak_quantum_state_init(&state,amplitudes,4U,DAK_QUANTUM_MAX_QUBITS+1U,0U)==DAK_QUANTUM_INVALID_ARGUMENT);
}

int main(void) {
    test_basis_hadamard_and_probability();
    test_bell_entanglement_and_deterministic_measurement();
    test_gate_and_state_validation();
    test_capacity_and_basis_validation();
    puts("DAK quantum simulator tests passed");
    return 0;
}
