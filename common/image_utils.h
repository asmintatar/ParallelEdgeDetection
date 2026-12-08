#ifndef PARALLEL_EDGE_DETECTION_IMAGE_UTILS_H
#define PARALLEL_EDGE_DETECTION_IMAGE_UTILS_H

#include <filesystem>
#include <string>

#include <opencv2/core.hpp>

namespace common {

cv::Mat loadColorImage(const std::filesystem::path& path);
void savePngImage(const std::filesystem::path& path, const cv::Mat& image);
void validateColorImage(const cv::Mat& image, const std::string& description);

}  // namespace common

#endif
