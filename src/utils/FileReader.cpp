#include "FileReader.h"
#include <QFile>
#include <QTextStream>

// Platform detection
#ifdef Q_OS_WIN
#include <windows.h>
#else
// Non-Windows implementation uses QFile
#endif

namespace {
    // Constants for file operations
    constexpr char NEWLINE_CHAR = '\n';
    constexpr int NOT_FOUND = -1;
    constexpr int CHAR_SKIP_AFTER_NEWLINE = 1;
    constexpr qint64 INVALID_POSITION = -1;
}

/**
 * @brief Interface for platform-specific file reader implementations
 */
struct FileReaderImplInterface {
    virtual ~FileReaderImplInterface() = default;
    virtual bool open() = 0;
    virtual void close() = 0;
    virtual bool isOpen() const = 0;
    virtual QString readLine() = 0;
    virtual bool atEnd() const = 0;
    virtual qint64 size() const = 0;
    virtual qint64 pos() const = 0;
    virtual bool seek(qint64 pos) = 0;
};

#ifdef Q_OS_WIN

/**
 * @brief Windows implementation using memory-mapped files
 */
struct WinFileReaderImpl : public FileReaderImplInterface {
public:
    explicit WinFileReaderImpl(const QString& filePath)
        : filePath_(filePath)
        , fileHandle_(INVALID_HANDLE_VALUE)
        , mapHandle_(INVALID_HANDLE_VALUE)
        , mappedView_(nullptr)
        , fileSize_(0)
        , currentPos_(0) {
    }

    ~WinFileReaderImpl() override {
        close();
    }

    bool open() override {
        // Open file
        fileHandle_ = CreateFileW(
            (LPCWSTR)filePath_.utf16(),
            GENERIC_READ,
            FILE_SHARE_READ,
            nullptr,
            OPEN_EXISTING,
            FILE_ATTRIBUTE_NORMAL,
            nullptr
        );

        if (fileHandle_ == INVALID_HANDLE_VALUE) {
            return false;
        }

        // Get file size
        LARGE_INTEGER fileSize;
        if (!GetFileSizeEx(fileHandle_, &fileSize)) {
            CloseHandle(fileHandle_);
            fileHandle_ = INVALID_HANDLE_VALUE;
            return false;
        }
        fileSize_ = fileSize.QuadPart;

        // Create file mapping
        mapHandle_ = CreateFileMappingW(
            fileHandle_,
            nullptr,
            PAGE_READONLY,
            0,
            0,
            nullptr
        );

        if (mapHandle_ == INVALID_HANDLE_VALUE) {
            CloseHandle(fileHandle_);
            fileHandle_ = INVALID_HANDLE_VALUE;
            return false;
        }

        // Map view of file
        mappedView_ = MapViewOfFile(
            mapHandle_,
            FILE_MAP_READ,
            0,
            0,
            0
        );

        if (mappedView_ == nullptr) {
            CloseHandle(mapHandle_);
            CloseHandle(fileHandle_);
            mapHandle_ = INVALID_HANDLE_VALUE;
            fileHandle_ = INVALID_HANDLE_VALUE;
            return false;
        }

        // Initialize buffer for reading lines
        buffer_ = QByteArray::fromRawData(
            reinterpret_cast<const char*>(mappedView_),
            static_cast<int>(fileSize_)
        );
        currentPos_ = 0;

        return true;
    }

    void close() override {
        if (mappedView_) {
            UnmapViewOfFile(mappedView_);
            mappedView_ = nullptr;
        }

        if (mapHandle_ != INVALID_HANDLE_VALUE) {
            CloseHandle(mapHandle_);
            mapHandle_ = INVALID_HANDLE_VALUE;
        }

        if (fileHandle_ != INVALID_HANDLE_VALUE) {
            CloseHandle(fileHandle_);
            fileHandle_ = INVALID_HANDLE_VALUE;
        }

        buffer_.clear();
        currentPos_ = 0;
        fileSize_ = 0;
    }

    bool isOpen() const override {
        return fileHandle_ != INVALID_HANDLE_VALUE &&
               mapHandle_ != INVALID_HANDLE_VALUE &&
               mappedView_ != nullptr;
    }

