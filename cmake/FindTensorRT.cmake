# FindTensorRT.cmake - Locate NVIDIA TensorRT
#
# Sets:
#   TensorRT_FOUND
#   TensorRT_INCLUDE_DIRS
#   TensorRT_LIBRARIES

find_path(TensorRT_INCLUDE_DIR
    NAMES NvInfer.h
    PATHS
        /usr/include/aarch64-linux-gnu
        /usr/include/x86_64-linux-gnu
        /usr/local/cuda/include
        $ENV{TENSORRT_ROOT}/include
)

find_library(TensorRT_LIBRARY_NVINFER
    NAMES nvinfer
    PATHS
        /usr/lib/aarch64-linux-gnu
        /usr/lib/x86_64-linux-gnu
        $ENV{TENSORRT_ROOT}/lib
)

find_library(TensorRT_LIBRARY_NVINFER_PLUGIN
    NAMES nvinfer_plugin
    PATHS
        /usr/lib/aarch64-linux-gnu
        /usr/lib/x86_64-linux-gnu
        $ENV{TENSORRT_ROOT}/lib
)

find_library(TensorRT_LIBRARY_NVPARSERS
    NAMES nvparsers
    PATHS
        /usr/lib/aarch64-linux-gnu
        /usr/lib/x86_64-linux-gnu
        $ENV{TENSORRT_ROOT}/lib
)

find_library(TensorRT_LIBRARY_NVONNXPARSER
    NAMES nvonnxparser
    PATHS
        /usr/lib/aarch64-linux-gnu
        /usr/lib/x86_64-linux-gnu
        $ENV{TENSORRT_ROOT}/lib
)

include(FindPackageHandleStandardArgs)
find_package_handle_standard_args(TensorRT
    REQUIRED_VARS TensorRT_LIBRARY_NVINFER TensorRT_INCLUDE_DIR
)

if(TensorRT_FOUND)
    set(TensorRT_INCLUDE_DIRS ${TensorRT_INCLUDE_DIR})
    set(TensorRT_LIBRARIES
        ${TensorRT_LIBRARY_NVINFER}
        ${TensorRT_LIBRARY_NVINFER_PLUGIN}
        ${TensorRT_LIBRARY_NVPARSERS}
        ${TensorRT_LIBRARY_NVONNXPARSER}
    )
endif()
