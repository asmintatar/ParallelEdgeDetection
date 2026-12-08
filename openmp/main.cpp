#include "../common/image_utils.h"

#include <omp.h>
#include <opencv2/core.hpp>

#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <map>
#include <set>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace {

constexpr int kThreshold = 100;
constexpr int kMinimumRepetitions = 5;

struct Options {
    std::filesystem::path input = "outputs/serial_test_4k.png";
    std::filesystem::path output = "outputs/openmp_output.png";
    std::filesystem::path timings = "outputs/openmp_timings.csv";
    int repetitions = kMinimumRepetitions;
    std::vector<int> threads{1, 2, 4, 8};
    std::vector<std::string> schedules{"static", "dynamic", "guided"};
    int chunk = 0;
};

struct Timing {
    double grayscaleMs = 0.0;
    double sobelMs = 0.0;
    double thresholdMs = 0.0;
    double totalMs = 0.0;
    long long whitePixels = 0;
};

struct PipelineResult {
    Timing timing;
    cv::Mat output;
};

using ExperimentKey = std::pair<std::string, int>;
using Measurements = std::map<ExperimentKey, std::vector<Timing>>;

std::string trim(const std::string& value) {
    const auto first = std::find_if_not(
        value.begin(), value.end(),
        [](const unsigned char character) { return std::isspace(character); });
    const auto last = std::find_if_not(
        value.rbegin(), value.rend(),
        [](const unsigned char character) { return std::isspace(character); })
                           .base();
    return first < last ? std::string(first, last) : std::string();
}

std::string lowercase(std::string value) {
    std::transform(value.begin(), value.end(), value.begin(),
                   [](const unsigned char character) {
                       return static_cast<char>(std::tolower(character));
                   });
    return value;
}

std::string csvEscape(const std::string& value) {
    std::string escaped = "\"";
    for (const char character : value) {
        escaped += character == '"' ? "\"\"" : std::string(1, character);
    }
    escaped += '"';
    return escaped;
}

int parseInteger(const std::string& text, const std::string& name,
                 const int minimum) {
    std::size_t parsedCharacters = 0;
    long long value = 0;
    try {
        value = std::stoll(text, &parsedCharacters);
    } catch (const std::exception&) {
        throw std::runtime_error(name + " must be an integer.");
    }
    if (parsedCharacters != text.size() || value < minimum ||
        value > static_cast<long long>(std::numeric_limits<int>::max())) {
        throw std::runtime_error(name + " must be an integer >= " +
                                 std::to_string(minimum) + ".");
    }
    return static_cast<int>(value);
}

std::vector<std::string> splitList(const std::string& value,
                                   const std::string& name) {
    std::vector<std::string> items;
    std::size_t start = 0;
    while (start <= value.size()) {
        const std::size_t comma = value.find(',', start);
        const std::string item =
            trim(value.substr(start, comma == std::string::npos
                                        ? std::string::npos
                                        : comma - start));
        if (item.empty()) {
            throw std::runtime_error(name + " must be a comma-separated list.");
        }
        items.push_back(item);
        if (comma == std::string::npos) {
            break;
        }
        start = comma + 1;
    }
    return items;
}

std::vector<int> parseThreads(const std::string& value) {
    std::vector<int> threads;
    std::set<int> uniqueThreads;
    for (const std::string& item : splitList(value, "--threads")) {
        const int threadCount = parseInteger(item, "--threads", 1);
        if (!uniqueThreads.insert(threadCount).second) {
            throw std::runtime_error("--threads must not contain duplicates.");
        }
        threads.push_back(threadCount);
    }
    if (uniqueThreads.count(1) == 0) {
        throw std::runtime_error(
            "--threads must include 1 for the required reference run.");
    }
    const auto baseline = std::find(threads.begin(), threads.end(), 1);
    std::rotate(threads.begin(), baseline, baseline + 1);
    return threads;
}

