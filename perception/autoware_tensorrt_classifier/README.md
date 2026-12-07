# TensorRT Classification for Efficient Dynamic Batched Inference

## Purpose

This package classifies arbitrary categories using TensorRT for efficient and faster inference.
Specifically, this optimizes preprocessing for efficient inference on embedded platform.
Moreover, we support dynamic batched inference in GPUs and DLAs.

## AMD GPUs (ROCm)

When CUDA is not found, the package builds with HIP on ROCm instead: its image preprocessing kernels compile with HIP, and the model runs on MIGraphX through the MIGraphX build of `autoware_tensorrt_common`. `autoware_cuda_utils` and `autoware_tensorrt_common` must be built for ROCm as well.

```bash
colcon build --packages-up-to autoware_tensorrt_classifier \
  --cmake-args -DCMAKE_PREFIX_PATH=/opt/rocm -DCMAKE_HIP_ARCHITECTURES=gfx942
```

Pass `-DAUTOWARE_HIP=ON` to build with HIP on a machine that also has CUDA. ROCm or MIGraphX installed outside `/opt/rocm` needs its prefix in `CMAKE_PREFIX_PATH` or `ROCM_PATH`.
