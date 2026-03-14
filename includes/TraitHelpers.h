#ifndef TRAITHELPERS_H_PETYMLG8
#define TRAITHELPERS_H_PETYMLG8

// Disregard this file. It's only here for my repetition practice of trait libraries and underlying mechanisms of C++20 concepts.

#include <utility>

template <class ...>
using void_t = void;
template <class Tp, Tp val>
struct IntegralConstant {

    static constexpr Tp value = val;
    using value_type = Tp;
    using type = IntegralConstant;

    constexpr operator Tp() const noexcept {
        return val;
    }

    constexpr Tp operator()() const noexcept {
        return val;
    }
};

using TrueType = IntegralConstant<bool, true>;
using FalseType = IntegralConstant<bool, false>;

// Fallback
template <class T, typename = void>
struct AddRvalueReference { using type = T; };

template <class T>
struct AddRvalueReference<T, void_t<T &&>> { using type = T &&; };

template <class T>
using AddRvalueReferenceT = typename AddRvalueReference<T>::type;

template <class T>
AddRvalueReferenceT<T> declval() noexcept {
    static_assert("Not actually run");
}


template <bool X, typename Tp>
struct EnableIf { };


template <typename Tp>
struct EnableIf<true, Tp> {
    using type = Tp;
};

template <class T, typename = void>
struct IsHiDpiCapable : FalseType {};


template <class T>
struct IsHiDpiCapable<T, void_t<
  decltype(declval<const T&>().per_monitor_dpi())
>> : TrueType {};


template <class T, typename = void>
struct SomeOtherTrait : FalseType {};

template <class T>
struct SomeOtherTrait<T, void_t<
    decltype(declval<const T&>().checkMe())
>> : TrueType {};

template <bool B, class T1, class T2>
struct Conditional;



template <class T1, class T2>
struct Conditional<true, T1, T2> {
    using type = T1;
};

template <class T1, class T2>
struct Conditional<false, T1, T2> {
    using type = T2;
};

template <class...>
struct Conjunction : TrueType { };

template <class B1>
struct Conjunction<B1> : B1 {};

template <class B1, class... Bs>
struct Conjunction<B1, Bs...>
                   : Conditional<bool(B1::value), Conjunction<Bs...>, B1>::type
{ };

template <class T>
struct HasBothTraits : Conjunction<IsHiDpiCapable<T>, SomeOtherTrait<T>> {};

#endif /* end of include guard: TRAITHELPERS_H_PETYMLG8 */
