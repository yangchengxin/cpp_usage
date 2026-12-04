// 互斥锁、递归锁、读写锁、自旋锁的四种用法示例
//
// 示例代码取自《C++锁机制详解、死锁问题及解决方案（理论+代码实现）》第 2 节：
// https://zhuanlan.zhihu.com/p/27139368421
//
// 每个示例保留原文代码的写法，只把独立的 main() 改为 run()，
// 由本文件末尾的 main() 依次调用。

#include <atomic>
#include <iostream>
#include <mutex>
#include <shared_mutex>
#include <thread>
#include <vector>

// ------------------------------------------------------------------
// 2.1 互斥锁
// 互斥锁（Mutex）是最基础的锁，通过阻塞线程保证互斥性。
// C++ 的 std::mutex 提供基础实现，配合 lock_guard 自动加锁和解锁。
// ------------------------------------------------------------------
namespace mutex_demo {

std::mutex mtx;
int counter = 0;

void safeIncrement() {
    for (int i = 0; i < 100000; ++i) {
        std::lock_guard<std::mutex> lock(mtx);  // 自动加锁和解锁
        ++counter;
    }
}

void run() {
    std::cout << "===== 2.1 互斥锁 std::mutex =====\n";

    std::thread t1(safeIncrement);
    std::thread t2(safeIncrement);

    t1.join();
    t2.join();

    std::cout << "Final counter: " << counter << "\n\n";
}

}  // namespace mutex_demo

// ------------------------------------------------------------------
// 2.2 递归锁
// 递归锁（Recursive Mutex）允许同一线程多次加锁，而不会导致死锁。
// 通常用于递归函数中。
// ------------------------------------------------------------------
namespace recursive_demo {

std::recursive_mutex rec_mtx;

void recursiveFunction(int depth) {
    if (depth <= 0) return;
    rec_mtx.lock();
    std::cout << "Lock acquired at depth: " << depth << "\n";
    recursiveFunction(depth - 1);
    rec_mtx.unlock();
}

void run() {
    std::cout << "===== 2.2 递归锁 std::recursive_mutex =====\n";

    std::thread t1(recursiveFunction, 5);
    t1.join();

    std::cout << "\n";
}

}  // namespace recursive_demo

// ------------------------------------------------------------------
// 2.3 读写锁
// 读写锁（Read-Write Lock）允许多线程并发读取，但写操作需要独占。
// C++17 提供了 std::shared_mutex。
// ------------------------------------------------------------------
namespace shared_mutex_demo {

std::shared_mutex rw_lock;
std::vector<int> data;

void reader() {
    std::shared_lock<std::shared_mutex> lock(rw_lock);  // 读锁
    for (const auto& val : data) {
        std::cout << "Reader sees: " << val << "\n";
    }
}

void writer(int value) {
    std::unique_lock<std::shared_mutex> lock(rw_lock);  // 写锁
    data.push_back(value);
    std::cout << "Writer adds: " << value << "\n";
}

void run() {
    std::cout << "===== 2.3 读写锁 std::shared_mutex =====\n";

    std::thread t1(reader);
    std::thread t2(writer, 42);
    std::thread t3(reader);

    t1.join();
    t2.join();
    t3.join();

    std::cout << "\n";
}

}  // namespace shared_mutex_demo

// ------------------------------------------------------------------
// 2.4 自旋锁
// 自旋锁（Spinlock）在无法立即获取锁时不会阻塞，而是在循环中不断
// 尝试获取锁，直到成功为止。这里用 std::atomic_flag 实现一个简单的自旋锁。
// ------------------------------------------------------------------
namespace spinlock_demo {

std::atomic_flag lock = ATOMIC_FLAG_INIT;

void spinlockTask(int id) {
    while (lock.test_and_set(std::memory_order_acquire)) {
        // 自旋等待，直到获取到锁
    }
    std::cout << "Thread " << id << " acquired the lock.\n";
    lock.clear(std::memory_order_release);
}

void run() {
    std::cout << "===== 2.4 自旋锁 std::atomic_flag =====\n";

    std::thread t1(spinlockTask, 1);
    std::thread t2(spinlockTask, 2);

    t1.join();
    t2.join();
}

}  // namespace spinlock_demo

int main() {
    mutex_demo::run();
    recursive_demo::run();
    shared_mutex_demo::run();
    spinlock_demo::run();
    return 0;
}