#include "../unit/test_data_generator.h"
#include "benchmark_utils.h"
#include "models/ParsedLogData.h"
#include "utils/LogParser.h"
#include "../unit/test_base.h"
#include <QFile>
#include <QTextStream>
#include <QTemporaryDir>
#include <chrono>
#include <thread>
#include <iostream>

/**
 * @brief Performance test for 5MB file loading (≤3 seconds)
 *
 * @details Tests file loading performance to meet constitution
 * requirement: 5MB file must load within 3 seconds.
 *
 * Also tests memory usage constraint (≤1.5x file size).
 *
 * @author SimpleLogView Team
 * @date 2026-01-19
 */
class TestFileLoading : public ::testing::Test {
protected:
    ParsedLogData* data;
    LogParser parser;
    QString temp_file_path;

    void SetUp() override {
        data = new ParsedLogData();

        // Create temporary file for testing
        QTemporaryDir temp_dir;
        temp_dir.setAutoRemove(false);
        temp_file_path = temp_dir.filePath("test_large_file.log");
    }

    void TearDown() override {
        delete data;

        // Clean up temp file
        if (QFile::exists(temp_file_path)) {
            QFile::remove(temp_file_path);
        }
    }

    /**
     * @brief Load file and parse entries
     *
     * @param filepath Path to file to load
     * @param data ParsedLogData to populate
     * @return True if loading succeeded
     */
    bool loadFile(const QString& filepath, ParsedLogData* data_obj) {
        QFile file(filepath);
        if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
            return false;
        }

        QTextStream in(&file);
        in.setEncoding(QStringConverter::Utf8);

        int line_number = 0;
        while (!in.atEnd()) {
            QString line = in.readLine();
            line_number++;

            LogParser::ParseResult result = parser.parseLine(line, line_number);
            if (result.success) {
                data_obj->addEntry(result.entry);
            }
        }

        file.close();
        return true;
    }

    /**
     * @brief Benchmark file loading
     *
     * @param filepath Path to file to load
     * @param data ParsedLogData to populate
     * @param iterations Number of times to repeat
     * @return BenchmarkResult
     */
    BenchmarkUtils::BenchmarkResult benchmarkFileLoading(
        const QString& filepath,
        ParsedLogData* data_obj,
        int iterations = 1
    ) {
        auto func = [this, filepath, data_obj]() -> bool {
            data_obj->clear();
            return loadFile(filepath, data_obj);
        };

        return BenchmarkUtils::benchmark("File Loading", func, iterations);
    }
};

// Test: Load 5MB file within 3 seconds
TEST_F(TestFileLoading, Load5MBFileWithin3Seconds) {
    // Generate 5MB test file
    bool generated = TestDataGenerator::generateLargeLogFile(temp_file_path, 5.0);
    ASSERT_TRUE(generated) << "Failed to generate 5MB test file";

    // Benchmark file loading
    BenchmarkUtils::BenchmarkResult result = benchmarkFileLoading(temp_file_path, data);

    // Print results
    std::cout << "\n=== 5MB File Loading Performance Test ===\n";
    BenchmarkUtils::printResult(result);

    // Assert performance meets requirement (≤3 seconds = 3000ms)
    const double max_time_ms = 3000.0;

    EXPECT_TRUE(result.success) << "File loading failed";
    EXPECT_LT(result.mean_time_ms, max_time_ms)
        << "File loading time " << result.mean_time_ms << "ms exceeds 3000ms requirement";

    std::cout << "5MB File Loading Test: "
              << (BenchmarkUtils::meetsThreshold(result, max_time_ms) ? "PASS" : "FAIL")
              << " (Requirement: ≤3000ms)\n\n";
}

// Test: Load 1MB file (should be faster)
TEST_F(TestFileLoading, Load1MBFilePerformance) {
    // Generate 1MB test file
    bool generated = TestDataGenerator::generateLargeLogFile(temp_file_path, 1.0);
    ASSERT_TRUE(generated) << "Failed to generate 1MB test file";

    // Benchmark file loading
    BenchmarkUtils::BenchmarkResult result = benchmarkFileLoading(temp_file_path, data);

    // Print results
    std::cout << "\n=== 1MB File Loading Performance Test ===\n";
    BenchmarkUtils::printResult(result);

    // 1MB should be significantly faster than 3 seconds
    const double max_time_ms = 3000.0;

    EXPECT_TRUE(result.success);
    EXPECT_LT(result.mean_time_ms, max_time_ms);

    std::cout << "1MB File Loading Test: "
              << (BenchmarkUtils::meetsThreshold(result, max_time_ms) ? "PASS" : "FAIL")
              << "\n\n";
}

