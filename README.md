# 🚀 Cpp_Usage

使用 C++ 构建的高性能基础组件库，包含线程池、无锁环形缓冲区等常用工具，适用于多线程应用开发。

---

## ✨ 特性

| 模块 | 描述 | 适用场景 |
|------|------|----------|
| **ThreadPool** | 高性能线程池，支持任务调度与并发执行 | 多线程任务处理、异步计算 |
| **RingBuffer** | 无锁单生产者消费者环形缓冲区（原子操作） | 高性能生产者消费者场景 |
| **RingBufferV2** | 带锁环形缓冲区（互斥锁+条件变量） | 多生产者多消费者场景 |
| **TodoStateMachine** | TODO 任务状态机（转换表方式） | 任务状态管理、工作流控制 |
| **Mutex** | 互斥锁、递归锁、读写锁、自旋锁四种用法示例 | 多线程同步、临界区保护 |
| **NHWC2NCHW** | NHWC ↔ NCHW 张量布局变换（含正反向与性能对比） | 图像/张量预处理、模型输入格式转换 |
| **NCHW2HWC** | NCHW → HWC 变换，HWC 布局可直接包装为 `cv::Mat`（模块本身无 OpenCV 依赖） | 推理输出转换、图像显示 |

---

## 📦 项目结构

```
Cpp_Usage
├── threadpool/          # 线程池实现
│   ├── include/
│   │   └── ThreadPool.hpp
│   ├── main.cpp
│   └── CMakeLists.txt
│
├── mutex/              # 四种锁用法示例
│   ├── mutexusage.cc
│   └── CMakeLists.txt
│
├── nhwc2nchw/          # NHWC ↔ NCHW 布局变换
│   ├── include/
│   │   └── nhwc2nchw.hpp
│   ├── src/
│   │   └── nhwc2nchw.cc
│   ├── main.cc
│   └── CMakeLists.txt
│
├── nchw2hwc/           # NCHW → HWC 布局变换
│   ├── include/
│   │   └── nchw2hwc.hpp
│   ├── src/
│   │   └── nchw2hwc.cc
│   ├── main.cc
│   └── CMakeLists.txt
│
├── ringbuffer/         # 无锁环形缓冲区 (v1)
│   ├── include/
│   │   └── ringbuffer.hpp
│   ├── src/
│   │   └── ringbuffer.cc
│   ├── main.cc
│   └── CMakeLists.txt
│
├── ringbufferv2/       # 带锁环形缓冲区 (v2)
│   ├── include/
│   │   └── ringbufferv2.hpp
│   ├── src/
│   │   └── ringbufferv2.cc
│   ├── test_ringbufferv2.cc
│   └── CMakeLists.txt
│
├── todostatemachine/   # TODO 状态机
│   ├── include/
│   │   └── todostatemachine.hpp
│   ├── src/
│   │   └── todostatemachine.cc
│   ├── test_todostatemachine.cc
│   └── CMakeLists.txt
│
├── CMakeLists.txt      # 根目录构建配置
└── README.md
```

---

## 🛠️ 快速开始

### 编译构建

```bash
# 创建构建目录
mkdir build && cd build

# 配置项目
cmake ..

# 编译
cmake --build .
```

### 运行示例

```bash
# 运行线程池示例
./threadpool/threadpool

# 运行锁用法示例（互斥锁 / 递归锁 / 读写锁 / 自旋锁）
./mutex/mutexusage

# 运行 NHWC ↔ NCHW 布局变换示例
./nhwc2nchw/nhwc2nchw_demo

# 运行 NCHW → HWC 布局变换示例
./nchw2hwc/nchw2hwc_demo

# 运行 RingBuffer 示例
./ringbuffer/ringbuffer

# 运行 RingBufferV2 测试
./ringbufferv2/test_ringbufferv2

# 运行 TODO 状态机测试
./todostatemachine/test_todostatemachine
```

---

## 📝 模块说明

### ThreadPool

- **接口**: `threadpool(size_t n)` - 创建 n 个工作线程
- **方法**: `enqueue(F&& f, Args&&... args)` - 添加任务，返回 `std::future`
- **特点**: 线程安全、支持返回值、自动管理生命周期

### RingBuffer (无锁版本)

- **接口**: `RingBuffer<T>(size_t capacity)` - 创建指定容量的缓冲区
- **方法**: 
  - `push(const T& item)` - 写入元素
  - `pop()` - 读取元素，返回 `std::optional<T>`
  - `size()`, `empty()`, `full()` - 状态查询
