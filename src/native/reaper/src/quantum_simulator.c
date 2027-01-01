#include "dak/reaper/quantum_simulator.h"
#include <math.h>
#include <stdint.h>

static double norm_squared(DakComplex64 value) {
    return value.real * value.real + value.imaginary * value.imaginary;
}
static DakComplex64 complex_add(DakComplex64 a, DakComplex64 b) {
    DakComplex64 result = {a.real + b.real, a.imaginary + b.imaginary};
    return result;
}
static DakComplex64 complex_multiply(DakComplex64 a, DakComplex64 b) {
    DakComplex64 result = {
        a.real * b.real - a.imaginary * b.imaginary,
        a.real * b.imaginary + a.imaginary * b.real
    };
    return result;
}
static int complex_finite(DakComplex64 value) {
    return isfinite(value.real) && isfinite(value.imaginary);
}
static int gate_unitary(const DakComplex64 matrix[4]) {
    for (size_t i = 0U; i < 4U; ++i)
        if (!complex_finite(matrix[i])) return 0;
    const DakComplex64 a=matrix[0], b=matrix[1], c=matrix[2], d=matrix[3];
    const double n0=norm_squared(a)+norm_squared(c);
    const double n1=norm_squared(b)+norm_squared(d);
    const double cross_re=a.real*b.real+a.imaginary*b.imaginary+c.real*d.real+c.imaginary*d.imaginary;
    const double cross_im=a.real*b.imaginary-a.imaginary*b.real+c.real*d.imaginary-c.imaginary*d.real;
    return fabs(n0-1.0)<=DAK_QUANTUM_NORM_TOLERANCE &&
           fabs(n1-1.0)<=DAK_QUANTUM_NORM_TOLERANCE &&
           fabs(cross_re)<=DAK_QUANTUM_NORM_TOLERANCE &&
           fabs(cross_im)<=DAK_QUANTUM_NORM_TOLERANCE;
}

DakQuantumStatus dak_quantum_state_init(DakQuantumState *state, DakComplex64 *storage,
    size_t capacity, uint32_t qubit_count, size_t basis_state) {
    if (state == NULL || storage == NULL || qubit_count == 0U ||
        qubit_count > DAK_QUANTUM_MAX_QUBITS) return DAK_QUANTUM_INVALID_ARGUMENT;
    const size_t required=(size_t)1U<<qubit_count;
    if (capacity<required) return DAK_QUANTUM_CAPACITY;
    if (basis_state>=required) return DAK_QUANTUM_INVALID_ARGUMENT;
    state->amplitudes=storage; state->capacity=capacity;
    state->amplitude_count=required; state->qubit_count=qubit_count;
    for (size_t i=0U;i<required;++i) { storage[i].real=0.0; storage[i].imaginary=0.0; }
    storage[basis_state].real=1.0;
    return DAK_QUANTUM_OK;
}

DakQuantumStatus dak_quantum_state_validate(const DakQuantumState *state) {
    if (state==NULL || state->amplitudes==NULL || state->qubit_count==0U ||
        state->qubit_count>DAK_QUANTUM_MAX_QUBITS) return DAK_QUANTUM_INVALID_ARGUMENT;
    const size_t required=(size_t)1U<<state->qubit_count;
    if (state->amplitude_count!=required || state->capacity<required) return DAK_QUANTUM_CAPACITY;
    double norm=0.0;
    for (size_t i=0U;i<required;++i) {
        const DakComplex64 value=state->amplitudes[i];
        if (!complex_finite(value)) return DAK_QUANTUM_INVALID_STATE;
        norm+=norm_squared(value);
        if (!isfinite(norm)) return DAK_QUANTUM_INVALID_STATE;
    }
    return fabs(norm-1.0)<=DAK_QUANTUM_NORM_TOLERANCE
        ? DAK_QUANTUM_OK : DAK_QUANTUM_INVALID_STATE;
}

DakQuantumStatus dak_quantum_apply_single_qubit(DakQuantumState *state,
    uint32_t qubit_index, const DakComplex64 matrix[4]) {
    if (matrix==NULL) return DAK_QUANTUM_INVALID_ARGUMENT;
    const DakQuantumStatus valid=dak_quantum_state_validate(state);
    if (valid!=DAK_QUANTUM_OK) return valid;
    if (qubit_index>=state->qubit_count) return DAK_QUANTUM_INVALID_ARGUMENT;
    if (!gate_unitary(matrix)) return DAK_QUANTUM_NON_UNITARY_GATE;
    const size_t mask=(size_t)1U<<qubit_index;
    const DakComplex64 a=matrix[0],b=matrix[1],c=matrix[2],d=matrix[3];
    for (size_t i=0U;i<state->amplitude_count;++i) {
        if ((i&mask)==0U) {
            const size_t j=i|mask;
            const DakComplex64 zero=state->amplitudes[i], one=state->amplitudes[j];
            state->amplitudes[i]=complex_add(complex_multiply(a,zero),complex_multiply(b,one));
            state->amplitudes[j]=complex_add(complex_multiply(c,zero),complex_multiply(d,one));
        }
    }
    return dak_quantum_state_validate(state);
}

