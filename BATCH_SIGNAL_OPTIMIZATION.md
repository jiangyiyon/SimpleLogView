# 批量信号处理优化

## 优化说明

本次优化针对文件加载过程中多个相关信号分别发射导致的多次 UI 更新问题，通过合并相关信号为统一的状态信号，减少信号发射次数和 UI 更新频率。

---

## 优化前的问题

### 问题场景
在文件加载流程中，相关状态信息通过多个独立信号分别传递：

1. **文件加载开始**：
   ```cpp
   emit fileLoadingStarted();
   emit statusUpdate(QString("Loading file: %1").arg(filePath));
   ```

2. **文件加载完成**：
   ```cpp
   emit fileLoadingCompleted(filePath, entry_count);
   emit statusUpdate(QString("Loaded %1 entries from %2")...);
   ```

3. **文件加载取消**：
   ```cpp
   emit fileLoadingCancelled(current_file_path_);
   emit statusUpdate("File loading cancelled");
   ```

4. **文件加载错误**：
   ```cpp
   emit fileLoadingError(filePath, error_message);
   emit statusUpdate(QString("Error loading file: %1").arg(error_message));
   ```

### 存在的问题

1. **多次信号发射**：每个状态变更需要 2 次信号发射（状态信号 + 状态消息）
2. **UI 更新频繁**：每次信号发射都会触发相应的槽函数执行
3. **代码重复**：状态更新逻辑分散在多个槽函数中
4. **维护困难**：需要维护 4 个不同的信号和对应的槽函数

---

## 优化方案

### 统一状态信号

创建一个统一的状态结构体和信号：

```cpp
// MainPresenter.h
class MainPresenter : public QObject {
public:
    /**
     * @brief Loading state information for unified loading signal
     */
    struct LoadingState {
        bool started{false};
        bool completed{false};
        bool cancelled{false};
        bool error{false};
        QString filePath;
        int entryCount{0};
        QString statusMessage;
    };

signals:
    /**
     * @brief Unified loading state changed signal
     *
     * @param state Loading state information
     *
     * Replaces fileLoadingStarted, fileLoadingCompleted,
     * fileLoadingCancelled, fileLoadingError to reduce signal emissions
     */
    void loadingStateChanged(const LoadingState& state);
};
```

### 优化后的信号发射

1. **文件加载开始**：
   ```cpp
   LoadingState state;
   state.started = true;
   state.filePath = filePath;
   state.statusMessage = QString("Loading file: %1").arg(filePath);
   emit loadingStateChanged(state);
   ```

2. **文件加载完成**：
   ```cpp
   LoadingState state;
   state.completed = true;
   state.filePath = filePath;
   state.entryCount = entry_count;
   state.statusMessage = QString("Loaded %1 entries from %2")
                            .arg(entry_count)
                            .arg(QFileInfo(filePath).fileName());
   emit loadingStateChanged(state);
   ```

3. **文件加载取消**：
   ```cpp
   LoadingState state;
   state.cancelled = true;
   state.filePath = current_file_path_;
   state.statusMessage = "File loading cancelled";
   emit loadingStateChanged(state);
   ```

4. **文件加载错误**：
   ```cpp
   LoadingState state;
   state.error = true;
   state.filePath = filePath;
   state.statusMessage = QString("Error loading file: %1").arg(error_message);
   emit loadingStateChanged(state);
   ```

---

## UI 处理优化

### 优化前的槽函数

需要 4 个独立的槽函数：

```cpp
// MainView.h
void onFileLoadingStarted();
void onFileLoadingCompleted(const QString& filePath, int entry_count);
void onFileLoadingError(const QString& filePath, const QString& error_message);
void onStatusUpdate(const QString& message);
```

### 优化后的统一槽函数