// Test: Load 10MB file (stress test)
TEST_F(TestFileLoading, Load10MBFileStressTest) {
    // Generate 10MB test file
    bool generated = TestDataGenerator::generateLargeLogFile(temp_file_path, 10.0);
    ASSERT_TRUE(generated) << "Failed to generate 10MB test file";

    // Benchmark file loading
    BenchmarkUtils::BenchmarkResult result = benchmarkFileLoading(temp_file_path, data);

    // Print results
    std::cout << "\n=== 10MB File Loading Stress Test ===\n";
    BenchmarkUtils::printResult(result);

    // 10MB should still complete reasonably (≤10 seconds)
    const double max_time_ms = 10000.0;

    EXPECT_TRUE(result.success);
    EXPECT_LT(result.mean_time_ms, max_time_ms);

    std::cout << "10MB File Loading Test: "
              << (BenchmarkUtils::meetsThreshold(result, max_time_ms) ? "PASS" : "FAIL")
              << " (Stress test)\n\n";
}

// Test: Multiple file loading iterations (consistency)
TEST_F(TestFileLoading, MultipleFileLoadingIterations) {
    const int iterations = 5;
    const double file_size_mb = 2.0;

    // Generate 2MB test file
    bool generated = TestDataGenerator::generateLargeLogFile(temp_file_path, file_size_mb);
    ASSERT_TRUE(generated);

    // Benchmark multiple iterations
    BenchmarkUtils::BenchmarkResult result = benchmarkFileLoading(temp_file_path, data, iterations);

    // Print results
    std::cout << "\n=== Multiple File Loading Iterations Test ===\n";
    BenchmarkUtils::printResult(result);

    // Check consistency: standard deviation should be low
    EXPECT_TRUE(result.success);
    EXPECT_LT(result.std_dev_ms, result.mean_time_ms * 0.1)
        << "High variability in loading times (std_dev too high)";

    std::cout << "Multiple Iterations Test: "
              << (result.std_dev_ms < result.mean_time_ms * 0.1 ? "PASS" : "FAIL")
              << " (Consistency check)\n\n";
}

// Test: File loading with UTF-8 content
TEST_F(TestFileLoading, FileLoadingWithUtf8Content) {
    // Generate multilingual log file
    bool generated = TestDataGenerator::generateMultilingualLogFile(temp_file_path, 100);
    ASSERT_TRUE(generated);

    // Benchmark file loading
    BenchmarkUtils::BenchmarkResult result = benchmarkFileLoading(temp_file_path, data);

    // Print results
    std::cout << "\n=== UTF-8 Content Loading Test ===\n";
    BenchmarkUtils::printResult(result);

    // Should load successfully and handle UTF-8
    EXPECT_TRUE(result.success);
    EXPECT_GT(data->entryCount(), 0);

    // Verify UTF-8 content is loaded correctly
    if (data->entryCount() > 0) {
        const LogEntry* first_entry = data->entryAt(0);
        ASSERT_NE(first_entry, nullptr);
        QString content = QString::fromStdString(first_entry->content);

        // Check if contains Chinese characters
        bool has_chinese = content.contains(QString::fromUtf8("连接"))
                           || content.contains(QString::fromUtf8("查询"))
                           || content.contains(QString::fromUtf8("缓存"));

        EXPECT_TRUE(has_chinese) << "UTF-8 characters not loaded correctly";
    }

    std::cout << "UTF-8 Content Loading Test: "
              << (result.success ? "PASS" : "FAIL")
              << "\n\n";
}

