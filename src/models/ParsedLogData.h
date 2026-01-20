#ifndef PARSEDLOGDATA_H
#define PARSEDLOGDATA_H

#include "LogEntry.h"
#include <QObject>
#include <QString>
#include <vector>
#include <string>
#include <unordered_set>
#include <mutex>
#include <cstddef>
#include <cstdint>

// Forward declaration
class LogFilterCriteria;

/**
 * @brief Container for parsed log data with metadata
 *
 * @details Maintains collection of LogEntry objects, file metadata,
 * and statistics about parsing success/failure rates.
 *
 * Thread-safe implementation using std::mutex for concurrent access.
 *
 * @pattern Observer (Design Pattern)
 * @role ConcreteSubject (Observer pattern participant)
 *
 * @note This class acts as the Subject in Observer pattern,
 *       emitting signals when data changes or filters are applied.
 *
 * @author SimpleLogView Team
 * @date 2026-01-19
 */
class ParsedLogData : public QObject {
    Q_OBJECT

public:
    // Constructor
    explicit ParsedLogData(QObject* parent = nullptr);

    // Destructor
    ~ParsedLogData() override = default;

    // Data access
    size_t entryCount() const;
    const LogEntry* entryAt(size_t index) const;  // Returns nullptr for out of range

    // Metadata getters (encapsulation)
    std::string getFilePath() const;
    std::uintmax_t getFileSize() const;
    size_t getTotalLinesParsed() const;
    size_t getValidEntries() const;
    size_t getMalformedLines() const;
    std::uintmax_t getParseTimeMs() const;

    // Detected levels/tags getters
    const std::unordered_set<std::string>& getDetectedLevels() const;
    const std::unordered_set<std::string>& getDetectedTags() const;

    // Filtering helpers
    size_t getFilteredCount() const;
    const std::vector<size_t>& getFilteredIndices() const;

    // Data operations
    void addEntry(const LogEntry& entry);
    void clear();
    void applyFilter(const LogFilterCriteria& filter);

    // Metadata setters (for testing purposes only)
    void setFilePath(const std::string& path);
    void setFileSize(std::uintmax_t size);
    void setTotalLinesParsed(size_t count);
    void setValidEntries(size_t count);
    void setMalformedLines(size_t count);
    void setParseTimeMs(std::uintmax_t time_ms);

signals:
    /**
     * @brief Emitted when entries are added or cleared
     *
     * Observer pattern: Notifies observers (Presenter) of data changes
     */
    void dataChanged();

    /**
     * @brief Emitted after filtering
     *
     * @param match_count Number of entries matching current filter
     *
     * Observer pattern: Notifies observers (Presenter) of filter results
     */
    void filterApplied(size_t match_count);

    /**
     * @brief Emitted after file load
     *
     * @param success True if file loaded successfully
     * @param error Error message if success is false
     *
     * Observer pattern: Notifies observers (Presenter) of load completion
     */
    void fileLoaded(bool success, const QString& error);

private:
    std::vector<LogEntry> entries_;
    mutable std::mutex data_mutex_;  // Thread safety for background loading

    // Filtering (live data)
    std::vector<size_t> filtered_indices;  // Indices of entries matching current filter

    // Detected levels/tags (auto-extracted from file)
    std::unordered_set<std::string> detected_levels;
    std::unordered_set<std::string> detected_tags;

    // Metadata (private for encapsulation)
    std::string file_path;
    std::uintmax_t file_size;
    size_t total_lines_parsed;
    size_t valid_entries;
    size_t malformed_lines;      // Skipped per spec requirements
    std::uintmax_t parse_time_ms;
};

#endif // PARSEDLOGDATA_H
