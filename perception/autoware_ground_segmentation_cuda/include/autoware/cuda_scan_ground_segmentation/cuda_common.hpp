// Copyright 2025 TIER IV, Inc.
//
// Licensed under the Apache License, Version 2.0 (the "License");
// you may not use this file except in compliance with the License.
// You may obtain a copy of the License at
//
//     http://www.apache.org/licenses/LICENSE-2.0
//
// Unless required by applicable law or agreed to in writing, software
// distributed under the License is distributed on an "AS IS" BASIS,
// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
// See the License for the specific language governing permissions and
// limitations under the License.

#ifndef AUTOWARE__CUDA_SCAN_GROUND_SEGMENTATION__CUDA_COMMON_HPP_
#define AUTOWARE__CUDA_SCAN_GROUND_SEGMENTATION__CUDA_COMMON_HPP_

#include "autoware/cuda_scan_ground_segmentation/cuda_runtime_compat.hpp"

#include <autoware/cuda_utils/cuda_check_error.hpp>

#if !defined(__HIP_PLATFORM_AMD__)
#include <cuda_runtime.h>
#endif

#ifndef CUDA_HOSTDEV
#define CUDA_HOSTDEV __forceinline__ __host__ __device__
#endif

#ifndef BLOCK_SIZE_X
#define BLOCK_SIZE_X (256)
#endif

#ifndef WARP_SIZE
#define WARP_SIZE (32)
#endif

#ifndef FULL_MASK
#if defined(__HIP_PLATFORM_AMD__)
// HIP masks are 64-bit and name lanes of the wavefront. A 64-wide wavefront holds two groups of
// WARP_SIZE threads, so the mask names the lanes of the calling thread's group.
#define FULL_MASK (0xFFFFFFFFull << (__lane_id() & ~(WARP_SIZE - 1)))
#else
#define FULL_MASK (0xFFFFFFFF)
#endif
#endif

#endif  // AUTOWARE__CUDA_SCAN_GROUND_SEGMENTATION__CUDA_COMMON_HPP_
