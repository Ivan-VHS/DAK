#ifndef DUCK_PORT_IO_H
#define DUCK_PORT_IO_H

#include <stdint.h>

#if defined(_MSC_VER) && defined(_M_X64)
#include <intrin.h>
static __forceinline uint8_t duck_x86_in8(uint16_t port) { return __inbyte(port); }
static __forceinline uint16_t duck_x86_in16(uint16_t port) { return __inword(port); }
static __forceinline uint32_t duck_x86_in32(uint16_t port) { return __indword(port); }
static __forceinline void duck_x86_out8(uint16_t port, uint8_t value) { __outbyte(port, value); }
static __forceinline void duck_x86_out16(uint16_t port, uint16_t value) { __outword(port, value); }
static __forceinline void duck_x86_out32(uint16_t port, uint32_t value) { __outdword(port, value); }
#elif defined(__x86_64__) && (defined(__GNUC__) || defined(__clang__))
static inline uint8_t duck_x86_in8(uint16_t port)
{
    uint8_t value;
    __asm__ volatile ("inb %1, %0" : "=a"(value) : "Nd"(port));
    return value;
}
static inline uint16_t duck_x86_in16(uint16_t port)
{
    uint16_t value;
    __asm__ volatile ("inw %1, %0" : "=a"(value) : "Nd"(port));
    return value;
}
static inline uint32_t duck_x86_in32(uint16_t port)
{
    uint32_t value;
    __asm__ volatile ("inl %1, %0" : "=a"(value) : "Nd"(port));
    return value;
}
static inline void duck_x86_out8(uint16_t port, uint8_t value)
{
    __asm__ volatile ("outb %0, %1" : : "a"(value), "Nd"(port));
}
static inline void duck_x86_out16(uint16_t port, uint16_t value)
{
    __asm__ volatile ("outw %0, %1" : : "a"(value), "Nd"(port));
}
static inline void duck_x86_out32(uint16_t port, uint32_t value)
{
    __asm__ volatile ("outl %0, %1" : : "a"(value), "Nd"(port));
}
#else
#error "Duck port I/O helpers require an x86_64 compiler"
#endif

#endif
