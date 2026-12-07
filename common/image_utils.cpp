#include "image_utils.h"

#include <algorithm>
#include <cctype>
#include <fstream>
#include <iterator>
#include <stdexcept>
#include <system_error>
#include <vector>

#include <opencv2/imgcodecs.hpp>

namespace common {
namespace {

std::string lowercaseExtension(const std::filesystem::path& path) {
    std::string extension = path.extension().string();
    std::transform(extension.begin(), extension.end(), extension.begin(),
                   [](const unsigned char character) {
                       return static_cast<char>(std::tolower(character));
                   });
    return extension;
}

bool isSupportedInputExtension(const std::string& extension) {
    return extension == ".jpg" || extension == ".jpeg" ||
           extension == ".png";
}

}  // namespace

void validateColorImage(const cv::Mat& image, const std::string& description) {
    if (image.empty()) {
        throw std::invalid_argument(description + " is empty.");
    }
    if (image.rows <= 0 || image.cols <= 0) {
        throw std::invalid_argument(description +
                                    " must have positive dimensions.");
    }
    if (image.type() != CV_8UC3) {
        throw std::invalid_argument(description +
                                    " must be an 8-bit, three-channel BGR image.");
    }
}

cv::Mat loadColorImage(const std::filesystem::path& path) {
    if (path.empty()) {
        throw std::invalid_argument("Input image path must not be empty.");
    }
    if (!isSupportedInputExtension(lowercaseExtension(path))) {
        throw std::invalid_argument(
            "Unsupported input image format; use JPEG (.jpg/.jpeg) or PNG: " +
            path.string());
    }

    std::error_code fileError;
    if (!std::filesystem::is_regular_file(path, fileError) || fileError) {
        throw std::runtime_error("Input image does not exist or is not a file: " +
                                 path.string());
    }

    std::ifstream file(path, std::ios::binary);
    if (!file) {
        throw std::runtime_error("Cannot open input image: " + path.string());
    }
    const std::vector<unsigned char> encoded(
        (std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
    if (encoded.empty()) {
        throw std::runtime_error("Input image file is empty: " + path.string());
    }

    cv::Mat image;
    try {
        image = cv::imdecode(encoded, cv::IMREAD_COLOR);
    } catch (const cv::Exception& error) {
        throw std::runtime_error("Cannot decode input image '" + path.string() +
                                 "': " + error.what());
    }
    if (image.empty()) {
        throw std::runtime_error(
            "Input file is unreadable or is not a valid JPEG/PNG image: " +
            path.string());
    }
    validateColorImage(image, "Decoded input image");
    return image;
}

void savePngImage(const std::filesystem::path& path, const cv::Mat& image) {
    if (path.empty() || lowercaseExtension(path) != ".png") {
        throw std::invalid_argument("Output path must have a .png extension.");
    }
    if (image.empty() || image.rows <= 0 || image.cols <= 0) {
        throw std::invalid_argument("Output image must not be empty.");
    }
    const std::filesystem::path parent = path.parent_path();
    if (!parent.empty()) {
        std::filesystem::create_directories(parent);
    }

    std::vector<unsigned char> encoded;
    try {
        if (!cv::imencode(".png", image, encoded)) {
            throw std::runtime_error("OpenCV could not encode PNG output.");
        }
    } catch (const cv::Exception& error) {
        throw std::runtime_error("Cannot encode PNG output '" + path.string() +
                                 "': " + error.what());
    }

    std::ofstream file(path, std::ios::binary | std::ios::trunc);
    if (!file) {
        throw std::runtime_error("Cannot create output image: " + path.string());
    }
    file.write(reinterpret_cast<const char*>(encoded.data()),
               static_cast<std::streamsize>(encoded.size()));
    if (!file) {
        throw std::runtime_error("Failed while writing output image: " +
                                 path.string());
    }
}

}  // namespace common
