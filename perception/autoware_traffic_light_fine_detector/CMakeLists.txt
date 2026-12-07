cmake_minimum_required(VERSION 3.14)
project(autoware_traffic_light_fine_detector)

find_package(autoware_cmake REQUIRED)
autoware_package()

add_compile_options(-Wno-deprecated-declarations)

option(CUDA_VERBOSE "Verbose output of CUDA modules" OFF)

find_package(OpenCV REQUIRED)

# set flags for CUDA availability
option(CUDA_AVAIL "CUDA available" OFF)
option(AUTOWARE_HIP "Build with HIP and MIGraphX for AMD GPUs even if CUDA is found" OFF)
if(NOT AUTOWARE_HIP)
  find_package(CUDA)
endif()
if(CUDA_FOUND)
  find_library(CUBLAS_LIBRARIES cublas HINTS
    ${CUDA_TOOLKIT_ROOT_DIR}/lib64
    ${CUDA_TOOLKIT_ROOT_DIR}/lib
  )
  if(CUDA_VERBOSE)
    message(STATUS "CUDA is available!")
    message(STATUS "CUDA Libs: ${CUDA_LIBRARIES}")
    message(STATUS "CUDA Headers: ${CUDA_INCLUDE_DIRS}")
  endif()
  set(CUDA_AVAIL ON)
else()
  message(STATUS "CUDA NOT FOUND")
  set(CUDA_AVAIL OFF)
endif()

# set flags for TensorRT availability
option(TRT_AVAIL "TensorRT available" OFF)
# try to find the tensorRT modules
find_library(NVINFER NAMES nvinfer)
find_library(NVONNXPARSER nvonnxparser)
find_library(NVINFER_PLUGIN NAMES nvinfer_plugin)
if(NVINFER AND NVONNXPARSER AND NVINFER_PLUGIN)
  if(CUDA_VERBOSE)
    message(STATUS "TensorRT is available!")
    message(STATUS "NVINFER: ${NVINFER}")
    message(STATUS "NVINFER_PLUGIN: ${NVINFER_PLUGIN}")
    message(STATUS "NVONNXPARSER: ${NVONNXPARSER}")
  endif()
  set(TRT_AVAIL ON)
else()
  message(STATUS "TensorRT is NOT Available")
  set(TRT_AVAIL OFF)
endif()

# cspell: ignore migraphx, rocm
# set flags for HIP availability (AMD GPUs, with autoware_tensorrt_common built on MIGraphX)
set(HIP_AVAIL OFF)
if(NOT CUDA_FOUND)
  if(autoware_tensorrt_common_BACKEND STREQUAL "migraphx")
    if(AUTOWARE_HIP)
      message(STATUS "AUTOWARE_HIP is ON, building ${PROJECT_NAME} with HIP and MIGraphX")
    else()
      message(STATUS "cuda is not found, building ${PROJECT_NAME} with HIP and MIGraphX")
    endif()
    set(HIP_AVAIL ON)
    # hipError_t is [[nodiscard]]; the sources ignore some results on purpose, as on CUDA.
    add_compile_options(-Wno-error=unused-result)
    # TensorRT comes from autoware_tensorrt_common; empty what the CUDA and TensorRT searches left.
    set(CUDA_INCLUDE_DIRS "")
    set(CUDA_LIBRARIES "")
    set(NVINFER "")
    set(NVONNXPARSER "")
    set(NVINFER_PLUGIN "")
  elseif(AUTOWARE_HIP)
    message(FATAL_ERROR "AUTOWARE_HIP is ON, but the MIGraphX build of autoware_tensorrt_common "
      "is not found. Add the ROCm prefix to CMAKE_PREFIX_PATH or set ROCM_PATH.")
  endif()
endif()

if((TRT_AVAIL AND CUDA_AVAIL) OR HIP_AVAIL)
  include_directories(
    ${OpenCV_INCLUDE_DIRS}
    ${CUDA_INCLUDE_DIRS}
  )

  ament_auto_add_library(${PROJECT_NAME} SHARED
    src/traffic_light_fine_detector_node.cpp
    src/traffic_light_fine_detector_process.cpp
  )

  target_include_directories(${PROJECT_NAME} PUBLIC
    lib/include
  )

  target_link_libraries(${PROJECT_NAME}
    ${NVINFER}
    ${NVONNXPARSER}
    ${NVINFER_PLUGIN}
    ${CUDA_LIBRARIES}
    ${CUBLAS_LIBRARIES}
    ${OpenCV_LIB}
    stdc++fs
  )

  rclcpp_components_register_node(${PROJECT_NAME}
    PLUGIN "autoware::traffic_light::TrafficLightFineDetectorNode"
    EXECUTABLE traffic_light_fine_detector_node
  )

  ament_auto_package(INSTALL_TO_SHARE
    launch
    config
  )

  if(BUILD_TESTING)
    find_package(ament_cmake_gtest REQUIRED)
    ament_auto_add_gtest(test_utils
      test/test_utils.cpp
    )
  endif()

else()
  message(STATUS "TrafficLightFineDetector won't be built, CUDA and/or TensorRT were not found.")
  # to avoid launch file missing without a gpu
  ament_auto_package(INSTALL_TO_SHARE
    launch
    config
  )
endif()
