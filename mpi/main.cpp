#include <mpi.h>
#include <opencv2/opencv.hpp>
#include <iostream>
#include <vector>
#include <cmath>
#include <algorithm>
#include <filesystem>
#include <iomanip>
#include <string>
#include <limits>
#include <exception>

// ============================================================
// PROJECT SETTINGS
// ============================================================

constexpr int THRESHOLD = 100;

// ============================================================
// 1. PREPROCESS - GRAYSCALE
// ============================================================

cv::Mat preprocess(const cv::Mat& input)
{
    cv::Mat gray(input.rows, input.cols, CV_8UC1);

    for (int y = 0; y < input.rows; y++)
    {
        for (int x = 0; x < input.cols; x++)
        {
            cv::Vec3b pixel = input.at<cv::Vec3b>(y, x);

            double B = pixel[0];
            double G = pixel[1];
            double R = pixel[2];

            gray.at<unsigned char>(y, x) =
                static_cast<unsigned char>(
                    std::round(
                        0.299 * R +
                        0.587 * G +
                        0.114 * B
                    )
                );
        }
    }

    return gray;
}

// ============================================================
// 2. HALO EXCHANGE
// ============================================================

cv::Mat exchangeHalo(
    const cv::Mat& localGray,
    int rank,
    int size,
    double& communicationTime)
{
    int rows = localGray.rows;
    int cols = localGray.cols;

    // Allocate two additional boundary rows

    cv::Mat padded = cv::Mat::zeros(
        rows + 2, cols, CV_8UC1
    );

    localGray.copyTo(
        padded.rowRange(1, rows + 1)
    );

    int previousRank =
        rank == 0 ? MPI_PROC_NULL : rank - 1;

    int nextRank =
        rank == size - 1 ? MPI_PROC_NULL : rank + 1;

    double start = MPI_Wtime();

    // Send first row to previous process
    // Receive bottom halo from next process

    MPI_Sendrecv(
        localGray.ptr<unsigned char>(0),
        cols,
        MPI_UNSIGNED_CHAR,
        previousRank,
        0,
        padded.ptr<unsigned char>(rows + 1),
        cols,
        MPI_UNSIGNED_CHAR,
        nextRank,
        0,
        MPI_COMM_WORLD,
        MPI_STATUS_IGNORE
    );

    // Send last row to next process
    // Receive top halo from previous process

    MPI_Sendrecv(
        localGray.ptr<unsigned char>(rows - 1),
        cols,
        MPI_UNSIGNED_CHAR,
        nextRank,
        1,
        padded.ptr<unsigned char>(0),
        cols,
        MPI_UNSIGNED_CHAR,
        previousRank,
        1,
        MPI_COMM_WORLD,
        MPI_STATUS_IGNORE
    );

    communicationTime =
        (MPI_Wtime() - start) * 1000.0;

    return padded;
}

// ============================================================
// 3. PROCESS - SOBEL CONVOLUTION
// ============================================================

cv::Mat process_stage(
    const cv::Mat& padded,
    int localRows,
    int startRow,
    int totalRows)
{
    int cols = padded.cols;

    cv::Mat output = cv::Mat::zeros(
        localRows, cols, CV_8UC1
    );

    // Horizontal gradient kernel

    const int kernelX[3][3] = {
        {-1,  0,  1},
        {-2,  0,  2},
        {-1,  0,  1}
    };

    // Vertical gradient kernel

    const int kernelY[3][3] = {
        {-1, -2, -1},
        { 0,  0,  0},
        { 1,  2,  1}
    };

    for (int y = 0; y < localRows; y++)
    {
        int globalY = startRow + y;

        // Skip external image boundaries

        if (globalY == 0 ||
            globalY == totalRows - 1)
        {
            continue;
        }

        for (int x = 1; x < cols - 1; x++)
        {
            int gx = 0;
            int gy = 0;

            // 3x3 convolution

            for (int ky = -1; ky <= 1; ky++)
            {
                for (int kx = -1; kx <= 1; kx++)
                {
                    int pixel =
                        padded.at<unsigned char>(
                            y + 1 + ky,
                            x + kx
                        );

                    gx += pixel *
                          kernelX[ky + 1][kx + 1];

                    gy += pixel *
                          kernelY[ky + 1][kx + 1];
                }
            }

            // Gradient magnitude

            int gradient = static_cast<int>(
                std::round(
                    std::sqrt(gx * gx + gy * gy)
                )
            );

            // Limit pixel range to 0-255

            gradient = std::clamp(
                gradient, 0, 255
            );

            output.at<unsigned char>(y, x) =
                static_cast<unsigned char>(gradient);
        }
    }

    return output;
}

