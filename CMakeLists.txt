cmake_minimum_required(VERSION 3.16)
project(AEON_Parking_Simulation VERSION 3.4 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(AEON_BUILD_APP "Build the OpenGL desktop application" ON)
include(CTest)

function(aeon_apply_warnings target_name)
    if(MSVC)
        target_compile_options(${target_name} PRIVATE /W4 /permissive-)
    else()
        target_compile_options(${target_name} PRIVATE -Wall -Wextra -Wpedantic)
    endif()
endfunction()

# 1. Core (GL-free layout constants & shared geometry descriptors)
add_library(aeon_core INTERFACE)
target_include_directories(aeon_core INTERFACE
    "${CMAKE_CURRENT_SOURCE_DIR}/include"
)

if(AEON_BUILD_APP)
    find_package(OpenGL REQUIRED)
    find_package(glfw3 REQUIRED)
    find_package(GLEW REQUIRED)
    find_package(glm REQUIRED)

    # 2. Simulation (GL-free world state, vehicle AI, elevator, motorbike bays)
    add_library(aeon_sim STATIC
        src/sim/parking_world.cpp
    )
    target_link_libraries(aeon_sim PUBLIC aeon_core glm::glm)
    aeon_apply_warnings(aeon_sim)

    # 3. Procedural models & OpenGL renderer
    add_library(aeon_render STATIC
        src/models/procedural_vios.cpp
        src/render/renderer.cpp
        src/render/camera.cpp
    )
    target_link_libraries(aeon_render PUBLIC aeon_core OpenGL::GL glfw GLEW::GLEW glm::glm)
    aeon_apply_warnings(aeon_render)

    # 4. Consolidated 3D model library (OBJ loader + imported fleet + procedural models)
    add_library(aeon_models STATIC
        src/models/obj_model.cpp
        src/models/model_library.cpp
    )
    target_link_libraries(aeon_models PUBLIC aeon_render)
    aeon_apply_warnings(aeon_models)

    # 5. Scene & HUD presentation
    add_library(aeon_scene STATIC
        src/scene/guard_station.cpp
        src/scene/basement_ramp.cpp
        src/scene/hud.cpp
        src/scene/scene_renderer.cpp
    )
    target_link_libraries(aeon_scene PUBLIC aeon_sim aeon_models)
    aeon_apply_warnings(aeon_scene)

    # 6. Desktop application
    add_executable(aeon_parking
        src/app/parking_main.cpp
    )
    target_link_libraries(aeon_parking PRIVATE aeon_scene)
    set_target_properties(aeon_parking PROPERTIES
        OUTPUT_NAME "aeon_parking_mingw"
        RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
    )
    aeon_apply_warnings(aeon_parking)
endif()

if(BUILD_TESTING)
    # Headless simulation library compiled with the lightweight GLM stub so CTest
    # runs cleanly even on machines without the OpenGL / GLM desktop SDK.
    add_library(aeon_sim_headless STATIC
        src/sim/parking_world.cpp
    )
    target_include_directories(aeon_sim_headless PUBLIC
        "${CMAKE_CURRENT_SOURCE_DIR}/include"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/stubs"
    )
    aeon_apply_warnings(aeon_sim_headless)

    add_executable(parking_world_tests tests/parking_world_tests.cpp)
    target_link_libraries(parking_world_tests PRIVATE aeon_sim_headless)
    aeon_apply_warnings(parking_world_tests)
    add_test(NAME parking_world_tests COMMAND parking_world_tests)

    add_executable(models_tests tests/models_tests.cpp)
    target_link_libraries(models_tests PRIVATE aeon_sim_headless)
    aeon_apply_warnings(models_tests)
    add_test(NAME models_tests COMMAND models_tests)

    add_executable(debug_full_state tests/debug_full_state.cpp)
    target_link_libraries(debug_full_state PRIVATE aeon_sim_headless)

    add_executable(debug_stuck tests/debug_stuck.cpp)
    target_link_libraries(debug_stuck PRIVATE aeon_sim_headless)
endif()

# assets/models/reference/vios.obj is kept as the supplied reference asset;
# Toyota Vios runtime geometry is generated procedurally in procedural_vios.cpp.