std::vector<std::string> parseSchedules(const std::string& value) {
    std::vector<std::string> schedules;
    std::set<std::string> uniqueSchedules;
    for (const std::string& item : splitList(value, "--schedules")) {
        const std::string schedule = lowercase(item);
        if (schedule != "static" && schedule != "dynamic" &&
            schedule != "guided") {
            throw std::runtime_error(
                "--schedules values must be static, dynamic, or guided.");
        }
        if (!uniqueSchedules.insert(schedule).second) {
            throw std::runtime_error("--schedules must not contain duplicates.");
        }
        schedules.push_back(schedule);
    }
    return schedules;
}

void printUsage(const char* executable) {
    std::cout
        << "Usage: " << executable << " [options]\n"
        << "  --input PATH        Input JPEG/PNG (default: outputs/serial_test_4k.png)\n"
        << "  --output PATH       Output PNG (default: outputs/openmp_output.png)\n"
        << "  --timings PATH      Raw timing CSV (default: outputs/openmp_timings.csv)\n"
        << "  --repetitions N     Number of measured runs; minimum 5 (default: 5)\n"
        << "  --threads LIST      Thread counts (default: 1,2,4,8; must include 1)\n"
        << "  --schedules LIST    Schedules: static,dynamic,guided (default: all)\n"
        << "  --chunk N           Runtime schedule chunk (default: 0, OpenMP default)\n"
        << "  --help              Show this help\n";
}

Options parseOptions(const int argc, char** argv) {
    Options options;
    for (int index = 1; index < argc; ++index) {
        const std::string argument = argv[index];
        if (argument == "--help") {
            printUsage(argv[0]);
            std::exit(EXIT_SUCCESS);
        }
        if (argument != "--input" && argument != "--output" &&
            argument != "--timings" && argument != "--repetitions" &&
            argument != "--threads" && argument != "--schedules" &&
            argument != "--chunk") {
            throw std::runtime_error("Unknown argument: " + argument);
        }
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
        } else if (argument == "--repetitions") {
            options.repetitions = parseInteger(value, argument, 1);
        } else if (argument == "--threads") {
            options.threads = parseThreads(value);
        } else if (argument == "--schedules") {
            options.schedules = parseSchedules(value);
        } else {
            options.chunk = parseInteger(value, argument, 0);
        }
    }
    if (options.repetitions < kMinimumRepetitions) {
        throw std::runtime_error("At least five repetitions are required.");
    }
    if (options.input.empty() || options.output.empty() ||
        options.timings.empty()) {
        throw std::runtime_error("Input, output, and timings paths must not be empty.");
    }
    return options;
}

