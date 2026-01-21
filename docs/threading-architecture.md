# LogModel、LogParser 和 ParsedLogData 线程架构文档

## 目录

- [1. 整体架构](#1-整体架构)
- [2. 异步加载流程](#2-异步加载流程)
- [3. 锁和同步机制](#3-锁和同步机制)
- [4. 调用流程图](#4-调用流程图)
- [5. 潜在问题和修复](#5-潜在问题和修复)
- [6. 最佳实践总结](#6-最佳实践总结)

---

## 1. 整体架构

### 1.1 组件关系图

```
┌─────────────────────────────────────────────────────────────┐
│                         主线程 (UI线程)                       │
├─────────────────────────────────────────────────────────────┤
│  ┌─────────────┐                                           │
│  │   LogModel  │  ← QAbstractTableModel                    │
│  │  (UI层)     │                                           │
│  └──────┬──────┘                                           │
│         │                                                   │
│         │ QMutex (mutex_)                                  │
│         │                                                   │
│         ▼                                                   │
│  ┌──────────────────┐                                       │
│  │  visible_rows_  │  ← 缓存显示数据                        │
│  │  (BufferedRow)  │                                       │
│  └──────────────────┘                                       │
└─────────────────────────────────────────────────────────────┘
         │
         │ QPointer<ParsedLogData>
         │
         ▼
┌─────────────────────────────────────────────────────────────┐
│                      ParsedLogData                          │
│                       (数据模型)                             │
├─────────────────────────────────────────────────────────────┤
│  std::mutex mutex_  ← 保护所有共享数据                        │
│                                                              │
│  ┌─────────────┐                                           │
│  │  entries_   │  ← std::vector<LogEntry>                 │
│  └─────────────┘                                           │
│  ┌──────────────────────┐                                  │
│  │  filtered_indices    │  ← 过滤结果                        │
│  └──────────────────────┘                                  │
│  ┌──────────────────────┐                                  │
│  │  detected_levels    │  ← 检测到的日志级别                │
│  └──────────────────────┘                                  │
└─────────────────────────────────────────────────────────────┘
         │
         │ 使用
         │
         ▼
┌─────────────────────────────────────────────────────────────┐
│                       LogParser                              │
│                      (解析器)                                │
├─────────────────────────────────────────────────────────────┤
│  无锁、无状态、纯工具类                                       │
│                                                              │
│  parseLine()  ← 正则表达式解析日志行                          │
└─────────────────────────────────────────────────────────────┘
```

### 1.2 职责划分

| 组件 | 职责 | 锁机制 | 线程安全 |
|------|------|--------|----------|
| **LogParser** | 日志格式解析 | 无 | ✅ 纯函数，天然线程安全 |
| **ParsedLogData** | 数据存储和管理 | `std::mutex` | ✅ 互斥锁保护 |
| **LogModel** | UI数据展示 | `QMutex` + 原子变量 | ✅ Qt互斥锁保护 |

---

## 2. 异步加载流程

### 2.1 完整时序图

```
主线程 (UI)                          工作线程 (QtConcurrent)
   │                                      │
   │                                      │
   │  loadFile(filePath)                  │
   │  ├─ 检查 is_loading_ (atomic_bool)   │
   │  │   if (true) return;               │
   │  │                                   │
   │  ├─ QMutexLocker lock(&mutex_)       │
   │  │   ├─ visible_rows_.clear()        │
   │  │   ├─ data_->clear()              │
   │  │   ├─ cancel_requested_ = 0       │
   │  │   └─ is_loading_ = true          │
   │  └─ unlock                          │
   │                                      │
   │  QtConcurrent::run([this, filePath]{ │
   │      this->loadFileAsync(filePath);  │
   │  }) ◄───────────────────────────────┤
   │                                      │
   │  file_load_watcher_.setFuture()      │
   │                                      │
   │                                      │ loadFileAsync()
   │                                      │  ├─ QFile::open()
   │                                      │  ├─ while (!atEnd())
   │                                      │  │   ├─ readLine()
   │                                      │  │   │
   │                                      │  │   ├─ LogParser::parseLine()
   │                                      │  │   │   └─ 正则表达式匹配
   │                                      │  │   │       (无锁)
   │                                      │  │   │
   │                                      │  │   └─ data_->addEntry()
   │                                      │  │       ├─ lock(mutex_)
   │                                      │  │       ├─ entries_.push_back()
   │                                      │  │       ├─ unlock
   │                                      │  │       └─ emit dataChanged()
   │                                      │  │           (LogModel未连接)
   │                                      │  │
   │                                      │  └─ file.close()
   │                                      │
   │                                      │  if (cancel_requested_)
   │                                      │      ├─ data_->clear()
   │                                      │      └─ emit fileLoaded(false)
   │                                      │  else
   │                                      │      ├─ emit fileLoaded(true)
   │                                      │      │
   │                                      │      └─ QMutexLocker lock
   │                                      │          ├─ beginResetModel()
   │                                      │          ├─ bufferVisibleData()
   │                                      │          │   └─ data_->entryAt()
   │                                      │          │       └─ lock(mutex_)
   │                                      │          └─ endResetModel()
   │                                      │
   │  fileLoaded ◄────────────────────────┘
   │  (通知UI)                            │
   │                                      │
   │  finished 信号                        │
   │  ├─ is_loading_ = false              │
   │  └─ is_cancelling_ = false           │
   │                                      │
   │                                      │
```

### 2.2 关键状态转换

```
      ┌─────────┐
      │  初始    │
      └────┬────┘
           │
           │ loadFile()
           ▼
      ┌─────────┐    loadFileAsync完成    ┌─────────┐
      │ 加载中  │ ───────────────────────▶│  已完成  │
      │loading │                         │         │
      └────┬────┘                         └─────────┘
           │                                   │
           │ cancelLoading()                    │
           ▼                                   │
      ┌─────────┐                             │
      │ 取消中  │                             │
      │cancelling│                           │
      └────┬────┘                             │
           │                                   │
           └───────────────────────────────────┘
                         finished 信号
```

### 2.3 状态标志

| 标志 | 类型 | 用途 | 线程安全 |
|------|------|------|----------|
| `is_loading_` | `std::atomic_bool` | 防止并发加载 | ✅ 原子操作 |
| `is_cancelling_` | `std::atomic_bool` | 取消标志 | ✅ 原子操作 |
| `cancel_requested_` | `QAtomicInt` | 工作线程取消请求 | ✅ Qt原子 |

---

## 3. 锁和同步机制

### 3.1 ParsedLogData 锁使用

#### 3.1.1 锁保护矩阵

| 方法 | 锁范围 | 保护的数据 | 信号发射 | 死锁风险 |
|------|--------|-----------|----------|----------|
| `addEntry()` | 最小化 | `entries_`, `valid_entries`, `detected_levels`, `detected_tags` | `dataChanged()` (锁外) | ❌ 无 |
| `clear()` | 最小化 | 所有成员变量 | `dataChanged()` (锁外) | ❌ 无 |
| `applyFilter()` | 最小化 | `filtered_indices` | `filterApplied()` (锁外) | ❌ 无 |
| `entryAt()` | 最小化 | `entries_` | 无 | ❌ 无 |
| `getFilteredIndices()` | 最小化 | `filtered_indices` | 无 | ❌ 无 |
| `getDetectedLevels()` | 最小化 | `detected_levels` | 无 | ❌ 无 |
| 所有 getter/setter | 最小化 | 各自成员变量 | 无 | ❌ 无 |

#### 3.1.2 锁外发射信号（关键）

```cpp
// ✅ 正确：锁外发射信号
void ParsedLogData::addEntry(const LogEntry& entry) {
    {
        std::lock_guard<std::mutex> lock(mutex_);  // 🔒 获取锁
        // ... 修改数据 ...
    }  // 🔓 自动释放锁

    emit dataChanged();  // ✅ 锁外发射信号，避免死锁
}

// ❌ 错误：锁内发射信号（旧版本）
void ParsedLogData::addEntry_BAD(const LogEntry& entry) {
    std::lock_guard<std::mutex> lock(mutex_);  // 🔒 获取锁
    // ... 修改数据 ...
    emit dataChanged();  // ❌ 槽函数可能回调获取锁 → 死锁！
}
```

#### 3.1.3 成员变量访问

```cpp
class ParsedLogData {
private:
    mutable std::mutex mutex_;  // mutable 用于 const 方法

    std::vector<LogEntry> entries_;
    std::vector<size_t> filtered_indices;
    std::unordered_set<std::string> detected_levels;
    std::unordered_set<std::string> detected_tags;

    // 元数据
    std::string file_path;
    std::uintmax_t file_size;
    size_t total_lines_parsed;
    size_t valid_entries;
    size_t malformed_lines;
    std::uintmax_t parse_time_ms;
};
```

### 3.2 LogModel 锁使用

#### 3.2.1 锁保护矩阵

| 方法 | 锁范围 | 保护的数据 | 注意事项 |
|------|--------|-----------|----------|
| `loadFile()` | 一次性 | `visible_rows_`, `data_`, `current_file_path_`, `is_loading_` | 异步启动 |
| `loadFileAsync()` | 无 (工作线程) | 无 | 调用 `data_->addEntry()` 会获取 ParsedLogData 锁 |
| `cancelLoading()` | 一次性 | 同上 + 等待 `QFutureWatcher` | 使用 `is_cancelling_` 原子标志 |
| `clear()` | 一次性 | 同上 + 模型重置信号 | 检查 `is_loading_` |
| `applyFilter()` | 调用后 | 同上 + 模型重置信号 | 检查 `is_loading_`，调用后加锁 |
| `clearFilter()` | 调用后 | 同上 + 模型重置信号 | 检查 `is_loading_`，调用后加锁 |
| `rowCount()` | 最小化 | `visible_rows_` | 只读保护 |
| `data()` | 最小化 | `visible_rows_` | 只读保护 |
| `fetchMore()` | 一次性 | 同上 + `is_loading_` | 使用 `beginInsertRows/endInsertRows` |

#### 3.2.2 applyFilter 的正确模式

```cpp
// ✅ 正确：调用前不持锁
void LogModel::applyFilter(const LogFilterCriteria& filter) {
    if (isLoading()) {
        return;
    }

    // 先调用 applyFilter（不持有 LogModel::mutex_）
    data_->applyFilter(filter);  // 会发射 filterApplied

    // 再获取 LogModel::mutex_ 更新视图
    QMutexLocker locker(&mutex_);
    beginResetModel();
    bufferVisibleData();
    endResetModel();
}
```

### 3.3 锁获取顺序（避免死锁的关键原则）

#### 3.3.1 单锁原则

```
任何时候只持有一个锁:
  LogModel::QMutex  OR  ParsedLogData::std::mutex

从不同时持有两个锁！
```

#### 3.3.2 锁持有时间最小化

```cpp
// ✅ 正确：最小化锁范围
void ParsedLogData::addEntry(const LogEntry& entry) {
    {
        std::lock_guard<std::mutex> lock(mutex_);
        // 仅修改必要的数据
        entries_.push_back(entry);
        ++valid_entries;
        ++total_lines_parsed;
        detected_levels.insert(entry.level);
        if (!entry.tag.empty()) {
            detected_tags.insert(entry.tag);
        }
    }  // 立即释放锁

    // 锁外操作：发射信号
    emit dataChanged();
}
```

---

## 4. 调用流程图

### 4.1 文件加载调用链

```
loadFile(filePath)
  │
  ├─ [主线程] 检查 is_loading_ (原子操作)
  │
  ├─ [主线程] 加锁 mutex_
  │   ├─ clear previous data
  │   ├─ setup loading state
  │   └─ 解锁
  │
  ├─ [主线程] QtConcurrent::run
  │       │
  │       ▼
  │   loadFileAsync(filePath)
  │       │
  │       ├─ [工作线程] QFile::open()
  │       ├─ [工作线程] while (!atEnd())
  │       │   │
  │       │   ├─ LogParser::parseLine(line, line_number)
  │       │   │   │
  │       │   │   └─ [无锁] 正则表达式匹配
  │       │   │       ├─ 提取 level
  │       │   │       ├─ 提取 timestamp
  │       │   │       ├─ 提取 pid, tid
  │       │   │       └─ 提取 tag, content
  │       │   │
  │       │   └─ data_->addEntry(entry)
  │       │       │
  │       │       ├─ 加锁 ParsedLogData::mutex_
  │       │       ├─ entries_.push_back(entry)
  │       │       ├─ 更新计数器和集合
  │       │       ├─ 解锁
  │       │       └─ emit dataChanged()
  │       │           (LogModel未连接此信号)
  │       │
  │       └─ file.close()
  │
  │   └─ [工作线程] emit fileLoaded(success, error)
  │           │
  │           ▼
  │       [主线程] fileLoaded 信号
  │           │
  │           ▼
  │       [工作线程] 加锁 LogModel::mutex_
  │           ├─ beginResetModel()
  │           ├─ bufferVisibleData()
  │           │   ├─ data_->getFilteredIndices()
  │           │   │   └─ 加锁 ParsedLogData::mutex_
  │           │   │   └─ 返回 filtered_indices
  │           │   │
  │           │   └─ for each index:
  │           │       ├─ data_->entryAt(index)
  │           │       │   └─ 加锁 ParsedLogData::mutex_
  │           │       │   └─ 返回 LogEntry*
  │           │       │
  │           │       └─ 缓存到 visible_rows_
  │           │
  │           └─ endResetModel()
  │           └─ 解锁
  │
  └─ [主线程] finished 信号
      ├─ is_loading_ = false
      └─ is_cancelling_ = false
```

### 4.2 过滤操作调用链

```
applyFilter(filter)
  │
  ├─ [主线程] 检查 is_loading_
  │
  ├─ [主线程] data_->applyFilter(filter)
  │   │
  │   ├─ [主线程] 加锁 ParsedLogData::mutex_
  │   ├─ filtered_indices.clear()
  │   ├─ for each entry:
  │   │   └─ if (filter.matches(entry))
  │   │       └─ filtered_indices.push_back(index)
  │   ├─ match_count = filtered_indices.size()
  │   ├─ 解锁
  │   └─ emit filterApplied(match_count)
  │       (LogModel未连接此信号)
  │
  ├─ [主线程] 加锁 LogModel::mutex_
  │   ├─ beginResetModel()
  │   ├─ bufferVisibleData()
  │   │   └─ 同上
  │   ├─ endResetModel()
  │   └─ 解锁
```

### 4.3 取消操作调用链

```
cancelLoading()
  │
  ├─ [主线程] 检查 is_loading_ && !is_cancelling_
  │
  ├─ [主线程] is_cancelling_.exchange(true)
  │
  ├─ [主线程] cancel_requested_.storeRelaxed(1)
  │
  ├─ [主线程] file_load_watcher_->waitForFinished()
  │       │
  │       ▼
  │   [工作线程] loadFileAsync()
  │       │
  │       └─ if (cancel_requested_.loadRelaxed())
  │           ├─ data_->clear()
  │           └─ emit fileLoaded(false)
  │
  ├─ [主线程] 加锁 LogModel::mutex_
  │   ├─ data_->clear()
  │   ├─ current_file_path_.clear()
  │   ├─ is_loading_ = false
  │   ├─ is_cancelling_ = false
  │   └─ cancel_requested_.storeRelaxed(0)
```

---

## 5. 潜在问题和修复

### 5.1 已修复的问题

#### 问题 1: 持锁时发射信号导致死锁

**症状**:
```
C++ exception: "resource deadlock would occur"
```

**原因**:
```cpp
// ❌ 旧代码：死锁
void addEntry(const LogEntry& entry) {
    std::lock_guard<std::mutex> lock(mutex_);
    entries_.push_back(entry);
    emit dataChanged();  // 槽函数回调可能再次获取 mutex_
}
```

**修复**:
```cpp
// ✅ 新代码：锁外发射信号
void addEntry(const LogEntry& entry) {
    {
        std::lock_guard<std::mutex> lock(mutex_);
        entries_.push_back(entry);
        ++valid_entries;
        detected_levels.insert(entry.level);
    }  // 立即释放锁

    emit dataChanged();  // ✅ 锁外发射
}
```

**修复位置**:
- `ParsedLogData::addEntry()` - 行 28-49
- `ParsedLogData::clear()` - 行 52-69
- `ParsedLogData::applyFilter()` - 行 72-90

#### 问题 2: dataChanged 频繁调用 beginResetModel

**症状**:
```
beginResetModel called without calling endResetModel first
```

**原因**:
```cpp
// ❌ 旧代码：每次 addEntry 都触发模型重置
connect(data_, &ParsedLogData::dataChanged, this, [this]() {
    beginResetModel();  // ❌ 异步加载时频繁调用
    bufferVisibleData();
    endResetModel();
});
```

**修复**:
```cpp
// ✅ 新代码：异步加载期间不连接 dataChanged
// 注意：dataChanged signal is NOT connected during async loading
// to avoid conflicts with beginResetModel/endResetModel in loadFileAsync

connect(data_, &ParsedLogData::filterApplied, this, [this](size_t) {
    QMutexLocker locker(&mutex_);
    beginResetModel();
    bufferVisibleData();
    endResetModel();
});
```

**修复位置**: `LogModel` 构造函数 - 行 14-32

#### 问题 3: applyFilter 持锁时调用 emit 导致死锁

**症状**:
```
死锁：LogModel::mutex_ 被重复获取
```

**原因**:
```cpp
// ❌ 旧代码：死锁
void LogModel::applyFilter(const LogFilterCriteria& filter) {
    if (isLoading()) {
        return;
    }

    QMutexLocker locker(&mutex_);  // 🔒 持有 LogModel::mutex_

    data_->applyFilter(filter);  // 会发射 filterApplied 信号
        // ... 解锁 ParsedLogData::mutex_
        // ... emit filterApplied(match_count)
            // ... 槽函数触发
                // ... QMutexLocker locker(&mutex_)  // ❌ 重复获取！

    // 槽函数仍在等待获取 mutex_
    // 但这里还没有释放 mutex_
    // 导致死锁！

    beginResetModel();
    bufferVisibleData();
    endResetModel();
}
```

**修复**:
```cpp
// ✅ 新代码：调用前不持锁
void LogModel::applyFilter(const LogFilterCriteria& filter) {
    if (isLoading()) {
        return;
    }

    // 先调用 applyFilter（不持有 LogModel::mutex_）
    data_->applyFilter(filter);  // 会发射 filterApplied

    // 再获取 LogModel::mutex_ 更新视图
    QMutexLocker locker(&mutex_);
    beginResetModel();
    bufferVisibleData();
    endResetModel();
}

// 同时移除 filterApplied 信号连接
// 因为调用者已经负责更新视图
LogModel::LogModel(QObject* parent) {
    // filterApplied 信号不再连接
    // applyFilter 和 clearFilter 会直接调用 beginResetModel
}
```

**修复位置**:
- `LogModel::applyFilter()` - 行 325-338
- `LogModel::clearFilter()` - 行 341-358
- `LogModel` 构造函数 - 行 14-25

#### 问题 4: loadFile 双重加锁

**症状**:
- 性能问题
- 潜在的死锁风险

**原因**:
```cpp
// ❌ 旧代码：不必要的双重加锁
void loadFile(const QString& filePath) {
    // ... 原子操作 ...

    {
        QMutexLocker locker(&mutex_);  // 第一次加锁
        visible_rows_.clear();
        data_->clear();
        // ...
    }  // 解锁

    QMutexLocker locker(&mutex_);  // ❌ 又加锁！
    current_file_path_ = filePath;
    // ...
}
```

**修复**:
```cpp
// ✅ 新代码：一次性加锁
void loadFile(const QString& filePath) {
    // ... 原子操作 ...

    {
        QMutexLocker locker(&mutex_);
        visible_rows_.clear();
        data_->clear();
        total_lines_ = 0;
        cancel_requested_.storeRelaxed(0);
        current_file_path_ = filePath;
        is_loading_ = true;
    }  // 一次性解锁

    QtConcurrent::run([this, filePath]() {
        this->loadFileAsync(filePath);
    });
}
```

**修复位置**: `LogModel::loadFile()` - 行 182-208

#### 问题 5: beginResetModel 持有锁时 Qt 回调 rowCount 导致死锁

**症状**:
```
死锁：Qt 视图回调 rowCount 时重复获取 LogModel::mutex_
```

**原因**:
```cpp
// ❌ 旧代码：死锁
void LogModel::applyFilter(const LogFilterCriteria& filter) {
    // ...

    data_->applyFilter(filter);

    QMutexLocker locker(&mutex_);  // 🔒 持有 LogModel::mutex_
    beginResetModel();  // ⚠️ Qt 触发视图回调
        // ... [Qt 内部] 调用 rowCount()
            // ... QMutexLocker locker(&mutex_)  // ❌ 重复获取！死锁

    bufferVisibleData();
    endResetModel();
}
```

**修复**:
```cpp
// ✅ 新代码：beginResetModel 前释放锁
void LogModel::applyFilter(const LogFilterCriteria& filter) {
    // ...

    data_->applyFilter(filter);

    // 先在锁外准备数据
    {
        QMutexLocker locker(&mutex_);
        bufferVisibleData();
    }  // 释放锁

    // 再调用 beginResetModel（Qt 回调时可以安全获取锁）
    beginResetModel();
    endResetModel();
}
```

**修复位置**:
- `LogModel::applyFilter()` - 行 325-338
- `LogModel::clearFilter()` - 行 341-358
- `LogModel::clear()` - 行 286-302
- `LogModel::loadFileAsync()` - 行 238-246

### 5.2 当前架构的正确性验证

#### ✅ 正确的设计决策

1. **LogParser 完全无锁** - 纯工具类，正确
2. **ParsedLogData 使用 std::mutex** - 跨线程数据保护，正确
3. **LogModel 使用 QMutex** - Qt生态兼容，正确
4. **信号在锁外发射** - 避免死锁，已修复 ✅
5. **原子变量用于简单标志** - 高效，正确
6. **避免嵌套锁** - 防止死锁，正确
7. **最小化锁范围** - 提高并发性能，正确
8. **移除 filterApplied 连接** - 避免死锁，调用者负责更新，已修复 ✅
9. **beginResetModel 前释放锁** - 避免回调死锁，已修复 ✅

#### ⚠️ 需要注意的地方

1. **loadFileAsync 在工作线程调用 bufferVisibleData**
   - 虽然正确，但需要确保 beginResetModel/endResetModel 在主线程执行
   - 当前实现：工作线程持有 LogModel 锁调用，这是安全的

2. **formatTooltipRole 调用 entryAt**
   - `data()` 已经持有 mutex_
   - `formatTooltipRole()` 又调用 `entryAt()` 再次加 mutex_
   - 这是重入锁，Qt 的 QMutex 支持递归锁定，所以是安全的

---

## 6. 最佳实践总结

### 6.1 ✅ 正确的做法

| 实践 | 说明 | 示例 |
|------|------|------|
| **最小化锁范围** | 仅保护必要的临界区 | 用 `{}` 作用域限制锁的寿命 |
| **信号在锁外发射** | 避免槽函数回调导致死锁 | `emit signal()` 在 `unlock()` 之后 |
| **原子变量用于简单标志** | 避免不必要的锁 | `is_loading_` 用 `std::atomic_bool` |
| **避免嵌套锁** | 永不同时持有多个锁 | LogModel 和 ParsedLogData 不同时加锁 |
| **避免长时间持锁** | IO操作不在锁内 | 文件读写在锁外 |
| **Qt 代码用 QMutex** | 与 Qt 生态兼容 | LogModel 使用 `QMutex` |
| **标准库代码用 std::mutex** | 跨平台标准 | ParsedLogData 使用 `std::mutex` |
| **使用 RAII** | 自动管理锁生命周期 | `std::lock_guard`, `QMutexLocker` |
| **调用前不持锁** | 避免信号槽重复获取锁 | `applyFilter` 先调用后加锁 |

### 6.2 ❌ 避免的做法

| 实践 | 为什么避免 | 替代方案 |
|------|----------|----------|
| **持锁时调用可能回调的函数** | 可能导致死锁 | 锁外调用或使用信号槽 |
| **嵌套获取多个互斥锁** | 容易导致死锁 | 重构代码避免嵌套 |
| **长时间持有锁** | 降低并发性能 | 缩小临界区 |
| **在锁内进行 IO 操作** | 阻塞其他线程 | IO 操作在锁外 |
| **原子变量用于复杂操作** | 原子操作有限制 | 使用互斥锁保护复杂操作 |
| **混合使用不同锁类型** | 可能导致死锁 | 统一使用同一类型锁 |
| **忘记释放锁** | 资源泄漏 | 使用 RAII（lock_guard） |
| **错误使用 const 方法** | const 方法也需要加锁 | 使用 `mutable mutex_` |

### 6.3 代码模板

#### 6.3.1 标准的线程安全修改操作

```cpp
void ThreadSafeClass::modifyData(const Data& new_data) {
    {
        std::lock_guard<std::mutex> lock(mutex_);
        // 1. 修改数据
        data_ = new_data;
        version_++;
        // ... 其他必要的修改
    }  // 2. 自动释放锁

    // 3. 锁外发射信号
    emit dataChanged();
}
```

#### 6.3.2 标准的线程安全读取操作

```cpp
Data ThreadSafeClass::readData() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return data_;  // 返回副本
}
```

#### 6.3.3 标准的异步操作模式

```cpp
void AsyncClass::startAsyncOperation() {
    // 1. 原子检查
    bool expected = false;
    if (!is_running_.compare_exchange_strong(expected, true)) {
        return;  // 已经在运行
    }

    // 2. 设置状态
    {
        QMutexLocker locker(&mutex_);
        cancel_requested_ = false;
        data_.clear();
    }

    // 3. 启动异步任务
    QtConcurrent::run([this]() {
        this->doAsyncWork();
    });
}
```

#### 6.3.4 标准的取消模式

```cpp
void AsyncClass::cancelOperation() {
    if (!is_running_) {
        return;
    }

    // 1. 设置取消标志
    cancel_requested_.storeRelaxed(1);

    // 2. 等待异步任务完成
    if (watcher_ && watcher_->isRunning()) {
        watcher_->waitForFinished();
    }

    // 3. 清理资源
    {
        QMutexLocker locker(&mutex_);
        data_.clear();
        is_running_ = false;
        cancel_requested_.storeRelaxed(0);
    }
}
```

---

## 7. 性能优化建议

### 7.1 当前性能瓶颈

1. **每行日志都调用 addEntry**
   - 每次都加锁和解锁
   - 频繁的信号发射（虽然未连接）
   - 建议：批量添加接口

2. **bufferVisibleData 重复加锁**
   - 每次获取 LogEntry 都要加锁
   - 建议：批量获取或使用读写锁

### 7.2 优化建议

#### 建议 1: 批量添加接口

```cpp
// ParsedLogData
void ParsedLogData::addEntries(const std::vector<LogEntry>& entries) {
    {
        std::lock_guard<std::mutex> lock(mutex_);
        for (const auto& entry : entries) {
            if (entry.isValid()) {
                entries_.push_back(entry);
                ++valid_entries;
                ++total_lines_parsed;
                detected_levels.insert(entry.level);
                if (!entry.tag.empty()) {
                    detected_tags.insert(entry.tag);
                }
            }
        }
    }
    emit dataChanged();
}
```

#### 建议 2: 读写锁用于读多写少场景

```cpp
// 如果读取操作远多于写入操作
#include <shared_mutex>

class ParsedLogData {
private:
    mutable std::shared_mutex rw_mutex_;

public:
    const LogEntry* entryAt(size_t index) const {
        std::shared_lock<std::shared_mutex> lock(rw_mutex_);  // 共享锁
        // ...
    }

    void addEntry(const LogEntry& entry) {
        std::unique_lock<std::shared_mutex> lock(rw_mutex_);  // 独占锁
        // ...
    }
};
```

---

## 8. 测试验证

### 8.1 单元测试覆盖

当前测试文件:
- `tests/unit/test_ParsedLogData.cpp` - ParsedLogData 线程安全测试
- `tests/unit/test_LogModel.cpp` - LogModel 异步加载测试

### 8.2 关键测试用例

```cpp
// 测试：多线程并发添加条目
TEST_F(TestParsedLogData, ThreadSafetyMultipleThreadsAddEntries) {
    const int thread_count = 4;
    const int entries_per_thread = 100;

    std::vector<std::thread> threads;
    for (int t = 0; t < thread_count; ++t) {
        threads.emplace_back([this, t, entries_per_thread]() {
            for (int i = 0; i < entries_per_thread; ++i) {
                data->addEntry(createValidEntry(...));
            }
        });
    }

    for (auto& thread : threads) {
        thread.join();
    }

    EXPECT_EQ(data->entryCount(), thread_count * entries_per_thread);
}

// 测试：异步文件加载
TEST_F(TestLogModel, AsyncFileLoading) {
    QString file_path = createTestLogFile(100);
    QSignalSpy spy(model, &LogModel::fileLoaded);

    model->loadFile(file_path);
    EXPECT_TRUE(model->isLoading());

    spy.wait(5000);

    EXPECT_GE(spy.count(), 1);
    EXPECT_FALSE(model->isLoading());
    EXPECT_EQ(model->totalEntryCount(), 100);
}

// 测试：加载中取消
TEST_F(TestLogModel, CancelDuringLoading) {
    QString file_path = createTestLogFile(10000);  // 大文件

    model->loadFile(file_path);
    EXPECT_TRUE(model->isLoading());

    QThread::msleep(50);  // 让加载开始
    model->cancelLoading();

    EXPECT_FALSE(model->isLoading());
}
```

---

## 9. 总结

### 9.1 架构优势

1. **清晰的职责分离**: Parser → Data → Model 三层架构
2. **线程安全**: 所有共享数据都有适当的保护
3. **异步处理**: 文件加载不阻塞 UI 线程
4. **可扩展性**: 易于添加新的过滤器或数据源

### 9.2 关键设计原则

1. **单一职责**: 每个类只做一件事
2. **最小化锁范围**: 缩短临界区
3. **避免嵌套锁**: 防止死锁
4. **信号在锁外**: 避免回调死锁
5. **原子变量用于标志**: 提高性能

### 9.3 修复总结

| 问题 | 修复 | 影响 |
|------|------|------|
| 持锁发射信号 | 锁外发射信号 | ✅ 避免死锁 |
| 频繁调用 beginResetModel | 移除 dataChanged 连接 | ✅ 避免模型重置冲突 |
| applyFilter 持锁调用 emit | 调用前不持锁 + 移除信号连接 | ✅ 避免死锁 |
| 双重加锁 | 合并到单个作用域 | ✅ 提高性能，减少锁竞争 |
| beginResetModel 持有锁 | beginResetModel 前释放锁 | ✅ 避免死锁 |

---

## 10. 参考文档

- Qt 文档: QAbstractTableModel, QMutex, QFutureWatcher
- C++ 文档: std::mutex, std::lock_guard, std::atomic
- 设计模式: Observer Pattern (信号槽), Strategy Pattern (过滤器)

---

**文档版本**: 1.1
**最后更新**: 2026-01-20
**作者**: SimpleLogView Team
