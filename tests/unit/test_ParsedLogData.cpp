#include "test_base.h"
#include "models/ParsedLogData.h"
#include "models/LogFilterCriteria.h"
#include <gtest/gtest.h>
#include <QSignalSpy>

/**
 * @brief Unit tests for ParsedLogData Observer pattern signals
 *
 * @details Tests data operations, statistics, thread safety,
 * and Qt signal/slot Observer pattern implementation.
 *
 * @author SimpleLogView Team
 * @date 2026-01-19
 */
class TestParsedLogData : public TestBase {
protected:
    ParsedLogData* data;

    void SetUp() override {
        TestBase::SetUp();
        data = new ParsedLogData();
    }

    void TearDown() override {
        delete data;
        TestBase::TearDown();
    }

    // Helper to create valid log entry
    LogEntry createValidEntry(int line_num, const std::string& level, const std::string& tag) {
        std::string raw_line = "[INFO]2026-01-19 10:30:45[1234,5678] tag:" + tag + " Test message";
        return LogEntry(
            line_num,
            level,
            "2026-01-19 10:30:45",
            1234,
            5678,
            tag,
            "Test message",
            raw_line
        );
    }
};

// Test: entryCount returns 0 initially
TEST_F(TestParsedLogData, EntryCountReturnsZeroInitially) {
    EXPECT_EQ(data->entryCount(), 0);
}

// Test: entryCount returns correct count after adding entries
TEST_F(TestParsedLogData, EntryCountReturnsCorrectCountAfterAdding) {
    data->addEntry(createValidEntry(1, "info", "Network"));
    data->addEntry(createValidEntry(2, "error", "Database"));
    data->addEntry(createValidEntry(3, "debug", "Cache"));

    EXPECT_EQ(data->entryCount(), 3);
}

// Test: entryAt returns nullptr for out of range
TEST_F(TestParsedLogData, EntryAtReturnsNullptrForOutOfRange) {
    EXPECT_EQ(data->entryAt(0), nullptr);
}

// Test: entryAt returns correct entry
TEST_F(TestParsedLogData, EntryAtReturnsCorrectEntry) {
    LogEntry entry = createValidEntry(1, "info", "Network");
    data->addEntry(entry);

    const LogEntry* retrieved = data->entryAt(0);
    ASSERT_NE(retrieved, nullptr);

    EXPECT_EQ(retrieved->line_number, entry.line_number);
    EXPECT_EQ(retrieved->level, entry.level);
    EXPECT_EQ(retrieved->tag, entry.tag);
}

// Test: addEntry increases entry count
TEST_F(TestParsedLogData, AddEntryIncreasesEntryCount) {
    EXPECT_EQ(data->entryCount(), 0);

    data->addEntry(createValidEntry(1, "info", "Network"));

    EXPECT_EQ(data->entryCount(), 1);
}

// Test: addEntry rejects invalid entry
TEST_F(TestParsedLogData, AddEntryRejectsInvalidEntry) {
    EXPECT_EQ(data->entryCount(), 0);

    LogEntry invalid_entry(
        -1, "info", "2026-01-19 10:30:45", 1234, 5678,
        "Network", "Test message", "raw"
    );

    data->addEntry(invalid_entry);

    EXPECT_EQ(data->entryCount(), 0);
    EXPECT_EQ(data->getMalformedLines(), 1);
}

// Test: addEntry increments total_lines_parsed
TEST_F(TestParsedLogData, AddEntryIncrementsTotalLinesParsed) {
    data->addEntry(createValidEntry(1, "info", "Network"));
    data->addEntry(createValidEntry(2, "error", "Database"));

    EXPECT_EQ(data->getTotalLinesParsed(), 2);
}

// Test: addEntry increments valid_entries for valid entries
TEST_F(TestParsedLogData, AddEntryIncrementsValidEntries) {
    data->addEntry(createValidEntry(1, "info", "Network"));
    data->addEntry(createValidEntry(2, "error", "Database"));

    EXPECT_EQ(data->getValidEntries(), 2);
}

