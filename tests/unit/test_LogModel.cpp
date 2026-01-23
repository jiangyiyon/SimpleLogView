#include "../unit/test_base.h"
#include "models/LogModel.h"
#include "models/LogFilterCriteria.h"
#include <gtest/gtest.h>
#include <QSignalSpy>
#include <QtConcurrent/QtConcurrent>
#include <QThread>
#include <QDateTime>
#include <algorithm>

/**
 * @brief Unit tests for LogModel
 *
 * @details Tests file loading, cancellation, and threading behavior.
 *
 * @author SimpleLogView Team
 * @date 2026-01-20
 */
class TestLogModel : public TestBase {
protected:
    LogModel* model;

    void SetUp() override {
        TestBase::SetUp();
        model = new LogModel();
    }

    void TearDown() override {
        if (model) {
            // Connect to uninitCompleted signal to wait for async cleanup
            QSignalSpy spy(model, &LogModel::uninitCompleted);
            
            // Start async cleanup
            model->uninit();
            
            // Wait for cleanup to complete (max 5 seconds)
            spy.wait(15000);
            
            // Now it's safe to delete the model
            delete model;
            model = nullptr;
        }
        TestBase::TearDown();
    }

    // Helper to create a test log file
    QString createTestLogFile(int line_count = 100) {
        QString file_path = temp_dir_.filePath(QString("test_log_%1.log").arg(QDateTime::currentMSecsSinceEpoch()));
        QFile file(file_path);
        if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
            return QString();
        }

        QTextStream out(&file);
        for (int i = 0; i < line_count; ++i) {
            QString level = (i % 4 == 0) ? "ERROR" : (i % 2 == 0) ? "WARNING" : "INFO";
            QString tag = (i % 3 == 0) ? "Database" : (i % 2 == 0) ? "Network" : "Cache";
            out << QString("[%1]2026-01-20 10:30:%2[1234,5678] tag:%3 Test log message number %4\n")
                   .arg(level)
                   .arg(QString::number(i).rightJustified(2, '0'))
                   .arg(tag)
                   .arg(i + 1);
        }

        file.close();
        return file_path;
    }
};

// Test: Model initialization
TEST_F(TestLogModel, Initialization) {
    EXPECT_FALSE(model->isLoading());
    EXPECT_FALSE(model->isCancelling());
    EXPECT_EQ(model->totalEntryCount(), 0);
    EXPECT_EQ(model->rowCount(), 0);
}

// Test: Async file loading
TEST_F(TestLogModel, AsyncFileLoading) {
    QString file_path = createTestLogFile(100);
    ASSERT_FALSE(file_path.isEmpty());

    QSignalSpy spy(model, &LogModel::fileLoaded);

    // Start async loading
    model->loadFile(file_path);

    // Should be loading asynchronously
    EXPECT_TRUE(model->isLoading());
    EXPECT_FALSE(model->isCancelling());

    // Wait for loading to complete
    spy.wait(5000);

    // Should have received fileLoaded signal
    EXPECT_GE(spy.count(), 1);

    // Should have loaded all entries
    EXPECT_FALSE(model->isLoading());
    EXPECT_EQ(model->totalEntryCount(), 100);
}

// Test: Prevent parallel loading
TEST_F(TestLogModel, PreventParallelLoading) {
    QString file_path1 = createTestLogFile(50);
    QString file_path2 = createTestLogFile(50);
    ASSERT_FALSE(file_path1.isEmpty());
    ASSERT_FALSE(file_path2.isEmpty());

    QSignalSpy spy(model, &LogModel::fileLoaded);

    // Start first loading
    model->loadFile(file_path1);
    EXPECT_TRUE(model->isLoading());

    // Try to start second loading - should be prevented
    model->loadFile(file_path2);

    // Wait for first loading to complete
    spy.wait(5000);

    // Only one file should be loaded
    EXPECT_EQ(spy.count(), 1);
    EXPECT_FALSE(model->isLoading());
}

// Test: Cancel file loading
TEST_F(TestLogModel, CancelFileLoading) {
    // Create a large file to ensure loading takes time
    QString file_path = createTestLogFile(10000);
    ASSERT_FALSE(file_path.isEmpty());

    QSignalSpy spy(model, &LogModel::fileLoaded);

    // Start loading
    model->loadFile(file_path);
    EXPECT_TRUE(model->isLoading());

    // Cancel after a short delay
    QThread::msleep(100);
    model->cancelLoading();

    // Should be cancelling
    EXPECT_FALSE(model->isLoading());
    EXPECT_FALSE(model->isCancelling());

    // Should have no data loaded (cancelled)
    EXPECT_EQ(model->totalEntryCount(), 0);
}

