cmake_minimum_required(VERSION 3.22)
project(GridSentinel LANGUAGES C CXX CUDA)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

list(APPEND CMAKE_MODULE_PATH "${CMAKE_SOURCE_DIR}/cmake")

option(USE_MOCK_PSDK "Use mock PSDK for testing without hardware" OFF)
option(BUILD_TESTS "Build unit and integration tests" ON)

# --- Dependencies ---
find_package(CUDAToolkit REQUIRED)
find_package(TensorRT REQUIRED)
find_package(Protobuf REQUIRED)
find_package(PkgConfig REQUIRED)

pkg_check_modules(ZMQ REQUIRED libzmq)
pkg_check_modules(SPDLOG REQUIRED spdlog)

find_package(yaml-cpp REQUIRED)
find_package(nlohmann_json 3.11 REQUIRED)

if(NOT USE_MOCK_PSDK)
    find_package(PSDK REQUIRED)
endif()

# --- Core library ---
add_library(grid_sentinel_core STATIC
    src/core/config_manager.cpp
    src/core/event_bus.cpp
    src/core/application.cpp
)
target_include_directories(grid_sentinel_core PUBLIC
    ${CMAKE_SOURCE_DIR}/src
    ${SPDLOG_INCLUDE_DIRS}
)
target_link_libraries(grid_sentinel_core PUBLIC
    yaml-cpp::yaml-cpp
    nlohmann_json::nlohmann_json
    ${SPDLOG_LIBRARIES}
)

# --- PSDK layer ---
if(USE_MOCK_PSDK)
    add_library(psdk_layer STATIC
        tests/simulation/mock_psdk.cpp
    )
    target_compile_definitions(psdk_layer PUBLIC GRID_SENTINEL_MOCK_PSDK)
else()
    add_library(psdk_layer STATIC
        src/psdk/psdk_wrapper.cpp
        src/psdk/liveview_manager.cpp
        src/psdk/camera_manager.cpp
        src/psdk/flight_controller.cpp
        src/psdk/waypoint_manager.cpp
        src/psdk/widget_manager.cpp
        src/psdk/gimbal_manager.cpp
    )
    target_link_libraries(psdk_layer PUBLIC ${PSDK_LIBRARIES})
    target_include_directories(psdk_layer PUBLIC ${PSDK_INCLUDE_DIRS})
endif()
target_include_directories(psdk_layer PUBLIC ${CMAKE_SOURCE_DIR}/src)
target_link_libraries(psdk_layer PUBLIC grid_sentinel_core)

# --- Vision pipeline ---
add_library(vision_pipeline STATIC
    src/vision/frame_buffer.cpp
    src/vision/h264_decoder.cpp
    src/vision/thermal_processor.cpp
    src/vision/frame_router.cpp
)
target_link_libraries(vision_pipeline PUBLIC
    grid_sentinel_core
    CUDA::cudart
    CUDA::nppig
)
target_include_directories(vision_pipeline PUBLIC ${CMAKE_SOURCE_DIR}/src)

# --- Inference engine ---
add_library(inference_engine STATIC
    src/inference/trt_engine.cpp
    src/inference/yolo_detector.cpp
    src/inference/zmq_bridge.cpp
)
target_link_libraries(inference_engine PUBLIC
    vision_pipeline
    ${TensorRT_LIBRARIES}
    ${ZMQ_LIBRARIES}
    CUDA::cudart
)
target_include_directories(inference_engine PUBLIC
    ${CMAKE_SOURCE_DIR}/src
    ${TensorRT_INCLUDE_DIRS}
    ${ZMQ_INCLUDE_DIRS}
)

# --- Flight control ---
add_library(flight_control STATIC
    src/flight/orbit_planner.cpp
    src/flight/mission_injector.cpp
    src/flight/geofence_checker.cpp
)
target_link_libraries(flight_control PUBLIC psdk_layer grid_sentinel_core)
target_include_directories(flight_control PUBLIC ${CMAKE_SOURCE_DIR}/src)

# --- Overlay ---
add_library(overlay STATIC
    src/overlay/widget_renderer.cpp
    src/overlay/hud_elements.cpp
)
target_link_libraries(overlay PUBLIC psdk_layer grid_sentinel_core)
target_include_directories(overlay PUBLIC ${CMAKE_SOURCE_DIR}/src)

# --- Comms ---
add_library(comms STATIC
    src/comms/connectivity_manager.cpp
    src/comms/mqtt_client.cpp
    src/comms/data_sync.cpp
)
target_link_libraries(comms PUBLIC
    grid_sentinel_core
    ${ZMQ_LIBRARIES}
)
target_include_directories(comms PUBLIC ${CMAKE_SOURCE_DIR}/src ${ZMQ_INCLUDE_DIRS})

# --- Main executable ---
add_executable(grid_sentinel src/main.cpp)
target_link_libraries(grid_sentinel PRIVATE
    grid_sentinel_core
    psdk_layer
    vision_pipeline
    inference_engine
    flight_control
    overlay
    comms
)

# --- Tests ---
if(BUILD_TESTS)
    enable_testing()
    find_package(GTest REQUIRED)
    add_subdirectory(tests)
endif()

# --- Install ---
install(TARGETS grid_sentinel DESTINATION bin)
install(DIRECTORY config/ DESTINATION etc/grid_sentinel)
