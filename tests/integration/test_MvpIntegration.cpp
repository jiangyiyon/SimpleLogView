#include "../unit/test_base.h"
#include "models/ParsedLogData.h"
#include "models/LogFilterCriteria.h"
#include <gtest/gtest.h>

/**
 * @brief Integration test for MVP data flow (Model→Presenter→View)
 *
 * @details Tests integration between Model layer (ParsedLogData),
 * filtering operations, and data flow patterns.
 *
 * @note This is a simplified MVP integration test since
 *       Presenter and View layers are not yet implemented.
 *
 * @author SimpleLogView Team
 * @date 2026-01-19
 */
class TestMvpIntegration : public TestBase {
protected:
    ParsedLogData* model;

    void SetUp() override {
        TestBase::SetUp();
        model = new ParsedLogData();
    }

    void TearDown() override {
        delete model;
        TestBase::TearDown();
    }

    // Helper to create valid log entry
    LogEntry createValidEntry(int line_num, const std::string& level, const std::string& tag) {
        std::string raw_line = "[INFO]2026-01-19 10:30:45[1234,5678] tag:" + tag + " Test message content";
        return LogEntry(
            line_num,
            level,
            "2026-01-19 10:30:45",
            1234,
            5678,
            tag,
            "Test message content",
            raw_line
        );
    }

    // Helper to load sample data into model
    void loadSampleData(int count = 100) {
        for (int i = 0; i < count; ++i) {
            std::string level = (i % 4 == 0) ? "error" : (i % 2 == 0) ? "warning" : "info";
            std::string tag = (i % 3 == 0) ? "Database" : (i % 2 == 0) ? "Network" : "Cache";
            model->addEntry(createValidEntry(i + 1, level, tag));
        }
    }
};

// Test: Model initialization
TEST_F(TestMvpIntegration, ModelInitialization) {
    EXPECT_EQ(model->entryCount(), 0);
    EXPECT_EQ(model->getTotalLinesParsed(), 0);
    EXPECT_EQ(model->getValidEntries(), 0);
    EXPECT_EQ(model->getMalformedLines(), 0);
    EXPECT_TRUE(model->getDetectedLevels().empty());
    EXPECT_TRUE(model->getDetectedTags().empty());
}

// Test: Load data flow
TEST_F(TestMvpIntegration, LoadDataFlow) {
    const int entry_count = 50;
    loadSampleData(entry_count);

    EXPECT_EQ(model->entryCount(), entry_count);
    EXPECT_EQ(model->getValidEntries(), entry_count);
    EXPECT_EQ(model->getTotalLinesParsed(), entry_count);
}

// Test: Filter data flow
TEST_F(TestMvpIntegration, FilterDataFlow) {
    loadSampleData(100);

    LogFilterCriteria filter;
    filter.selected_levels = {"error"};
    filter.level_filter_enabled = true;

    model->applyFilter(filter);

    size_t expected_matches = 0;
    for (int i = 0; i < 100; ++i) {
        if (i % 4 == 0) { // error entries
            expected_matches++;
        }
    }

    EXPECT_EQ(model->getFilteredCount(), expected_matches);
}

// Test: Clear and reload flow
TEST_F(TestMvpIntegration, ClearAndReloadFlow) {
    loadSampleData(50);

    EXPECT_EQ(model->entryCount(), 50);

    model->clear();

    EXPECT_EQ(model->entryCount(), 0);

    loadSampleData(30);

    EXPECT_EQ(model->entryCount(), 30);
}

// Test: Multiple filter applications
TEST_F(TestMvpIntegration, MultipleFilterApplications) {
    loadSampleData(100);

    // First filter: level = error
    LogFilterCriteria filter1;
    filter1.selected_levels = {"error"};
    filter1.level_filter_enabled = true;
    model->applyFilter(filter1);

    size_t error_count = model->getFilteredCount();

    // Second filter: level = warning
    LogFilterCriteria filter2;
    filter2.selected_levels = {"warning"};
    filter2.level_filter_enabled = true;
    model->applyFilter(filter2);

    size_t warning_count = model->getFilteredCount();

    EXPECT_GT(error_count, 0);
    EXPECT_GT(warning_count, 0);
}

// Test: Tag filtering flow
TEST_F(TestMvpIntegration, TagFilteringFlow) {
    loadSampleData(100);

    LogFilterCriteria filter;
    filter.selected_tags = {"Database"};
    filter.tag_filter_enabled = true;

    model->applyFilter(filter);

    size_t expected_matches = 0;
    for (int i = 0; i < 100; ++i) {
        if (i % 3 == 0) { // Database entries
            expected_matches++;
        }
    }

    EXPECT_EQ(model->getFilteredCount(), expected_matches);
}