cv::Mat grayscale(const cv::Mat& input) {
    common::validateColorImage(input, "grayscale input");

    cv::Mat gray(input.rows, input.cols, CV_8UC1);
    // Renkli pikseller bağımsızdır; satırları thread'lere bölerek çakışmasız yazar.
#pragma omp parallel for schedule(runtime)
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
        throw std::invalid_argument(
            "Sobel input must be a non-empty CV_8UC1 image.");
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
    // Her iterasyon ayrı bir iç satır yazar; sıfır matris dış sınırları korur.
#pragma omp parallel for schedule(runtime)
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

long long threshold(const cv::Mat& magnitude, cv::Mat& binary) {
    if (magnitude.empty() || magnitude.type() != CV_8UC1 ||
        magnitude.rows <= 0 || magnitude.cols <= 0) {
        throw std::invalid_argument(
            "Threshold input must be a non-empty CV_8UC1 image.");
    }

    binary.create(magnitude.rows, magnitude.cols, CV_8UC1);
    long long whitePixels = 0;
    // Satırlar ayrı yazılır; reduction her thread'in yerel beyaz sayısını birleştirir.
#pragma omp parallel for schedule(runtime) reduction(+ : whitePixels)
    for (int row = 0; row < magnitude.rows; ++row) {
        const unsigned char* source = magnitude.ptr<unsigned char>(row);
        unsigned char* destination = binary.ptr<unsigned char>(row);
        for (int column = 0; column < magnitude.cols; ++column) {
            const bool isEdge = source[column] >= kThreshold;
            destination[column] = isEdge ? 255 : 0;
            whitePixels += isEdge ? 1LL : 0LL;
        }
    }
    return whitePixels;
}

PipelineResult runPipeline(const cv::Mat& input) {
    PipelineResult result;
    const double pipelineStart = omp_get_wtime();

    double stageStart = omp_get_wtime();
    const cv::Mat gray = grayscale(input);
    result.timing.grayscaleMs = (omp_get_wtime() - stageStart) * 1000.0;

    stageStart = omp_get_wtime();
    const cv::Mat magnitude = sobelMagnitude(gray);
    result.timing.sobelMs = (omp_get_wtime() - stageStart) * 1000.0;

    stageStart = omp_get_wtime();
    result.timing.whitePixels = threshold(magnitude, result.output);
    result.timing.thresholdMs = (omp_get_wtime() - stageStart) * 1000.0;

    result.timing.totalMs = (omp_get_wtime() - pipelineStart) * 1000.0;
    return result;
}

void validateResult(const PipelineResult& result, cv::Mat& reference,
                    long long& referenceWhitePixels, const std::string& label) {
    if (reference.empty()) {
        reference = result.output.clone();
        referenceWhitePixels = result.timing.whitePixels;
        return;
    }
    if (result.output.size() != reference.size() ||
        result.output.type() != reference.type()) {
        throw std::runtime_error(label + ": output dimensions or type changed.");
    }
    const int differingPixels = cv::countNonZero(result.output != reference);
    if (differingPixels != 0) {
        throw std::runtime_error(label + ": " +
                                 std::to_string(differingPixels) +
                                 " pixels differ from the 1-thread reference.");
    }
    if (result.timing.whitePixels != referenceWhitePixels) {
        throw std::runtime_error(label +
                                 ": white pixel count differs from the reference.");
    }
}

void writeTimings(const std::filesystem::path& path,
                  const std::filesystem::path& inputPath, const int width,
                  const int height, const std::string& schedule,
                  const int threads, const std::vector<Timing>& measurements,
                  std::ofstream& csv) {
    csv << std::setprecision(12);
    for (std::size_t index = 0; index < measurements.size(); ++index) {
        const Timing& timing = measurements[index];
        csv << "openmp," << threads << ',' << schedule << ',' << index + 1
            << ',' << csvEscape(inputPath.u8string()) << ',' << width << ','
            << height << ',' << timing.grayscaleMs << ',' << timing.sobelMs
            << ',' << timing.thresholdMs << ',' << timing.totalMs << ','
            << timing.whitePixels << '\n';
    }
    if (!csv) {
        throw std::runtime_error("Failed while writing timing CSV: " +
                                 path.string());
    }
}

double average(const std::vector<Timing>& measurements,
               const double Timing::*member) {
    double sum = 0.0;
    for (const Timing& timing : measurements) {
        sum += timing.*member;
    }
    return sum / static_cast<double>(measurements.size());
}

void prepareTimingsFile(const std::filesystem::path& path,
                        std::ofstream& csv) {
    const std::filesystem::path parent = path.parent_path();
    if (!parent.empty()) {
        std::filesystem::create_directories(parent);
    }
    csv.open(path, std::ios::out | std::ios::trunc);
    if (!csv) {
        throw std::runtime_error("Cannot create timing CSV: " + path.string());
    }
    csv << "implementation,workers,schedule,repetition,input,width,height,"
           "grayscale_ms,sobel_ms,threshold_ms,total_ms,white_pixels\n";
    if (!csv) {
        throw std::runtime_error("Failed while writing timing CSV header: " +
                                 path.string());
    }
}

omp_sched_t scheduleKind(const std::string& schedule) {
    if (schedule == "static") {
        return omp_sched_static;
    }
    if (schedule == "dynamic") {
        return omp_sched_dynamic;
    }
    return omp_sched_guided;
}

void run(const Options& options) {
    const cv::Mat input = common::loadColorImage(options.input);
    std::cout << "Input: " << options.input.u8string() << " (" << input.cols
              << 'x' << input.rows << ")\n"
              << "Repetitions: " << options.repetitions << ", chunk: "
              << options.chunk << " (0 means OpenMP default)\n";

    std::ofstream csv;
    prepareTimingsFile(options.timings, csv);

    cv::Mat reference;
    long long referenceWhitePixels = 0;
    cv::Mat finalOutput;
    Measurements measurements;

    for (const std::string& schedule : options.schedules) {
        for (const int threadCount : options.threads) {
            omp_set_num_threads(threadCount);
            const int configuredThreads = omp_get_max_threads();
            if (configuredThreads != threadCount) {
                throw std::runtime_error(
                    "OpenMP thread count mismatch: requested " +
                    std::to_string(threadCount) + ", reported " +
                    std::to_string(configuredThreads) + ".");
            }
            omp_set_schedule(scheduleKind(schedule), options.chunk);

            const std::string label = "schedule=" + schedule +
                                      ", threads=" +
                                      std::to_string(threadCount);
            std::cout << "\nRunning " << label << ", chunk=" << options.chunk
                      << " (omp_get_max_threads="
                      << configuredThreads << ")\n";

            PipelineResult warmup = runPipeline(input);
            validateResult(warmup, reference, referenceWhitePixels,
                           label + " warm-up");
            finalOutput = warmup.output;

            std::vector<Timing>& runs =
                measurements[{schedule, threadCount}];
            runs.reserve(static_cast<std::size_t>(options.repetitions));
            for (int repetition = 0; repetition < options.repetitions;
                 ++repetition) {
                PipelineResult result = runPipeline(input);
                validateResult(result, reference, referenceWhitePixels,
                               label + ", repetition " +
                                   std::to_string(repetition + 1));
                finalOutput = std::move(result.output);
                runs.push_back(result.timing);
            }
            writeTimings(options.timings, options.input, input.cols, input.rows,
                         schedule, threadCount, runs, csv);
            std::cout << std::fixed << std::setprecision(3)
                      << "  averages (ms): grayscale="
                      << average(runs, &Timing::grayscaleMs)
                      << ", sobel=" << average(runs, &Timing::sobelMs)
                      << ", threshold="
                      << average(runs, &Timing::thresholdMs)
                      << ", total=" << average(runs, &Timing::totalMs)
                      << ", white_pixels=" << referenceWhitePixels << '\n';
        }
    }

    common::savePngImage(options.output, finalOutput);
    std::cout << "\nPerformance summary (averages in ms)\n"
              << "Schedule | Threads | Grayscale | Sobel | Threshold | Total | "
                 "Speedup | Efficiency (%)\n";
    for (const std::string& schedule : options.schedules) {
        const auto baseline = measurements.find({schedule, 1});
        for (const int threadCount : options.threads) {
            const std::vector<Timing>& runs =
                measurements.at({schedule, threadCount});
            const double total = average(runs, &Timing::totalMs);
            const double baselineTotal =
                average(baseline->second, &Timing::totalMs);
            const double speedup = baselineTotal / total;
            const double efficiency =
                speedup / static_cast<double>(threadCount) * 100.0;
            std::cout << std::fixed << std::setprecision(3) << schedule << " | "
                      << threadCount << " | "
                      << average(runs, &Timing::grayscaleMs) << " | "
                      << average(runs, &Timing::sobelMs) << " | "
                      << average(runs, &Timing::thresholdMs) << " | " << total
                      << " | " << speedup << " | " << efficiency << '\n';
        }
    }
    std::cout << "\nWhite pixels: " << referenceWhitePixels << '\n'
              << "Output: " << options.output.u8string() << '\n'
              << "Raw timings: " << options.timings.u8string() << '\n';
}

}  // namespace

int main(int argc, char** argv) {
    try {
        const Options options = parseOptions(argc, argv);
        run(options);
        return EXIT_SUCCESS;
    } catch (const std::exception& error) {
        std::cerr << "openmp: " << error.what() << '\n';
        return EXIT_FAILURE;
    }
}