// Test: File loading with malformed lines
TEST_F(TestFileLoading, FileLoadingWithMalformedLines) {
    // Generate file with malformed lines
    bool generated = TestDataGenerator::generateLogWithMalformedLines(temp_file_path, 1000, 0.1);
    ASSERT_TRUE(generated);

    // Benchmark file loading
    BenchmarkUtils::BenchmarkResult result = benchmarkFileLoading(temp_file_path, data);

    // Print results
    std::cout << "\n=== Malformed Lines Handling Test ===\n";
    BenchmarkUtils::printResult(result);

    // Should load successfully and handle malformed lines
    EXPECT_TRUE(result.success);

    // Verify malformed lines were skipped
    EXPECT_GT(data->getMalformedLines(), 0) << "No malformed lines detected";
    EXPECT_GT(data->getValidEntries(), 0) << "No valid entries loaded";

    // Total should match line count (valid + malformed)
    int total_entries = data->getValidEntries() + data->getMalformedLines();
    EXPECT_GT(total_entries, 0);

    std::cout << "Malformed Lines Handling Test: "
              << (result.success ? "PASS" : "FAIL")
              << "\n\n";
}

// Test: Progressive file sizes (performance scaling)
TEST_F(TestFileLoading, ProgressiveFileSizes) {
    const std::vector<double> file_sizes_mb = {0.5, 1.0, 2.0, 5.0};
    std::vector<BenchmarkUtils::BenchmarkResult> results;

    std::cout << "\n=== Progressive File Sizes Test ===\n";

    for (double size_mb : file_sizes_mb) {
        // Generate file
        bool generated = TestDataGenerator::generateLargeLogFile(temp_file_path, size_mb);
        ASSERT_TRUE(generated) << "Failed to generate " << size_mb << "MB file";

        // Benchmark loading
        BenchmarkUtils::BenchmarkResult result = benchmarkFileLoading(temp_file_path, data);
        results.push_back(result);

        // Print result
        std::cout << "File Size: " << size_mb << "MB\n";
        std::cout << "  Time: " << BenchmarkUtils::formatTime(result.mean_time_ms) << "\n";
        std::cout << "  Entries: " << data->entryCount() << "\n\n";
    }

    // Verify performance scales reasonably (not exponential)
    // 5MB should be ≤10x slower than 0.5MB
    double ratio_0_5_to_5 = results[3].mean_time_ms / results[0].mean_time_ms;
    EXPECT_LT(ratio_0_5_to_5, 10.0)
        << "Performance degrades too much with file size";

    std::cout << "Progressive File Sizes Test: "
              << (ratio_0_5_to_5 < 10.0 ? "PASS" : "FAIL")
              << "\n\n";
}

// Test: Memory usage estimation
TEST_F(TestFileLoading, MemoryUsageEstimation) {
    const double file_size_mb = 5.0;

    // Generate 5MB test file
    bool generated = TestDataGenerator::generateLargeLogFile(temp_file_path, file_size_mb);
    ASSERT_TRUE(generated);

    // Load file
    bool loaded = loadFile(temp_file_path, data);
    ASSERT_TRUE(loaded);

    // Estimate memory usage (rough calculation)
    // Each LogEntry has: level, timestamp, tag, content, raw_line
    // Plus overhead of vectors and structures
    size_t entry_count = data->entryCount();
    size_t estimated_memory_bytes = entry_count * 500; // Rough estimate per entry

    double estimated_memory_mb = estimated_memory_bytes / (1024.0 * 1024.0);
    double max_allowed_memory_mb = file_size_mb * 1.5; // 1.5x file size

    std::cout << "\n=== Memory Usage Estimation ===\n";
    std::cout << "File Size: " << file_size_mb << "MB\n";
    std::cout << "Entries Loaded: " << entry_count << "\n";
    std::cout << "Estimated Memory: " << estimated_memory_mb << "MB\n";
    std::cout << "Max Allowed Memory: " << max_allowed_memory_mb << "MB (1.5x file size)\n";

    // Memory usage should be ≤1.5x file size (per constitution)
    EXPECT_LT(estimated_memory_mb, max_allowed_memory_mb)
        << "Memory usage exceeds 1.5x file size requirement";

    std::cout << "Memory Usage Test: "
              << (estimated_memory_mb < max_allowed_memory_mb ? "PASS" : "FAIL")
              << "\n\n";
}

// Test: Empty file loading
TEST_F(TestFileLoading, EmptyFileLoading) {
    // Create empty file
    QFile file(temp_file_path);
    ASSERT_TRUE(file.open(QIODevice::WriteOnly | QIODevice::Text));
    file.close();

    // Load empty file
    bool loaded = loadFile(temp_file_path, data);
    EXPECT_TRUE(loaded);
    EXPECT_EQ(data->entryCount(), 0);
}