// Test: addEntry increments malformed_lines for invalid entries
TEST_F(TestParsedLogData, AddEntryIncrementsMalformedLines) {
    LogEntry invalid_entry(
        -1, "info", "2026-01-19 10:30:45", 1234, 5678,
        "Network", "Test message", "raw"
    );

    data->addEntry(invalid_entry);
    data->addEntry(invalid_entry);

    EXPECT_EQ(data->getMalformedLines(), 2);
}

// Test: addEntry adds to detected_levels
TEST_F(TestParsedLogData, AddEntryAddsToDetectedLevels) {
    data->addEntry(createValidEntry(1, "info", "Network"));
    data->addEntry(createValidEntry(2, "error", "Database"));

    const auto& levels = data->getDetectedLevels();
    EXPECT_EQ(levels.size(), 2);
    EXPECT_TRUE(levels.count("info") > 0);
    EXPECT_TRUE(levels.count("error") > 0);
}

// Test: addEntry does not duplicate levels
TEST_F(TestParsedLogData, AddEntryDoesNotDuplicateLevels) {
    data->addEntry(createValidEntry(1, "info", "Network"));
    data->addEntry(createValidEntry(2, "info", "Database"));

    const auto& levels = data->getDetectedLevels();
    EXPECT_EQ(levels.size(), 1);
    EXPECT_TRUE(levels.count("info") > 0);
}

// Test: addEntry adds to detected_tags
TEST_F(TestParsedLogData, AddEntryAddsToDetectedTags) {
    data->addEntry(createValidEntry(1, "info", "Network"));
    data->addEntry(createValidEntry(2, "error", "Database"));

    const auto& tags = data->getDetectedTags();
    EXPECT_EQ(tags.size(), 2);
    EXPECT_TRUE(tags.count("Network") > 0);
    EXPECT_TRUE(tags.count("Database") > 0);
}

// Test: addEntry does not duplicate tags
TEST_F(TestParsedLogData, AddEntryDoesNotDuplicateTags) {
    data->addEntry(createValidEntry(1, "info", "Network"));
    data->addEntry(createValidEntry(2, "error", "Network"));

    const auto& tags = data->getDetectedTags();
    EXPECT_EQ(tags.size(), 1);
    EXPECT_TRUE(tags.count("Network") > 0);
}

// Test: clear removes all entries
TEST_F(TestParsedLogData, ClearRemovesAllEntries) {
    data->addEntry(createValidEntry(1, "info", "Network"));
    data->addEntry(createValidEntry(2, "error", "Database"));

    EXPECT_EQ(data->entryCount(), 2);

    data->clear();

    EXPECT_EQ(data->entryCount(), 0);
}

// Test: clear resets statistics
TEST_F(TestParsedLogData, ClearResetsStatistics) {
    data->addEntry(createValidEntry(1, "info", "Network"));
    data->addEntry(createValidEntry(2, "error", "Database"));

    data->clear();

    EXPECT_EQ(data->getTotalLinesParsed(), 0);
    EXPECT_EQ(data->getValidEntries(), 0);
    EXPECT_EQ(data->getMalformedLines(), 0);
    EXPECT_TRUE(data->getDetectedLevels().empty());
    EXPECT_TRUE(data->getDetectedTags().empty());
}

// Test: clear clears filtered_indices
TEST_F(TestParsedLogData, ClearClearsFilteredIndices) {
    data->addEntry(createValidEntry(1, "info", "Network"));
    data->addEntry(createValidEntry(2, "error", "Database"));

    LogFilterCriteria filter;
    filter.selected_levels = {"info"};
    filter.level_filter_enabled = true;
    data->applyFilter(filter);

    EXPECT_GT(data->getFilteredCount(), 0);

    data->clear();

    EXPECT_EQ(data->getFilteredCount(), 0);
}

// Test: clear clears file metadata
TEST_F(TestParsedLogData, ClearClearsFileMetadata) {
    data->setFilePath("test.log");
    data->setFileSize(1024);
    data->setParseTimeMs(500);

    data->clear();

    EXPECT_TRUE(data->getFilePath().empty());
    EXPECT_EQ(data->getFileSize(), 0);
    EXPECT_EQ(data->getParseTimeMs(), 0);
}

