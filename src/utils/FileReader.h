#ifndef FILEREADER_H
#define FILEREADER_H

#include <QString>
#include <QTextStream>
#include <memory>

// Forward declarations
struct FileReaderImplInterface;

/**
 * @brief Cross-platform file reader with memory-mapped file support for Windows
 *
 * @details Provides a unified interface for reading files across different platforms.
 * On Windows, uses memory-mapped files for better performance with large files.
 * On other platforms, uses standard QFile-based implementation.
 *
 * @pattern Strategy (Design Pattern)
 * @author SimpleLogView Team
 * @date 2026-01-23
 */
class FileReader {
public:
    /**
     * @brief Constructor
     * @param filePath Path to the file to read
     */
    explicit FileReader(const QString& filePath);

    /**
     * @brief Destructor
     */
    ~FileReader();

    /**
     * @brief Open the file for reading
     * @return true if file opened successfully, false otherwise
     */
    bool open();

    /**
     * @brief Close the file
     */
    void close();

    /**
     * @brief Check if the file is open
     * @return true if file is open, false otherwise
     */
    bool isOpen() const;

    /**
     * @brief Read a line from the file
     * @return The read line, or empty string if end of file
     */
    QString readLine();

    /**
     * @brief Check if end of file has been reached
     * @return true if end of file, false otherwise
     */
    bool atEnd() const;

    /**
     * @brief Get the file size
     * @return File size in bytes
     */
    qint64 size() const;

    /**
     * @brief Get the current position in the file
     * @return Current position in bytes
     */
    qint64 pos() const;

    /**
     * @brief Set the current position in the file
     * @param pos New position in bytes
     * @return true if position set successfully, false otherwise
     */
    bool seek(qint64 pos);

private:
    std::unique_ptr<FileReaderImplInterface> impl_;
};

#endif // FILEREADER_H
