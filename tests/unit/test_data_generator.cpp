#include "test_data_generator.h"
#include "models/ParsedLogData.h"  // Add this include for LogEntry
#include <QFile>
#include <QTextStream>
#include <algorithm>
#include <QDateTime>
#include <QRegularExpression>

// Static definitions
const QStringList TestDataGenerator::LOG_LEVELS = {
    "INFO", "DEBUG", "WARNING", "ERROR", "FATAL"
};

const QStringList TestDataGenerator::LOG_TAGS = {
    "Network", "Database", "Cache", "UI", "Controller",
    "Service", "Utils", "Auth", "Logger", "Main"
};

const QStringList TestDataGenerator::MESSAGE_TEMPLATES = {
    "Connection established to {host}:{port}",
    "Failed to connect to {host}:{port}",
    "Query executed successfully: {query}",
    "Cache miss for key: {key}",
    "Cache hit for key: {key}",
    "User {user_id} logged in successfully",
    "User {user_id} failed login attempt",
    "Processing request {request_id}",
    "Response sent with status {status_code}",
    "File {filename} loaded successfully",
    "File {filename} not found",
    "Service {service_name} started",
    "Service {service_name} stopped",
    "Memory usage: {memory_mb} MB",
    "CPU usage: {cpu_percent}%",
    "Task {task_id} completed in {duration_ms} ms",
    "Task {task_id} failed: {error_message}",
    "Data validation passed for {entity}",
    "Data validation failed for {entity}"
};

QString TestDataGenerator::generateLogEntry(
    const QString& level,
    const QString& tag,
    const QString& message,
    const QDateTime& timestamp,
    int pid,
    int tid
) {
    QString actual_level = level.isEmpty() ? getRandomLevel() : level;
    QString actual_tag = tag.isEmpty() ? getRandomTag() : tag;
    QString actual_message = message.isEmpty() ? getRandomMessage() : message;

    QDateTime actual_timestamp;
    if (timestamp.isValid()) {
        actual_timestamp = timestamp;
    } else {
        QRandomGenerator* rng = QRandomGenerator::global();
        actual_timestamp = QDateTime::currentDateTime().addSecs(-rng->bounded(86400)); // Random time in last 24 hours
    }
    int actual_pid = pid > 0 ? pid : getRandomPid();
    int actual_tid = tid > 0 ? tid : getRandomTid();

    // Format: [LEVEL]TIME[PID,TID] tag:TAG MESSAGE
    return QString("[%1]%2[%3,%4] tag:%5 %6")
        .arg(actual_level)
        .arg(actual_timestamp.toString("yyyy-MM-dd HH:mm:ss"))
        .arg(actual_pid)
        .arg(actual_tid)
        .arg(actual_tag)
        .arg(actual_message);
}

QStringList TestDataGenerator::generateLogEntries(int count) {
    QStringList entries;
    entries.reserve(count);

    for (int i = 0; i < count; ++i) {
        entries.append(generateLogEntry());
    }

    return entries;
}

bool TestDataGenerator::generateLogFile(const QString& filepath, int line_count) {
    QFile file(filepath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        return false;
    }

    QTextStream out(&file);
    QStringList entries = generateLogEntries(line_count);

    for (const QString& entry : entries) {
        out << entry << "\n";
    }

    file.close();
    return true;
}

bool TestDataGenerator::generateLargeLogFile(const QString& filepath, double size_mb) {
    QFile file(filepath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        return false;
    }

    QTextStream out(&file);
    qint64 target_size = static_cast<qint64>(size_mb * 1024 * 1024);

    qint64 current_size = 0;
    int line_number = 0;

    while (current_size < target_size) {
        QString entry = generateLogEntry();
        qint64 entry_size = entry.toUtf8().size() + 1; // +1 for newline

        if (current_size + entry_size > target_size) {
            break;
        }

        out << entry << "\n";
        current_size += entry_size;
        line_number++;

        if (line_number % 1000 == 0) {
            // Prevent memory bloat by flushing periodically
            out.flush();
        }
    }

    file.close();
    return true;
}

bool TestDataGenerator::generateLogWithLevelDistribution(
    const QString& filepath,
    int total_lines,
    const std::vector<std::pair<QString, int>>& level_counts
) {
    QFile file(filepath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        return false;
    }

    QTextStream out(&file);

    for (const auto& level_pair : level_counts) {
        QString level = level_pair.first;
        int count = level_pair.second;

        for (int i = 0; i < count; ++i) {
            QString entry = generateLogEntry(
                level,        // Fixed level
                QString(),    // Random tag
                QString(),    // Random message
                QDateTime(),  // Random timestamp
                -1,          // Random PID
                -1           // Random TID
            );
            out << entry << "\n";
        }
    }

    file.close();
    return true;
}

