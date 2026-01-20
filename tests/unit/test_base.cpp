#include "test_base.h"
#include <QDateTime>
#include <QRandomGenerator>
#include <sstream>

QCoreApplication* TestBase::app = nullptr;

TestBase::TestBase() {
    // Get the existing QCoreApplication instance or create one if none exists
    // This prevents duplicate creation which causes Qt assertion failures
    app = QCoreApplication::instance();
    if (!app) {
        // Only create a new QCoreApplication if one doesn't exist yet
        static int argc = 1;
        static char* arg_program_name = const_cast<char*>("test_application");
        static char** argv = &arg_program_name;

        app = new QCoreApplication(argc, argv);
    }
}

void TestBase::SetUp() {
    // Create temporary directory for each test
    temp_dir_.setAutoRemove(true);
}

void TestBase::TearDown() {
    // Temporary directory will be automatically removed
    // due to setAutoRemove(true)

    // Do not delete the QCoreApplication instance here as it might be shared
    // with the main application or other test fixtures
    // The Qt application will be cleaned up properly when the program exits
}

QString TestBase::createTestFile(const QString& filename, const QString& content) {
    QString filepath = temp_dir_.filePath(filename);

    QFile file(filepath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        return QString();
    }

    QTextStream out(&file);
    out << content;
    file.close();

    return filepath;
}

QString TestBase::createTestFileFromLines(const QString& filename, const QStringList& lines) {
    QString filepath = temp_dir_.filePath(filename);

    QFile file(filepath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        return QString();
    }

    QTextStream out(&file);
    for (const QString& line : lines) {
        out << line << "\n";
    }
    file.close();

    return filepath;
}

QString TestBase::readFile(const QString& filepath) const {
    QFile file(filepath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        return QString();
    }

    QTextStream in(&file);
    QString content = in.readAll();
    file.close();

    return content;
}

QStringList TestBase::readLines(const QString& filepath) const {
    QFile file(filepath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        return QStringList();
    }

    QStringList lines;
    QTextStream in(&file);

    while (!in.atEnd()) {
        QString line = in.readLine();
        lines.append(line);
    }

    file.close();
    return lines;
}

bool TestBase::appendToFile(const QString& filepath, const QString& content) {
    QFile file(filepath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Append | QIODevice::Text)) {
        return false;
    }

    QTextStream out(&file);
    out << content;
    file.close();

    return true;
}

bool TestBase::fileExists(const QString& filepath) const {
    return QFile::exists(filepath);
}

QString TestBase::getTempDirPath() const {
    return temp_dir_.path();
}

QString TestBase::createLogEntry(
    const QString& level,
    const QString& tag,
    const QString& message
) {
    QString timestamp = QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss");
    return createLogEntry(level, timestamp, 1234, 5678, tag, message);
}

QString TestBase::createLogEntry(
    const QString& level,
    const QString& timestamp,
    int pid,
    int tid,
    const QString& tag,
    const QString& message
) {
    // Format: [LEVEL]TIME[PID,TID] tag:TAG MESSAGE
    return QString("[%1]%2[%3,%4] tag:%5 %6")
        .arg(level)
        .arg(timestamp)
        .arg(pid)
        .arg(tid)
        .arg(tag)
        .arg(message);
}

bool TestBase::generateSampleLogFile(const QString& filepath, int line_count) {
    QFile file(filepath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        return false;
    }

    QTextStream out(&file);

    const QStringList levels = { "INFO", "DEBUG", "WARNING", "ERROR" };
    const QStringList tags = { "Network", "Database", "Cache", "UI", "Controller" };

    QRandomGenerator* rng = QRandomGenerator::global();

    for (int i = 0; i < line_count; ++i) {
        QString level = levels[rng->bounded(levels.size())];
        QString tag = tags[rng->bounded(tags.size())];
        QString timestamp = QDateTime::currentDateTime().addSecs(-i).toString("yyyy-MM-dd HH:mm:ss");
        int pid = 1000 + rng->bounded(9000);
        int tid = 1000 + rng->bounded(9000);

        QString message = QString("Sample log message %1 with some additional content").arg(i + 1);

        QString entry = createLogEntry(level, timestamp, pid, tid, tag, message);
        out << entry << "\n";
    }

    file.close();
    return true;
}

void TestBase::assertStringEquals(
    const QString& expected,
    const QString& actual,
    const std::string& message
) {
    if (message.empty()) {
        ASSERT_EQ(expected.toStdString(), actual.toStdString());
    }
    else {
        ASSERT_EQ(expected.toStdString(), actual.toStdString()) << message;
    }
}