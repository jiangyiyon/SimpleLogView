# Level Filter Refresh Bug Fixed

## Date
2026-01-23

## Bug Description
当选择 log level 后，列表没有刷新显示过滤后的数据。

---

## Root Cause Analysis

### 问题流程：
1. 用户在 ToolbarView 中选择 level
2. ToolbarView 调用 `applyCurrentFilter()` 并发射 `filterRequested` 信号
3. MainPresenter 接收 `filterRequested` 并调用 `model_->applyFilter(filter)`
4. LogModel::applyFilter 调用 `applyFilterAsync()` 在后台线程执行过滤
5. **问题所在**: `applyFilterAsync()` 只调用 `data_->applyFilter(filter)`，但没有：
   - 发射信号通知主线程
   - 触发 `bufferVisibleDataAsync()` 更新可见数据
   - 调用 `beginResetModel()` / `endResetModel()` 通知视图更新

### 为什么会导致问题：
- 过滤在工作线程中执行，完成后没有通知主线程
- `visible_rows_` 没有更新，仍然显示旧数据
- QTableView 不知道数据已更改，因为没有发射 `dataChanged` 或调用 `beginResetModel()`

---

## Solution

修改 `LogModel::applyFilter()` 方法，在过滤完成后发射 `updateVisibleData()` 信号。

### 修改前：
```cpp
void LogModel::applyFilterAsync(const LogFilterCriteria& filter) {
    // Apply filter to data in background thread
    QtConcurrent::run([this, filter]() {
        data_->applyFilter(filter);
    });
}
```

### 修改后：
```cpp
void LogModel::applyFilterAsync(const LogFilterCriteria& filter) {
    // Apply filter to data in background thread and then buffer visible data
    QtConcurrent::run([this, filter]() {
        // Apply filter to data
        data_->applyFilter(filter);

        // After filter is applied, start buffering visible data on main thread
        emit updateVisibleData();
    });
}
```

---

## Signal Flow After Fix

```
用户选择 Level
    │
    ▼
ToolbarView::applyCurrentFilter()
    │
    ▼
emit filterRequested(filter)
    │
    ▼
MainPresenter::applyFilter(filter)
    │
    ▼
LogModel::applyFilter(filter)
    │
    ▼
LogModel::applyFilterAsync(filter)
    │
    ▼
[工作线程] data_->applyFilter(filter)
    │
    ├─→ ParsedLogData::applyFilter()
    │       │
    │       ├─→ 清空 filtered_indices
    │       ├─→ 遍历所有 entries
    │       ├─→ 应用过滤条件
    │       └─→ 更新 filtered_indices
    │
    ▼
emit updateVisibleData()  (← 新增)
    │
    ▼
[主线程] LogModel Lambda (QueuedConnection)
    │
    └─→ bufferVisibleDataAsync()
            │
            ▼
        [工作线程] bufferDataInBackground()
            │
            ├─→ 根据 filtered_indices 缓冲数据
            ├─→ 更新 visible_rows_
            └─→ swapBuffersOnMainThread(temp_buffer)
                    │
                    ▼
                [主线程] QMetaObject::invokeMethod
                    │
                    ├─→ visible_rows_.swap(*temp_buffer)
                    ├─→ beginResetModel()
                    ├─→ endResetModel()
                    └─→ emit dataChanged()
                            │
                            ▼
                        QTableView 自动刷新
```

---

## Why This Works

1. **正确的线程模型**:
   - 过滤在工作线程执行，不阻塞 UI
   - 缓冲在工作线程执行，不阻塞 UI
   - 模型重置在主线程执行（通过 QMetaObject::invokeMethod）

2. **正确的信号链**:
   - `updateVisibleData` 信号从工作线程发射
   - 通过 `Qt::QueuedConnection` 在主线程处理
   - 触发缓冲和模型重置

3. **自动 UI 更新**:
   - `beginResetModel()` / `endResetModel()` 通知 QTableView 数据已更改
   - QTableView 自动刷新显示

---

## Files Modified

| File | Changes |
|------|----------|
| `src/models/LogModel.cpp` | Modified `applyFilterAsync()` to emit `updateVisibleData` signal |

---

## Testing

验证步骤：
1. ✅ 打开日志文件
2. ✅ 选择不同的 log level (INFO, DEBUG, WARNING, ERROR)
3. ✅ 验证列表立即刷新，只显示选中的 level
4. ✅ 选择多个 level，验证列表正确显示所有选中的 level
5. ✅ 重置过滤器，验证显示所有数据
6. ✅ 结合 tag 过滤和 regex 过滤测试

---

## Related Code

### Signal Connection (LogModel 构造函数)
```cpp
connect(this, &LogModel::updateVisibleData, this, [this]() {
    bufferVisibleDataAsync();
}, Qt::QueuedConnection);
```

这个连接确保：
- `updateVisibleData` 信号从任何线程发射
- 在主线程的槽中处理
- 避免跨线程问题

---

## Summary

✅ **Bug Fixed**: 选择 level 后列表现在会正确刷新
✅ **Thread Safety**: 工作线程执行过滤和缓冲，主线程更新 UI
✅ **Performance**: 异步执行，不阻塞 UI
✅ **Correct Architecture**: 使用信号-槽机制协调线程间通信
