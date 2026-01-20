# 异步加载与取消功能实现

## 修改日期
2026-01-20

## 修改概述
将 LogModel 的文件加载从同步改为异步，添加取消加载功能，并防止并行加载。

## 核心改进

### 1. 异步加载
- 使用 `QtConcurrent::run` 在后台线程中执行文件加载
- 主线程不会被阻塞，UI保持响应
- 使用 `QFutureWatcher<void>` 监控异步任务状态

### 2. 取消功能
- 用户可以随时取消正在进行的文件加载
- 使用 `QAtomicInt` 作为线程安全的取消标志
- 取消后清理部分加载的数据

### 3. 防止并行加载
- 检查 `is_loading_` 状态，阻止并发加载请求
- 确保同一时间只有一个文件在加载

## 修改的文件

### 1. src/models/LogModel.h
**修改内容：**
- 添加头文件：`QFutureWatcher`, `QFuture`, `QAtomicInt`, `QtConcurrent`, `QApplication`
- 添加公开方法：
  - `void cancelLoading()` - 取消正在进行的文件加载
  - `bool isCancelling() const` - 检查是否正在取消
- 添加私有成员：
  - `bool is_cancelling_` - 取消状态标志
  - `QFutureWatcher<void>* file_load_watcher_` - 异步任务监视器
  - `QAtomicInt cancel_requested_` - 原子取消请求标志（线程安全）
- 添加私有方法：
  - `void loadFileAsync(const QString& filePath)` - 异步加载辅助方法

### 2. src/models/LogModel.cpp
**修改内容：**
- 修改构造函数：
  - 初始化 `is_cancelling_ = false`
  - 初始化 `file_load_watcher_` 为 QFutureWatcher<void> 的子对象
  - 初始化 `cancel_requested_ = 0`
  - 连接 `file_load_watcher_` 的 `finished` 信号
- 修改 `loadFile()` 方法：
  - 检查 `is_loading_` 防止并行加载
  - 使用 `QtConcurrent::run` 启动异步任务
  - 重置 `cancel_requested_` 标志
- 新增 `loadFileAsync()` 方法：
  - 在后台线程中执行文件读取
  - 使用 `cancel_requested_.loadRelaxed()` 检查取消请求
  - 检查取消状态并清理部分数据
- 新增 `cancelLoading()` 方法：
  - 设置 `is_cancelling_ = true`
  - 设置 `cancel_requested_ = 1`
  - 等待异步任务完成（`waitForFinished()`）
  - 清理部分数据并重置状态
- 新增 `isCancelling()` 方法：
  - 返回 `is_cancelling_` 状态
- 修改 `clear()` 方法：
  - 重置 `is_cancelling_ = false`
  - 重置 `cancel_requested_.storeRelaxed(0)`

### 3. src/presenters/MainPresenter.h
**修改内容：**
- 添加公开方法：
  - `void cancelFileLoading()` - 取消文件加载
- 添加信号：
  - `void fileLoadingCancelled(const QString& filePath)` - 文件加载已取消信号

### 4. src/presenters/MainPresenter.cpp
**修改内容：**
- 修改 `openFile()` 方法：
  - 检查 `model_->isLoading()` 防止并行加载
  - 如果正在加载，显示状态消息并返回
- 新增 `cancelFileLoading()` 方法：
  - 检查是否正在加载
  - 检查是否已经在取消过程中
  - 调用 `model_->cancelLoading()`
  - 发送取消信号和状态更新
- 修改 `onModelFileLoaded()` 方法：
  - 检查错误消息是否包含"cancelled"
  - 区分真正的错误和用户取消操作
  - 取消操作不显示错误对话框

### 5. tests/unit/test_LogModel.cpp (新文件)
**测试内容：**
- 初始化测试
- 异步文件加载测试
- 防止并行加载测试
- 取消文件加载测试
- 完成后取消测试
- 状态查询测试（isLoading, isCancelling）
- 空文件和非存在文件测试
- 多次顺序加载测试
- 取消后重新加载测试
- 行数统计测试

### 6. CMakeLists.txt
**修改内容：**
- 在测试可执行文件中添加 `tests/unit/test_LogModel.cpp`

## 技术要点

### 线程安全
- 使用 `QAtomicInt::loadRelaxed()` 和 `storeRelaxed()` 实现无锁线程安全
- 使用 `QMutex` 保护数据访问
- `QtConcurrent::run` 自动管理线程生命周期

### 信号槽机制
- `fileLoaded` 信号通知加载完成
- `QFutureWatcher::finished` 信号处理异步任务结束
- 在回调函数中更新 UI 状态

### 资源管理
- `QFutureWatcher` 作为子对象，自动析构
- 取消后清理部分加载的数据
- 避免内存泄漏

## 使用示例

### 正常加载
```cpp
// 在主线程调用，不会阻塞
model->loadFile("/path/to/log.log");
```

### 取消加载
```cpp
// 取消正在进行的加载
model->cancelLoading();
```

### 检查状态
```cpp
if (model->isLoading()) {
    qDebug() << "Loading...";
}
if (model->isCancelling()) {
    qDebug() << "Cancelling...";
}
```

### 防止并行加载
```cpp
// 如果已经在加载，新的加载请求会被拒绝
if (!model->isLoading()) {
    model->loadFile("/path/to/log.log");
} else {
    qDebug() << "Already loading, please wait";
}
```

## 测试覆盖

所有新功能都有对应的单元测试：
- ✅ 异步加载不阻塞主线程
- ✅ 防止并行加载
- ✅ 取消功能正确工作
- ✅ 状态查询准确
- ✅ 错误处理正确
- ✅ 资源清理完整

## 兼容性

- 保持现有接口不变
- 新接口为可选功能
- 不影响现有代码行为
