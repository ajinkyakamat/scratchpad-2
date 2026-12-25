find_package(Boost REQUIRED COMPONENTS container)

add_executable(day12 day12.cpp)
target_compile_features(day12 PRIVATE cxx_std_20)

add_executable(realtime_logging realtime_logging.cpp)
target_compile_features(realtime_logging PRIVATE cxx_std_20)
target_compile_options(realtime_logging PRIVATE "-fmacro-prefix-map=${CMAKE_CURRENT_SOURCE_DIR}/=")

add_executable(console console.cpp)
target_compile_features(console PRIVATE cxx_std_20)

add_executable(vt100 vt100.cpp)
target_link_libraries(vt100 PRIVATE Boost::container)
target_compile_features(vt100 PRIVATE cxx_std_20)
target_include_directories(vt100 PRIVATE include Boost::container)

add_executable(nmea_strings nmea_strings.cpp)
target_compile_features(nmea_strings PRIVATE cxx_std_20)

add_executable(ini_sax_parser ini_sax_parser.cpp)
target_compile_features(ini_sax_parser PRIVATE cxx_std_20)

add_executable(embedded_message embedded_message.cpp)
target_compile_features(embedded_message PRIVATE cxx_std_20)

add_executable(constexpr_two_step constexpr_two_step.cpp)
target_compile_features(constexpr_two_step PRIVATE cxx_std_20)

add_executable(cli_opts cli_opts.cpp)
target_compile_features(cli_opts PRIVATE cxx_std_20)

add_executable(ini_demo ini_demo.cpp)
target_link_libraries(ini_demo PRIVATE Boost::container)
target_compile_features(ini_demo PRIVATE cxx_std_20)
target_include_directories(ini_demo PRIVATE include Boost::container)

add_executable(ini_sax_parser2 ini_sax_parser2.cpp)
target_compile_features(ini_sax_parser2 PRIVATE cxx_std_20)

add_executable(se-substring se-substring.cpp)
target_compile_features(se-substring PRIVATE cxx_std_20)

add_executable(vt100_2 vt100_2.cpp)
target_link_libraries(vt100_2 PRIVATE Boost::container)
target_compile_features(vt100_2 PRIVATE cxx_std_20)
target_include_directories(vt100_2 PRIVATE include Boost::container)

add_executable(usb_descriptor usb_descriptor.cpp)
target_compile_features(usb_descriptor PRIVATE cxx_std_20)

add_executable(shell shell.cpp)
target_compile_features(shell PRIVATE cxx_std_20)
target_link_libraries(vt100_2 PRIVATE Boost::container Boost::headers)
target_include_directories(vt100_2 PRIVATE include Boost::container Boost::headers)


add_executable(fixed_string fixed_string.cpp)
target_compile_features(fixed_string PRIVATE cxx_std_20)

add_executable(planner planner.cpp)
target_compile_features(planner PRIVATE cxx_std_20)
target_include_directories(planner PRIVATE include)

add_executable(fixed_point fixed_point.cpp)
target_compile_features(fixed_point PRIVATE cxx_std_20)

add_executable(defer defer.cpp)
target_compile_features(defer PRIVATE cxx_std_20)

add_executable(function_traits function_traits.cpp)
target_compile_features(function_traits PRIVATE cxx_std_20)

add_executable(micro_ros micro_ros.cpp)
target_compile_features(micro_ros PRIVATE cxx_std_20)

add_executable(logger logger.cpp)
target_compile_features(logger PRIVATE cxx_std_20)

add_executable(enumerating_alphabet enumerating_alphabet.cpp)
target_compile_features(enumerating_alphabet PRIVATE cxx_std_20)

add_executable(static_vector static_vector.cpp)
target_compile_features(static_vector PRIVATE cxx_std_20)

add_executable(circular_buffer circular_buffer.cpp)
target_compile_features(circular_buffer PRIVATE cxx_std_20)

add_executable(socket socket.cpp)
target_compile_features(socket PRIVATE cxx_std_20)
add_executable(socket_server socket_server.cpp)
target_compile_features(socket_server PRIVATE cxx_std_20)
add_executable(socket_client socket_client.cpp)
target_compile_features(socket_client PRIVATE cxx_std_20)

add_executable(debounce debounce.cpp)
target_compile_features(debounce PRIVATE cxx_std_20)

add_executable(ws2812 ws2812.cpp)
target_compile_features(ws2812 PRIVATE cxx_std_14)


add_executable(ws2812_2 ws2812_2.cpp)
target_compile_features(ws2812_2 PRIVATE cxx_std_14)


add_executable(ws2812_3 ws2812_3.cpp)
target_compile_features(ws2812_3 PRIVATE cxx_std_14)

add_executable(span span.cpp)
target_compile_features(span PRIVATE cxx_std_14)

add_subdirectory(iridium)
add_subdirectory(webserver)

add_executable(plot_pixel plot_pixel.cpp)
target_compile_features(plot_pixel PRIVATE cxx_std_20)

add_executable(bst_word bst_word.cpp)
target_compile_features(bst_word PRIVATE cxx_std_20)

add_executable(chess_clock chess_clock.cpp)
target_compile_features(chess_clock PRIVATE cxx_std_20)

add_executable(bit_cast_with_xyz bit_cast_with_xyz.cpp)
target_compile_features(bit_cast_with_xyz PRIVATE cxx_std_20)

add_executable(mqtt mqtt.cpp)
target_compile_features(mqtt PRIVATE cxx_std_20)