DakQuantumStatus dak_quantum_hadamard(DakQuantumState *state, uint32_t qubit_index) {
    const double scale=sqrt(0.5);
    const DakComplex64 h[4]={{scale,0.0},{scale,0.0},{scale,0.0},{-scale,0.0}};
    return dak_quantum_apply_single_qubit(state,qubit_index,h);
}

DakQuantumStatus dak_quantum_cnot(DakQuantumState *state,uint32_t control_qubit,uint32_t target_qubit) {
    const DakQuantumStatus valid=dak_quantum_state_validate(state);
    if (valid!=DAK_QUANTUM_OK) return valid;
    if (control_qubit>=state->qubit_count || target_qubit>=state->qubit_count ||
        control_qubit==target_qubit) return DAK_QUANTUM_INVALID_ARGUMENT;
    const size_t control=(size_t)1U<<control_qubit,target=(size_t)1U<<target_qubit;
    for (size_t i=0U;i<state->amplitude_count;++i) {
        if ((i&control)!=0U && (i&target)==0U) {
            const size_t j=i|target;
            const DakComplex64 temporary=state->amplitudes[i];
            state->amplitudes[i]=state->amplitudes[j];
            state->amplitudes[j]=temporary;
        }
    }
    return dak_quantum_state_validate(state);
}

DakQuantumStatus dak_quantum_probability(const DakQuantumState *state,uint32_t qubit_index,
    uint8_t outcome,double *probability) {
    if (probability==NULL || outcome>1U) return DAK_QUANTUM_INVALID_ARGUMENT;
    const DakQuantumStatus valid=dak_quantum_state_validate(state);
    if (valid!=DAK_QUANTUM_OK) return valid;
    if (qubit_index>=state->qubit_count) return DAK_QUANTUM_INVALID_ARGUMENT;
    const size_t mask=(size_t)1U<<qubit_index;
    double total=0.0;
    for (size_t i=0U;i<state->amplitude_count;++i) {
        const uint8_t bit=(uint8_t)((i&mask)==0U?0U:1U);
        if (bit==outcome) total+=norm_squared(state->amplitudes[i]);
    }
    if (!isfinite(total) || total<0.0 || total>1.0+DAK_QUANTUM_NORM_TOLERANCE)
        return DAK_QUANTUM_INVALID_STATE;
    *probability=total>1.0?1.0:total;
    return DAK_QUANTUM_OK;
}

DakQuantumStatus dak_quantum_measure(DakQuantumState *state,uint32_t qubit_index,
    double sample,uint8_t *outcome) {
    if (outcome==NULL || !isfinite(sample) || sample<0.0 || sample>=1.0)
        return DAK_QUANTUM_INVALID_ARGUMENT;
    const DakQuantumStatus valid=dak_quantum_state_validate(state);
    if (valid!=DAK_QUANTUM_OK) return valid;
    if (qubit_index>=state->qubit_count) return DAK_QUANTUM_INVALID_ARGUMENT;
    double p1=0.0;
    const DakQuantumStatus pstatus=dak_quantum_probability(state,qubit_index,1U,&p1);
    if (pstatus!=DAK_QUANTUM_OK) return pstatus;
    const double p0=1.0-p1;
    const uint8_t selected=(uint8_t)(sample<p0?0U:1U);
    const double selected_probability=selected==0U?p0:p1;
    if (!(selected_probability>0.0) || !isfinite(selected_probability))
        return DAK_QUANTUM_INVALID_STATE;
    const double scale=1.0/sqrt(selected_probability);
    const size_t mask=(size_t)1U<<qubit_index;
    for (size_t i=0U;i<state->amplitude_count;++i) {
        const uint8_t bit=(uint8_t)((i&mask)==0U?0U:1U);
        if (bit!=selected) {
            state->amplitudes[i].real=0.0;
            state->amplitudes[i].imaginary=0.0;
        } else {
            state->amplitudes[i].real*=scale;
            state->amplitudes[i].imaginary*=scale;
        }
    }
    *outcome=selected;
    return dak_quantum_state_validate(state);
}

const char *dak_quantum_status_name(DakQuantumStatus status) {
    switch(status) {
    case DAK_QUANTUM_OK:return "ok";
    case DAK_QUANTUM_INVALID_ARGUMENT:return "invalid_argument";
    case DAK_QUANTUM_CAPACITY:return "capacity";
    case DAK_QUANTUM_INVALID_STATE:return "invalid_state";
    case DAK_QUANTUM_NON_UNITARY_GATE:return "non_unitary_gate";
    default:return "unknown";
    }
}