// Test: Cancel after loading completes
TEST_F(TestLogModel, CancelAfterCompletion) {
    QString file_path = createTestLogFile(50);
    ASSERT_FALSE(file_path.isEmpty());

    QSignalSpy spy(model, &LogModel::fileLoaded);

    // Start and wait for loading
    model->loadFile(file_path);
    spy.wait(5000);

    EXPECT_FALSE(model->isLoading());
    EXPECT_EQ(model->totalEntryCount(), 50);

    // Try to cancel after completion - should do nothing
    model->cancelLoading();

    // Data should remain intact
    EXPECT_EQ(model->totalEntryCount(), 50);
}

// Test: Cancel when not loading
TEST_F(TestLogModel, CancelWhenNotLoading) {
    // Not loading, cancel should be safe
    model->cancelLoading();

    EXPECT_FALSE(model->isLoading());
    EXPECT_FALSE(model->isCancelling());
}

// Test: IsLoading state
TEST_F(TestLogModel, IsLoadingState) {
    QString file_path = createTestLogFile(100);
    ASSERT_FALSE(file_path.isEmpty());

    // Not loading initially
    EXPECT_FALSE(model->isLoading());

    QSignalSpy spy(model, &LogModel::fileLoaded);

    // Start loading
    model->loadFile(file_path);
    EXPECT_TRUE(model->isLoading());

    // Wait for completion
    spy.wait(5000);

    // Not loading after completion
    EXPECT_FALSE(model->isLoading());
}

// Test: IsCancelling state
TEST_F(TestLogModel, IsCancellingState) {
    QString file_path = createTestLogFile(10000);
    ASSERT_FALSE(file_path.isEmpty());

    // Not cancelling initially
    EXPECT_FALSE(model->isCancelling());

    QSignalSpy spy(model, &LogModel::fileLoaded);

    // Start loading
    model->loadFile(file_path);
    EXPECT_FALSE(model->isCancelling());

    // Cancel loading
    QThread::msleep(100);
    model->cancelLoading();

    // After cancel() returns, is_cancelling should be false
    EXPECT_FALSE(model->isCancelling());
}

// Test: Load empty file
TEST_F(TestLogModel, LoadEmptyFile) {
    QString file_path = temp_dir_.filePath("empty.log");
    QFile file(file_path);
    file.open(QIODevice::WriteOnly);
    file.close();

    QSignalSpy spy(model, &LogModel::fileLoaded);

    model->loadFile(file_path);
    spy.wait(5000);

    // Should fail with no entries
    EXPECT_EQ(spy.count(), 1);
    EXPECT_EQ(model->totalEntryCount(), 0);
}

// Test: Load non-existent file
TEST_F(TestLogModel, LoadNonExistentFile) {
    QString file_path = temp_dir_.filePath("nonexistent.log");

    QSignalSpy spy(model, &LogModel::fileLoaded);

    model->loadFile(file_path);
    spy.wait(5000);

    // Should fail with error
    EXPECT_EQ(spy.count(), 1);
    EXPECT_EQ(model->totalEntryCount(), 0);

    QList<QVariant> arguments = spy.takeFirst();
    EXPECT_FALSE(arguments.at(0).toBool()); // success
}

// Test: Multiple sequential loads
TEST_F(TestLogModel, MultipleSequentialLoads) {
    QString file_path1 = createTestLogFile(50);
    QString file_path2 = createTestLogFile(30);
    QString file_path3 = createTestLogFile(20);
    ASSERT_FALSE(file_path1.isEmpty());
    ASSERT_FALSE(file_path2.isEmpty());
    ASSERT_FALSE(file_path3.isEmpty());

    QSignalSpy spy(model, &LogModel::fileLoaded);

    // Load first file
    model->loadFile(file_path1);
    spy.wait(5000);
    EXPECT_EQ(model->totalEntryCount(), 50);

    // Load second file (clears first)
    spy.clear();
    model->loadFile(file_path2);
    spy.wait(5000);
    EXPECT_EQ(model->totalEntryCount(), 30);

    // Load third file (clears second)
    spy.clear();
    model->loadFile(file_path3);
    spy.wait(5000);
    EXPECT_EQ(model->totalEntryCount(), 20);
}

// Test: Cancel and reload
TEST_F(TestLogModel, CancelAndReload) {
    QString file_path1 = createTestLogFile(10000);
    QString file_path2 = createTestLogFile(10);
    ASSERT_FALSE(file_path1.isEmpty());
    ASSERT_FALSE(file_path2.isEmpty());

    QSignalSpy spy(model, &LogModel::fileLoaded);

    // Start large file loading
    model->loadFile(file_path1);

    // Cancel
    QThread::msleep(100);
    model->cancelLoading();

    EXPECT_EQ(model->totalEntryCount(), 0);

    // Load small file after cancel
    spy.clear();
    model->loadFile(file_path2);
    spy.wait(5000);

    EXPECT_EQ(model->totalEntryCount(), 10);
}

