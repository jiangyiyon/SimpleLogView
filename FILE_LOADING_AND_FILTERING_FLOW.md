# 文件加载和过滤条件应用完整流程

## 文档版本
v2.0
创建日期: 2026-01-23
最后更新: 2026-01-23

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

SimpleLogView 采用 **MVP (Model-View-Presenter)** 架构，结合 **核心模型适配器模式** 将业务逻辑与 UI 框架解耦。

```
┌─────────────────────────────────────────────────────────────┐
│                    主线程                     │
├─────────────────────────────────────────────────────────────┤
│  ┌──────────────┐      ┌──────────────┐                     │
│  │   MainView   │◄────►│MainPresenter │◄─────►  MainView    │
│  │   (View层)   │      │ (Presenter层) │                     │
│  └──────┬───────┘      └──────┬───────┘                     │
│         │                      │                              │
│         │                      ▼                              │
│         │              ┌──────────────┐                      │
│         │              │LogTableModel │◄─────► QTableView     │
│         │              │(适配器层)    │                      │
│         │              └──────┬───────┘                     │
│         │                     │                               │
│         │              ┌──────▼───────┐                      │
│         │              │  LogModelCore │                      │
│         │              │  (业务逻辑)   │                      │
│         │              └──────┬───────┘                      │
│         │                     │                               │
│         │              ┌──────▼───────┐                      │
│         │              │ ParsedLogData│                      │
│         │              │  (数据存储)   │                      │
│         │              └──────────────┘                      │
│  ┌──────▼───────────────────────┐                          │
│  │  子视图组件                       │                          │
│  │  ├─ ToolbarView               │                          │
│  │  ├─ StatusView                │                          │
│  │  └─ ColorSettingsDialog       │                          │
│  └──────────────────────────────┘                          │
│                                                              │
└─────────────────────────────────────────────────────────────┘
                    │
                    │ QtConcurrent::run()
                    ▼
        ┌──────────────────────┐
        │   工作线程池          │
        │   (文件加载/过滤/缓冲)  │
        └──────────────────────┘
```

### 核心设计原则
- **LogModelCore**: 纯业务逻辑，不依赖 Qt UI 框架，便于单元测试
- **LogTableModel**: Qt Model/View 架构适配器，实现 QAbstractTableModel 接口
- **线程安全**: `visible_rows_` 仅在主线程访问，无需锁；`current_filter_` 使用互斥锁保护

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

**位置**: `src/presenters/MainPresenter.cpp`

```cpp
void MainPresenter::openFile(const QString& filePath) {
    // 步骤 1: 验证文件路径
    if (filePath.isEmpty()) {
        return;
    }

    // 步骤 2: 检查是否正在加载
    if (table_model_->isLoading()) {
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
    table_model_->loadFile(filePath);
}
```

### 3. TableModel 转发到 Core

**位置**: `src/models/LogTableModel.cpp:180`

```cpp
void LogTableModel::loadFile(const QString& filePath) {
    if (core_model_) {
        core_model_->loadFile(filePath);  // 转发到核心模型
    }
}
```

### 4. Core Model 开始异步加载

**位置**: `src/models/LogModelCore.cpp:131`

```cpp
void LogModelCore::loadFile(const QString& filePath) {
    // 步骤 1: 设置加载状态（原子操作，线程安全）
    bool expected = false;
    while (!is_loading_.compare_exchange_weak(expected, true)) {
        if (expected) {
            return;  // 已在加载中
        }
        expected = false;
    }

    // 步骤 2: 清空旧数据（主线程）
    visible_rows_.clear();  // 主线程 only，无锁

    {
        QMutexLocker locker(&mutex_);
        current_filter_ = LogFilterCriteria();  // 清空过滤器
    }

    data_->clear();
    cancel_requested_.storeRelaxed(0);
    current_file_path_ = filePath;
    is_loading_.store(true);

    // 步骤 3: 启动异步加载任务
    QFuture<void> future = QtConcurrent::run([this, filePath]() {
        this->loadFileAsync(filePath);
    });
    file_load_watcher_->setFuture(future);
}
```

