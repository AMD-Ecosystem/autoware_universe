// Copyright 2026 The Autoware Foundation
//
// Licensed under the Apache License, Version 2.0 (the "License");
// you may not use this file except in compliance with the License.
// You may obtain a copy of the License at
//
//     http://www.apache.org/licenses/LICENSE-2.0
//
// Unless required by applicable law or agreed to in writing, software
// distributed under the License is distributed on an "AS IS" BASIS,
// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
// See the License for the specific language governing permissions and
// limitations under the License.

#ifndef AUTOWARE__CUDA_SCAN_GROUND_SEGMENTATION__CUDA_RUNTIME_COMPAT_HPP_
#define AUTOWARE__CUDA_SCAN_GROUND_SEGMENTATION__CUDA_RUNTIME_COMPAT_HPP_

// Maps the CUDA runtime names and CUB used by this package to HIP when building for AMD GPUs.
// With CUDA it is empty: the sources include the CUDA headers themselves.

#if defined(__HIP_PLATFORM_AMD__)

#include <hip/hip_runtime.h>

#if defined(__HIPCC__)
#include <hipcub/hipcub.hpp>

namespace cub = hipcub;
#endif

// Types
#define cudaError_t hipError_t
#define cudaStream_t hipStream_t
#define cudaMemPool_t hipMemPool_t
#define cudaMemPoolProps hipMemPoolProps

// Constants
#define cudaSuccess hipSuccess
#define cudaErrorInvalidValue hipErrorInvalidValue
#define cudaErrorLaunchFailure hipErrorLaunchFailure
#define cudaMemcpyHostToDevice hipMemcpyHostToDevice
#define cudaMemcpyDeviceToHost hipMemcpyDeviceToHost
#define cudaMemcpyDeviceToDevice hipMemcpyDeviceToDevice
#define cudaMemAllocationTypePinned hipMemAllocationTypePinned
#define cudaMemLocationTypeDevice hipMemLocationTypeDevice
#define cudaMemPoolAttrReleaseThreshold hipMemPoolAttrReleaseThreshold

// Errors and devices
#define cudaGetLastError hipGetLastError
#define cudaGetDevice hipGetDevice

// Memory
#define cudaMalloc hipMalloc
#define cudaMallocAsync hipMallocAsync
#define cudaMemcpyAsync hipMemcpyAsync
#define cudaMemsetAsync hipMemsetAsync
#define cudaMemPoolCreate hipMemPoolCreate
#define cudaMemPoolDestroy hipMemPoolDestroy
#define cudaMemPoolSetAttribute hipMemPoolSetAttribute
#define cudaMallocFromPoolAsync hipMallocFromPoolAsync
#define cudaFreeAsync hipFreeAsync

// Streams
#define cudaStreamCreate hipStreamCreate
#define cudaStreamDestroy hipStreamDestroy
#define cudaStreamSynchronize hipStreamSynchronize

#endif

#endif  // AUTOWARE__CUDA_SCAN_GROUND_SEGMENTATION__CUDA_RUNTIME_COMPAT_HPP_
