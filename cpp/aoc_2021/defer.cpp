#include <cstdlib>
#include <iostream>
#include <optional>


using Int32 = int;

struct Abc {
    void cb(Int32 const & m) {
        std::cout << "got : " << m << " has : " << a << std::endl;;
    }

    int a = 3453;
};

void wrapper(const void * msgin, void * a) {
    std::launder(reinterpret_cast<Abc*>(a))->cb(*std::launder(reinterpret_cast<Int32 const *>(msgin)));
}

template<typename T, typename Msg, void (T::*Method)(Msg const & )>
void subscriber_callback_wrapper(const void * msg_buffer, void * obj) {
    (std::launder(reinterpret_cast<T*>(obj))->*Method)(*std::launder(reinterpret_cast<Msg const *>(msg_buffer)));
}


template <typename>
struct FunctionSignatureTraits;

/* free function type */
template <typename R, typename... Args>
struct FunctionSignatureTraits<R(Args...)> {
    using ClassType = void;
    using ReturnType = R;
    using ArgsType = std::tuple<Args...>;

    static constexpr bool is_member = false;
    static constexpr bool is_const_member = false;

    template <std::size_t I>
    using ArgType = std::tuple_element_t<I, ArgsType>;
};

/* free function pointer */
template <typename R, typename... Args>
struct FunctionSignatureTraits<R (*)(Args...)>
    : FunctionSignatureTraits<R(Args...)> {};

/* free function reference */
template <typename R, typename... Args>
struct FunctionSignatureTraits<R (&)(Args...)>
    : FunctionSignatureTraits<R(Args...)> {};

/* non-const member function */
template <typename C, typename R, typename... Args>
struct FunctionSignatureTraits<R (C::*)(Args...)> {
    using ClassType = C;
    using ReturnType = R;
    using ArgsType = std::tuple<Args...>;

    static constexpr bool is_member = true;
    static constexpr bool is_const_member = false;

    template <std::size_t I>
    using ArgType = std::tuple_element_t<I, ArgsType>;
};

/* const member function */
template <typename C, typename R, typename... Args>
struct FunctionSignatureTraits<R (C::*)(Args...) const> {
    using ClassType = C;
    using ReturnType = R;
    using ArgsType = std::tuple<Args...>;

    static constexpr bool is_member = true;
    static constexpr bool is_const_member = true;

    template <std::size_t I>
    using ArgType = std::tuple_element_t<I, ArgsType>;
};

/* noexcept free function */
template <typename R, typename... Args>
struct FunctionSignatureTraits<R (*)(Args...) noexcept>
    : FunctionSignatureTraits<R (*)(Args...)> {};

/* noexcept non-const member */
template <typename C, typename R, typename... Args>
struct FunctionSignatureTraits<R (C::*)(Args...) noexcept>
    : FunctionSignatureTraits<R (C::*)(Args...)> {};

/* noexcept const member */
template <typename C, typename R, typename... Args>
struct FunctionSignatureTraits<R (C::*)(Args...) const noexcept>
    : FunctionSignatureTraits<R (C::*)(Args...) const> {};

/* auto NTTP wrapper: &Class::method or &free_function */
template <auto Func>
struct FunctionTraits : FunctionSignatureTraits<decltype(Func)> {
    static constexpr auto function = Func;
};

/* lambda / functor traits */
template <typename Callable>
struct CallableTraits 
    : FunctionSignatureTraits<decltype(&std::remove_reference_t<Callable>::operator())> {};


template <auto Method>
void subscriber_callback_wrapper2(const void * msg_buffer, void * obj) {
    using Traits = FunctionTraits<Method>;
    using Msg = typename std::remove_cvref_t<typename Traits::ArgType<0>>;

    auto& self = *std::launder(reinterpret_cast<typename Traits::ClassType*>(obj));
    auto& msg = *std::launder(reinterpret_cast<Msg const*>(msg_buffer));
    
    (self.*Traits::method)(msg);
}

using FunctionType = void(*)(void const *, void *);

int main(int argc, char const *argv[]) {

 
    FunctionType func = subscriber_callback_wrapper2<&Abc::cb>;

    auto abc = Abc{344};
    auto i = Int32{2};
    func(&i, &abc);

    return EXIT_SUCCESS;
}
