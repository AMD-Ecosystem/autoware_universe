cmake_minimum_required(VERSION 3.5)
project(autoware_tensorrt_classifier)

set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -std=c++17 -O3 -Wno-write-strings -fopenmp -Wall")

find_package(autoware_cmake REQUIRED)
autoware_package()

# TODO(amadeuszsz): Remove -Wno-deprecated-declarations once removing implicit quantization
add_compile_options(-Wno-deprecated-declarations)

option(AUTOWARE_HIP "Build with HIP and MIGraphX for AMD GPUs even if CUDA is found" OFF)
if(NOT AUTOWARE_HIP)
  find_package(CUDA)
  find_package(TENSORRT)
endif()
find_package(OpenCV REQUIRED)

# cspell: ignore migraphx, rocm
set(USE_HIP FALSE)
if(NOT CUDA_FOUND)
  find_package(hip CONFIG QUIET PATHS $ENV{ROCM_PATH} /opt/rocm)
  if(hip_FOUND AND autoware_tensorrt_common_BACKEND STREQUAL "migraphx")
    if(AUTOWARE_HIP)
      message(STATUS "AUTOWARE_HIP is ON, building ${PROJECT_NAME} with HIP ${hip_VERSION} and MIGraphX")
    else()
      message(STATUS "cuda is not found, building ${PROJECT_NAME} with HIP ${hip_VERSION} and MIGraphX")
    endif()
    enable_language(HIP)
    set(USE_HIP TRUE)
    # hipError_t is [[nodiscard]]; the sources ignore some results on purpose, as on CUDA.
    add_compile_options(-Wno-error=unused-result)
  elseif(AUTOWARE_HIP)
    message(FATAL_ERROR "AUTOWARE_HIP is ON, but HIP or the MIGraphX build of "
      "autoware_tensorrt_common is not found. Add the ROCm prefix to CMAKE_PREFIX_PATH or set ROCM_PATH.")
  endif()
endif()

if(NOT USE_HIP AND NOT (CUDA_FOUND AND TENSORRT_FOUND))
  message(WARNING "cuda, tensorrt libraries are not found")
  return()
endif()

ament_auto_add_library(${PROJECT_NAME} SHARED
  src/tensorrt_classifier.cpp
)

ament_target_dependencies(${PROJECT_NAME}
  rclcpp
  OpenCV
)

  list(APPEND CUDA_NVCC_FLAGS "-gencode arch=compute_75,code=sm_75")
  list(APPEND CUDA_NVCC_FLAGS "-gencode arch=compute_86,code=sm_86")
  list(APPEND CUDA_NVCC_FLAGS "-gencode arch=compute_87,code=sm_87")
  list(APPEND CUDA_NVCC_FLAGS "-gencode arch=compute_89,code=sm_89")
  if(CUDA_VERSION VERSION_GREATER_EQUAL "12.8")
    if(CUDA_VERSION VERSION_LESS "13.0")
      list(APPEND CUDA_NVCC_FLAGS "-gencode arch=compute_101,code=sm_101")
    else()  # CUDA 13.0 renamed SM101 to SM110
      list(APPEND CUDA_NVCC_FLAGS "-gencode arch=compute_110,code=sm_110")
    endif()
    list(APPEND CUDA_NVCC_FLAGS "-gencode arch=compute_120,code=sm_120")
    list(APPEND CUDA_NVCC_FLAGS "-gencode arch=compute_120,code=compute_120")
  else()
    list(APPEND CUDA_NVCC_FLAGS "-gencode arch=compute_89,code=compute_89")
  endif()

if(USE_HIP)
  set_source_files_properties(src/preprocess.cu PROPERTIES LANGUAGE HIP)
  add_library(${PROJECT_NAME}_gpu_preprocess SHARED
    src/preprocess.cu
  )
  target_link_libraries(${PROJECT_NAME}_gpu_preprocess hip::host)
  # nvcc never saw the -Werror that autoware_package() adds; keep the kernels' warnings as warnings.
  set_target_properties(${PROJECT_NAME}_gpu_preprocess PROPERTIES COMPILE_WARNING_AS_ERROR OFF)
else()
  cuda_add_library(${PROJECT_NAME}_gpu_preprocess
    SHARED
    src/preprocess.cu
  )
endif()

target_include_directories(${PROJECT_NAME}_gpu_preprocess
  PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include/${PROJECT_NAME}>
    ${TENSORRT_INCLUDE_DIRS}
)

target_link_libraries(${PROJECT_NAME}
  ${TENSORRT_LIBRARIES}
  ${PROJECT_NAME}_gpu_preprocess
  stdc++fs
)

install(
  TARGETS ${PROJECT_NAME}_gpu_preprocess
  LIBRARY DESTINATION lib
)

target_compile_definitions(${PROJECT_NAME} PRIVATE
  TENSORRT_VERSION_MAJOR=${TENSORRT_VERSION_MAJOR}
)

list(APPEND ${PROJECT_NAME}_LIBRARIES "${PROJECT_NAME}")

if(BUILD_TESTING)
  find_package(ament_lint_auto REQUIRED)
  ament_lint_auto_find_test_dependencies()
endif()

ament_export_include_directories(include)
if(NOT USE_HIP)
  ament_export_dependencies(CUDA)
  ament_export_dependencies(tensorrt_cmake_module)
  ament_export_dependencies(TENSORRT)
endif()

ament_auto_package()