// Test: applyFilter with no filters returns all entries
TEST_F(TestParsedLogData, ApplyFilterWithNoFiltersReturnsAllEntries) {
    data->addEntry(createValidEntry(1, "info", "Network"));
    data->addEntry(createValidEntry(2, "error", "Database"));
    data->addEntry(createValidEntry(3, "debug", "Cache"));

    LogFilterCriteria filter;
    data->applyFilter(filter);

    EXPECT_EQ(data->getFilteredCount(), 3);
}

// Test: applyFilter with level filter
TEST_F(TestParsedLogData, ApplyFilterWithLevelFilter) {
    data->addEntry(createValidEntry(1, "info", "Network"));
    data->addEntry(createValidEntry(2, "error", "Database"));
    data->addEntry(createValidEntry(3, "info", "Cache"));

    LogFilterCriteria filter;
    filter.selected_levels = {"info"};
    filter.level_filter_enabled = true;
    data->applyFilter(filter);

    EXPECT_EQ(data->getFilteredCount(), 2);
}

// Test: applyFilter with tag filter
TEST_F(TestParsedLogData, ApplyFilterWithTagFilter) {
    data->addEntry(createValidEntry(1, "info", "Network"));
    data->addEntry(createValidEntry(2, "error", "Database"));
    data->addEntry(createValidEntry(3, "debug", "Network"));

    LogFilterCriteria filter;
    filter.selected_tags = {"Network"};
    filter.tag_filter_enabled = true;
    data->applyFilter(filter);

    EXPECT_EQ(data->getFilteredCount(), 2);
}

// Test: applyFilter with combined filters (AND logic)
TEST_F(TestParsedLogData, ApplyFilterWithCombinedFiltersUsesAndLogic) {
    data->addEntry(createValidEntry(1, "info", "Network"));
    data->addEntry(createValidEntry(2, "error", "Network"));
    data->addEntry(createValidEntry(3, "info", "Database"));

    LogFilterCriteria filter;
    filter.selected_levels = {"info"};
    filter.selected_tags = {"Network"};
    filter.level_filter_enabled = true;
    filter.tag_filter_enabled = true;
    data->applyFilter(filter);

    // Only entry 1 matches both "info" level AND "Network" tag
    EXPECT_EQ(data->getFilteredCount(), 1);
}

// Test: applyFilter with no matches returns empty
TEST_F(TestParsedLogData, ApplyFilterWithNoMatchesReturnsEmpty) {
    data->addEntry(createValidEntry(1, "info", "Network"));
    data->addEntry(createValidEntry(2, "error", "Database"));

    LogFilterCriteria filter;
    filter.selected_levels = {"warning"}; // No warning entries
    filter.level_filter_enabled = true;
    data->applyFilter(filter);

    EXPECT_EQ(data->getFilteredCount(), 0);
}

// Test: Signal dataChanged is emitted on addEntry
TEST_F(TestParsedLogData, SignalDataChangedEmittedOnAddEntry) {
    QSignalSpy spy(data, &ParsedLogData::dataChanged);

    data->addEntry(createValidEntry(1, "info", "Network"));

    EXPECT_EQ(spy.count(), 1);
}

// Test: Signal dataChanged is emitted on clear
TEST_F(TestParsedLogData, SignalDataChangedEmittedOnClear) {
    data->addEntry(createValidEntry(1, "info", "Network"));

    QSignalSpy spy(data, &ParsedLogData::dataChanged);
    data->clear();

    EXPECT_EQ(spy.count(), 1);
}

