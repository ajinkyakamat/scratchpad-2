add_executable(ws main.cpp)
target_compile_features(ws PRIVATE cxx_std_20)
target_include_directories(ws PRIVATE include)