### 5. 工作线程加载文件

**位置**: `src/models/LogModelCore.cpp:161`

```cpp
void LogModelCore::loadFileAsync(const QString& filePath) {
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
        return;
    }
    file.close();

    // 步骤 3: 检查是否取消
    if (cancel_requested_.loadRelaxed()) {
        emit fileLoaded(false, filePath, "Loading cancelled");
        return;
    }

    // 步骤 4: 缓冲数据并通知完成
    bufferLoadedDataAndNotify(filePath);
}
```

### 6. 解析日志行

**位置**: `src/models/LogModelCore.cpp:185`

```cpp
bool LogModelCore::parseLogFileContent(QTextStream& in) {
    int line_number = 0;
    LogParser parser;

    // 逐行读取并解析（工作线程）
    while (!in.atEnd() && !cancel_requested_.loadRelaxed()) {
        QString line = in.readLine();
        line_number++;

        LogParser::ParseResult result = parser.parseLine(line, line_number);
        if (result.success) {
            data_->addEntry(result.entry);
        }
    }

    return !cancel_requested_.loadRelaxed();
}
```

### 7. 缓冲数据并通知主线程

**位置**: `src/models/LogModelCore.cpp:202`

```cpp
void LogModelCore::bufferLoadedDataAndNotify(const QString& filePath) {
    // 步骤 1: 计算缓冲数量（最大 BUFFER_SIZE 条）
    int fetch_count = std::min(BUFFER_SIZE, static_cast<int>(data_->entryCount()));

    // 步骤 2: 创建临时缓冲区（工作线程）
    auto temp_buffer = QSharedPointer<QVector<BufferedRow>>::create();
    temp_buffer->reserve(fetch_count);

    // 步骤 3: 缓冲条目
    for (int i = 0; i < fetch_count; ++i) {
        const LogEntry* entry_ptr = data_->entryAt(i);
        if (entry_ptr) {
            BufferedRow row = createBufferedRow(*entry_ptr, i);
            temp_buffer->append(row);
        }
    }

    // 步骤 4: 在主线程交换缓冲区、重置模型、发射信号
    QPointer<LogModelCore> safe_this(this);
    QMetaObject::invokeMethod(safe_this, [safe_this, temp_buffer, filePath]() {
        if (!safe_this) {
            return;
        }

        safe_this->visible_rows_.swap(*temp_buffer);  // 主线程 only，无锁

        emit safe_this->resetModelAsync();

        bool success = safe_this->data_->entryCount() > 0;
        QString error_message = success ? "" : "No valid entries found in file";
        emit safe_this->fileLoaded(success, filePath, error_message);
    }, Qt::QueuedConnection);
}
```

### 8. Presenter 处理加载完成

**位置**: `src/presenters/MainPresenter.cpp`

```cpp
void MainPresenter::onModelFileLoaded(bool success, const QString& filePath,
                                   const QString& error_message) {
    if (success) {
        // 步骤 1: 获取条目数量
        int entry_count = table_model_->totalEntryCount();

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
            emit loadingStateChanged({.cancelled=true, ...});
        } else {
            emit loadingStateChanged({.error=true, ...});
            QMessageBox::warning(...);
        }
    }
}
```

### 9. 加载任务完成清理

**位置**: `src/models/LogModelCore.cpp:33` (构造函数中的连接)