// Test: Signal filterApplied is emitted on applyFilter
TEST_F(TestParsedLogData, SignalFilterAppliedEmittedOnApplyFilter) {
    data->addEntry(createValidEntry(1, "info", "Network"));
    data->addEntry(createValidEntry(2, "error", "Database"));

    QSignalSpy spy(data, &ParsedLogData::filterApplied);

    LogFilterCriteria filter;
    filter.selected_levels = {"info"};
    filter.level_filter_enabled = true;
    data->applyFilter(filter);

    EXPECT_EQ(spy.count(), 1);

    QList<QVariant> arguments = spy.takeFirst();
    size_t match_count = arguments[0].toULongLong();
    EXPECT_EQ(match_count, 1);
}

// Test: Thread safety - multiple threads add entries
TEST_F(TestParsedLogData, ThreadSafetyMultipleThreadsAddEntries) {
    const int thread_count = 4;
    const int entries_per_thread = 100;

    std::vector<std::thread> threads;

    for (int t = 0; t < thread_count; ++t) {
        threads.emplace_back([this, t, entries_per_thread]() {
            for (int i = 0; i < entries_per_thread; ++i) {
                int line_num = t * entries_per_thread + i + 1;
                data->addEntry(createValidEntry(line_num, "info", "Network"));
            }
        });
    }

    for (auto& thread : threads) {
        thread.join();
    }

    EXPECT_EQ(data->entryCount(), thread_count * entries_per_thread);
    EXPECT_EQ(data->getTotalLinesParsed(), thread_count * entries_per_thread);
}

// Test: Large dataset performance
TEST_F(TestParsedLogData, LargeDatasetPerformance) {
    const int entry_count = 10000;
    auto start = std::chrono::high_resolution_clock::now();

    for (int i = 0; i < entry_count; ++i) {
        data->addEntry(createValidEntry(i, "info", "Network"));
    }

    auto end = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);

    // Should complete within reasonable time (< 1 second for 10k entries)
    EXPECT_LT(duration.count(), 1000);
    EXPECT_EQ(data->entryCount(), entry_count);
}

// Test: Filter performance on large dataset
TEST_F(TestParsedLogData, FilterPerformanceOnLargeDataset) {
    // Add 10k entries
    for (int i = 0; i < 10000; ++i) {
        std::string level = (i % 2 == 0) ? "info" : "error";
        data->addEntry(createValidEntry(i, level, "Network"));
    }

    LogFilterCriteria filter;
    filter.selected_levels = {"info"};
    filter.level_filter_enabled = true;

    auto start = std::chrono::high_resolution_clock::now();
    data->applyFilter(filter);
    auto end = std::chrono::high_resolution_clock::now();

    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);

    // Should filter within 500ms (constitution requirement)
    EXPECT_LT(duration.count(), 500);
    EXPECT_EQ(data->getFilteredCount(), 5000); // Half of 10k
}

// Test: Empty tag handling
TEST_F(TestParsedLogData, EmptyTagHandling) {
    LogEntry entry(
        1, "info", "2026-01-19 10:30:45", 1234, 5678,
        "", "Test message", "raw"
    );

    data->addEntry(entry);

    const auto& tags = data->getDetectedTags();
    EXPECT_TRUE(tags.count("") > 0);
}

// Test: UTF-8 character handling in entries
TEST_F(TestParsedLogData, Utf8CharacterHandling) {
    LogEntry entry(
        1, "info", "2026-01-19 10:30:45", 1234, 5678,
        "Network", "连接成功", "[INFO]2026-01-19 10:30:45[1234,5678] tag:Network 连接成功"
    );

    data->addEntry(entry);

    EXPECT_EQ(data->entryCount(), 1);
    const LogEntry* retrieved = data->entryAt(0);
    ASSERT_NE(retrieved, nullptr);
    EXPECT_EQ(retrieved->content, "连接成功");
}

// Test: Sequential line numbers
TEST_F(TestParsedLogData, SequentialLineNumbers) {
    for (int i = 1; i <= 100; ++i) {
        data->addEntry(createValidEntry(i, "info", "Network"));
    }

    EXPECT_EQ(data->entryCount(), 100);

    for (int i = 0; i < 100; ++i) {
        const LogEntry* entry = data->entryAt(i);
        ASSERT_NE(entry, nullptr);
        EXPECT_EQ(entry->line_number, i + 1);
    }
}