// Test: Combined filter flow (AND logic)
TEST_F(TestMvpIntegration, CombinedFilterAndLogicFlow) {
    loadSampleData(100);

    LogFilterCriteria filter;
    filter.selected_levels = {"error"};
    filter.selected_tags = {"Database"};
    filter.level_filter_enabled = true;
    filter.tag_filter_enabled = true;

    model->applyFilter(filter);

    // Count entries that are both error AND Database tag
    size_t expected_matches = 0;
    for (int i = 0; i < 100; ++i) {
        if (i % 4 == 0 && i % 3 == 0) { // error AND Database
            expected_matches++;
        }
    }

    EXPECT_EQ(model->getFilteredCount(), expected_matches);
}

// Test: Statistics tracking flow
// Test: Detected levels and tags flow
TEST_F(TestMvpIntegration, DetectedLevelsAndTagsFlow) {
    loadSampleData(50);

    const auto& levels = model->getDetectedLevels();
    const auto& tags = model->getDetectedTags();

    EXPECT_EQ(levels.size(), 3); // info, warning, error
    EXPECT_EQ(tags.size(), 3); // Network, Database, Cache

    // Verify levels are detected
    EXPECT_TRUE(levels.count("info") > 0);
    EXPECT_TRUE(levels.count("warning") > 0);
    EXPECT_TRUE(levels.count("error") > 0);

    // Verify tags are detected
    EXPECT_TRUE(tags.count("Network") > 0);
    EXPECT_TRUE(tags.count("Database") > 0);
    EXPECT_TRUE(tags.count("Cache") > 0);
}

// Test: Entry retrieval flow
TEST_F(TestMvpIntegration, EntryRetrievalFlow) {
    const int entry_count = 30;
    loadSampleData(entry_count);

    for (int i = 0; i < entry_count; ++i) {
        const LogEntry* entry = model->entryAt(i);
        ASSERT_NE(entry, nullptr);
        EXPECT_EQ(entry->line_number, i + 1);
    }
}

// Test: Malformed line handling flow
TEST_F(TestMvpIntegration, MalformedLineHandlingFlow) {
    const int valid_count = 50;
    const int invalid_count = 10;

    // Add valid entries
    for (int i = 0; i < valid_count; ++i) {
        model->addEntry(createValidEntry(i + 1, "info", "Network"));
    }

    // Add invalid entries (negative line number)
    for (int i = 0; i < invalid_count; ++i) {
        LogEntry invalid_entry(
            -1, "info", "2026-01-19 10:30:45", 1234, 5678,
            "Network", "Test", "raw"
        );
        model->addEntry(invalid_entry);
    }

    EXPECT_EQ(model->entryCount(), valid_count);
    EXPECT_EQ(model->getValidEntries(), valid_count);
    EXPECT_EQ(model->getMalformedLines(), invalid_count);
    EXPECT_EQ(model->getTotalLinesParsed(), valid_count + invalid_count);
}

// Test: Filter reset flow
TEST_F(TestMvpIntegration, FilterResetFlow) {
    loadSampleData(100);

    // Apply filter
    LogFilterCriteria filter;
    filter.selected_levels = {"error"};
    filter.level_filter_enabled = true;
    model->applyFilter(filter);

    size_t filtered_count = model->getFilteredCount();

    // Clear model (should also clear filtered indices)
    model->clear();

    EXPECT_EQ(model->getFilteredCount(), 0);
    EXPECT_GT(filtered_count, 0); // Filter had results before clear
}

// Test: UTF-8 data flow
TEST_F(TestMvpIntegration, Utf8DataFlow) {
    LogEntry entry1 = createValidEntry(1, "info", "Network");
    entry1.content = "连接成功";
    entry1.raw_line = "[INFO]2026-01-19 10:30:45[1234,5678] tag:Network 连接成功";

    LogEntry entry2 = createValidEntry(2, "error", "Database");
    entry2.content = "查询失败";
    entry2.raw_line = "[ERROR]2026-01-19 10:30:46[1234,5678] tag:Database 查询失败";

    model->addEntry(entry1);
    model->addEntry(entry2);

    EXPECT_EQ(model->entryCount(), 2);

    const LogEntry* retrieved1 = model->entryAt(0);
    const LogEntry* retrieved2 = model->entryAt(1);
    ASSERT_NE(retrieved1, nullptr);
    ASSERT_NE(retrieved2, nullptr);

    EXPECT_EQ(retrieved1->content, "连接成功");
    EXPECT_EQ(retrieved2->content, "查询失败");
}