```cpp
// QFutureWatcher::finished 信号处理
connect(file_load_watcher_, &QFutureWatcher<void>::finished,
        this, [this]() {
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

**位置**: `src/views/ToolbarView.cpp`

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

**位置**: `src/presenters/MainPresenter.cpp`

```cpp
void MainPresenter::applyFilter(const LogFilterCriteria& filter) {
    // 步骤 1: 保存当前过滤器
    current_filter_ = filter;

    // 步骤 2: 应用过滤到 Model
    table_model_->applyFilter(filter);

    // 步骤 3: 获取匹配数量
    int match_count = table_model_->rowCount();

    // 步骤 4: 更新状态栏
    if (match_count == 0) {
        emit statusUpdate("No entries match current filter");
    } else {
        emit statusUpdate(QString("Showing %1 entries").arg(match_count));
    }
}
```

### 4. TableModel 转发到 Core

**位置**: `src/models/LogTableModel.cpp:230`

```cpp
void LogTableModel::applyFilter(const LogFilterCriteria& filter) {
    if (core_model_) {
        core_model_->applyFilter(filter);  // 转发到核心模型
    }
}
```

### 5. Core Model 开始异步过滤

**位置**: `src/models/LogModelCore.cpp:291`

```cpp
void LogModelCore::applyFilter(const LogFilterCriteria& filter) {
    // 步骤 1: 更新当前过滤器（互斥锁保护）
    {
        QMutexLocker locker(&mutex_);
        current_filter_ = filter;
    }

    // 步骤 2: 异步应用过滤
    applyFilterAsync(filter);
}
```

### 6. 工作线程执行过滤

**位置**: `src/models/LogModelCore.cpp:302`

```cpp
void LogModelCore::applyFilterAsync(const LogFilterCriteria& filter) {
    QFuture<void> future = QtConcurrent::run([this, filter]() {
        data_->applyFilter(filter);  // 在工作线程应用过滤
        emit updateVisibleData();    // 触发缓冲更新
    });

    buffer_watcher_->setFuture(future);  // 监控任务完成
}
```

### 7. ParsedLogData 执行过滤逻辑

**位置**: `src/models/ParsedLogData.cpp`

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
            // 步骤 3: 检查是否匹配过滤条件
            if (filter.matches(entries_[i])) {
                filtered_indices.push_back(i);
            }
        }

        match_count = filtered_indices.size();
    }
}
```

### 8. 主线程触发缓冲

**位置**: `src/models/LogModelCore.cpp:54` (构造函数中的连接)

```cpp
// updateVisibleData 信号连接到 bufferVisibleDataAsync
connect(this, &LogModelCore::updateVisibleData, this, [this]() {
    bufferVisibleDataAsync();
}, Qt::QueuedConnection);  // 确保在主线程执行
```

### 9. 异步缓冲可见数据

**位置**: `src/models/LogModelCore.cpp:323`

```cpp
void LogModelCore::bufferVisibleDataAsync() {
    // 步骤 1: 检查是否正在缓冲（防止重复缓冲）
    if (is_buffering_.exchange(true)) {
        return;
    }

    // 步骤 2: 发射缓冲状态信号
    emit bufferingStateChanged(true);
        │
        ▼
    LogTableModel.onCoreBufferingStateChanged()
        │
        ▼
    MainView.onBufferingStateChanged(true)
        │
        └─→ 显示处理进度

    // 步骤 3: 检查过滤状态（互斥锁保护）
    bool has_filter;
    {
        QMutexLocker locker(&mutex_);
        has_filter = current_filter_.level_filter_enabled ||
                     current_filter_.tag_filter_enabled ||
                     current_filter_.regex_filter_enabled;
    }

    // 步骤 4: 在工作线程缓冲数据
    QPointer<LogModelCore> safe_this(this);
    QFuture<void> future = QtConcurrent::run([this, safe_this, has_filter]() {
        auto buffer = QSharedPointer<QVector<BufferedRow>>::create();
        buffer->reserve(BUFFER_SIZE);

        if (has_filter) {
            bufferFilteredData(buffer);      // 缓冲过滤后的数据
        } else {
            bufferUnfilteredData(buffer);    // 缓冲所有数据
        }

        // 步骤 5: 在主线程交换缓冲区
        if (safe_this) {
            QMetaObject::invokeMethod(safe_this, [safe_this, buffer]() {
                safe_this->visible_rows_.swap(*buffer);  // 主线程 only，无锁
            }, Qt::QueuedConnection);
        }
    });

    buffer_watcher_->setFuture(future);  // 监控任务完成
}
```