// ============================================================
// 4. POSTPROCESS - THRESHOLDING
// ============================================================

cv::Mat postprocess(
    const cv::Mat& input,
    int threshold,
    long long& edgeCount)
{
    cv::Mat output(
        input.rows,
        input.cols,
        CV_8UC1
    );

    edgeCount = 0;

    for (int y = 0; y < input.rows; y++)
    {
        for (int x = 0; x < input.cols; x++)
        {
            unsigned char pixel =
                input.at<unsigned char>(y, x);

            if (pixel >= threshold)
            {
                output.at<unsigned char>(y, x) = 255;
                edgeCount++;
            }
            else
            {
                output.at<unsigned char>(y, x) = 0;
            }
        }
    }

    return output;
}

// ============================================================
// MAIN PROGRAM
// ============================================================

int main(int argc, char** argv)
{
    // --------------------------------------------------------
    // 1. MPI INITIALIZATION
    // --------------------------------------------------------

    MPI_Init(&argc, &argv);

    int rank = 0;
    int size = 0;

    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);

    // Disable OpenCV internal parallelism

    cv::setNumThreads(1);

    try
    {
        // ----------------------------------------------------
        // 2. IMAGE LOADING - RANK 0
        // ----------------------------------------------------

        cv::Mat image;

        int rows = 0;
        int cols = 0;

        int loadSuccess = 1;

        std::string imagePath =
            argc > 1
            ? argv[1]
            : "images/geo-dist.png";

        std::string outputPath =
            argc > 2
            ? argv[2]
            : "outputs/mpi_output.png";

        if (rank == 0)
        {
            image = cv::imread(
                imagePath,
                cv::IMREAD_COLOR
            );

            if (image.empty())
            {
                std::cerr
                    << "ERROR: Failed to load image!\n";

                loadSuccess = 0;
            }
            else
            {
                rows = image.rows;
                cols = image.cols;

                if (!image.isContinuous())
                {
                    image = image.clone();
                }

                long long totalBytes =
                    static_cast<long long>(rows)
                    * cols * 3;

                if (totalBytes >
                    std::numeric_limits<int>::max())
                {
                    std::cerr
                        << "ERROR: Image too large for "
                        << "MPI_Scatterv counts!\n";

                    loadSuccess = 0;
                }
            }
        }

        // Synchronize before total pipeline measurement

        MPI_Barrier(MPI_COMM_WORLD);

        double totalStart = MPI_Wtime();

        // ----------------------------------------------------
        // 3. MPI BROADCAST
        // ----------------------------------------------------

        double broadcastStart = MPI_Wtime();

        MPI_Bcast(
            &loadSuccess,
            1,
            MPI_INT,
            0,
            MPI_COMM_WORLD
        );

        if (!loadSuccess)
        {
            MPI_Finalize();
            return 1;
        }

        MPI_Bcast(
            &rows,
            1,
            MPI_INT,
            0,
            MPI_COMM_WORLD
        );

        MPI_Bcast(
            &cols,
            1,
            MPI_INT,
            0,
            MPI_COMM_WORLD
        );

        double broadcastTime =
            (MPI_Wtime() - broadcastStart) * 1000.0;

        if (size > rows)
        {
            if (rank == 0)
            {
                std::cerr
                    << "ERROR: Too many processes!\n";
            }

            MPI_Finalize();
            return 1;
        }

        // ----------------------------------------------------
        // 4. ROW DISTRIBUTION
        // ----------------------------------------------------

        int baseRows = rows / size;
        int remainder = rows % size;

        int localRows =
            baseRows + (rank < remainder ? 1 : 0);

        int startRow =
            rank * baseRows +
            (rank < remainder ? rank : remainder);

        std::vector<int> sendCounts(size);
        std::vector<int> displacements(size);

        std::vector<int> gatherCounts(size);
        std::vector<int> gatherDisplacements(size);

        int scatterOffset = 0;
        int gatherOffset = 0;

        for (int i = 0; i < size; i++)
        {
            int processRows =
                baseRows + (i < remainder ? 1 : 0);

            // BGR image - 3 channels

            sendCounts[i] =
                processRows * cols * 3;

            displacements[i] = scatterOffset;

            scatterOffset += sendCounts[i];

            // Binary image - 1 channel

            gatherCounts[i] =
                processRows * cols;

            gatherDisplacements[i] =
                gatherOffset;

            gatherOffset += gatherCounts[i];
        }

        // ----------------------------------------------------
        // 5. MPI SCATTERV
        // ----------------------------------------------------

        cv::Mat localImage(
            localRows,
            cols,
            CV_8UC3
        );

        double scatterStart = MPI_Wtime();

        MPI_Scatterv(
            rank == 0 ? image.data : nullptr,
            sendCounts.data(),
            displacements.data(),
            MPI_UNSIGNED_CHAR,
            localImage.data,
            localRows * cols * 3,
            MPI_UNSIGNED_CHAR,
            0,
            MPI_COMM_WORLD
        );

        double scatterTime =
            (MPI_Wtime() - scatterStart) * 1000.0;

        // ----------------------------------------------------
        // 6. PREPROCESS - GRAYSCALE
        // ----------------------------------------------------

        MPI_Barrier(MPI_COMM_WORLD);

        double preStart = MPI_Wtime();

        cv::Mat localGray =
            preprocess(localImage);

        double preTime =
            (MPI_Wtime() - preStart) * 1000.0;

        // ----------------------------------------------------
        // 7. HALO EXCHANGE
        // ----------------------------------------------------

        MPI_Barrier(MPI_COMM_WORLD);

        double haloStart = MPI_Wtime();

        double haloCommunicationTime = 0.0;

        cv::Mat paddedGray =
            exchangeHalo(
                localGray,
                rank,
                size,
                haloCommunicationTime
            );

        double haloTime =
            (MPI_Wtime() - haloStart) * 1000.0;

        // ----------------------------------------------------
        // 8. PROCESS - SOBEL CONVOLUTION
        // ----------------------------------------------------

        MPI_Barrier(MPI_COMM_WORLD);

        double processStart = MPI_Wtime();

        cv::Mat localSobel =
            process_stage(
                paddedGray,
                localRows,
                startRow,
                rows
            );

        double processTime =
            (MPI_Wtime() - processStart) * 1000.0;

        // ----------------------------------------------------
        // 9. POSTPROCESS - THRESHOLDING
        // ----------------------------------------------------

        MPI_Barrier(MPI_COMM_WORLD);

        long long localEdgeCount = 0;

        double postStart = MPI_Wtime();

        cv::Mat localOutput =
            postprocess(
                localSobel,
                THRESHOLD,
                localEdgeCount
            );

        double postTime =
            (MPI_Wtime() - postStart) * 1000.0;

        // ----------------------------------------------------
        // 10. MPI REDUCE - TOTAL EDGE PIXELS
        // ----------------------------------------------------

        long long totalEdgeCount = 0;

        double reduceStart = MPI_Wtime();

        MPI_Reduce(
            &localEdgeCount,
            &totalEdgeCount,
            1,
            MPI_LONG_LONG_INT,
            MPI_SUM,
            0,
            MPI_COMM_WORLD
        );

        double reduceTime =
            (MPI_Wtime() - reduceStart) * 1000.0;

        // ----------------------------------------------------
        // 11. MPI GATHERV - MERGE OUTPUT IMAGE
        // ----------------------------------------------------

        cv::Mat finalOutput;

        if (rank == 0)
        {
            finalOutput = cv::Mat(
                rows,
                cols,
                CV_8UC1
            );
        }

        double gatherStart = MPI_Wtime();

        MPI_Gatherv(
            localOutput.data,
            localRows * cols,
            MPI_UNSIGNED_CHAR,
            rank == 0
                ? finalOutput.data
                : nullptr,
            gatherCounts.data(),
            gatherDisplacements.data(),
            MPI_UNSIGNED_CHAR,
            0,
            MPI_COMM_WORLD
        );

        double gatherTime =
            (MPI_Wtime() - gatherStart) * 1000.0;

        // ----------------------------------------------------
        // 12. TOTAL PIPELINE TIME
        // ----------------------------------------------------

        MPI_Barrier(MPI_COMM_WORLD);

        double totalTime =
            (MPI_Wtime() - totalStart) * 1000.0;

        // Total measured MPI communication time per process

        double communicationTime =
            broadcastTime +
            scatterTime +
            haloCommunicationTime +
            reduceTime +
            gatherTime;

        // ----------------------------------------------------
        // 13. COLLECT PERFORMANCE RESULTS
        // ----------------------------------------------------

        double localTimes[10] = {
            broadcastTime,
            scatterTime,
            preTime,
            haloTime,
            haloCommunicationTime,
            processTime,
            postTime,
            gatherTime,
            reduceTime,
            totalTime
        };

        double maxTimes[10] = {0.0};

        MPI_Reduce(
            localTimes,
            maxTimes,
            10,
            MPI_DOUBLE,
            MPI_MAX,
            0,
            MPI_COMM_WORLD
        );

        double maxCommunicationTime = 0.0;

        MPI_Reduce(
            &communicationTime,
            &maxCommunicationTime,
            1,
            MPI_DOUBLE,
            MPI_MAX,
            0,
            MPI_COMM_WORLD
        );

        // ----------------------------------------------------
        // 14. SAVE OUTPUT IMAGE
        // ----------------------------------------------------

        int saveSuccess = 1;

        if (rank == 0)
        {
            try
            {
                std::filesystem::path path(outputPath);

                if (path.has_parent_path())
                {
                    std::filesystem::create_directories(
                        path.parent_path()
                    );
                }

                if (!cv::imwrite(outputPath, finalOutput))
                {
                    std::cerr
                        << "ERROR: Failed to save image!\n";

                    saveSuccess = 0;
                }
            }
            catch (const std::exception& e)
            {
                std::cerr
                    << "ERROR: "
                    << e.what()
                    << "\n";

                saveSuccess = 0;
            }

            // ------------------------------------------------
            // 15. PRINT PERFORMANCE RESULTS
            // ------------------------------------------------

            long long totalPixels =
                static_cast<long long>(rows) * cols;

            double edgeRatio =
                100.0 * totalEdgeCount / totalPixels;

            double communicationRatio =
                maxTimes[9] > 0.0
                ? 100.0 * maxCommunicationTime
                    / maxTimes[9]
                : 0.0;

            std::cout
                << std::fixed
                << std::setprecision(3);

            std::cout
                << "\n"
                << "========================================\n"
                << "     PARALLEL EDGE DETECTION - MPI      \n"
                << "========================================\n";

            std::cout
                << "Input image       : "
                << imagePath << "\n"
                << "Image resolution  : "
                << cols << " x " << rows << "\n"
                << "Total pixels      : "
                << totalPixels << "\n"
                << "Process count     : "
                << size << "\n"
                << "Threshold         : "
                << THRESHOLD << "\n";

            std::cout
                << "\n"
                << "--------- PROCESS DISTRIBUTION ---------\n";

            for (int i = 0; i < size; i++)
            {
                int processRows =
                    baseRows +
                    (i < remainder ? 1 : 0);

                int firstRow =
                    i * baseRows +
                    (i < remainder ? i : remainder);

                std::cout
                    << "Rank " << i
                    << " | Start row: " << firstRow
                    << " | Rows: " << processRows
                    << " | Pixels: "
                    << processRows * cols
                    << "\n";
            }

            std::cout
                << "\n"
                << "--------- PIPELINE PERFORMANCE ---------\n";

            std::cout
                << "Broadcast         : "
                << maxTimes[0] << " ms\n"
                << "Scatter           : "
                << maxTimes[1] << " ms\n"
                << "Preprocess        : "
                << maxTimes[2] << " ms\n"
                << "Halo Exchange     : "
                << maxTimes[3] << " ms\n"
                << "Halo MPI calls    : "
                << maxTimes[4] << " ms\n"
                << "Process (Sobel)   : "
                << maxTimes[5] << " ms\n"
                << "Postprocess       : "
                << maxTimes[6] << " ms\n"
                << "Gather            : "
                << maxTimes[7] << " ms\n"
                << "Reduce            : "
                << maxTimes[8] << " ms\n";

            std::cout
                << "\n"
                << "Total pipeline    : "
                << maxTimes[9] << " ms\n"
                << "Communication     : "
                << maxCommunicationTime << " ms\n"
                << "Communication ratio: "
                << communicationRatio << " %\n";

            std::cout
                << "\n"
                << "------------- IMAGE RESULTS ------------\n";

            std::cout
                << "Edge pixels       : "
                << totalEdgeCount << "\n"
                << "Edge ratio        : "
                << edgeRatio << " %\n";

            if (saveSuccess)
            {
                std::cout
                    << "Output image      : "
                    << outputPath << "\n"
                    << "Status            : SUCCESS\n";
            }
            else
            {
                std::cout
                    << "Status            : FAILED\n";
            }

            std::cout
                << "========================================\n";
        }

        // Broadcast output saving status

        MPI_Bcast(
            &saveSuccess,
            1,
            MPI_INT,
            0,
            MPI_COMM_WORLD
        );

        // ----------------------------------------------------
        // 16. MPI FINALIZATION
        // ----------------------------------------------------

        MPI_Finalize();

        return saveSuccess ? 0 : 1;
    }
    catch (const std::exception& e)
    {
        std::cerr
            << "Rank " << rank
            << " ERROR: "
            << e.what()
            << "\n";

        MPI_Abort(MPI_COMM_WORLD, 1);

        return 1;
    }
}