bool TestDataGenerator::generateLogWithTagDistribution(
    const QString& filepath,
    int total_lines,
    const std::vector<std::pair<QString, int>>& tag_counts
) {
    QFile file(filepath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        return false;
    }

    QTextStream out(&file);

    for (const auto& tag_pair : tag_counts) {
        QString tag = tag_pair.first;
        int count = tag_pair.second;

        for (int i = 0; i < count; ++i) {
            QString entry = generateLogEntry(
                QString(),    // Random level
                tag,         // Fixed tag
                QString(),    // Random message
                QDateTime(),  // Random timestamp
                -1,          // Random PID
                -1           // Random TID
            );
            out << entry << "\n";
        }
    }

    file.close();
    return true;
}

bool TestDataGenerator::generateMultilingualLogFile(const QString& filepath, int line_count) {
    QFile file(filepath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        return false;
    }

    QTextStream out(&file);
    out.setEncoding(QStringConverter::Utf8);

    const QStringList chinese_messages = {
        "连接到服务器成功",
        "数据库查询失败",
        "用户登录成功",
        "缓存未命中",
        "任务执行完成",
        "系统启动完成"
    };

    const QStringList english_messages = {
        "Connection established to server",
        "Database query failed",
        "User login successful",
        "Cache miss for key",
        "Task execution completed",
        "System startup complete"
    };

    for (int i = 0; i < line_count; ++i) {
        QString level = getRandomLevel();
        QString tag = getRandomTag();

        // Alternate between Chinese and English
        bool use_chinese = (i % 2 == 0);
        QString message = use_chinese
            ? chinese_messages[i % chinese_messages.size()]
            : english_messages[i % english_messages.size()];

        QString entry = generateLogEntry(level, tag, message);
        out << entry << "\n";
    }

    file.close();
    return true;
}

bool TestDataGenerator::generateLogWithMalformedLines(
    const QString& filepath,
    int line_count,
    double malformed_ratio
) {
    QFile file(filepath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        return false;
    }

    QTextStream out(&file);

    int malformed_count = static_cast<int>(line_count * malformed_ratio);
    int valid_count = line_count - malformed_count;

    QRandomGenerator* rng = QRandomGenerator::global();

    // Generate all valid lines first
    for (int i = 0; i < valid_count; ++i) {
        QString entry = generateLogEntry();
        out << entry << "\n";
    }

    // Generate malformed lines
    for (int i = 0; i < malformed_count; ++i) {
        QString malformed_line;

        switch (rng->bounded(4)) {
            case 0:
                // Missing brackets
                malformed_line = QString("INFO timestamp tag:Test message");
                break;
            case 1:
                // Invalid level
                malformed_line = QString("INVALID]2026-01-19 10:30:45[1234,5678] tag:Test message");
                break;
            case 2:
                // Missing PID/TID
                malformed_line = QString("[INFO]2026-01-19 10:30:45 tag:Test message");
                break;
            case 3:
                // Empty line
                malformed_line = QString("");
                break;
        }

        out << malformed_line << "\n";
    }

    file.close();
    return true;
}

QString TestDataGenerator::getRandomLevel() {
    QRandomGenerator* rng = QRandomGenerator::global();
    return LOG_LEVELS[rng->bounded(LOG_LEVELS.size())];
}

QString TestDataGenerator::getRandomTag() {
    QRandomGenerator* rng = QRandomGenerator::global();
    return LOG_TAGS[rng->bounded(LOG_TAGS.size())];
}

QString TestDataGenerator::getRandomMessage() {
    QRandomGenerator* rng = QRandomGenerator::global();
    return MESSAGE_TEMPLATES[rng->bounded(MESSAGE_TEMPLATES.size())];
}

int TestDataGenerator::getRandomPid() {
    QRandomGenerator* rng = QRandomGenerator::global();
    return 1000 + rng->bounded(9000);
}

int TestDataGenerator::getRandomTid() {
    QRandomGenerator* rng = QRandomGenerator::global();
    return 1000 + rng->bounded(9000);
}

QString TestDataGenerator::getRandomTimestamp(int seconds_ago) {
    QDateTime dt = QDateTime::currentDateTime().addSecs(-seconds_ago);
    return dt.toString("yyyy-MM-dd HH:mm:ss");
}
