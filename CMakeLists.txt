cmake_minimum_required(VERSION 3.25)

project(fluent_imgui
    VERSION 0.1.0
    DESCRIPTION "A Fluent Design inspired widget library for Dear ImGui"
    HOMEPAGE_URL "https://github.com/z1990700333/fluent_imgui"
    LANGUAGES CXX
)

option(FLUENT_IMGUI_BUILD_DEMO "Build the Windows DirectX 11 demo application" ${PROJECT_IS_TOP_LEVEL})
option(FLUENT_IMGUI_BUILD_TESTS "Build fluent_imgui tests" ${PROJECT_IS_TOP_LEVEL})
option(FLUENT_IMGUI_USE_SYSTEM_IMGUI "Use an externally provided Dear ImGui package" OFF)
option(FLUENT_IMGUI_INSTALL "Generate install rules for fluent_imgui" OFF)

include(FetchContent)
include(GNUInstallDirs)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

configure_file(
    ${CMAKE_CURRENT_SOURCE_DIR}/cmake/version.hpp.in
    ${CMAKE_CURRENT_BINARY_DIR}/generated/include/fluent_imgui/version.hpp
    @ONLY
)

if(FLUENT_IMGUI_USE_SYSTEM_IMGUI)
    find_package(imgui CONFIG REQUIRED)
    if(TARGET imgui::imgui)
        set(FLUENT_IMGUI_IMGUI_TARGET imgui::imgui)
    elseif(TARGET imgui)
        set(FLUENT_IMGUI_IMGUI_TARGET imgui)
    else()
        message(FATAL_ERROR "FLUENT_IMGUI_USE_SYSTEM_IMGUI requires an imgui::imgui or imgui target")
    endif()
else()
    FetchContent_Declare(
        imgui
        GIT_REPOSITORY https://github.com/ocornut/imgui.git
        GIT_TAG b61e56346a92cfcaf1f43a545ca37b0b32239654 # v1.92.8-docking peeled tag
        GIT_SHALLOW FALSE
    )
    FetchContent_MakeAvailable(imgui)

    add_library(fluent_imgui_imgui STATIC
        ${imgui_SOURCE_DIR}/imgui.cpp
        ${imgui_SOURCE_DIR}/imgui_draw.cpp
        ${imgui_SOURCE_DIR}/imgui_tables.cpp
        ${imgui_SOURCE_DIR}/imgui_widgets.cpp
        ${imgui_SOURCE_DIR}/misc/cpp/imgui_stdlib.cpp
    )
    target_include_directories(fluent_imgui_imgui
        PUBLIC
            ${imgui_SOURCE_DIR}
            ${imgui_SOURCE_DIR}/misc/cpp
    )
    target_compile_features(fluent_imgui_imgui PUBLIC cxx_std_20)
    add_library(imgui::imgui ALIAS fluent_imgui_imgui)
    set(FLUENT_IMGUI_IMGUI_TARGET imgui::imgui)
endif()

set(JSON_BuildTests OFF CACHE INTERNAL "")
FetchContent_Declare(
    nlohmann_json
    GIT_REPOSITORY https://github.com/nlohmann/json.git
    GIT_TAG v3.12.0
)
FetchContent_MakeAvailable(nlohmann_json)

add_library(fluent_imgui STATIC
    src/animation.cpp
    src/context.cpp
    src/layout.cpp
    src/settings.cpp
    src/theme.cpp
    src/toast.cpp
    src/widgets.cpp
)
add_library(fluent_imgui::fluent_imgui ALIAS fluent_imgui)

target_compile_features(fluent_imgui PUBLIC cxx_std_20)
target_include_directories(fluent_imgui
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<BUILD_INTERFACE:${CMAKE_CURRENT_BINARY_DIR}/generated/include>
        $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src
        ${nlohmann_json_SOURCE_DIR}/include
)
target_link_libraries(fluent_imgui
    PUBLIC
        ${FLUENT_IMGUI_IMGUI_TARGET}
)

if(MSVC)
    target_compile_options(fluent_imgui PRIVATE /W4 /permissive- /utf-8)
    if(TARGET fluent_imgui_imgui)
        target_compile_options(fluent_imgui_imgui PRIVATE /W3 /utf-8)
    endif()
else()
    target_compile_options(fluent_imgui PRIVATE -Wall -Wextra -Wpedantic)
endif()

if(FLUENT_IMGUI_BUILD_DEMO)
    if(WIN32)
        if(NOT TARGET fluent_imgui_imgui AND FLUENT_IMGUI_USE_SYSTEM_IMGUI)
            message(FATAL_ERROR "DX11 demo currently requires the bundled ImGui backend sources. Configure with FLUENT_IMGUI_USE_SYSTEM_IMGUI=OFF.")
        endif()

        FetchContent_Declare(
            font_awesome
            GIT_REPOSITORY https://github.com/FortAwesome/Font-Awesome.git
            GIT_TAG 6.7.2
            GIT_SHALLOW TRUE
        )
        FetchContent_MakeAvailable(font_awesome)
        set(FLUENT_IMGUI_FONT_AWESOME_SOLID "${font_awesome_SOURCE_DIR}/webfonts/fa-solid-900.ttf")

        add_executable(fluent_imgui_demo_dx11 WIN32
            examples/dx11_demo/main.cpp
            ${imgui_SOURCE_DIR}/backends/imgui_impl_dx11.cpp
            ${imgui_SOURCE_DIR}/backends/imgui_impl_win32.cpp
        )
        target_include_directories(fluent_imgui_demo_dx11 PRIVATE
            ${imgui_SOURCE_DIR}
            ${imgui_SOURCE_DIR}/backends
        )
        target_link_libraries(fluent_imgui_demo_dx11 PRIVATE
            fluent_imgui::fluent_imgui
            d3d11
            dxgi
        )
        target_compile_features(fluent_imgui_demo_dx11 PRIVATE cxx_std_20)
        target_compile_definitions(fluent_imgui_demo_dx11 PRIVATE
            FLUENT_IMGUI_FONT_AWESOME_PATH="${FLUENT_IMGUI_FONT_AWESOME_SOLID}"
        )
        if(MSVC)
            target_compile_options(fluent_imgui_demo_dx11 PRIVATE /W4 /permissive- /utf-8)
        endif()
    else()
        message(STATUS "Skipping fluent_imgui_demo_dx11 because it only builds on Windows")
    endif()
endif()

if(FLUENT_IMGUI_BUILD_TESTS)
    enable_testing()
    add_executable(fluent_imgui_tests tests/fluent_imgui_tests.cpp)
    target_link_libraries(fluent_imgui_tests PRIVATE fluent_imgui::fluent_imgui)
    target_compile_features(fluent_imgui_tests PRIVATE cxx_std_20)
    if(MSVC)
        target_compile_options(fluent_imgui_tests PRIVATE /W4 /permissive- /utf-8)
    endif()
    add_test(NAME fluent_imgui_tests COMMAND fluent_imgui_tests)
endif()

if(FLUENT_IMGUI_INSTALL)
    install(TARGETS fluent_imgui
        ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
        LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
        RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    )
    install(DIRECTORY include/ DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})
    install(DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/generated/include/ DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})
endif()
