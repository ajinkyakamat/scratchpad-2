add_executable(iridium Main.cpp Files.cpp)
target_compile_features(iridium PRIVATE cxx_std_20)
target_include_directories(iridium PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})