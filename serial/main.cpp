#include "../common/image_utils.h"

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <string>
#include <system_error>
#include <vector>

#include <opencv2/imgcodecs.hpp>

namespace {

constexpr int kThreshold = 100;
constexpr int kMinimumRepetitions = 5;

struct Options {
    std::filesystem::path input = "images/geo-dist.png";
    std::filesystem::path output = "outputs/serial_output.png";
    std::filesystem::path timings = "outputs/serial_timings.csv";
    int repetitions = kMinimumRepetitions;
    bool selfTest = false;
};

struct Timing {
    double grayscaleMs = 0.0;
    double sobelMs = 0.0;
    double thresholdMs = 0.0;
    double totalMs = 0.0;
    std::size_t whitePixels = 0;
};

using Clock = std::chrono::steady_clock;

std::string csvEscape(const std::string& value) {
    std::string escaped = "\"";
    for (const char character : value) {
        if (character == '"') {
            escaped += "\"\"";
        } else {
            escaped += character;
        }
    }
    escaped += '"';
    return escaped;
}

double elapsedMilliseconds(const Clock::time_point start,
                          const Clock::time_point end) {
    return std::chrono::duration<double, std::milli>(end - start).count();
}

void require(bool condition, const std::string& message) {
    if (!condition) {
        throw std::runtime_error("Self-test failed: " + message);
    }
}

void printUsage(const char* executable) {
    std::cout
        << "Usage: " << executable << " [options]\n"
        << "  --input PATH       Input JPEG/PNG (default: images/geo-dist.png)\n"
        << "  --output PATH      Output PNG (default: outputs/serial_output.png)\n"
        << "  --timings PATH     Raw timing CSV (default: outputs/serial_timings.csv)\n"
        << "  --repetitions N    Number of runs; must be at least 5 (default: 5)\n"
        << "  --self-test        Run deterministic algorithm tests without image files\n"
        << "  --help             Show this help\n";
}

int parsePositiveInteger(const std::string& text, const std::string& name) {
    std::size_t parsedCharacters = 0;
    int value = 0;
    try {
        value = std::stoi(text, &parsedCharacters);
    } catch (const std::exception&) {
        throw std::runtime_error(name + " must be a positive integer.");
    }
    if (parsedCharacters != text.size() || value <= 0) {
        throw std::runtime_error(name + " must be a positive integer.");
    }
    return value;
}

Options parseOptions(const int argc, char** argv) {
    Options options;
    for (int index = 1; index < argc; ++index) {
        const std::string argument = argv[index];
        if (argument == "--help") {
            printUsage(argv[0]);
            std::exit(EXIT_SUCCESS);
        }
        if (argument == "--self-test") {
            options.selfTest = true;
            continue;
        }
        if (argument == "--input" || argument == "--output" ||
            argument == "--timings" || argument == "--repetitions") {
            if (index + 1 >= argc) {
                throw std::runtime_error("Missing value for " + argument + ".");
            }
            const std::string value = argv[++index];
            if (argument == "--input") {
                options.input = value;
            } else if (argument == "--output") {
                options.output = value;
            } else if (argument == "--timings") {
                options.timings = value;
            } else {
                options.repetitions = parsePositiveInteger(value, argument);
            }
            continue;
        }
        throw std::runtime_error("Unknown argument: " + argument);
    }
    if (options.repetitions < kMinimumRepetitions) {
        throw std::runtime_error("At least five repetitions are required.");
    }
    return options;
}

cv::Mat grayscale(const cv::Mat& input) {
    common::validateColorImage(input, "grayscale input");

    cv::Mat gray(input.rows, input.cols, CV_8UC1);
    for (int row = 0; row < input.rows; ++row) {
        const cv::Vec3b* source = input.ptr<cv::Vec3b>(row);
        unsigned char* destination = gray.ptr<unsigned char>(row);
        for (int column = 0; column < input.cols; ++column) {
            const double blue = source[column][0];
            const double green = source[column][1];
            const double red = source[column][2];
            const double value = 0.299 * red + 0.587 * green + 0.114 * blue;
            destination[column] = cv::saturate_cast<unsigned char>(
                static_cast<int>(std::lround(value)));
        }
    }
    return gray;
}

cv::Mat sobelMagnitude(const cv::Mat& gray) {
    if (gray.empty() || gray.type() != CV_8UC1 || gray.rows <= 0 ||
        gray.cols <= 0) {
        throw std::invalid_argument("Sobel input must be a non-empty CV_8UC1 image.");
    }

    constexpr std::array<std::array<int, 3>, 3> kGx = {{
        {{-1, 0, 1}},
        {{-2, 0, 2}},
        {{-1, 0, 1}},
    }};
    constexpr std::array<std::array<int, 3>, 3> kGy = {{
        {{-1, -2, -1}},
        {{0, 0, 0}},
        {{1, 2, 1}},
    }};

    cv::Mat magnitude = cv::Mat::zeros(gray.rows, gray.cols, CV_8UC1);
    for (int row = 1; row < gray.rows - 1; ++row) {
        unsigned char* destination = magnitude.ptr<unsigned char>(row);
        for (int column = 1; column < gray.cols - 1; ++column) {
            int gx = 0;
            int gy = 0;
            for (int kernelRow = 0; kernelRow < 3; ++kernelRow) {
                const unsigned char* source =
                    gray.ptr<unsigned char>(row + kernelRow - 1);
                for (int kernelColumn = 0; kernelColumn < 3; ++kernelColumn) {
                    const int pixel = source[column + kernelColumn - 1];
                    gx += pixel * kGx[kernelRow][kernelColumn];
                    gy += pixel * kGy[kernelRow][kernelColumn];
                }
            }
            const double gradient =
                std::sqrt(static_cast<double>(gx) * gx +
                          static_cast<double>(gy) * gy);
            const long rounded = std::lround(gradient);
            destination[column] = static_cast<unsigned char>(
                std::clamp(rounded, 0L, 255L));
        }
    }
    return magnitude;
}

std::size_t threshold(const cv::Mat& magnitude, cv::Mat& binary) {
    if (magnitude.empty() || magnitude.type() != CV_8UC1 ||
        magnitude.rows <= 0 || magnitude.cols <= 0) {
        throw std::invalid_argument(
            "Threshold input must be a non-empty CV_8UC1 image.");
    }

    binary.create(magnitude.rows, magnitude.cols, CV_8UC1);
    std::size_t whitePixels = 0;
    for (int row = 0; row < magnitude.rows; ++row) {
        const unsigned char* source = magnitude.ptr<unsigned char>(row);
        unsigned char* destination = binary.ptr<unsigned char>(row);
        for (int column = 0; column < magnitude.cols; ++column) {
            const bool isEdge = source[column] >= kThreshold;
            destination[column] = isEdge ? 255 : 0;
            whitePixels += isEdge ? 1U : 0U;
        }
    }
    return whitePixels;
}

void runSelfTests() {
    cv::Mat colors(1, 3, CV_8UC3);
    colors.at<cv::Vec3b>(0, 0) = cv::Vec3b(0, 0, 255);
    colors.at<cv::Vec3b>(0, 1) = cv::Vec3b(0, 255, 0);
    colors.at<cv::Vec3b>(0, 2) = cv::Vec3b(255, 0, 0);
    const cv::Mat gray = grayscale(colors);
    require(gray.type() == CV_8UC1 && gray.rows == 1 && gray.cols == 3,
            "grayscale output must be an 8-bit single-channel image");
    require(gray.at<unsigned char>(0, 0) == 76 &&
                gray.at<unsigned char>(0, 1) == 150 &&
                gray.at<unsigned char>(0, 2) == 29,
            "BGR-to-gray values must follow the specified coefficients");

    cv::Mat step = cv::Mat::zeros(5, 5, CV_8UC1);
    for (int row = 0; row < step.rows; ++row) {
        for (int column = 2; column < step.cols; ++column) {
            step.at<unsigned char>(row, column) = 25;
        }
    }
    const cv::Mat gradients = sobelMagnitude(step);
    require(gradients.at<unsigned char>(2, 1) == 100 &&
                gradients.at<unsigned char>(2, 2) == 100,
            "Sobel must produce the exact threshold-boundary gradient");
    cv::Mat diagonal = cv::Mat::zeros(3, 3, CV_8UC1);
    diagonal.at<unsigned char>(0, 0) = 100;
    require(sobelMagnitude(diagonal).at<unsigned char>(1, 1) == 141,
            "Sobel magnitude must be rounded to the nearest integer");
    for (int column = 0; column < gradients.cols; ++column) {
        require(gradients.at<unsigned char>(0, column) == 0 &&
                    gradients.at<unsigned char>(gradients.rows - 1, column) == 0,
                "top and bottom Sobel borders must be zero");
    }
    for (int row = 0; row < gradients.rows; ++row) {
        require(gradients.at<unsigned char>(row, 0) == 0 &&
                    gradients.at<unsigned char>(row, gradients.cols - 1) == 0,
                "left and right Sobel borders must be zero");
    }
    cv::Mat binary;
    require(threshold(gradients, binary) == 6,
            "gradient values equal to 100 must count as white pixels");
    require(binary.at<unsigned char>(2, 1) == 255 &&
                binary.at<unsigned char>(0, 1) == 0,
            "threshold must preserve edges and zero-valued borders");

    cv::Mat black = cv::Mat::zeros(4, 4, CV_8UC3);
    const cv::Mat blackGray = grayscale(black);
    const cv::Mat blackEdges = sobelMagnitude(blackGray);
    require(threshold(blackEdges, binary) == 0,
            "a fully black image must contain no detected edges");

    cv::Mat white(4, 4, CV_8UC3, cv::Scalar(255, 255, 255));
    const cv::Mat whiteGray = grayscale(white);
    const cv::Mat whiteEdges = sobelMagnitude(whiteGray);
    require(threshold(whiteEdges, binary) == 0,
            "a fully white image must contain no detected edges");

    const cv::Mat tiny = cv::Mat::ones(2, 2, CV_8UC1) * 255;
    const cv::Mat tinyEdges = sobelMagnitude(tiny);
    require(cv::countNonZero(tinyEdges) == 0,
            "images smaller than the 3x3 kernel must have zero output");
    require(tinyEdges.rows == tiny.rows && tinyEdges.cols == tiny.cols,
            "Sobel output dimensions must match its input");

    cv::Mat saturated = step.clone();
    saturated.setTo(255, saturated > 0);
    const cv::Mat saturatedEdges = sobelMagnitude(saturated);
    require(saturatedEdges.at<unsigned char>(2, 1) == 255,
            "Sobel magnitude must clamp values above 255");

    const std::filesystem::path temporaryDirectory =
        std::filesystem::temp_directory_path() /
        ("parallel_edge_serial_self_test_" +
         std::to_string(Clock::now().time_since_epoch().count()));
    std::filesystem::create_directories(temporaryDirectory);
    struct TemporaryDirectoryCleanup {
        std::filesystem::path path;
        ~TemporaryDirectoryCleanup() {
            std::error_code ignored;
            std::filesystem::remove_all(path, ignored);
        }
    } cleanup{temporaryDirectory};

    const std::filesystem::path pngPath = temporaryDirectory / "roundtrip.png";
    common::savePngImage(pngPath, colors);
    const cv::Mat loadedPng = common::loadColorImage(pngPath);
    require(loadedPng.rows == colors.rows && loadedPng.cols == colors.cols &&
                loadedPng.type() == CV_8UC3 &&
                cv::countNonZero(loadedPng.reshape(1) != colors.reshape(1)) == 0,
            "PNG load/save must preserve dimensions, type, and pixel values");

    std::vector<unsigned char> jpegBytes;
    require(cv::imencode(".jpg", colors, jpegBytes),
            "OpenCV must encode the JPEG input fixture");
    const std::filesystem::path jpegPath = temporaryDirectory / "input.jpg";
    {
        std::ofstream jpegFile(jpegPath, std::ios::binary);
        jpegFile.write(reinterpret_cast<const char*>(jpegBytes.data()),
                       static_cast<std::streamsize>(jpegBytes.size()));
        require(static_cast<bool>(jpegFile), "JPEG fixture must be written");
    }
    const cv::Mat loadedJpeg = common::loadColorImage(jpegPath);
    require(loadedJpeg.rows == colors.rows && loadedJpeg.cols == colors.cols &&
                loadedJpeg.type() == CV_8UC3,
            "JPEG input must decode as a BGR image with unchanged dimensions");

    bool missingPathRejected = false;
    try {
        common::loadColorImage(temporaryDirectory / "missing.png");
    } catch (const std::runtime_error&) {
        missingPathRejected = true;
    }
    require(missingPathRejected, "a missing image path must produce an error");

    bool unsupportedExtensionRejected = false;
    try {
        common::loadColorImage(temporaryDirectory / "input.bmp");
    } catch (const std::invalid_argument&) {
        unsupportedExtensionRejected = true;
    }
    require(unsupportedExtensionRejected,
            "unsupported image extensions must produce an error");

    std::cout << "All serial self-tests passed.\n";
}

std::vector<Timing> measurePipeline(const cv::Mat& input, const int repetitions,
                                   cv::Mat& finalOutput) {
    std::vector<Timing> measurements;
    measurements.reserve(static_cast<std::size_t>(repetitions));

    for (int repetition = 0; repetition < repetitions; ++repetition) {
        Timing timing;
        const auto pipelineStart = Clock::now();

        auto stageStart = Clock::now();
        const cv::Mat gray = grayscale(input);
        auto stageEnd = Clock::now();
        timing.grayscaleMs = elapsedMilliseconds(stageStart, stageEnd);

        stageStart = Clock::now();
        const cv::Mat magnitude = sobelMagnitude(gray);
        stageEnd = Clock::now();
        timing.sobelMs = elapsedMilliseconds(stageStart, stageEnd);

        stageStart = Clock::now();
        timing.whitePixels = threshold(magnitude, finalOutput);
        stageEnd = Clock::now();
        timing.thresholdMs = elapsedMilliseconds(stageStart, stageEnd);

        timing.totalMs = elapsedMilliseconds(pipelineStart, Clock::now());
        measurements.push_back(timing);
    }
    return measurements;
}

void writeTimings(const std::filesystem::path& path,
                  const std::filesystem::path& inputPath,
                  const int imageWidth,
                  const int imageHeight,
                  const std::vector<Timing>& measurements) {
    if (path.empty()) {
        throw std::invalid_argument("Timing CSV path must not be empty.");
    }
    const std::filesystem::path parent = path.parent_path();
    if (!parent.empty()) {
        std::filesystem::create_directories(parent);
    }

    std::ofstream csv(path, std::ios::out | std::ios::trunc);
    if (!csv) {
        throw std::runtime_error("Cannot create timing CSV: " + path.string());
    }
    csv << "implementation,workers,schedule,repetition,input,width,height,"
           "grayscale_ms,sobel_ms,threshold_ms,total_ms,white_pixels\n";
    csv << std::setprecision(12);
    for (std::size_t index = 0; index < measurements.size(); ++index) {
        const Timing& timing = measurements[index];
        csv << "serial,1,serial," << index + 1 << ','
            << csvEscape(inputPath.u8string()) << ',' << imageWidth << ','
            << imageHeight << ',' << timing.grayscaleMs << ','
            << timing.sobelMs << ',' << timing.thresholdMs << ','
            << timing.totalMs << ',' << timing.whitePixels << '\n';
    }
    if (!csv) {
        throw std::runtime_error("Failed while writing timing CSV: " +
                                 path.string());
    }
}

double average(const std::vector<Timing>& measurements,
               double Timing::*member) {
    double sum = 0.0;
    for (const Timing& timing : measurements) {
        sum += timing.*member;
    }
    return sum / static_cast<double>(measurements.size());
}

void run(const Options& options) {
    const cv::Mat input = common::loadColorImage(options.input);
    std::cout << "Input: " << options.input.u8string() << " (" << input.cols
              << 'x' << input.rows << ")\n";
    std::cout << "Pipeline repetitions: " << options.repetitions << '\n';

    cv::Mat output;
    const std::vector<Timing> measurements =
        measurePipeline(input, options.repetitions, output);

    for (std::size_t index = 0; index < measurements.size(); ++index) {
        const Timing& timing = measurements[index];
        std::cout << std::fixed << std::setprecision(3) << "Run " << index + 1
                  << ": grayscale=" << timing.grayscaleMs
                  << " ms, sobel=" << timing.sobelMs
                  << " ms, threshold=" << timing.thresholdMs
                  << " ms, total=" << timing.totalMs
                  << " ms, white_pixels=" << timing.whitePixels << '\n';
    }

    common::savePngImage(options.output, output);
    writeTimings(options.timings, options.input, input.cols, input.rows,
                 measurements);

    std::cout << std::fixed << std::setprecision(3)
              << "Average grayscale: " << average(measurements, &Timing::grayscaleMs)
              << " ms\n"
              << "Average Sobel: " << average(measurements, &Timing::sobelMs)
              << " ms\n"
              << "Average threshold: "
              << average(measurements, &Timing::thresholdMs) << " ms\n"
              << "Average total pipeline: "
              << average(measurements, &Timing::totalMs) << " ms\n"
              << "White pixels: " << measurements.back().whitePixels << '\n'
              << "Output: " << options.output.u8string() << '\n'
              << "Raw timings: " << options.timings.u8string() << '\n';
}

}  // namespace

int main(int argc, char** argv) {
    try {
        const Options options = parseOptions(argc, argv);
        if (options.selfTest) {
            runSelfTests();
        } else {
            run(options);
        }
        return EXIT_SUCCESS;
    } catch (const std::exception& error) {
        std::cerr << "serial: " << error.what() << '\n';
        return EXIT_FAILURE;
    }
}