### 10. 缓冲过滤后的数据

**位置**: `src/models/LogModelCore.cpp:362`

```cpp
void LogModelCore::bufferFilteredData(QSharedPointer<QVector<BufferedRow>> buffer) {
    const std::vector<size_t>& filtered_indices = data_->getFilteredIndices();
    int fetch_count = std::min(BUFFER_SIZE, static_cast<int>(filtered_indices.size()));
    buffer->reserve(fetch_count);

    // 根据过滤索引缓冲数据（工作线程）
    for (int i = 0; i < fetch_count; ++i) {
        size_t data_index = filtered_indices[i];
        const LogEntry* entry_ptr = data_->entryAt(data_index);

        if (entry_ptr) {
            BufferedRow row = createBufferedRow(*entry_ptr, static_cast<int>(data_index));
            buffer->append(row);
        }
    }
}
```

### 11. 缓冲未过滤的数据

**位置**: `src/models/LogModelCore.cpp:378`

```cpp
void LogModelCore::bufferUnfilteredData(QSharedPointer<QVector<BufferedRow>> buffer) {
    int fetch_count = std::min(BUFFER_SIZE, static_cast<int>(data_->entryCount()));
    buffer->reserve(fetch_count);

    // 按顺序缓冲所有数据（工作线程）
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

**位置**: `src/models/LogModelCore.cpp:392`

```cpp
LogModelCore::BufferedRow LogModelCore::createBufferedRow(const LogEntry& entry, int data_index) {
    BufferedRow row;
    row.data_index = data_index;

    // 步骤 1: 复制基本字段（工作线程）
    row.level = QString::fromStdString(entry.level);
    row.timestamp = QString::fromStdString(entry.timestamp);
    row.process_id = QString::number(entry.process_id);
    row.thread_id = QString::number(entry.thread_id);
    row.tag = QString::fromStdString(entry.tag);

    // 步骤 2: 处理内容和 Regex 高亮
    if (current_filter_.regex_filter_enabled) {
        row.content = generateHighlightedContentForEntry(entry);  // HTML 高亮格式
    } else {
        row.content = QString::fromStdString(entry.content);
    }

    return row;
}
```

### 13. 生成高亮内容

**位置**: `src/models/LogModelCore.cpp:415`

```cpp
QString LogModelCore::generateHighlightedContentForEntry(const LogEntry& entry) const {
    const QRegularExpression& regex = current_filter_.getCompiledRegex();

    if (!regex.isValid()) {
        return QString::fromStdString(entry.content);
    }

    QString content_text = QString::fromStdString(entry.content);
    QString highlighted_text = content_text;
    const QString& color_name = current_filter_.regex_highlight_color.name();

    // 步骤 1: 收集所有匹配（倒序收集）
    QVector<QPair<size_t, size_t>> matches;
    QRegularExpressionMatchIterator it = regex.globalMatch(content_text);

    while (it.hasNext()) {
        QRegularExpressionMatch match = it.next();
        size_t start = match.capturedStart();
        size_t end = match.capturedEnd();

        if (end <= content_text.length()) {
            matches.append({start, end});
        }
    }

    if (matches.isEmpty()) {
        return content_text;
    }

    // 步骤 2: 倒序排序
    std::sort(matches.begin(), matches.end(), [](const auto& a, const auto& b) {
        return a.first > b.first;
    });

    // 步骤 3: 应用高亮（倒序应用）
    for (const auto& match : matches) {
        QString before = content_text.left(match.first);
        QString matched = content_text.mid(match.first, match.second - match.first);
        QString after = content_text.mid(match.second);

        matched = matched.toHtmlEscaped();
        QString highlighted_part = u"<span style=\"background-color: \""_s
                                         % color_name
                                         % u";\">"_s % matched % u"</span>"_s;

        highlighted_text = before % highlighted_part % after;
        content_text = highlighted_text;
    }

    return highlighted_text;
}
```

### 14. 缓冲完成

**位置**: `src/models/LogModelCore.cpp:40` (构造函数中的连接)

```cpp
connect(buffer_watcher_, &QFutureWatcher<void>::finished,
        this, [this]() {
            is_buffering_.store(false);
            emit bufferingStateChanged(false);
                │
                ▼
            LogTableModel.onCoreBufferingStateChanged(false)
                │
                ▼
            MainView.onBufferingStateChanged(false)
                │
                └─→ 隐藏处理进度
            emit resetModelAsync();  // 通知模型重置
        }, Qt::AutoConnection);
