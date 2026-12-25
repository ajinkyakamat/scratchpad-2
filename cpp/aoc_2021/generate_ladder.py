import sys
import textwrap

def main():

    num_members = int(sys.argv[1])
    
    print(
        """
    if constexpr (apsl::is_aggregrate_constructible_v<Type, {argument_types}>) {{
        static_assert(false, "Max limit of {num_members} member variables reached");
        return 0;
    }} else""".format(
            argument_types = ", ".join('AnyType' for _ in range(num_members + 1)),
            num_members=num_members
        )
    )

    for i in range(num_members, 0, -1):
        print(textwrap.indent(textwrap.dedent(
            """
            if constexpr (apsl::is_aggregrate_constructible_v<Type, {argument_types}>) {{
                auto& [{identifiers}] = t;
                return std::tie({identifiers});
            }} else """.format(
                identifiers = ", ".join(f'm{i}' for i in range(i)),
                argument_types = ", ".join('AnyType' for _ in range(i))
            )
        ), '    '))


    print(
        """
    if constexpr (apsl::is_aggregrate_constructible_v<Type>) {
        return std::tie();
    } else {
        return 0;
    }
        """
    )


if __name__ == '__main__':
    main()