#include "LogTableModel.h"

LogTableModel::LogTableModel(QObject* parent)
    : QAbstractTableModel(parent)
    , core_model_(nullptr)
{
}

LogTableModel::~LogTableModel() {
}

void LogTableModel::setCoreModel(LogModelCore* core) {
    // Disconnect from old core model if exists
    if (core_model_) {
        disconnect(core_model_, nullptr, this, nullptr);
    }

    core_model_ = core;

    // Connect to new core model signals
    if (core_model_) {
        connect(core_model_, &LogModelCore::fileLoaded,
                this, &LogTableModel::onCoreFileLoaded);
        connect(core_model_, &LogModelCore::resetModelAsync,
                this, &LogTableModel::onCoreResetModel);
        connect(core_model_, &LogModelCore::bufferingStateChanged,
                this, &LogTableModel::onCoreBufferingStateChanged);
        connect(core_model_, &LogModelCore::uninitCompleted,
                this, &LogTableModel::onCoreUninitCompleted);
    }
}

LogModelCore* LogTableModel::coreModel() const {
    return core_model_;
}

int LogTableModel::rowCount(const QModelIndex& parent) const {
    if (parent.isValid()) {
        return 0;
    }

    if (!core_model_) {
        return 0;
    }

    return core_model_->visibleRows().size();
}

int LogTableModel::columnCount(const QModelIndex& parent) const {
    if (parent.isValid()) {
        return 0;
    }
    return ColumnCount;
}

QVariant LogTableModel::data(const QModelIndex& index, int role) const {
    if (!index.isValid()) {
        return QVariant();
    }

    if (role == Qt::DisplayRole) {
        return formatDisplayRole(index);
    }

    if (role == Qt::ToolTipRole) {
        return formatTooltipRole(index);
    }

    if (role == Qt::ForegroundRole) {
        return formatForegroundRole(index);
    }

    return QVariant();
}

QVariant LogTableModel::headerData(int section, Qt::Orientation orientation,
                               int role) const {
    if (orientation != Qt::Horizontal || role != Qt::DisplayRole) {
        return QVariant();
    }

    switch (section) {
        case ColumnLevel:    return tr("Level");
        case ColumnTime:     return tr("Time");
        case ColumnProcessId: return tr("PID");
        case ColumnThreadId: return tr("TID");
        case ColumnTag:      return tr("Tag");
        case ColumnContent:  return tr("Content");
        default:            return QVariant();
    }
}

bool LogTableModel::canFetchMore(const QModelIndex& parent) const {
    if (parent.isValid()) {
        return false;
    }

    if (!core_model_) {
        return false;
    }

    int visible_count = core_model_->visibleRows().size();

    return visible_count < core_model_->filteredEntryCount();
}

void LogTableModel::fetchMore(const QModelIndex& parent) {
    Q_UNUSED(parent);

    if (!core_model_) {
        return;
    }

    // Signal core model to buffer more data (append to existing buffer)
    core_model_->fetchMoreData();
}

QString LogTableModel::formatDisplayRole(const QModelIndex& index) const {
    if (!core_model_) {
        return QString();
    }

    const auto& visible_rows = core_model_->visibleRows();
    if (index.row() >= visible_rows.size()) {
        return QString();
    }

    const auto& row = visible_rows[index.row()];

    switch (index.column()) {
        case ColumnLevel:     return row.level;
        case ColumnTime:      return row.timestamp;
        case ColumnProcessId: return row.process_id;
        case ColumnThreadId:   return row.thread_id;
        case ColumnTag:       return row.tag;
        case ColumnContent:   return row.content;
        default:             return QString();
    }
}

QString LogTableModel::formatTooltipRole(const QModelIndex& index) const {
    if (!core_model_) {
        return QString();
    }

    const LogEntry& entry = core_model_->entryAt(index.row());
    return QString::fromStdString(entry.raw_line);
}

QVariant LogTableModel::formatForegroundRole(const QModelIndex& index) const {
    if (!core_model_) {
        return QVariant();
    }

    const auto* color_scheme = core_model_->colorScheme();
    if (!color_scheme) {
        return QVariant();
    }

    const auto& visible_rows = core_model_->visibleRows();
    if (index.row() >= visible_rows.size()) {
        return QVariant();
    }

    const QString& level = visible_rows[index.row()].level;

    if (level.compare("ERROR", Qt::CaseInsensitive) == 0) {
        return color_scheme->error_color;
    } else if (level.compare("WARNING", Qt::CaseInsensitive) == 0) {
        return color_scheme->warning_color;
    } else if (level.compare("INFO", Qt::CaseInsensitive) == 0) {
        return color_scheme->info_color;
    } else if (level.compare("DEBUG", Qt::CaseInsensitive) == 0) {
        return color_scheme->debug_color;
    }

    return QVariant();
}

void LogTableModel::loadFile(const QString& filePath) {
    if (core_model_) {
        core_model_->loadFile(filePath);
    }
}

void LogTableModel::uninit() {
    if (core_model_) {
        core_model_->uninit();
    }
}

void LogTableModel::cancelLoading() {
    if (core_model_) {
        core_model_->cancelLoading();
    }
}

bool LogTableModel::isLoading() const {
    return core_model_ ? core_model_->isLoading() : false;
}

bool LogTableModel::isCancelling() const {
    return core_model_ ? core_model_->isCancelling() : false;
}

bool LogTableModel::isBuffering() const {
    return core_model_ ? core_model_->isBuffering() : false;
}

void LogTableModel::clear() {
    if (core_model_) {
        beginResetModel();
        core_model_->clear();
        endResetModel();
    }
}

const LogEntry& LogTableModel::entryAt(int row) const {
    if (!core_model_) {
        static LogEntry invalid_entry;
        return invalid_entry;
    }
    return core_model_->entryAt(row);
}

int LogTableModel::totalEntryCount() const {
    return core_model_ ? core_model_->totalEntryCount() : 0;
}

void LogTableModel::applyFilter(const LogFilterCriteria& filter) {
    if (core_model_) {
        core_model_->applyFilter(filter);
    }
}

void LogTableModel::clearFilter() {
    if (core_model_) {
        core_model_->clearFilter();
    }
}

bool LogTableModel::hasActiveFilter() const {
    return core_model_ ? core_model_->hasActiveFilter() : false;
}

QStringList LogTableModel::detectedLevels() const {
    return core_model_ ? core_model_->detectedLevels() : QStringList();
}

QStringList LogTableModel::detectedTags() const {
    return core_model_ ? core_model_->detectedTags() : QStringList();
}

void LogTableModel::setColorScheme(const ColorScheme& scheme) {
    if (core_model_) {
        core_model_->setColorScheme(scheme);
    }
}

const ColorScheme* LogTableModel::colorScheme() const {
    return core_model_ ? core_model_->colorScheme() : nullptr;
}

void LogTableModel::onCoreFileLoaded(bool success, const QString& filePath,
                                     const QString& error_message) {
    emit fileLoaded(success, filePath, error_message);
}

void LogTableModel::onCoreResetModel() {
    beginResetModel();
    endResetModel();
}

void LogTableModel::onCoreBufferingStateChanged(bool buffering) {
    emit bufferingStateChanged(buffering);
}

void LogTableModel::onCoreUninitCompleted() {
    emit uninitCompleted();
}
