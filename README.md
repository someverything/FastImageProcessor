# High-Performance Image Processor (C++)

A lightweight, zero-dependency, and highly optimized C++ engine for image processing. This project demonstrates fundamental High-Performance Computing (HPC) concepts, memory optimization, and core Computer Vision (CV) algorithms from scratch.

## Why this project?
This tool was built to deeply understand the mechanics behind **Convolutional Neural Networks (CNNs)** and CPU optimization before transitioning to GPU/CUDA programming. Instead of using heavy libraries like OpenCV, all matrix convolutions, multithreading, and memory allocations are implemented manually to ensure maximum performance.

## Key Features
* **Multithreaded Processing:** Utilizes `std::thread` to dynamically divide the image into chunks based on available CPU cores (Embarrassingly Parallel workload).
* **Cache-Friendly Memory Layout:** Images are loaded as 1D flattened arrays (`stb_image`). Processing loops are structured in Row-Major order to maximize CPU L1/L2 cache locality.
* **Convolution Matrix Engine:** Custom implementation of 3x3 kernel convolutions for applying various mathematical filters.
* **CLI Interface:** Simple and fast command-line tool for server or script integration.

## Available Filters
* `edge` - Edge Detection (Laplacian kernel). Detects sharp color changes, foundational for object recognition in AI.
* `blur` - Box Blur. Averages pixel values for noise reduction.
* `sharpen` - Enhances local contrast and edges.
* `emboss` - Applies a 3D-shadow effect by highlighting directional gradients.
* `grayscale` - Fast luminance conversion based on the human eye perception formula (NTSC).

## Performance Benchmark
Tested on a multi-core CPU (Release Mode, `-O3` equivalent):
* **Image Resolution:** 5760 x 3840 (22 Megapixels)
* **Total Data Processed:** ~66 Million bytes
* **Processing Time (Edge Detection):** **~149 ms**

## Build Instructions

**Prerequisites:** You need a C++17 compatible compiler and CMake installed.

```bash
# 1. Clone the repository
git clone [https://github.com/someverything/FastImageProcessor.git](https://github.com/someverything/FastImageProcessor.git)
cd FastImageProcessor

# 2. Generate build files
cmake -B build

# 3. Build the project in Release mode (Crucial for performance!)
cmake --build build --config Release