// Test: Large dataset flow
TEST_F(TestMvpIntegration, LargeDatasetFlow) {
    const int entry_count = 10000;
    auto start = std::chrono::high_resolution_clock::now();

    for (int i = 0; i < entry_count; ++i) {
        model->addEntry(createValidEntry(i + 1, "info", "Network"));
    }

    auto end = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);

    EXPECT_EQ(model->entryCount(), entry_count);

    // Should complete within reasonable time
    EXPECT_LT(duration.count(), 1000); // < 1 second for 10k entries
}

// Test: Filter performance on large dataset
TEST_F(TestMvpIntegration, FilterPerformanceOnLargeDataset) {
    const int entry_count = 10000;

    for (int i = 0; i < entry_count; ++i) {
        std::string level = (i % 2 == 0) ? "info" : "error";
        model->addEntry(createValidEntry(i + 1, level, "Network"));
    }

    LogFilterCriteria filter;
    filter.selected_levels = {"error"};
    filter.level_filter_enabled = true;

    auto start = std::chrono::high_resolution_clock::now();
    model->applyFilter(filter);
    auto end = std::chrono::high_resolution_clock::now();

    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);

    EXPECT_EQ(model->getFilteredCount(), 5000); // Half of 10k

    // Should filter within 500ms (constitution requirement)
    EXPECT_LT(duration.count(), 500);
}

// Test: Multiple rapid filter changes
TEST_F(TestMvpIntegration, MultipleRapidFilterChanges) {
    loadSampleData(1000);

    auto start = std::chrono::high_resolution_clock::now();

    // Apply 10 different filters rapidly
    for (int i = 0; i < 10; ++i) {
        LogFilterCriteria filter;
        filter.selected_levels = {i % 2 == 0 ? "info" : "error"};
        filter.level_filter_enabled = true;
        model->applyFilter(filter);
    }

    auto end = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);

    // All 10 filters should complete within reasonable time
    EXPECT_LT(duration.count(), 1000);
}

// Test: Data consistency after operations
TEST_F(TestMvpIntegration, DataConsistencyAfterOperations) {
    loadSampleData(100);

    // Apply filter
    LogFilterCriteria filter1;
    filter1.selected_levels = {"error"};
    filter1.level_filter_enabled = true;
    model->applyFilter(filter1);

    // Clear
    model->clear();

    // Reload
    loadSampleData(100);

    // Verify counts are consistent
    EXPECT_EQ(model->entryCount(), 100);
    EXPECT_EQ(model->getValidEntries(), 100);
    EXPECT_EQ(model->getTotalLinesParsed(), 100);
}

// Test: Empty dataset operations
TEST_F(TestMvpIntegration, EmptyDatasetOperations) {
    // Apply filter on empty dataset
    LogFilterCriteria filter;
    filter.selected_levels = {"info"};
    filter.level_filter_enabled = true;
    model->applyFilter(filter);

    EXPECT_EQ(model->getFilteredCount(), 0);
    EXPECT_TRUE(model->getDetectedLevels().empty());
    EXPECT_TRUE(model->getDetectedTags().empty());
}

// Test: Single entry operations
TEST_F(TestMvpIntegration, SingleEntryOperations) {
    model->addEntry(createValidEntry(1, "info", "Network"));

    EXPECT_EQ(model->entryCount(), 1);

    const LogEntry* entry = model->entryAt(0);
    ASSERT_NE(entry, nullptr);

    EXPECT_EQ(entry->line_number, 1);
    EXPECT_EQ(entry->level, "info");
    EXPECT_EQ(entry->tag, "Network");
}

// Test: Sequential operations
TEST_F(TestMvpIntegration, SequentialOperations) {
    const int batch_size = 100;

    for (int batch = 0; batch < 10; ++batch) {
        for (int i = 0; i < batch_size; ++i) {
            int line_num = batch * batch_size + i + 1;
            model->addEntry(createValidEntry(line_num, "info", "Network"));
        }

        // Verify count after each batch
        EXPECT_EQ(model->entryCount(), (batch + 1) * batch_size);
    }

    EXPECT_EQ(model->entryCount(), 1000);
}
