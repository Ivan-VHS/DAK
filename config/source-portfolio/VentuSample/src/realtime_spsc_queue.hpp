#pragma once

#include <array>
#include <atomic>
#include <cstdint>
#include <type_traits>

namespace ventu::realtime {

/*
 * Fixed-capacity single-producer/single-consumer transport primitive.
 *
 * The producer and consumer each own one cursor. No allocation, locks,
 * waiting, logging, or dynamic dispatch occurs in tryPush/tryPop.
 * The queue is usable only when uint32_t atomics are always lock-free on the
 * target. Unsupported targets fail closed: operations return false.
 *
 * This primitive is not a callback engine, scheduler, or proof of WCET.
 */
template <typename T, std::uint32_t Capacity>
class SpscQueue final {
    static_assert(Capacity >= 2u, "SPSC capacity must be at least two");
    static_assert((Capacity & (Capacity - 1u)) == 0u,
                  "SPSC capacity must be a power of two");
    static_assert(std::is_trivially_copyable_v<T>,
                  "SPSC messages must be trivially copyable");
    static_assert(std::is_default_constructible_v<T>,
                  "SPSC messages must be default constructible");

public:
    static constexpr bool lockFreeAvailable =
        std::atomic<std::uint32_t>::is_always_lock_free;
    static constexpr std::uint32_t capacity = Capacity;

    [[nodiscard]] bool tryPush(const T& value) noexcept {
        if constexpr (!lockFreeAvailable) {
            (void)value;
            return false;
        } else {
            const auto write = write_.load(std::memory_order_relaxed);
            const auto read = read_.load(std::memory_order_acquire);
            if (static_cast<std::uint32_t>(write - read) >= Capacity) {
                return false;
            }
            entries_[write & (Capacity - 1u)] = value;
            write_.store(write + 1u, std::memory_order_release);
            return true;
        }
    }

    [[nodiscard]] bool tryPop(T& value) noexcept {
        if constexpr (!lockFreeAvailable) {
            (void)value;
            return false;
        } else {
            const auto read = read_.load(std::memory_order_relaxed);
            const auto write = write_.load(std::memory_order_acquire);
            if (read == write) {
                return false;
            }
            value = entries_[read & (Capacity - 1u)];
            read_.store(read + 1u, std::memory_order_release);
            return true;
        }
    }

    [[nodiscard]] std::uint32_t approximateSize() const noexcept {
        if constexpr (!lockFreeAvailable) {
            return 0u;
        } else {
            const auto write = write_.load(std::memory_order_acquire);
            const auto read = read_.load(std::memory_order_acquire);
            const auto size = static_cast<std::uint32_t>(write - read);
            return size > Capacity ? Capacity : size;
        }
    }

    [[nodiscard]] bool empty() const noexcept {
        return approximateSize() == 0u;
    }

private:
    alignas(64) std::atomic<std::uint32_t> write_{0u};
    alignas(64) std::atomic<std::uint32_t> read_{0u};
    std::array<T, Capacity> entries_{};
};

} // namespace ventu::realtime
