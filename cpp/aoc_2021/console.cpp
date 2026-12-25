#include <algorithm>
#include <cctype>
#include <charconv>
#include <cstddef>
#include <cstdlib>
#include <iostream>
#include <iterator>
#include <string_view>
#include <system_error>
#include <tuple>
#include <type_traits>

template<typename T>
struct NullValidator {
    bool validate(T const & t) const { return true; }
};

template<typename T>
struct InRangeValidator {

    using Type = T;

    InRangeValidator(T min, T max) : m_min{min}, m_max{max} {}
    bool validate(T const & t) const { return (m_min <= t) && (t <= m_max); }

    std::to_chars_result to_chars(char * first, char * last) const {
        if(first == last) {
            return {first, std::errc::value_too_large};
        }
        *(first++) = '(';

        auto result = std::to_chars(first, last, m_min);
        if(result.ec != std::errc{}) {
            return result;
        }
        first = result.ptr;

        if(first == last) {
            return {first, std::errc::value_too_large};
        }
        *(first++) = ',';

        result = std::to_chars(first, last, m_max);
        if(result.ec != std::errc{}) {
            return result;
        }
        first = result.ptr;

        if(first == last) {
            return {first, std::errc::value_too_large};
        }
        *(first++) = ')';

        return {first, std::errc{}};
    }

    T m_min;
    T m_max;
};

template<typename T, std::size_t NameSize, typename Validator>
struct ArgumentDescription {

    using Type = T;
    static constexpr const std::size_t name_size = NameSize;

    ArgumentDescription(const char (&name)[NameSize], Validator validator)
    : m_validator(std::move(validator)) {
        static_assert(std::is_same_v<Type, typename Validator::Type>);
        std::copy_n(name, NameSize, m_name);
    }

    std::to_chars_result to_chars(char * first, char * last) const {

        if(std::distance(first, last) < name_size) {
            return {first, std::errc::value_too_large};
        }
        std::copy_n(m_name, name_size, first);
        first += name_size - 1;

        return m_validator.to_chars(first, last);
    }

    char m_name[NameSize];
    Validator m_validator;
};

std::from_chars_result skip_whitespace(char const * first, char const * last) {
    for(;first != last; ++first) {
        if (!std::isspace(*first)){
            return {first, std::errc{}};
        }
    }
    return {0, std::errc::invalid_argument}; 
}

template<typename T>
std::from_chars_result parse_argument(char const * first, char const * last, T & t) {
    auto result = std::from_chars(first, last, t);
    if(result.ec != std::errc{}) {
        return result;
    }
    if(result.ptr != last && !std::isspace(*result.ptr)) {
        return {0, std::errc::invalid_argument};
    }
    return result;
}

template<typename T, std::size_t NameSize, typename Validator = NullValidator<T>>
auto make_argument_description(const char (&name)[NameSize], Validator validator = {}) {
    return ArgumentDescription<T, NameSize, Validator>(name, validator);
}

template<std::size_t NameSize, typename Callable, typename... ArgumentDescriptions>
struct Action {

    static constexpr const std::size_t name_size = NameSize;
    
    Action(const char (&name)[NameSize], Callable callable, ArgumentDescriptions&&... args)
    : m_callable(std::move(callable)), m_argument_descriptions{
        std::forward<ArgumentDescriptions>(args)...
    } {
        std::copy_n(name, NameSize, m_name);
    }

    bool execute_action(std::string_view v) {

        auto arguments = std::tuple<typename ArgumentDescriptions::Type...>{};

        auto zip_argument_and_description = std::apply([&]<typename... Argument>(Argument & ... argument) {
            return std::apply([&]<typename... Description>(Description const & ... description) {
                return std::make_tuple(std::pair<Argument&, Description const &>(argument, description)...); 
            }, m_argument_descriptions);
        }, arguments);

        auto first = v.data();
        auto last = v.data() + v.size();

        auto parse_and_validate_argument = [&](auto & argument_and_description){

            auto & [argument, description] = argument_and_description;
            if(!std::isspace(*first)) {
                return false;
            }
            ++first;
            auto result = skip_whitespace(first, last);
            if(result.ec != std::errc{}) {
                return false;
            }
            first = result.ptr;

            result = parse_argument(first, last, argument);
            if(result.ec != std::errc{}) {
                return false;
            }

            first = result.ptr;

            return description.m_validator.validate(argument);;
        };

        bool is_valid = std::apply(
            [&](auto &... pair) { return (parse_and_validate_argument(pair) && ...);},
            zip_argument_and_description
        );

        if (!is_valid) {
            return false;
        }

        std::apply(
            [&](auto const &... argument) { m_callable(argument...); },
            arguments
        );

        return true;
    }

    std::to_chars_result to_chars(char * first, char * last) const {
        if(std::distance(first, last) < NameSize) {
            return {0, std::errc::value_too_large};
        }
        std::copy_n(m_name, NameSize, first);
        first += NameSize - 1;

        std::to_chars_result result;
        std::apply(
            [&](auto const &... descriptions) { 
                
                auto to_chars_argument = [&](auto const & description){
                    
                    if(first == last) {
                        result = {first, std::errc::value_too_large};
                        return false;
                    }
                    *(first++) = ' ';

                    result = description.to_chars(first, last);
                    if(result.ec != std::errc{}) {
                        return false;
                    }
                    first = result.ptr;

                    return true;
                };

                (to_chars_argument(descriptions) && ...);
            
            },
            m_argument_descriptions
        );

        return result;
    }

    char m_name[NameSize];
    std::tuple<ArgumentDescriptions...> m_argument_descriptions;
    Callable m_callable;
};

template<typename F, std::size_t Size>
struct Command {
    Command(const char (&str)[Size], F f) : f{std::move(f)} {
        std::copy_n(str, Size, name);
    }

    char name[Size]{};
    F f;
};

struct ConsoleBase {
    virtual void execute(std::string_view input) = 0;
};

template<typename... Commands>
struct Console : ConsoleBase {
public:

    Console(Commands... commands)
    : m_commands{commands...} {

    };

    void execute(std::string_view input) override {

        std::apply([&](auto&... command) {
            auto execute_if_command_matches = [&](auto & command){
                if (input.starts_with(command.m_name)) {
                    auto args = input.substr(command.name_size - 1);
                    command.execute_action(args);
                    return true;
                } 

                return false;
            };

            ((execute_if_command_matches(command)) || ...);

        }, m_commands);
    }

private:

    std::tuple<Commands...> m_commands;

};

int main(int argc, char ** argv) {

    auto value = 10;

    auto console = Console{
        Action("read", [&](){ std::cout << value << std::endl; }),
        Action("write", [&](auto value, auto value2) { std::cout << value << ", " << value2 << std::endl; },
            make_argument_description<float>("value", InRangeValidator(-1.3f, 2.0f)),
            make_argument_description<int>("value1", InRangeValidator(-1, 2))
        )
    };

    console.execute("write 1.23 0");
    console.execute("read");

    console.execute("help");

    
    return EXIT_SUCCESS;
}