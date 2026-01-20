#ifndef BENCHMARK_UTILS_H
#define BENCHMARK_UTILS_H

#include <chrono>
#include <string>
#include <vector>
#include <functional>
#include <iostream>
#include <iomanip>
#include <algorithm>

/**
 * @brief Performance benchmarking utilities
 *
 * @details Provides high-precision timing and statistics for
 * performance testing of log loading and filtering operations.
 *
 * Supports multiple iterations, statistical analysis, and formatted output.
 *
 * @pattern None (Test utility)
 *
 * @author SimpleLogView Team
 * @date 2026-01-19
 */
class BenchmarkUtils {
public:
    // Benchmark result structure
    struct BenchmarkResult {
        std::string operation_name;
        std::vector<double> execution_times_ms;
        double min_time_ms;
        double max_time_ms;
        double mean_time_ms;
        double median_time_ms;
        double std_dev_ms;
        int iterations;
        bool success;

        BenchmarkResult()
            : min_time_ms(0.0)
            , max_time_ms(0.0)
            , mean_time_ms(0.0)
            , median_time_ms(0.0)
            , std_dev_ms(0.0)
            , iterations(0)
            , success(false)
        {}
    };

    /**
     * @brief Benchmark a function with high-precision timing
     *
     * @param operation_name Name of the operation being benchmarked
     * @param func Function to benchmark (returns bool for success)
     * @param iterations Number of times to run the function
     * @return BenchmarkResult with timing statistics
     */
    static BenchmarkResult benchmark(
        const std::string& operation_name,
        std::function<bool()> func,
        int iterations = 1
    );

    /**
     * @brief Benchmark a function with single execution
     *
     * @param operation_name Name of the operation
     * @param func Function to benchmark
     * @return BenchmarkResult
     */
    static BenchmarkResult benchmarkOnce(
        const std::string& operation_name,
        std::function<bool()> func
    );

    /**
     * @brief Print benchmark results to console
     *
     * @param result BenchmarkResult to print
     * @param threshold_ms Optional threshold for pass/fail marking
     */
    static void printResult(const BenchmarkResult& result, double threshold_ms = 0.0);

    /**
     * @brief Print multiple benchmark results as a table
     *
     * @param results Vector of BenchmarkResults
     * @param threshold_ms Optional threshold for pass/fail marking
     */
    static void printResults(const std::vector<BenchmarkResult>& results, double threshold_ms = 0.0);

    /**
     * @brief Check if benchmark result meets performance threshold
     *
     * @param result BenchmarkResult to check
     * @param threshold_ms Performance threshold in milliseconds
     * @return True if mean time is within threshold
     */
    static bool meetsThreshold(const BenchmarkResult& result, double threshold_ms);

    /**
     * @brief Assert benchmark result meets threshold
     *
     * @param result BenchmarkResult to check
     * @param threshold_ms Performance threshold in milliseconds
     * @param test_name Name of the test (for assertion message)
     */
    static void assertThreshold(
        const BenchmarkResult& result,
        double threshold_ms,
        const std::string& test_name
    );

    /**
     * @brief Get current time in milliseconds
     *
     * @return Current time in milliseconds
     */
    static double getCurrentTimeMs();

    /**
     * @brief Convert milliseconds to human-readable string
     *
     * @param time_ms Time in milliseconds
     * @return Formatted string (e.g., "1.234s", "500ms")
     */
    static std::string formatTime(double time_ms);

    /**
     * @brief Calculate median of a vector of doubles
     *
     * @param values Vector of values
     * @return Median value
     */
    static double calculateMedian(std::vector<double>& values);

    /**
     * @brief Calculate standard deviation
     *
     * @param values Vector of values
     * @param mean Mean of the values
     * @return Standard deviation
     */
    static double calculateStdDev(const std::vector<double>& values, double mean);

    /**
     * @brief Performance assertion helper for file loading
     *
     * @param result BenchmarkResult from file loading test
     * @param max_time_ms Maximum allowed time in milliseconds
     * @param file_size_mb Size of loaded file in MB
     */
    static void assertFileLoadingPerformance(
        const BenchmarkResult& result,
        double max_time_ms,
        double file_size_mb
    );

    /**
     * @brief Performance assertion helper for filter response
     *
     * @param result BenchmarkResult from filter test
     * @param max_time_ms Maximum allowed time in milliseconds
     * @param entry_count Number of entries filtered
     */
    static void assertFilterPerformance(
        const BenchmarkResult& result,
        double max_time_ms,
        int entry_count
    );
};

#endif // BENCHMARK_UTILS_H
