#pragma once
#include <type_traits>
#include <utility>

namespace dak {
template<class F> class ScopeExit {
 F fn_; bool active_{true};
public:
 explicit ScopeExit(F&& fn) noexcept(std::is_nothrow_move_constructible_v<F>):fn_(std::forward<F>(fn)){}
 ScopeExit(const ScopeExit&)=delete; ScopeExit& operator=(const ScopeExit&)=delete;
 ScopeExit(ScopeExit&& other) noexcept(std::is_nothrow_move_constructible_v<F>):fn_(std::move(other.fn_)),active_(std::exchange(other.active_,false)){}
 ~ScopeExit() noexcept { if(active_) { try { fn_(); } catch(...) {} } }
 void release() noexcept { active_=false; }
};
template<class F> ScopeExit(F)->ScopeExit<F>;
} // namespace dak
