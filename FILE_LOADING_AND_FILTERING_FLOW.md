# 文件加载和过滤条件应用完整流程

## 文档版本
v1.0
创建日期: 2026-01-23

---

## 目录
1. [架构概述](#架构概述)
2. [文件加载流程](#文件加载流程)
3. [过滤条件应用流程](#过滤条件应用流程)
4. [数据结构](#数据结构)
5. [线程模型](#线程模型)
6. [信号-槽连接](#信号-槽连接)

---

## 架构概述

SimpleLogView 采用 **MVP (Model-View-Presenter)** 架构，使用 Qt 信号-槽机制进行组件间通信。

```
┌─────────────────────────────────────────────────────────────┐
│                    主线程                     │
├─────────────────────────────────────────────────────────────┤
│  ┌──────────────┐      ┌──────────────┐                     │
│  │   MainView   │◄────►│MainPresenter │◄─────►  MainView    │
│  │   (View层)   │      │ (Presenter层) │                     │
│  └──────┬───────┘      └──────┬───────┘                     │
│         │                      │                              │
│         │                      │                              │
│         │                      ▼                              │
│         │              ┌──────────────┐                      │
│         │              │   LogModel   │                      │
│         │              │  (Model层)   │                      │
│         │              └──────┬───────┘                      │
│         │                     │                               │
│         │              ┌──────▼───────┐                      │
│         │              │ ParsedLogData│                      │
│         │              │  (数据存储)   │                      │
│         │              └──────────────┘                      │
│  ┌──────▼───────────────────────┐                          │
│  │  子视图组件                       │                          │
│  │  ├─ ToolbarView               │                          │
│  │  ├─ LogTableView              │                          │
│  │  ├─ StatusView                │                          │
│  │  └─ MultiSelectButton         │                          │
│  └──────────────────────────────┘                          │
│                                                              │
└─────────────────────────────────────────────────────────────┘
                    │
                    │ QtConcurrent::run()
                    ▼
        ┌──────────────────────┐
        │   工作线程池          │
        │   (文件加载/过滤)     │
        └──────────────────────┘
```

---

## 文件加载流程

### 1. 用户触发文件打开

```
用户点击 "Open" 按钮
    │
    ▼
ToolbarView.openFileRequested (emit)
    │
    ▼
MainView.openFileRequested (转发)
    │
    ▼
MainPresenter.onViewOpenFileRequested()
    │
    ├─→ QFileDialog::getOpenFileName()
    │
    ▼
MainPresenter.openFile(filePath)
```

### 2. Presenter 处理文件加载请求

**位置**: `src/presenters/MainPresenter.cpp:82`

```cpp
void MainPresenter::openFile(const QString& filePath) {
    // 步骤 1: 验证文件路径
    if (filePath.isEmpty()) {
        return;
    }

    // 步骤 2: 检查是否正在加载（防止并行加载）
    if (model_->isLoading()) {
        emit statusUpdate("Another file is loading, please wait or cancel first");
        return;
    }

    // 步骤 3: 保存当前文件路径
    current_file_path_ = filePath;

    // 步骤 4: 发射加载开始信号
    LoadingState state;
    state.started = true;
    state.filePath = filePath;
    state.statusMessage = QString("Loading file: %1").arg(filePath);
    emit loadingStateChanged(state);
        │
        ├─→ MainView.onLoadingStateChanged(state.started)
        │       │
        │       ├─→ 显示加载对话框
        │       └─→ 禁用工具栏
        │
    // 步骤 5: 调用 Model 加载文件
    model_->loadFile(filePath);
}
```

### 3. Model 开始异步加载

**位置**: `src/models/LogModel.cpp:231`

```cpp
void LogModel::loadFile(const QString& filePath) {
    // 步骤 1: 设置加载状态（原子操作，线程安全）
    is_loading_.store(true);
    cancel_requested_.storeRelaxed(0);

    // 步骤 2: 清空旧数据
    visible_rows_.clear();
    data_->clear();
    current_file_path_ = filePath;

    // 步骤 3: 清空过滤器
    current_filter_ = LogFilterCriteria();

    // 步骤 4: 启动异步加载任务
    QFuture<void> future = QtConcurrent::run([this, filePath]() {
        this->loadFileAsync(filePath);
    });
    file_load_watcher_->setFuture(future);
}
```

### 4. 工作线程加载文件

**位置**: `src/models/LogModel.cpp:258`

```cpp
void LogModel::loadFileAsync(const QString& filePath) {
    // 步骤 1: 打开文件
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        emit fileLoaded(false, filePath, "Failed to open file");
        return;
    }

    // 步骤 2: 解析文件内容
    QTextStream in(&file);
    in.setAutoDetectUnicode(true);

    if (!parseLogFileContent(in)) {
        return;  // 错误已处理
    }
    file.close();

    // 步骤 3: 检查是否取消
    if (cancel_requested_.loadRelaxed()) {
        data_->clear();
        emit fileLoaded(false, filePath, "Loading cancelled");
        return;
    }

    // 步骤 4: 缓冲数据并通知完成
    bufferLoadedDataAndNotify(filePath);
}
```

### 5. 解析日志行

**位置**: `src/models/LogModel.cpp:287`

```cpp
bool LogModel::parseLogFileContent(QTextStream& in) {
    int line_number = 0;
    LogParser parser;

    // 逐行读取并解析
    while (!in.atEnd() && !cancel_requested_.loadRelaxed()) {
        QString line = in.readLine();
        line_number++;

        LogParser::ParseResult result = parser.parseLine(line, line_number);
        if (result.success) {
            // 将解析后的日志条目添加到数据
            data_->addEntry(result.entry);
        }
    }

    return true;
}
```

### 6. 缓冲数据并通知主线程

**位置**: `src/models/LogModel.cpp:304`

```cpp
void LogModel::bufferLoadedDataAndNotify(const QString& filePath) {
    // 步骤 1: 计算缓冲数量（最大 BUFFER_SIZE 条）
    int fetch_count = std::min(BUFFER_SIZE, static_cast<int>(data_->entryCount()));

    // 步骤 2: 创建临时缓冲区
    auto temp_buffer = QSharedPointer<QVector<BufferedRow>>::create();
    temp_buffer->reserve(fetch_count);

    // 步骤 3: 缓冲条目（在工作线程）
    for (int i = 0; i < fetch_count; ++i) {
        const LogEntry* entry_ptr = data_->entryAt(i);
        if (entry_ptr) {
            BufferedRow row = createBufferedRow(*entry_ptr, i);
            temp_buffer->append(row);
        }
    }

    // 步骤 4: 在主线程交换缓冲区、重置模型、发射信号
    QMetaObject::invokeMethod(this, [this, temp_buffer, filePath]() {
        // 交换缓冲区
        visible_rows_.swap(*temp_buffer);

        // 重置模型通知视图数据已更改
        beginResetModel();
        endResetModel();

        // 通知加载完成
        bool success = data_->entryCount() > 0;
        QString error_message = success ? "" : "No valid entries found in file";
        emit fileLoaded(success, filePath, error_message);
    }, Qt::QueuedConnection);
}
```

### 7. Presenter 处理加载完成

**位置**: `src/presenters/MainPresenter.cpp:344`

```cpp
void MainPresenter::onModelFileLoaded(bool success, const QString& filePath,
                                   const QString& error_message) {
    if (success) {
        // 步骤 1: 获取条目数量
        int entry_count = model_->totalEntryCount();

        // 步骤 2: 发射加载完成信号
        LoadingState state;
        state.completed = true;
        state.filePath = filePath;
        state.entryCount = entry_count;
        state.statusMessage = QString("Loaded %1 entries from %2")
                                 .arg(entry_count)
                                 .arg(QFileInfo(filePath).fileName());
        emit loadingStateChanged(state);
            │
            ▼
        MainView.onLoadingStateChanged(state.completed)
            │
            ├─→ 隐藏加载对话框
            ├─→ 启用工具栏
            ├─→ 更新状态栏
            └─→ resizeColumnsToContents()

        // 步骤 3: 更新视图（包括过滤选项）
        updateViewWithNewData();
            │
            ├─→ 获取检测到的 levels
            ├─→ 获取检测到的 tags
            └─→ 更新 ToolbarView 的下拉选项
    } else {
        // 处理错误或取消
        if (error_message.contains("cancelled", Qt::CaseInsensitive)) {
            // 用户取消
            emit loadingStateChanged({.cancelled=true, ...});
        } else {
            // 真正的错误
            emit loadingStateChanged({.error=true, ...});
            QMessageBox::warning(...);
        }
    }
}
```

### 8. 加载任务完成清理

**位置**: `src/models/LogModel.cpp:36` (构造函数中的连接)

```cpp
// QFutureWatcher::finished 信号处理
connect(file_load_watcher_, &QFutureWatcher<void>::finished,
        this, [this]() {
            // 重置加载状态
            is_loading_.store(false);
            is_cancelling_.store(false);
        }, Qt::AutoConnection);
```

---

## 过滤条件应用流程

### 1. 用户修改过滤条件

**触发方式**:
- 选择 Level (INFO, DEBUG, WARNING, ERROR)
- 选择 Tag
- 输入 Regex 模式
- 点击 "Apply" 按钮

```
用户选择 Level/Tag/Regex
    │
    ▼
MultiSelectButton.selectionChanged (emit)
    │
    ▼
ToolbarView Lambda
    │
    ▼
ToolbarView.applyCurrentFilter()
```

### 2. ToolbarView 构建过滤条件

**位置**: `src/views/ToolbarView.cpp:208`

```cpp
void ToolbarView::applyCurrentFilter() {
    LogFilterCriteria filter;

    // 步骤 1: Level 过滤
    QStringList levels = getSelectedLevels();
    filter.selected_levels.clear();
    for (const QString& level : levels) {
        filter.selected_levels.push_back(level.toStdString());
    }
    filter.level_filter_enabled = !levels.isEmpty();

    // 步骤 2: Tag 过滤
    QStringList tags = getSelectedTags();
    filter.selected_tags.clear();
    for (const QString& tag : tags) {
        filter.selected_tags.push_back(tag.toStdString());
    }
    filter.tag_filter_enabled = !tags.isEmpty();

    // 步骤 3: Regex 过滤
    QString regex_pattern = getRegexPattern();
    filter.regex_pattern = regex_pattern;
    filter.regex_filter_enabled = !regex_pattern.isEmpty();
    filter.regex_case_sensitive = false;

    // 步骤 4: 发射过滤请求
    emit filterRequested(filter);
}
```

### 3. Presenter 应用过滤

**位置**: `src/presenters/MainPresenter.cpp:127`

```cpp
void MainPresenter::applyFilter(const LogFilterCriteria& filter) {
    // 步骤 1: 保存当前过滤器
    current_filter_ = filter;

    // 步骤 2: 应用过滤到 Model
    model_->applyFilter(filter);

    // 步骤 3: 获取匹配数量
    int match_count = model_->rowCount();

    // 步骤 4: 更新状态栏
    if (match_count == 0) {
        emit statusUpdate("No entries match the current filter");
    } else {
        emit statusUpdate(QString("Showing %1 entries").arg(match_count));
    }
}
```

### 4. Model 开始异步过滤

**位置**: `src/models/LogModel.cpp:454`

```cpp
void LogModel::applyFilter(const LogFilterCriteria& filter) {
    // 步骤 1: 检查是否正在加载
    if (isLoading()) {
        return;
    }

    // 步骤 2: 保存过滤器（主线程，无需锁）
    current_filter_ = filter;

    // 步骤 3: 异步应用过滤
    applyFilterAsync(filter);
}
```

### 5. 工作线程执行过滤

**位置**: `src/models/LogModel.cpp:528`

```cpp
void LogModel::applyFilterAsync(const LogFilterCriteria& filter) {
    // 步骤 1: 在工作线程应用过滤到数据
    QtConcurrent::run([this, filter]() {
        data_->applyFilter(filter);

        // 步骤 2: 过滤完成后，通知主线程更新可见数据
        emit updateVisibleData();  // ← 关键：触发缓冲和视图刷新
    });
}
```

### 6. ParsedLogData 执行过滤逻辑

**位置**: `src/models/ParsedLogData.cpp:72`

```cpp
void ParsedLogData::applyFilter(const LogFilterCriteria& filter) {
    size_t match_count = 0;

    {
        std::lock_guard<std::mutex> lock(mutex_);

        // 步骤 1: 清空过滤结果
        filtered_indices.clear();
        filtered_indices.reserve(entries_.size());

        // 步骤 2: 遍历所有条目
        for (size_t i = 0; i < entries_.size(); ++i) {
            // 清空高亮
            entries_[i].clearHighlights();

            // 步骤 3: 检查是否匹配过滤条件
            if (filter.matches(entries_[i])) {
                filtered_indices.push_back(i);
            }
        }

        match_count = filtered_indices.size();
    }
    // 注意：不发射信号（ParsedLogData 不是 QObject）
}
```

### 7. 主线程触发缓冲

**位置**: `src/models/LogModel.cpp:56` (构造函数中的连接)

```cpp
// updateVisibleData 信号连接到 bufferVisibleDataAsync
connect(this, &LogModel::updateVisibleData, this, [this]() {
    bufferVisibleDataAsync();
}, Qt::QueuedConnection);  // 确保在主线程执行
```

### 8. 异步缓冲可见数据

**位置**: `src/models/LogModel.cpp:539`

```cpp
void LogModel::bufferVisibleDataAsync() {
    // 步骤 1: 检查是否正在缓冲（防止重复缓冲）
    bool expected = false;
    while (!is_buffering_.compare_exchange_weak(expected, true)) {
        if (expected) {
            return;  // 已经在缓冲
        }
    }

    // 步骤 2: 发射缓冲状态信号
    emit bufferingStateChanged(true);
        │
        ▼
    MainPresenter.onModelBufferingStateChanged()
        │
        ▼
    MainView.onBufferingStateChanged(true)
        │
        └─→ 显示处理进度

    // 步骤 3: 在工作线程缓冲数据
    QFuture<void> future = QtConcurrent::run([this]() {
        bufferDataInBackground();
    });
    buffer_watcher_->setFuture(future);
}
```

### 9. 工作线程缓冲数据

**位置**: `src/models/LogModel.cpp:559`

```cpp
void LogModel::bufferDataInBackground() {
    // 步骤 1: 创建临时缓冲区
    auto temp_buffer = QSharedPointer<QVector<BufferedRow>>::create();

    // 步骤 2: 根据是否有过滤器选择缓冲方式
    if (hasActiveFilter() && !data_->getFilteredIndices().empty()) {
        // 有过滤器：缓冲过滤后的数据
        bufferFilteredData(temp_buffer);
    } else if (!hasActiveFilter()) {
        // 无过滤器：缓冲所有数据
        bufferUnfilteredData(temp_buffer);
    }

    // 步骤 3: 交换缓冲区
    swapBuffersOnMainThread(temp_buffer);
}
```

### 10. 缓冲过滤后的数据

**位置**: `src/models/LogModel.cpp:572`

```cpp
void LogModel::bufferFilteredData(QSharedPointer<QVector<BufferedRow>> buffer) {
    int fetch_count = std::min(BUFFER_SIZE, static_cast<int>(data_->getFilteredCount()));
    buffer->reserve(fetch_count);

    // 根据过滤索引缓冲数据
    for (int i = 0; i < fetch_count; ++i) {
        // 获取原始数据中的索引
        int data_index = static_cast<int>(data_->getFilteredIndices()[i]);
        const LogEntry* entry_ptr = data_->entryAt(data_index);

        if (entry_ptr) {
            // 创建缓冲行（包括高亮处理）
            BufferedRow row = createBufferedRow(*entry_ptr, data_index);
            buffer->append(row);
        }
    }
}
```

### 11. 缓冲未过滤的数据

**位置**: `src/models/LogModel.cpp:587`

```cpp
void LogModel::bufferUnfilteredData(QSharedPointer<QVector<BufferedRow>> buffer) {
    int fetch_count = std::min(BUFFER_SIZE, static_cast<int>(data_->entryCount()));
    buffer->reserve(fetch_count);

    // 按顺序缓冲所有数据
    for (int i = 0; i < fetch_count; ++i) {
        const LogEntry* entry_ptr = data_->entryAt(i);

        if (entry_ptr) {
            BufferedRow row = createBufferedRow(*entry_ptr, i);
            buffer->append(row);
        }
    }
}
```

### 12. 创建缓冲行（处理高亮）

**位置**: `src/models/LogModel.cpp:601`

```cpp
LogModel::BufferedRow LogModel::createBufferedRow(const LogEntry& entry, int data_index) {
    BufferedRow row;
    row.data_index = data_index;

    // 步骤 1: 复制基本字段
    row.level = QString::fromStdString(entry.level);
    row.timestamp = QString::fromStdString(entry.timestamp);
    row.process_id = QString::number(entry.process_id);
    row.thread_id = QString::number(entry.thread_id);
    row.tag = QString::fromStdString(entry.tag);

    // 步骤 2: 处理内容和 Regex 高亮
    if (current_filter_.regex_filter_enabled) {
        // 生成高亮内容（HTML 格式）
        row.content = generateHighlightedContentForEntry(entry);
    } else {
        // 普通内容
        row.content = QString::fromStdString(entry.content);
    }

    return row;
}
```

### 13. 生成高亮内容

**位置**: `src/models/LogModel.cpp:619`

```cpp
QString LogModel::generateHighlightedContentForEntry(const LogEntry& entry) const {
    const QRegularExpression& regex = current_filter_.getCompiledRegex();

    if (!regex.isValid()) {
        return QString::fromStdString(entry.content);
    }

    QString content_text = QString::fromStdString(entry.content);
    QString highlighted_text = content_text;
    const QString& color_name = current_filter_.regex_highlight_color.name();

    // 步骤 1: 收集所有匹配（倒序收集，避免排序）
    QVector<QPair<size_t, size_t>> matches;
    QRegularExpressionMatchIterator it = regex.globalMatch(content_text);

    while (it.hasNext()) {
        QRegularExpressionMatch match = it.next();
        size_t start_pos = static_cast<size_t>(match.capturedStart());
        size_t end_pos = static_cast<size_t>(match.capturedEnd());

        if (start_pos < content_text.length() && end_pos <= content_text.length()) {
            matches.prepend(qMakePair(start_pos, end_pos));
        }
    }

    // 步骤 2: 应用高亮（倒序应用）
    for (const auto& match : matches) {
        highlighted_text = applyHighlightToString(highlighted_text, match.first, match.second, color_name);
    }

    return highlighted_text;
}
```

### 14. 在主线程交换缓冲区

**位置**: `src/models/LogModel.cpp:675`

```cpp
void LogModel::swapBuffersOnMainThread(QSharedPointer<QVector<BufferedRow>> new_buffer) {
    // 使用 QMetaObject::invokeMethod 在主线程执行
    QMetaObject::invokeMethod(this, [this, new_buffer]() {
        // 步骤 1: 交换缓冲区（原子操作）
        visible_rows_.swap(*new_buffer);

        // 步骤 2: 通知模型数据已更改
        emit dataChanged(QModelIndex(), QModelIndex());
            │
            ▼
        MainPresenter.onModelDataChanged()
            │
            ▼
        MainView 自动刷新（通过 Qt Model/View 机制）
    }, Qt::QueuedConnection);  // 跨线程安全
}
```

### 15. 缓冲完成

**位置**: `src/models/LogModel.cpp:38` (构造函数中的连接)

```cpp
connect(buffer_watcher_, &QFutureWatcher<void>::finished,
        this, [this]() {
            is_buffering_.store(false);
            emit bufferingStateChanged(false);
                │
                ▼
            MainView.onBufferingStateChanged(false)
                │
                └─→ 隐藏处理进度
            emit resetModelAsync();
        }, Qt::AutoConnection);
```

### 16. 异步重置模型

**位置**: `src/models/LogModel.cpp:378` (信号定义)

```cpp
// 信号定义
signals:
    void resetModelAsync();

// 连接（构造函数）
connect(this, &LogModel::resetModelAsync, this, [this]() {
    beginResetModel();
    endResetModel();
}, Qt::QueuedConnection);
```

---

## 数据结构

### 1. LoadingState (MainPresenter)
```cpp
struct LoadingState {
    bool started{false};      // 加载开始
    bool completed{false};    // 加载完成
    bool cancelled{false};    // 加载取消
    bool error{false};       // 加载错误
    QString filePath;         // 文件路径
    int entryCount{0};      // 条目数量
    QString statusMessage;   // 状态消息
};
```

### 2. LogFilterCriteria
```cpp
struct LogFilterCriteria {
    // Level 过滤
    std::vector<std::string> selected_levels;
    bool level_filter_enabled{false};

    // Tag 过滤
    std::vector<std::string> selected_tags;
    bool tag_filter_enabled{false};

    // Regex 过滤
    std::string regex_pattern;
    bool regex_filter_enabled{false};
    bool regex_case_sensitive{false};
    QColor regex_highlight_color;
};
```

### 3. BufferedRow (LogModel)
```cpp
struct BufferedRow {
    int data_index;        // 原始数据中的索引
    QString level;        // 日志级别
    QString timestamp;     // 时间戳
    QString process_id;    // 进程 ID
    QString thread_id;     // 线程 ID
    QString tag;          // 标签
    QString content;       // 内容（可能包含 HTML 高亮）
};
```

### 4. 数据存储层次
```
LogModel.visible_rows_ (QVector<BufferedRow>)
    ↓ 缓冲
ParsedLogData.filtered_indices (std::vector<size_t>)
    ↓ 引用
ParsedLogData.entries_ (std::vector<LogEntry>)
```

---

## 线程模型

### 主线程职责
- UI 事件处理
- 信号发射
- 模型重置（`beginResetModel()` / `endResetModel()`）
- 缓冲区交换
- 状态更新

### 工作线程职责
- 文件读取
- 日志解析
- 过滤逻辑执行
- 数据缓冲

### 线程间通信
- **QtConcurrent::run()** - 在工作线程执行任务
- **QFutureWatcher** - 监控异步任务完成
- **Qt::QueuedConnection** - 跨线程信号传递
- **QMetaObject::invokeMethod** - 在主线程执行代码

---

## 信号-槽连接

### View → Presenter 连接
```cpp
// MainPresenter::connectViewSignals()
connect(this, &MainPresenter::loadingStateChanged,
        view_, &MainView::onLoadingStateChanged);
connect(this, &MainPresenter::statusUpdate,
        view_, &MainView::onStatusUpdate);
connect(this, &MainPresenter::bufferingStateChanged,
        view_, &MainView::onBufferingStateChanged);

connect(view_, &MainView::openFileRequested,
        this, &MainPresenter::onViewOpenFileRequested);
connect(view_, &MainView::filterRequested,
        this, &MainPresenter::onViewFilterRequested);
```

### Model → Presenter 连接（跨线程）
```cpp
// MainPresenter::connectModelSignals()
connect(model_.data(), &LogModel::fileLoaded,
        this, &MainPresenter::onModelFileLoaded,
        Qt::QueuedConnection);  // 跨线程
connect(model_.data(), &LogModel::bufferingStateChanged,
        this, &MainPresenter::onModelBufferingStateChanged,
        Qt::QueuedConnection);
connect(model_.data(), &LogModel::dataChanged,
        this, &MainPresenter::onModelDataChanged,
        Qt::QueuedConnection);  // 避免递归锁
```

### Model 内部自连接
```cpp
// LogModel 构造函数
connect(this, &LogModel::updateVisibleData, this, [this]() {
    bufferVisibleDataAsync();
}, Qt::QueuedConnection);

connect(this, &LogModel::resetModelAsync, this, [this]() {
    beginResetModel();
    endResetModel();
}, Qt::QueuedConnection);
```

---

## 关键优化点

### 1. 异步加载
- 文件读取和解析在工作线程执行
- 主线程保持响应

### 2. 懒加载（Lazy Loading）
- 初始只缓冲前 BUFFER_SIZE 条
- 减少内存使用和启动时间

### 3. 批量信号处理
- `loadingStateChanged` 替代 4 个独立信号
- 减少 UI 更新频率

### 4. 线程安全
- 原子变量用于简单状态标志
- 互斥锁保护数据访问
- 队列连接避免跨线程问题

### 5. 避免递归锁
- `dataChanged` 使用 `Qt::QueuedConnection`
- 防止 `setColorScheme()` 持有锁时调用 `detectedLevels()`

---

## 常见问题和解决方案

### 问题 1: 选择 level 后列表不刷新
**原因**: `applyFilterAsync()` 没有发射 `updateVisibleData` 信号
**解决**: 在 `applyFilterAsync()` 中添加 `emit updateVisibleData()`

### 问题 2: 并行加载
**原因**: 没有 `is_loading_` 检查
**解决**: 在 `loadFile()` 开始时检查并设置 `is_loading_`

### 问题 3: 过滤器在新加载时未清空
**原因**: 加载新文件时保留旧过滤器
**解决**: 在 `loadFile()` 中设置 `current_filter_ = LogFilterCriteria()`

### 问题 4: 工作线程直接修改可见数据
**原因**: `visible_rows_` 在工作线程修改
**解决**: 使用 `QMetaObject::invokeMethod` 在主线程交换缓冲区

---

## 总结

### 文件加载流程（16步）
1. 用户触发 → 2. Presenter 处理 → 3. Model 启动异步 → 4. 工作线程读取文件 → 5. 解析日志 → 6. 缓冲数据 → 7. 主线程交换缓冲区 → 8. 通知完成 → 9. Presenter 更新 UI → 10. 更新过滤选项 → 11. 任务完成清理

### 过滤流程（16步）
1. 用户修改条件 → 2. ToolbarView 构建过滤器 → 3. Presenter 应用 → 4. Model 启动异步 → 5. 工作线程过滤 → 6. 发射更新信号 → 7. 主线程触发缓冲 → 8. 工作线程缓冲数据 → 9. 根据过滤器选择缓冲方式 → 10. 创建缓冲行（处理高亮） → 11. 主线程交换缓冲区 → 12. 发射 dataChanged → 13. 自动刷新视图 → 14. 缓冲完成 → 15. 重置模型 → 16. 完成更新

---

**文档维护**: 当修改文件加载或过滤流程时，请更新本文档以保持同步。
