cmake_minimum_required(VERSION 3.16)
project(rt_aic8800 VERSION 0.1.0 LANGUAGES C)

add_library(rt_aic8800 STATIC protocol/version.c transport/sdio/command.c)
target_include_directories(rt_aic8800 PUBLIC include)
target_compile_features(rt_aic8800 PUBLIC c_std_99)
set_target_properties(rt_aic8800 PROPERTIES C_EXTENSIONS OFF)

include(CTest)
if(BUILD_TESTING)
    add_executable(sdio_test tests/sdio_test.c)
    target_link_libraries(sdio_test PRIVATE rt_aic8800)
    add_test(NAME sdio_wire COMMAND sdio_test)
endif()
