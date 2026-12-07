cmake_minimum_required(VERSION 3.14)
project(autoware_lidar_transfusion)

find_package(autoware_cmake REQUIRED)
autoware_package()

add_compile_options(-Wno-deprecated-declarations)

option(CUDA_VERBOSE "Verbose output of CUDA modules" OFF)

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
    message("CUDA is available!")
    message("CUDA Libs: ${CUDA_LIBRARIES}")
    message("CUDA Headers: ${CUDA_INCLUDE_DIRS}")
  endif()
  # Note: cublas_device was depreciated in CUDA version 9.2
  #       https://forums.developer.nvidia.com/t/where-can-i-find-libcublas-device-so-or-libcublas-device-a/67251/4
  #       In LibTorch, CUDA_cublas_device_LIBRARY is used.
  unset(CUDA_cublas_device_LIBRARY CACHE)
  set(CUDA_AVAIL ON)
else()
  message("CUDA NOT FOUND")
  set(CUDA_AVAIL OFF)
endif()

# set flags for TensorRT availability
option(TRT_AVAIL "TensorRT available" OFF)
# try to find the tensorRT modules
find_library(NVINFER nvinfer)
find_library(NVONNXPARSER nvonnxparser)
if(NVINFER AND NVONNXPARSER)
  if(CUDA_VERBOSE)
    message("TensorRT is available!")
    message("NVINFER: ${NVINFER}")
    message("NVONNXPARSER: ${NVONNXPARSER}")
  endif()
  set(TRT_AVAIL ON)
else()
  message("TensorRT is NOT Available")
  set(TRT_AVAIL OFF)
endif()

# cspell: ignore migraphx, rocm, rocprim, rocthrust
# set flags for HIP availability (AMD GPUs, with autoware_tensorrt_common built on MIGraphX)
set(HIP_AVAIL OFF)
if(NOT CUDA_FOUND)
  find_package(hip CONFIG QUIET PATHS $ENV{ROCM_PATH} /opt/rocm)
  find_package(rocthrust CONFIG QUIET PATHS $ENV{ROCM_PATH} /opt/rocm)
  if(hip_FOUND AND rocthrust_FOUND AND autoware_tensorrt_common_BACKEND STREQUAL "migraphx")
    if(AUTOWARE_HIP)
      message(STATUS "AUTOWARE_HIP is ON, building ${PROJECT_NAME} with HIP ${hip_VERSION} and MIGraphX")
    else()
      message(STATUS "cuda is not found, building ${PROJECT_NAME} with HIP ${hip_VERSION} and MIGraphX")
    endif()
    enable_language(HIP)
    set(HIP_AVAIL ON)
    # hipError_t is [[nodiscard]]; the sources ignore some results on purpose, as on CUDA.
    add_compile_options(-Wno-error=unused-result)
    # TensorRT comes from autoware_tensorrt_common; empty what the CUDA and TensorRT searches left.
    set(CUDA_LIBRARIES "")
    set(CUDA_curand_LIBRARY "")
    set(NVINFER "")
    set(NVONNXPARSER "")
    # The host sources include Thrust headers too: give them rocThrust's include directories,
    # since roc::rocthrust would compile them as HIP.
    get_target_property(rocthrust_INCLUDE_DIRS roc::rocthrust INTERFACE_INCLUDE_DIRECTORIES)
    get_target_property(rocprim_INCLUDE_DIRS roc::rocprim INTERFACE_INCLUDE_DIRECTORIES)
    set(CUDA_INCLUDE_DIRS ${rocthrust_INCLUDE_DIRS} ${rocprim_INCLUDE_DIRS})
  elseif(AUTOWARE_HIP)
    message(FATAL_ERROR "AUTOWARE_HIP is ON, but HIP, rocThrust or the MIGraphX build of "
      "autoware_tensorrt_common is not found. Add the ROCm prefix to CMAKE_PREFIX_PATH or set ROCM_PATH.")
  endif()
endif()

