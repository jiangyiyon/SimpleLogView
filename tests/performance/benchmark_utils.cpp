#include "benchmark_utils.h"
#include <numeric>
#include <cmath>
#include <algorithm>
#include <sstream>
#include <iomanip>

BenchmarkUtils::BenchmarkResult BenchmarkUtils::benchmark(
    const std::string& operation_name,
    std::function<bool()> func,
    int iterations
) {
    BenchmarkResult result;
    result.operation_name = operation_name;
    result.iterations = iterations;
    result.execution_times_ms.reserve(iterations);

    bool all_success = true;

    for (int i = 0; i < iterations; ++i) {
        double start_time = getCurrentTimeMs();
        bool success = func();
        double end_time = getCurrentTimeMs();

        double elapsed = end_time - start_time;
        result.execution_times_ms.push_back(elapsed);

        if (!success) {
            all_success = false;
        }
    }

    result.success = all_success;

    // Calculate statistics
    if (!result.execution_times_ms.empty()) {
        result.min_time_ms = *std::min_element(result.execution_times_ms.begin(),
                                               result.execution_times_ms.end());
        result.max_time_ms = *std::max_element(result.execution_times_ms.begin(),
                                               result.execution_times_ms.end());

        double sum = std::accumulate(result.execution_times_ms.begin(),
                                   result.execution_times_ms.end(), 0.0);
        result.mean_time_ms = sum / result.execution_times_ms.size();

        // Calculate median
        std::vector<double> sorted_times = result.execution_times_ms;
        std::sort(sorted_times.begin(), sorted_times.end());
        result.median_time_ms = calculateMedian(sorted_times);

        // Calculate standard deviation
        result.std_dev_ms = calculateStdDev(result.execution_times_ms, result.mean_time_ms);
    }

    return result;
}

BenchmarkUtils::BenchmarkResult BenchmarkUtils::benchmarkOnce(
    const std::string& operation_name,
    std::function<bool()> func
) {
    return benchmark(operation_name, func, 1);
}

void BenchmarkUtils::printResult(const BenchmarkResult& result, double threshold_ms) {
    std::cout << std::fixed << std::setprecision(3);

    std::cout << "Benchmark: " << result.operation_name << "\n";
    std::cout << "  Iterations: " << result.iterations << "\n";
    std::cout << "  Min: " << formatTime(result.min_time_ms) << "\n";
    std::cout << "  Max: " << formatTime(result.max_time_ms) << "\n";
    std::cout << "  Mean: " << formatTime(result.mean_time_ms) << "\n";
    std::cout << "  Median: " << formatTime(result.median_time_ms) << "\n";
    std::cout << "  Std Dev: " << formatTime(result.std_dev_ms) << "\n";

    if (threshold_ms > 0.0) {
        bool meets = meetsThreshold(result, threshold_ms);
        std::cout << "  Threshold (" << formatTime(threshold_ms) << "): "
                  << (meets ? "PASS" : "FAIL") << "\n";
    }

    std::cout << "  Status: " << (result.success ? "SUCCESS" : "FAILURE") << "\n";
    std::cout << "\n";
}

void BenchmarkUtils::printResults(const std::vector<BenchmarkResult>& results, double threshold_ms) {
    std::cout << "========================================\n";
    std::cout << "      BENCHMARK RESULTS              \n";
    std::cout << "========================================\n\n";

    for (const auto& result : results) {
        printResult(result, threshold_ms);
    }
}

bool BenchmarkUtils::meetsThreshold(const BenchmarkResult& result, double threshold_ms) {
    return result.mean_time_ms <= threshold_ms;
}

void BenchmarkUtils::assertThreshold(
    const BenchmarkResult& result,
    double threshold_ms,
    const std::string& test_name
) {
    printResult(result, threshold_ms);

    if (!meetsThreshold(result, threshold_ms)) {
        std::stringstream ss;
        ss << test_name << " FAILED: Mean time " << formatTime(result.mean_time_ms)
           << " exceeds threshold " << formatTime(threshold_ms);
        std::cout << "\n" << ss.str() << "\n";
    } else {
        std::cout << test_name << " PASSED\n\n";
    }
}

double BenchmarkUtils::getCurrentTimeMs() {
    auto now = std::chrono::high_resolution_clock::now();
    auto duration = now.time_since_epoch();
    return std::chrono::duration<double, std::milli>(duration).count();
}

std::string BenchmarkUtils::formatTime(double time_ms) {
    std::stringstream ss;

    if (time_ms >= 1000.0) {
        ss << std::fixed << std::setprecision(3) << (time_ms / 1000.0) << "s";
    } else {
        ss << std::fixed << std::setprecision(3) << time_ms << "ms";
    }

    return ss.str();
}

double BenchmarkUtils::calculateMedian(std::vector<double>& values) {
    if (values.empty()) {
        return 0.0;
    }

    size_t size = values.size();
    size_t mid = size / 2;

    if (size % 2 == 0) {
        return (values[mid - 1] + values[mid]) / 2.0;
    } else {
        return values[mid];
    }
}

double BenchmarkUtils::calculateStdDev(const std::vector<double>& values, double mean) {
    if (values.empty()) {
        return 0.0;
    }

    double variance = 0.0;
    for (double value : values) {
        variance += (value - mean) * (value - mean);
    }

    variance /= values.size();
    return std::sqrt(variance);
}

void BenchmarkUtils::assertFileLoadingPerformance(
    const BenchmarkResult& result,
    double max_time_ms,
    double file_size_mb
) {
    std::string test_name = "File Loading (" + std::to_string(file_size_mb) + "MB)";
    assertThreshold(result, max_time_ms, test_name);
}

void BenchmarkUtils::assertFilterPerformance(
    const BenchmarkResult& result,
    double max_time_ms,
    int entry_count
) {
    std::string test_name = "Filter Response (" + std::to_string(entry_count) + " entries)";
    assertThreshold(result, max_time_ms, test_name);
}