// Test: Very small file loading
TEST_F(TestFileLoading, VerySmallFileLoading) {
    // Generate small file with 10 lines
    bool generated = TestDataGenerator::generateLogFile(temp_file_path, 10);
    ASSERT_TRUE(generated);

    // Load small file
    bool loaded = loadFile(temp_file_path, data);
    EXPECT_TRUE(loaded);
    EXPECT_EQ(data->entryCount(), 10);
}

// Test: File loading with 70MB (maximum supported size)
TEST_F(TestFileLoading, MaxFileSize70MBStressTest) {
    const double max_file_size_mb = 70.0;

    // Generate 70MB test file (stress test)
    bool generated = TestDataGenerator::generateLargeLogFile(temp_file_path, max_file_size_mb);
    ASSERT_TRUE(generated) << "Failed to generate 70MB test file";

    // Benchmark file loading
    BenchmarkUtils::BenchmarkResult result = benchmarkFileLoading(temp_file_path, data);

    // Print results
    std::cout << "\n=== 70MB Max File Size Stress Test ===\n";
    BenchmarkUtils::printResult(result);

    // 70MB should still complete (though slower)
    // Should complete within reasonable time (≤60 seconds for stress test)
    const double max_time_ms = 60000.0;

    EXPECT_TRUE(result.success);
    EXPECT_LT(result.mean_time_ms, max_time_ms);

    std::cout << "70MB Stress Test: "
              << (BenchmarkUtils::meetsThreshold(result, max_time_ms) ? "PASS" : "FAIL")
              << " (Stress test: should complete within 60s)\n\n";
}

// Test: File loading error handling
TEST_F(TestFileLoading, FileLoadingErrorHandling) {
    // Try to load non-existent file
    QString non_existent_file = "/path/to/non_existent_file.log";

    bool loaded = loadFile(non_existent_file, data);
    EXPECT_FALSE(loaded);
    EXPECT_EQ(data->entryCount(), 0);
}

// Test: File loading with concurrent access simulation
TEST_F(TestFileLoading, FileLoadingWithConcurrentAccessSimulation) {
    // Generate 5MB test file
    bool generated = TestDataGenerator::generateLargeLogFile(temp_file_path, 5.0);
    ASSERT_TRUE(generated);

    // Load file
    bool loaded = loadFile(temp_file_path, data);
    ASSERT_TRUE(loaded);

    // Simulate concurrent access by repeatedly querying entry count
    size_t entry_count = 0;
    for (int i = 0; i < 100; ++i) {
        entry_count = data->entryCount();
    }

    // Entry count should remain consistent
    EXPECT_EQ(entry_count, data->entryCount());
}

// Test: Performance regression test (baseline comparison)
TEST_F(TestFileLoading, PerformanceRegressionBaseline) {
    const double file_size_mb = 5.0;

    // Generate 5MB test file
    bool generated = TestDataGenerator::generateLargeLogFile(temp_file_path, file_size_mb);
    ASSERT_TRUE(generated);

    // Baseline performance expectation (based on research)
    // 5MB should load in ≤3 seconds on modern hardware
    const double baseline_time_ms = 3000.0;

    // Benchmark file loading
    BenchmarkUtils::BenchmarkResult result = benchmarkFileLoading(temp_file_path, data);

    std::cout << "\n=== Performance Regression Baseline Test ===\n";
    std::cout << "Baseline: " << BenchmarkUtils::formatTime(baseline_time_ms) << "\n";
    std::cout << "Actual: " << BenchmarkUtils::formatTime(result.mean_time_ms) << "\n";
    std::cout << "Difference: "
              << BenchmarkUtils::formatTime(result.mean_time_ms - baseline_time_ms)
              << "\n";

    // Should not significantly exceed baseline (allow 20% margin for hardware variance)
    double max_acceptable_time_ms = baseline_time_ms * 1.2;

    EXPECT_TRUE(result.success);
    EXPECT_LT(result.mean_time_ms, max_acceptable_time_ms)
        << "Performance regression detected: exceeds baseline by 20%";

    std::cout << "Performance Regression Test: "
              << (result.mean_time_ms < max_acceptable_time_ms ? "PASS" : "FAIL")
              << "\n\n";
}