    QString readLine() override {
        if (!isOpen() || currentPos_ >= fileSize_) {
            return QString();
        }

        // Find next newline
        int nextNewline = buffer_.indexOf(NEWLINE_CHAR, static_cast<int>(currentPos_));
        if (nextNewline == NOT_FOUND) {
            // No more newlines, read remaining data
            QString line = QString::fromUtf8(buffer_.mid(static_cast<int>(currentPos_)));
            currentPos_ = fileSize_;
            return line;
        }

        // Read line including newline
        QString line = QString::fromUtf8(buffer_.mid(static_cast<int>(currentPos_), nextNewline - static_cast<int>(currentPos_)));
        currentPos_ = nextNewline + CHAR_SKIP_AFTER_NEWLINE;
        return line;
    }

    bool atEnd() const override {
        return currentPos_ >= fileSize_;
    }

    qint64 size() const override {
        return static_cast<qint64>(fileSize_);
    }

    qint64 pos() const override {
        return static_cast<qint64>(currentPos_);
    }

    bool seek(qint64 pos) override {
        if (!isOpen() || pos < INVALID_POSITION || pos > static_cast<qint64>(fileSize_)) {
            return false;
        }

        currentPos_ = static_cast<ULONGLONG>(pos);
        return true;
    }

private:
    QString filePath_;
    HANDLE fileHandle_;
    HANDLE mapHandle_;
    LPVOID mappedView_;
    QByteArray buffer_;
    ULONGLONG fileSize_;
    ULONGLONG currentPos_;
};

#else

/**
 * @brief Non-Windows implementation using QFile
 */
struct NonWinFileReaderImpl : public FileReaderImplInterface {
public:
    explicit NonWinFileReaderImpl(const QString& filePath)
        : file_(filePath) {
    }

    bool open() override {
        if (!file_.open(QIODevice::ReadOnly | QIODevice::Text)) {
            return false;
        }

        stream_.setDevice(&file_);
        stream_.setAutoDetectUnicode(true);
        return true;
    }

    void close() override {
        file_.close();
    }

    bool isOpen() const override {
        return file_.isOpen();
    }

    QString readLine() override {
        if (!isOpen() || stream_.atEnd()) {
            return QString();
        }

        return stream_.readLine();
    }

    bool atEnd() const override {
        return !isOpen() || stream_.atEnd();
    }

    qint64 size() const override {
        return file_.size();
    }

    qint64 pos() const override {
        return file_.pos();
    }

    bool seek(qint64 pos) override {
        if (!isOpen()) {
            return false;
        }

        return file_.seek(pos);
    }

private:
    QFile file_;
    QTextStream stream_;
};

#endif

/**
 * @brief FileReader constructor
 */
FileReader::FileReader(const QString& filePath)
    : impl_(nullptr) {
#ifdef Q_OS_WIN
    impl_ = std::make_unique<WinFileReaderImpl>(filePath);
#else
    impl_ = std::make_unique<NonWinFileReaderImpl>(filePath);
#endif
}

/**
 * @brief FileReader destructor
 */
FileReader::~FileReader() = default;

/**
 * @brief Open the file for reading
 */
bool FileReader::open() {
    return impl_->open();
}

/**
 * @brief Close the file
 */
void FileReader::close() {
    impl_->close();
}

/**
 * @brief Check if the file is open
 */
bool FileReader::isOpen() const {
    return impl_->isOpen();
}

/**
 * @brief Read a line from the file
 */
QString FileReader::readLine() {
    return impl_->readLine();
}

/**
 * @brief Check if end of file has been reached
 */
bool FileReader::atEnd() const {
    return impl_->atEnd();
}

/**
 * @brief Get the file size
 */
qint64 FileReader::size() const {
    return impl_->size();
}

/**
 * @brief Get the current position in the file
 */
qint64 FileReader::pos() const {
    return impl_->pos();
}

/**
 * @brief Set the current position in the file
 */
bool FileReader::seek(qint64 pos) {
    return impl_->seek(pos);
}