```

### 15. 异步重置模型

**位置**: `src/models/LogTableModel.cpp:269`

```cpp
void LogTableModel::onCoreResetModel() {
    beginResetModel();
    endResetModel();
}
```

---

## 数据结构

### 1. LogModelCore::BufferedRow
```cpp
struct BufferedRow {
    int data_index;        // 在 data_->entries_ 中的索引
    QString level;         // 日志级别（不区分大小写匹配颜色）
    QString timestamp;      // 时间戳
    QString process_id;    // 进程 ID
    QString thread_id;     // 线程 ID
    QString tag;           // 标签
    QString content;       // 内容（可能包含 HTML 高亮）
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

### 3. 数据存储层次
```
LogTableModel (QAbstractTableModel 适配器)
    ↓ 委托
LogModelCore.visible_rows_ (QVector<BufferedRow>)  // 主线程 only，无锁
    ↓ 引用
ParsedLogData.filtered_indices (std::vector<size_t>)  // 有过滤器时
    ↓ 引用
ParsedLogData.entries_ (std::vector<LogEntry>)  // 原始数据
```

---

## 线程模型

### 主线程职责
- UI 事件处理
- 信号发射
- `visible_rows_` 访问和修改
- `beginResetModel()` / `endResetModel()`
- 缓冲区交换
- 状态更新

### 工作线程职责
- 文件读取
- 日志解析
- 过滤逻辑执行
- 数据缓冲（创建 BufferedRow）

### 线程间通信
- **QtConcurrent::run()** - 在工作线程执行任务
- **QFutureWatcher** - 监控异步任务完成
- **Qt::QueuedConnection** - 跨线程信号传递
- **QMetaObject::invokeMethod** - 在主线程执行代码

### 线程安全设计
| 数据成员 | 访问线程 | 同步机制 |
|---------|---------|---------|
| `visible_rows_` | 仅主线程 | 无需锁 |
| `current_filter_` | 主线程+工作线程 | `QMutex` 保护 |
| `is_loading_` | 多线程 | `std::atomic_bool` |
| `is_buffering_` | 多线程 | `std::atomic_bool` |
| `cancel_requested_` | 多线程 | `QAtomicInt` |

---

## 信号-槽连接

### Model 内部自连接 (LogModelCore)
```cpp
// 构造函数
connect(file_load_watcher_, &QFutureWatcher<void>::finished,
        this, [this]() {
            is_loading_.store(false);
            is_cancelling_.store(false);
        }, Qt::AutoConnection);

connect(buffer_watcher_, &QFutureWatcher<void>::finished,
        this, [this]() {
            is_buffering_.store(false);
            emit bufferingStateChanged(false);
            emit resetModelAsync();
        }, Qt::AutoConnection);

connect(uninit_watcher_, &QFutureWatcher<void>::finished,
        this, [this]() {
            emit uninitCompleted();
        }, Qt::QueuedConnection);

connect(this, &LogModelCore::updateVisibleData, this, [this]() {
    bufferVisibleDataAsync();
}, Qt::QueuedConnection);
```

### Core → TableModel 连接
```cpp
// LogTableModel::setCoreModel()
connect(core_model_, &LogModelCore::fileLoaded,
        this, &LogTableModel::onCoreFileLoaded);
connect(core_model_, &LogModelCore::resetModelAsync,
        this, &LogTableModel::onCoreResetModel);
connect(core_model_, &LogModelCore::bufferingStateChanged,
        this, &LogTableModel::onCoreBufferingStateChanged);
connect(core_model_, &LogModelCore::uninitCompleted,
        this, &LogTableModel::onCoreUninitCompleted);
```

### TableModel → Presenter 连接
```cpp
// MainPresenter 连接
connect(table_model_.data(), &LogTableModel::fileLoaded,
        this, &MainPresenter::onModelFileLoaded,
        Qt::QueuedConnection);
connect(table_model_.data(), &LogTableModel::bufferingStateChanged,
        this, &MainPresenter::onModelBufferingStateChanged,
        Qt::QueuedConnection);
connect(table_model_.data(), &LogTableModel::uninitCompleted,
        this, &MainPresenter::onModelUninitCompleted,
        Qt::QueuedConnection);
```

---

## 关键优化点

### 1. 核心模型与 UI 框架解耦
- `LogModelCore` 不依赖 QAbstractTableModel，便于单元测试
- `LogTableModel` 作为适配器桥接业务逻辑和 Qt Model/View

### 2. 懒加载（Lazy Loading）
- 初始只缓冲前 BUFFER_SIZE（100）条
- 通过 `canFetchMore()` 和 `fetchMore()` 实现按需加载
- 减少内存使用和启动时间

### 3. 线程安全设计
- `visible_rows_` 仅在主线程访问，通过 `QMetaObject::invokeMethod` 确保线程安全
- `current_filter_` 使用互斥锁保护，避免竞争条件
- 原子变量用于简单状态标志

### 4. 默认颜色方案初始化
- `LogModelCore` 构造时初始化默认 `ColorScheme`
- 避免首次显示时颜色为空的问题

### 5. 不区分大小写的日志级别匹配
- 使用 `QString::compare(..., Qt::CaseInsensitive)` 匹配日志级别
- 支持 ERROR、error、Error 等不同大小写形式的颜色显示

---

## 常见问题和解决方案

### 问题 1: Error/Warning 颜色不显示
**原因**: `LogModelCore` 未初始化默认 `ColorScheme`
**解决**: 构造函数中添加 `color_scheme_(std::make_unique<ColorScheme>())`

### 问题 2: 日志级别颜色大小写敏感
**原因**: 使用 `==` 直接比较字符串
**解决**: 使用 `QString::compare(..., Qt::CaseInsensitive)` 不区分大小写匹配

### 问题 3: 主线程执行耗时操作
**原因**: `bufferVisibleDataAsync` 直接在主线程执行缓冲操作
**解决**: 使用 `QtConcurrent::run()` 在工作线程执行缓冲，通过 `QMetaObject::invokeMethod` 在主线程交换缓冲区

### 问题 4: 并行加载
**原因**: 没有 `is_loading_` 检查
**解决**: 在 `loadFile()` 开始时使用 `compare_exchange_weak` 原子操作检查并设置 `is_loading_`

### 问题 5: 过滤器在新加载时未清空
**原因**: 加载新文件时保留旧过滤器
**解决**: 在 `loadFile()` 中设置 `current_filter_ = LogFilterCriteria()`

---

## 总结

### 文件加载流程（9步）
1. 用户触发 → 2. Presenter 处理 → 3. TableModel 转发 → 4. Core 启动异步 → 5. 工作线程读取文件 → 6. 解析日志 → 7. 工作线程缓冲数据 → 8. 主线程交换缓冲区 → 9. 通知完成

### 过滤流程（15步）
1. 用户修改条件 → 2. ToolbarView 构建过滤器 → 3. Presenter 应用 → 4. TableModel 转发 → 5. Core 启动异步 → 6. 工作线程过滤 → 7. 发射更新信号 → 8. 主线程触发缓冲 → 9. 工作线程缓冲数据 → 10. 根据过滤器选择缓冲方式 → 11. 创建缓冲行（处理高亮） → 12. 主线程交换缓冲区 → 13. 缓冲完成 → 14. 重置模型 → 15. 完成更新

---

**文档维护**: 当修改文件加载或过滤流程时，请更新本文档以保持同步。