if((TRT_AVAIL AND CUDA_AVAIL) OR HIP_AVAIL)
  find_package(ament_cmake_auto REQUIRED)
  ament_auto_find_build_dependencies()

  include_directories(
    include
    ${CUDA_INCLUDE_DIRS}
  )

  if(CMAKE_BUILD_TYPE STREQUAL "Debug")
    set(CMAKE_CUDA_FLAGS ${CMAKE_CUDA_FLAGS} "-g -G")
    set(CUDA_NVCC_FLAGS "-g -G")
  endif()

  ament_auto_add_library(${PROJECT_NAME}_lib SHARED
    lib/detection_class_remapper.cpp
    lib/preprocess/voxel_generator.cpp
    lib/preprocess/pointcloud_densification.cpp
    lib/ros_utils.cpp
    lib/transfusion_trt.cpp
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

  set(${PROJECT_NAME}_cuda_sources
    lib/postprocess/circle_nms_kernel.cu
    lib/postprocess/postprocess_kernel.cu
    lib/preprocess/preprocess_kernel.cu
  )
  if(HIP_AVAIL)
    set_source_files_properties(${${PROJECT_NAME}_cuda_sources} PROPERTIES LANGUAGE HIP)
    add_library(${PROJECT_NAME}_cuda_lib SHARED ${${PROJECT_NAME}_cuda_sources})
    target_link_libraries(${PROJECT_NAME}_cuda_lib PUBLIC hip::host PRIVATE roc::rocthrust)
    # nvcc never saw the -Werror that autoware_package() adds; keep the kernels' warnings as warnings.
    set_target_properties(${PROJECT_NAME}_cuda_lib PROPERTIES COMPILE_WARNING_AS_ERROR OFF)
    target_link_libraries(${PROJECT_NAME}_lib hip::host)
  else()
    cuda_add_library(${PROJECT_NAME}_cuda_lib SHARED ${${PROJECT_NAME}_cuda_sources})
  endif()

  target_link_libraries(${PROJECT_NAME}_lib
    ${NVINFER}
    ${NVONNXPARSER}
    ${CUDA_LIBRARIES}
    ${CUBLAS_LIBRARIES}
    ${CUDA_curand_LIBRARY}
    ${PROJECT_NAME}_cuda_lib
  )

  target_include_directories(${PROJECT_NAME}_lib
    PUBLIC
      $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
      $<INSTALL_INTERFACE:include>
  )

  # To suppress unknown-pragmas error. The root-cause is CUB library in CUDA 11.6.
  # This issue was fixed by https://github.com/NVIDIA/cub/commit/7d608bf1dc14553e2fb219eabeed80b76621b6fe
  target_include_directories(${PROJECT_NAME}_lib
    SYSTEM PUBLIC
    ${CUDA_INCLUDE_DIRS}
  )

  ament_auto_add_library(${PROJECT_NAME}_component SHARED
    src/lidar_transfusion_node.cpp
  )

  target_link_libraries(${PROJECT_NAME}_component
    ${PROJECT_NAME}_lib
  )

  rclcpp_components_register_node(${PROJECT_NAME}_component
    PLUGIN "autoware::lidar_transfusion::LidarTransfusionNode"
    EXECUTABLE ${PROJECT_NAME}_node
  )

  install(
    TARGETS ${PROJECT_NAME}_cuda_lib
    DESTINATION lib
  )

  if(BUILD_TESTING)
    find_package(ament_lint_auto REQUIRED)
    ament_lint_auto_find_test_dependencies()

    find_package(ament_cmake_gtest REQUIRED)
    ament_auto_add_gtest(test_detection_class_remapper
      test/test_detection_class_remapper.cpp
    )
    ament_auto_add_gtest(test_ros_utils
      test/test_ros_utils.cpp
    )
    # Temporary disabled, tracked by:
    # https://github.com/autowarefoundation/autoware_universe/issues/7724
    # ament_auto_add_gtest(test_voxel_generator
    #   test/test_voxel_generator.cpp
    # )

    # # preprocess kernel test
    # add_executable(test_preprocess_kernel
    #   test/test_preprocess_kernel.cpp
    # )
    # target_include_directories(test_preprocess_kernel PUBLIC
    #   ${test_preprocess_kernel_SOURCE_DIR}
    # )
    # target_link_libraries(test_preprocess_kernel
    #   ${PROJECT_NAME}_cuda_lib
    #   gtest
    #   gtest_main
    # )
    # ament_add_test(test_preprocess_kernel
    #   GENERATE_RESULT_FOR_RETURN_CODE_ZERO
    #   COMMAND "$<TARGET_FILE:test_preprocess_kernel>"
    # )

    # # postprocess kernel test
    # add_executable(test_postprocess_kernel
    #   test/test_postprocess_kernel.cpp
    # )
    # target_include_directories(test_postprocess_kernel PUBLIC
    #   ${test_postprocess_kernel_SOURCE_DIR}
    # )
    # target_link_libraries(test_postprocess_kernel
    #   ${PROJECT_NAME}_cuda_lib
    #   gtest
    #   gtest_main
    # )
    # ament_add_test(test_postprocess_kernel
    #   GENERATE_RESULT_FOR_RETURN_CODE_ZERO
    #   COMMAND "$<TARGET_FILE:test_postprocess_kernel>"
    # )

  endif()

  ament_auto_package(
    INSTALL_TO_SHARE
      launch
      config
  )

else()
  find_package(ament_cmake_auto REQUIRED)
  ament_auto_find_build_dependencies()

  autoware_ament_auto_package(
    INSTALL_TO_SHARE
      launch
  )
endif()