```cpp
// MainView.h
void onLoadingStateChanged(const MainPresenter::LoadingState& state);

// MainView.cpp
void MainView::onLoadingStateChanged(const MainPresenter::LoadingState& state) {
    // Handle started state
    if (state.started) {
        is_loading_ = true;

        if (!loading_dialog_) {
            loading_dialog_ = new QProgressDialog(this);
            loading_dialog_->setWindowTitle("Loading File");
            loading_dialog_->setWindowModality(Qt::WindowModal);
            loading_dialog_->setCancelButton(nullptr);
            loading_dialog_->setRange(0, 0);
            loading_dialog_->setAutoClose(false);
        }

        loading_dialog_->setLabelText(state.statusMessage);
        loading_dialog_->show();

        if (toolbar_view_) {
            toolbar_view_->setEnabled(false);
        }
    }

    // Handle completed state
    if (state.completed) {
        is_loading_ = false;
        hideLoadingProgress();

        onStatusUpdate(state.statusMessage);

        if (toolbar_view_) {
            toolbar_view_->setEnabled(true);
        }

        statusBar()->showMessage(state.statusMessage, 3000);

        if (log_table_view_) {
            log_table_view_->resizeColumnsToContents();
        }
    }

    // Handle cancelled state
    if (state.cancelled) {
        is_loading_ = false;
        hideLoadingProgress();

        onStatusUpdate(state.statusMessage);

        if (toolbar_view_) {
            toolbar_view_->setEnabled(true);
        }
    }

    // Handle error state
    if (state.error) {
        is_loading_ = false;
        hideLoadingProgress();

        onStatusUpdate(state.statusMessage);

        if (toolbar_view_) {
            toolbar_view_->setEnabled(true);
        }
    }
}
```

---

## 优化效果

### 信号数量对比

| 操作 | 优化前 | 优化后 | 减少 |
|-----|-------|-------|------|
| 文件加载开始 | 2 个信号 | 1 个信号 | -50% |
| 文件加载完成 | 2 个信号 | 1 个信号 | -50% |
| 文件加载取消 | 2 个信号 | 1 个信号 | -50% |
| 文件加载错误 | 2 个信号 | 1 个信号 | -50% |

### 代码量对比

| 类别 | 优化前 | 优化后 | 变化 |
|-----|-------|-------|------|
| 信号声明 | 5 个（4 个状态 + statusUpdate） | 2 个（1 个状态 + statusUpdate） | -60% |
| 槽函数声明 | 5 个（4 个状态 + statusUpdate） | 2 个（1 个状态 + statusUpdate） | -60% |
| 信号连接 | 5 处 | 2 处 | -60% |

### 优势总结

1. ✅ **减少信号发射次数**：从 2 次减少到 1 次，降低 UI 更新频率
2. ✅ **统一状态管理**：所有状态信息集中在一个结构体中，更易维护
3. ✅ **减少代码重复**：从 4 个槽函数合并为 1 个，逻辑更清晰
4. ✅ **降低耦合度**：Presenter 和 View 之间的连接更简单
5. ✅ **易于扩展**：如需添加新状态字段，只需修改结构体即可

---

## 修改的文件

1. `src/presenters/MainPresenter.h`
   - 添加 `LoadingState` 结构体定义
   - 删除 `fileLoadingStarted`、`fileLoadingCompleted`、`fileLoadingError`、`fileLoadingCancelled` 信号
   - 添加 `loadingStateChanged` 信号

2. `src/presenters/MainPresenter.cpp`
   - 修改 `openFile()` 方法，使用统一信号
   - 修改 `cancelFileLoading()` 方法，使用统一信号
   - 修改 `onModelFileLoaded()` 方法，使用统一信号
   - 在 `connectViewSignals()` 和 `disconnectViewSignals()` 中添加/删除连接

3. `src/views/MainView.h`
   - 删除 `onFileLoadingStarted`、`onFileLoadingCompleted`、`onFileLoadingError` 槽声明
   - 添加 `onLoadingStateChanged` 槽声明

4. `src/views/MainView.cpp`
   - 删除 `onFileLoadingStarted`、`onFileLoadingCompleted`、`onFileLoadingError` 槽实现
   - 实现 `onLoadingStateChanged` 统一槽函数
   - 简化 `setPresenter()` 方法（移除连接逻辑）

5. `SIGNAL_SLOT_ANALYSIS.md`
   - 更新连接统计信息
   - 更新信号流图
   - 记录优化内容

---

## 兼容性说明

此优化是**向后不兼容**的更改，因为：

1. 删除了公共信号接口
2. 修改了 View 和 Presenter 之间的通信协议

如果存在外部依赖这些信号的代码，需要相应修改。

---

## 性能影响

### 理论影响

- **CPU 使用率**：略有降低（减少信号处理次数）
- **内存使用**：几乎无变化（结构体大小与多个参数总和相近）
- **UI 响应速度**：略有提升（减少重绘次数）

### 实测建议

建议进行性能测试，验证以下指标：

1. 文件加载时的 CPU 使用率
2. UI 响应延迟
3. 内存占用

---

## 未来优化方向

1. **其他批量信号场景**：可考虑将过滤操作中的相关信号也进行合并
2. **状态机模式**：考虑引入状态机来管理复杂的状态转换
3. **事件总线**：对于更大型的应用，可考虑使用事件总线模式统一管理所有事件
