#pragma once
#include <type_traits>
#include <limits>

namespace pytyliki::checked {
template<class T> constexpr bool add(T a,T b,T& out) noexcept {
 static_assert(std::is_integral_v<T> && !std::is_same_v<T,bool>);
 if constexpr(std::is_unsigned_v<T>) { if(b>std::numeric_limits<T>::max()-a) return false; }
 else { if((b>0 && a>std::numeric_limits<T>::max()-b)||(b<0 && a<std::numeric_limits<T>::min()-b)) return false; }
 out=static_cast<T>(a+b); return true;
}
template<class T> constexpr bool subtract(T a,T b,T& out) noexcept {
 static_assert(std::is_integral_v<T> && !std::is_same_v<T,bool>);
 if constexpr(std::is_unsigned_v<T>) { if(a<b) return false; }
 else { if((b<0 && a>std::numeric_limits<T>::max()+b)||(b>0 && a<std::numeric_limits<T>::min()+b)) return false; }
 out=static_cast<T>(a-b); return true;
}
template<class T> constexpr bool multiply(T a,T b,T& out) noexcept {
 static_assert(std::is_integral_v<T> && !std::is_same_v<T,bool>);
 if(a==0||b==0){out=0;return true;}
 if constexpr(std::is_unsigned_v<T>) { if(a>std::numeric_limits<T>::max()/b) return false; }
 else {
  constexpr T lo=std::numeric_limits<T>::min(), hi=std::numeric_limits<T>::max();
  if((a==-1&&b==lo)||(b==-1&&a==lo)) return false;
  if(a>0 ? (b>0 ? a>hi/b : b<lo/a) : (b>0 ? a<lo/b : a!=0&&b<hi/a)) return false;
 }
 out=static_cast<T>(a*b); return true;
}
} // namespace pytyliki::checked
