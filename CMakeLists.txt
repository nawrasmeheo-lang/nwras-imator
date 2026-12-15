cmake_minimum_required(VERSION 3.20)
cmake_policy(SET CMP0091 NEW)
project(NwrasImatorUI LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(FetchContent)

FetchContent_Declare(
    glfw
    GIT_REPOSITORY https://github.com/glfw/glfw.git
    GIT_TAG 3.4
    GIT_SHALLOW TRUE
)
set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(glfw)

FetchContent_Declare(
    imgui
    GIT_REPOSITORY https://github.com/ocornut/imgui.git
    GIT_TAG docking
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(imgui)

add_library(imgui_lib
    ${imgui_SOURCE_DIR}/imgui.cpp
    ${imgui_SOURCE_DIR}/imgui_draw.cpp
    ${imgui_SOURCE_DIR}/imgui_tables.cpp
    ${imgui_SOURCE_DIR}/imgui_widgets.cpp
    ${imgui_SOURCE_DIR}/backends/imgui_impl_glfw.cpp
    ${imgui_SOURCE_DIR}/backends/imgui_impl_opengl3.cpp
)
target_include_directories(imgui_lib PUBLIC ${imgui_SOURCE_DIR} ${imgui_SOURCE_DIR}/backends)
target_link_libraries(imgui_lib PUBLIC glfw)

find_package(OpenGL REQUIRED)
add_executable(nwras-imator src/main.cpp src/plugin_manager.cpp src/render_backend.cpp src/render_scene.cpp src/low_end_viewport.cpp src/engine_core.cpp src/mesh_primitives.cpp src/scene_model.cpp src/material_system.cpp src/game_runtime.cpp src/cpu_renderer.cpp src/animation_system.cpp)
target_include_directories(nwras-imator PRIVATE plugins/native/include src)
target_link_libraries(nwras-imator PRIVATE imgui_lib OpenGL::GL ${CMAKE_DL_LIBS})

# Build plugin modules and place each module next to its manifest.
add_library(nwras-animation MODULE plugins/examples/cpp/animation_plugin.cpp)
target_include_directories(nwras-animation PRIVATE plugins/native/include)
set_target_properties(nwras-animation PROPERTIES OUTPUT_NAME "nwras_animation")
add_custom_command(TARGET nwras-animation POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E make_directory "${CMAKE_BINARY_DIR}/plugins/examples/animation"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "$<TARGET_FILE:nwras-animation>"
        "${CMAKE_BINARY_DIR}/plugins/examples/animation/$<TARGET_FILE_NAME:nwras-animation>"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${CMAKE_SOURCE_DIR}/plugins/examples/animation/manifest.json"
        "${CMAKE_BINARY_DIR}/plugins/examples/animation/manifest.json"
)

add_library(nwras-example-hello MODULE plugins/examples/cpp/hello_plugin.cpp)
target_include_directories(nwras-example-hello PRIVATE plugins/native/include)
set_target_properties(nwras-example-hello PROPERTIES OUTPUT_NAME "hello_plugin")
add_custom_command(TARGET nwras-example-hello POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E make_directory "${CMAKE_BINARY_DIR}/plugins/examples/cpp"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "$<TARGET_FILE:nwras-example-hello>"
        "${CMAKE_BINARY_DIR}/plugins/examples/cpp/$<TARGET_FILE_NAME:nwras-example-hello>"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${CMAKE_SOURCE_DIR}/plugins/examples/cpp/manifest.json"
        "${CMAKE_BINARY_DIR}/plugins/examples/cpp/manifest.json"
)

include(CTest)
if(BUILD_TESTING)
    add_executable(nwras-render-backend-tests tests/render_backend_tests.cpp src/render_backend.cpp)
    target_include_directories(nwras-render-backend-tests PRIVATE src)
    add_test(NAME render-backend-registry COMMAND nwras-render-backend-tests)

    add_executable(nwras-render-scene-tests tests/render_scene_tests.cpp src/render_scene.cpp)
    target_include_directories(nwras-render-scene-tests PRIVATE src)
    add_test(NAME render-scene-validation COMMAND nwras-render-scene-tests)

    add_executable(nwras-engine-core-tests tests/engine_core_tests.cpp src/engine_core.cpp)
    target_include_directories(nwras-engine-core-tests PRIVATE src)
    add_test(NAME engine-core-validation COMMAND nwras-engine-core-tests)

    add_executable(nwras-mesh-primitives-tests tests/mesh_primitives_tests.cpp src/mesh_primitives.cpp)
    target_include_directories(nwras-mesh-primitives-tests PRIVATE src)
    add_test(NAME mesh-primitives-validation COMMAND nwras-mesh-primitives-tests)

    add_executable(nwras-scene-model-tests
        tests/scene_model_tests.cpp src/scene_model.cpp src/engine_core.cpp
        src/mesh_primitives.cpp src/material_system.cpp)
    target_include_directories(nwras-scene-model-tests PRIVATE src)
    add_test(NAME scene-model-validation COMMAND nwras-scene-model-tests)

    add_executable(nwras-material-system-tests tests/material_system_tests.cpp src/material_system.cpp)
    target_include_directories(nwras-material-system-tests PRIVATE src)
    add_test(NAME material-system-validation COMMAND nwras-material-system-tests)

    add_executable(nwras-game-runtime-tests tests/game_runtime_tests.cpp src/game_runtime.cpp src/scene_model.cpp src/engine_core.cpp src/mesh_primitives.cpp src/material_system.cpp)
    target_include_directories(nwras-game-runtime-tests PRIVATE src)
    add_test(NAME game-runtime-validation COMMAND nwras-game-runtime-tests)

    add_executable(nwras-cpu-renderer-tests tests/cpu_renderer_tests.cpp src/cpu_renderer.cpp src/render_scene.cpp)
    target_include_directories(nwras-cpu-renderer-tests PRIVATE src)
    add_test(NAME cpu-renderer-validation COMMAND nwras-cpu-renderer-tests)

    add_executable(nwras-animation-system-tests tests/animation_system_tests.cpp src/animation_system.cpp src/engine_core.cpp)
    target_include_directories(nwras-animation-system-tests PRIVATE src)
    add_test(NAME animation-system-validation COMMAND nwras-animation-system-tests)
endif()
