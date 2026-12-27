#pragma once
#include <array>
#include <atomic>
#include <cstddef>
#include <type_traits>

namespace ventu {
// Exactly one producer and one consumer. Capacity is fixed at compile time;
// one slot is reserved to distinguish full from empty. T must be trivially copyable.
template<class T,std::size_t N> class SpscRing {
 static_assert(N>=2); static_assert(std::is_trivially_copyable_v<T>);
 std::array<T,N> data_{};
 alignas(64) std::atomic<std::size_t> head_{0};
 alignas(64) std::atomic<std::size_t> tail_{0};
 static constexpr std::size_t next(std::size_t i) noexcept{return (i+1)%N;}
public:
 bool try_push(const T& value) noexcept {
  const auto h=head_.load(std::memory_order_relaxed), n=next(h);
  if(n==tail_.load(std::memory_order_acquire))return false;
  data_[h]=value;head_.store(n,std::memory_order_release);return true;
 }
 bool try_pop(T& value) noexcept {
  const auto t=tail_.load(std::memory_order_relaxed);
  if(t==head_.load(std::memory_order_acquire))return false;
  value=data_[t];tail_.store(next(t),std::memory_order_release);return true;
 }
 constexpr std::size_t usable_capacity()const noexcept{return N-1;}
};
} // namespace ventu
