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

#ifndef AUTOWARE__LIDAR_FRNET__CUDA_RUNTIME_COMPAT_HPP_
#define AUTOWARE__LIDAR_FRNET__CUDA_RUNTIME_COMPAT_HPP_

// Maps the CUDA runtime names, half type, CUB and Thrust policies used by this package to HIP when
// building for AMD GPUs.

#if defined(__HIP_PLATFORM_AMD__)

#include <hip/hip_fp16.h>
#include <hip/hip_runtime.h>

#if defined(__HIPCC__)
#include <hipcub/device/device_radix_sort.hpp>

#include <thrust/system/hip/execution_policy.h>

namespace cub = hipcub;
namespace thrust
{
namespace cuda = ::thrust::hip;
}  // namespace thrust
#endif

// Types
#define cudaError_t hipError_t
#define cudaStream_t hipStream_t

// Constants
#define cudaErrorInvalidValue hipErrorInvalidValue
#define cudaMemcpyHostToDevice hipMemcpyHostToDevice
#define cudaMemcpyDeviceToHost hipMemcpyDeviceToHost
#define cudaMemcpyDeviceToDevice hipMemcpyDeviceToDevice

// Errors and devices
#define cudaGetLastError hipGetLastError

// Memory
#define cudaMemcpyAsync hipMemcpyAsync
#define cudaMemcpyToSymbol hipMemcpyToSymbol

// Streams and events
#define cudaStreamCreate hipStreamCreate
#define cudaStreamSynchronize hipStreamSynchronize

#else

#include <cuda_fp16.h>
#include <cuda_runtime.h>

#if defined(__CUDACC__)
#include <cub/device/device_radix_sort.cuh>
#endif

#endif

#endif  // AUTOWARE__LIDAR_FRNET__CUDA_RUNTIME_COMPAT_HPP_