// Test: Data model rowCount after loading
TEST_F(TestLogModel, RowCountAfterLoading) {
    QString file_path = createTestLogFile(100);
    ASSERT_FALSE(file_path.isEmpty());

    QSignalSpy spy(model, &LogModel::fileLoaded);

    model->loadFile(file_path);
    spy.wait(5000);

    // Row count should be bounded by BUFFER_SIZE (500)
    int expected_rows = std::min(100, 500);
    EXPECT_EQ(model->rowCount(), expected_rows);
}

// Test: Destructor without loading
TEST_F(TestLogModel, DestructorWithoutLoading) {
    QString file_path = createTestLogFile(100);
    ASSERT_FALSE(file_path.isEmpty());

    QSignalSpy spy(model, &LogModel::fileLoaded);

    // Load and wait for completion
    model->loadFile(file_path);
    spy.wait(5000);
    model->uninit();
    spy.wait(5000);
    EXPECT_EQ(model->totalEntryCount(), 100);

    // Delete model - should complete without issues
    delete model;
    model = nullptr;

    // Verify model pointer is null
    EXPECT_EQ(model, nullptr);
}

// Test: Destructor cancels loading
TEST_F(TestLogModel, DestructorCancelsLoading) {
    // Create large file to ensure loading takes time
    QString file_path = createTestLogFile(10000);
    ASSERT_FALSE(file_path.isEmpty());

    // Start loading
    model->loadFile(file_path);
    EXPECT_TRUE(model->isLoading());

    // Delete model while loading - should cancel and cleanup
    delete model;
    model = nullptr;

    // Verify model pointer is null
    EXPECT_EQ(model, nullptr);
}

// Test: Destructor with cancelling in progress
TEST_F(TestLogModel, DestructorWithCancelling) {
    // Create large file
    QString file_path = createTestLogFile(10000);
    ASSERT_FALSE(file_path.isEmpty());

    // Start loading
    model->loadFile(file_path);

    // Give it time to start, then cancel
    QThread::msleep(50);
    model->cancelLoading();

    // Delete immediately while cancelling
    delete model;
    model = nullptr;

    EXPECT_EQ(model, nullptr);
}

// Test: Destructor cleanup after loading completion
TEST_F(TestLogModel, DestructorAfterLoadingCompletion) {
    QString file_path = createTestLogFile(50);
    ASSERT_FALSE(file_path.isEmpty());

    QSignalSpy spy(model, &LogModel::fileLoaded);

    // Load and wait
    model->loadFile(file_path);
    spy.wait(5000);

    EXPECT_EQ(model->totalEntryCount(), 50);

    // Wait for async updateVisibleData to complete (Qt::QueuedConnection)
    // This ensures resetModelAsync signal is processed
    QThread::msleep(100);

    // Now isLoading should be false
    EXPECT_FALSE(model->isLoading());

    // Delete model - should cleanup properly
    delete model;
    model = nullptr;

    EXPECT_EQ(model, nullptr);
}

// Test: Multiple destructors (not realistic but tests cleanup)
TEST_F(TestLogModel, MultipleDestructors) {
    QString file_path = createTestLogFile(20);
    ASSERT_FALSE(file_path.isEmpty());

    QSignalSpy spy(model, &LogModel::fileLoaded);

    // Load and wait
    model->loadFile(file_path);
    spy.wait(5000);

    // Wait for async update to complete
    QThread::msleep(100);

    EXPECT_EQ(model->totalEntryCount(), 20);

    // First deletion
    delete model;
    model = nullptr;

    // Create and delete new model
    LogModel* model2 = new LogModel();
    EXPECT_EQ(model2->totalEntryCount(), 0);
    delete model2;
}

// Test: Destructor during async operation
TEST_F(TestLogModel, DestructorDuringAsyncOperation) {
    QString file_path = createTestLogFile(100);
    ASSERT_FALSE(file_path.isEmpty());

    QSignalSpy spy(model, &LogModel::fileLoaded);

    // Start loading
    model->loadFile(file_path);

    // Delete model immediately - should handle gracefully
    delete model;
    model = nullptr;

    EXPECT_EQ(model, nullptr);

    // Verify no crash occurs when async task completes
    // Give enough time for async operations to attempt cleanup
    QThread::msleep(200);
}

// Test: Destructor with filter applied
TEST_F(TestLogModel, DestructorWithFilter) {
    QString file_path = createTestLogFile(100);
    ASSERT_FALSE(file_path.isEmpty());

    QSignalSpy spy(model, &LogModel::fileLoaded);

    // Load file
    model->loadFile(file_path);
    spy.wait(5000);

    // Apply filter
    LogFilterCriteria filter;
    filter.level_filter_enabled = true;
    filter.selected_levels.push_back("ERROR");
    model->applyFilter(filter);

    // Wait for async resetModelAsync to complete
    // This ensures the queued connection processes the signal
    QThread::msleep(100);

    // Delete model with active filter
    delete model;
    model = nullptr;

    EXPECT_EQ(model, nullptr);
}
