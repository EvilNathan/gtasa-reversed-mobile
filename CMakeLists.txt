cmake_minimum_required(VERSION 3.22)
project(gtasa-reversed-mobile CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Foundation library: hook registry + reversed game code.
# On Android this becomes the companion .so loaded next to libGTASA.so;
# on host it exists so the logic is testable without a device.
add_library(gtarev STATIC
    source/hook/HookRegistry.cpp
    source/game/Core/Vector.cpp
)
target_include_directories(gtarev PUBLIC source)

if(ANDROID)
    # Phase 1: TargetAndroid.cpp + inline-hook backend land here.
    # target_sources(gtarev PRIVATE source/hook/TargetAndroid.cpp)
else()
    target_sources(gtarev PRIVATE source/hook/TargetHost.cpp)
    enable_testing()
    add_executable(test_foundation tests/test_foundation.cpp)
    target_link_libraries(test_foundation PRIVATE gtarev)
    add_test(NAME foundation COMMAND test_foundation)
endif()