- **特点**: 单生产者单消费者、无锁实现（原子操作）

### RingBufferV2 (带锁版本)

- **接口**: `RingBufferV2<T>(size_t capacity)` - 创建指定容量的缓冲区
- **方法**: 同 RingBuffer
- **特点**: 多生产者多消费者、线程安全、阻塞等待

### TodoStateMachine (状态机)

- **实现方式**: 转换表方式（Transition Table），无需状态父类和子类
- **状态**: `TODO` → `IN_PROGRESS` → `DONE`
- **事件**: `START`, `CANCEL`, `COMPLETE`
- **接口**:
  - `handleEvent(Event)` - 处理事件，触发状态转换
  - `getCurrentState()` - 获取当前状态
  - `setOnTransition(callback)` - 设置状态转换回调
  - `setOnEnter(State, callback)` - 设置状态进入回调
  - `setOnExit(State, callback)` - 设置状态退出回调
- **特点**: 简单直观、易于扩展、回调机制

### Mutex (锁用法示例)

- **来源**: 示例代码取自知乎《[C++锁机制详解、死锁问题及解决方案（理论+代码实现）](https://zhuanlan.zhihu.com/p/27139368421)》第 2 节
- **实现方式**: 所有 demo 写在同一个 `mutexusage.cc` 中，原文各自的 `main()` 改为 `run()`，由本文件 `main()` 依次调用
- **四种锁**:
  - `std::mutex` - 互斥锁，两个线程用 `lock_guard` 保护计数器累加
  - `std::recursive_mutex` - 递归锁，同一线程在递归函数中重复加锁不会死锁
  - `std::shared_mutex` - 读写锁，`shared_lock` 允许多个读者并发，`unique_lock` 保证写者独占
  - `std::atomic_flag` - 自旋锁，`test_and_set` 拿不到锁时忙等待，`clear` 释放
- **要求**: C++17（`std::shared_mutex` 自 C++17 起提供）

### NHWC2NCHW (布局变换)

- **输入布局**: NHWC，内存为 `src[(h * W + w) * C + c]`，同一像素的通道连续存放
- **输出布局**: NCHW，内存为 `dst[c * H * W + h * W + w]`，每个通道是一张 HxW 平面
- **接口**:
  - `nhwc_to_nchw(src, dst, C, H, W)` - NHWC 转 NCHW
  - `nchw_to_nhwc(src, dst, C, H, W)` - NCHW 转 NHWC（逆向）
  - 参数非法（空指针 / 维度非正）返回 `false`
- **实现要点**: 按像素遍历，保证 NHWC 侧连续读取；demo 中与“按通道外层遍历（dst 连续写）”的写法做了性能对比
- **示例内容**: 小规模数值演示 + 逐元素校验 + 往返还原 + 非法参数检查

### NCHW2HWC (布局变换)

- **输入布局**: NCHW，内存为 `src[c * H * W + h * W + w]`，每个通道是一张 HxW 平面
- **输出布局**: HWC，内存为 `dst[(h * W + w) * C + c]`，同一像素的通道连续存放
- **接口**:
  - `nchw_to_hwc(src, dst, C, H, W)` - NCHW 转 HWC
  - `hwc_to_nchw(src, dst, C, H, W)` - HWC 转 NCHW（逆向）
  - 参数非法（空指针 / 维度非正）返回 `false`
- **与 OpenCV 对接**: HWC 布局与 `cv::Mat(H, W, CV_32FC(C))` 内存布局一致，可直接用
  `cv::Mat mat(H, W, CV_32FC(C), dst.data());` 包装输出，无需额外拷贝
- **依赖**: 模块本身不依赖 OpenCV，便于在任何 C++ 环境中构建
- **示例内容**: 小规模数值演示 + 逐元素校验 + 往返还原 + 非法参数检查

---

## 🔄 状态转换图

```
       ┌─────────┐    START     ┌─────────────┐    COMPLETE    ┌──────┐
       │  TODO   │ ──────────►  │ IN_PROGRESS │ ────────────► │ DONE │
       └─────────┘              └─────────────┘               └──────┘
            ▲                        │                              │
            │                        │ CANCEL                       │
            └────────────────────────┴──────────────────────────────┘
```

**转换规则**:
- `TODO` + `START` → `IN_PROGRESS`
- `IN_PROGRESS` + `CANCEL` → `TODO`
- `IN_PROGRESS` + `COMPLETE` → `DONE`
- `DONE` + 任意事件 → 无效转换

---

## 📄 许可证

MIT License
