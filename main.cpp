#include <iostream>
#include <vector>
#include <chrono>
#include <thread>
#include <string>
#include <map>

#define STB_IMAGE_IMPLEMENTATION
#include "include/stb_image.h"

#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "include/stb_image_write.h"

// ==========================================
// 1. СТРУКТУРЫ ДАННЫХ
// ==========================================
struct Image {
    unsigned char* data = nullptr;
    int width = 0;
    int height = 0;
    int channels = 0;

    ~Image() {
        if (data) {
            stbi_image_free(data);
        }
    }
};

// ==========================================
// 2. БИБЛИОТЕКА ФИЛЬТРОВ (KERNELS)
// ==========================================
const std::map<std::string, std::vector<float>> filters = {
    {"blur", {
        1.0f/9, 1.0f/9, 1.0f/9,
        1.0f/9, 1.0f/9, 1.0f/9,
        1.0f/9, 1.0f/9, 1.0f/9
    }},
    {"edge", {
        -1.0f, -1.0f, -1.0f,
        -1.0f,  8.0f, -1.0f,
        -1.0f, -1.0f, -1.0f
    }},
    {"sharpen", { // Делает картинку резкой
         0.0f, -1.0f,  0.0f,
        -1.0f,  5.0f, -1.0f,
         0.0f, -1.0f,  0.0f
    }},
    {"emboss", { // Эффект 3D-тиснения (выдавливания)
        -2.0f, -1.0f,  0.0f,
        -1.0f,  1.0f,  1.0f,
         0.0f,  1.0f,  2.0f
    }}
};

// ==========================================
// 3. АЛГОРИТМЫ ОБРАБОТКИ
// ==========================================

// Перевод в Ч/Б (опциональный шаг)
void ConvertToGrayscale(Image& img) {
    int totalPixels = img.width * img.height;
    if (img.channels < 3) return;

    for (int i = 0; i < totalPixels; ++i) {
        int idx = i * img.channels;
        unsigned char r = img.data[idx + 0];
        unsigned char g = img.data[idx + 1];
        unsigned char b = img.data[idx + 2];

        unsigned char gray = static_cast<unsigned char>(0.299f * r + 0.587f * g + 0.114f * b);

        img.data[idx + 0] = gray;
        img.data[idx + 1] = gray;
        img.data[idx + 2] = gray;
    }
}

// Многопоточная свертка
void ApplyConvolutionParallel(Image& img, const std::vector<float>& kernel) {
    int width = img.width;
    int height = img.height;
    int channels = img.channels;
    int offset = 1;

    std::vector<unsigned char> temp_data(width * height * channels);

    int num_threads = std::thread::hardware_concurrency();
    if (num_threads == 0) num_threads = 4;

    std::cout << "[INFO] Using " << num_threads << " CPU threads..." << std::endl;

    std::vector<std::thread> threads;
    int chunk_size = (height - 2 * offset) / num_threads;

    auto worker = [&](int start_y, int end_y) {
        for (int y = start_y; y < end_y; ++y) {
            for (int x = offset; x < width - offset; ++x) {
                for (int c = 0; c < channels; ++c) {
                    float sum = 0.0f;
                    for (int ky = -offset; ky <= offset; ++ky) {
                        for (int kx = -offset; kx <= offset; ++kx) {
                            int pixel_index = ((y + ky) * width + (x + kx)) * channels + c;
                            int kernel_index = (ky + offset) * 3 + (kx + offset);
                            sum += img.data[pixel_index] * kernel[kernel_index];
                        }
                    }

                    int out_val = static_cast<int>(sum);
                    if (out_val < 0) out_val = 0;
                    if (out_val > 255) out_val = 255;

                    int out_index = (y * width + x) * channels + c;
                    temp_data[out_index] = static_cast<unsigned char>(out_val);
                }
            }
        }
    };

    for (int i = 0; i < num_threads; ++i) {
        int start_y = offset + i * chunk_size;
        int end_y = (i == num_threads - 1) ? (height - offset) : (start_y + chunk_size);
        threads.emplace_back(worker, start_y, end_y);
    }

    for (auto& t : threads) {
        t.join();
    }

    for (int y = offset; y < height - offset; ++y) {
        for (int x = offset; x < width - offset; ++x) {
            for (int c = 0; c < channels; ++c) {
                int idx = (y * width + x) * channels + c;
                img.data[idx] = temp_data[idx];
            }
        }
    }
}

// ==========================================
// 4. ГЛАВНАЯ ТОЧКА ВХОДА
// ==========================================
int main(int argc, char* argv[]) {
    // 1. Проверяем, правильно ли пользователь запустил программу
    if (argc < 4) {
        std::cerr << "=========================================\n";
        std::cerr << "Fast Image Processor (HPC C++ Engine)\n";
        std::cerr << "=========================================\n";
        std::cerr << "Usage: " << argv[0] << " <input_file> <output_file> <filter_type>\n";
        std::cerr << "Available filters: grayscale, blur, edge, sharpen, emboss\n";
        std::cerr << "Example: " << argv[0] << " input.jpg output.png edge\n";
        return 1;
    }

    // Читаем аргументы из консоли
    const char* input_file = argv[1];
    const char* output_file = argv[2];
    std::string filter_type = argv[3];

    // Проверяем, существует ли такой фильтр
    if (filter_type != "grayscale" && filters.find(filter_type) == filters.end()) {
        std::cerr << "[ERROR] Unknown filter: " << filter_type << std::endl;
        return 1;
    }

    Image img;
    std::cout << "[INFO] Loading image: " << input_file << " ..." << std::endl;
    img.data = stbi_load(input_file, &img.width, &img.height, &img.channels, 0);

    if (!img.data) {
        std::cerr << "[ERROR] Failed to load image! Check if file exists." << std::endl;
        return -1;
    }

    std::cout << "[INFO] Resolution: " << img.width << "x" << img.height 
              << " (" << img.channels << " channels)" << std::endl;

    auto start_time = std::chrono::high_resolution_clock::now();
    
    // 2. Применяем фильтр в зависимости от выбора пользователя
    if (filter_type == "grayscale") {
        std::cout << "[INFO] Applying Grayscale..." << std::endl;
        ConvertToGrayscale(img);
    } else {
        std::cout << "[INFO] Applying Convolution: " << filter_type << " ..." << std::endl;
        // Для выделения границ лучше сначала сделать картинку Ч/Б
        if (filter_type == "edge" || filter_type == "emboss") {
            ConvertToGrayscale(img);
        }
        ApplyConvolutionParallel(img, filters.at(filter_type));
    }

    auto end_time = std::chrono::high_resolution_clock::now();
    std::chrono::duration<double, std::milli> elapsed = end_time - start_time;

    std::cout << "=========================================\n";
    std::cout << "[SUCCESS] Processing took: " << elapsed.count() << " ms\n";
    std::cout << "=========================================\n";

    stbi_write_png(output_file, img.width, img.height, img.channels, img.data, img.width * img.channels);
    std::cout << "[INFO] Saved result to: " << output_file << std::endl;

    return 0;
}