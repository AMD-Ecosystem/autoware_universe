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

#ifndef AUTOWARE__DIFFUSION_PLANNER__CUDA_RUNTIME_COMPAT_HPP_
#define AUTOWARE__DIFFUSION_PLANNER__CUDA_RUNTIME_COMPAT_HPP_

// Maps the CUDA runtime names used by this package to HIP when building for AMD GPUs.
// With CUDA it is empty: the sources include the CUDA headers themselves.

#if defined(__HIP_PLATFORM_AMD__)

#include <hip/hip_runtime.h>

// Types
#define cudaStream_t hipStream_t
#define cudaGraph_t hipGraph_t
#define cudaGraphExec_t hipGraphExec_t

// Constants
#define cudaSuccess hipSuccess
#define cudaHostAllocDefault hipHostAllocDefault
#define cudaMemcpyHostToDevice hipMemcpyHostToDevice
#define cudaMemcpyDeviceToHost hipMemcpyDeviceToHost
#define cudaStreamCaptureModeGlobal hipStreamCaptureModeGlobal

// Memory
#define cudaMemcpyAsync hipMemcpyAsync

// Streams and events
#define cudaStreamCreate hipStreamCreate
#define cudaStreamDestroy hipStreamDestroy
#define cudaStreamSynchronize hipStreamSynchronize

// Graphs
#define cudaStreamBeginCapture hipStreamBeginCapture
#define cudaStreamEndCapture hipStreamEndCapture
#define cudaGraphInstantiate hipGraphInstantiateWithFlags
#define cudaGraphLaunch hipGraphLaunch
#define cudaGraphDestroy hipGraphDestroy
#define cudaGraphExecDestroy hipGraphExecDestroy

#endif

#endif  // AUTOWARE__DIFFUSION_PLANNER__CUDA_RUNTIME_COMPAT_HPP_
