// 互斥锁、递归锁、读写锁、自旋锁的四种用法示例
//
// 每个 demo 都使用多线程对共享数据进行读写：
//   1. std::mutex            -- 最常用的互斥锁
//   2. std::recursive_mutex  -- 同一线程可重复加锁的递归锁
//   3. std::shared_mutex     -- 读写锁（多读单写）
//   4. SpinLock              -- 基于 std::atomic_flag 实现的自旋锁

#include <atomic>
#include <chrono>
#include <iostream>
#include <mutex>
#include <shared_mutex>
#include <thread>
#include <vector>

namespace {

constexpr int kThreads = 8;        // 并发线程数
constexpr int kIterations = 100000; // 每个线程累加次数

// ------------------------------------------------------------------
// 1. 互斥锁 std::mutex
//    同一时刻只允许一个线程进入临界区，用 lock_guard 自动加解锁。
// ------------------------------------------------------------------
void demo_mutex() {
    std::cout << "===== 1. 互斥锁 std::mutex =====\n";

    std::mutex mtx;
    long long counter = 0;

    std::vector<std::thread> threads;
    threads.reserve(kThreads);
    for (int i = 0; i < kThreads; ++i) {
        threads.emplace_back([&mtx, &counter] {
            for (int j = 0; j < kIterations; ++j) {
                // lock_guard 在构造时加锁、析构时解锁，异常安全
                std::lock_guard<std::mutex> lock(mtx);
                ++counter;
            }
        });
    }
    for (auto& t : threads) {
        t.join();
    }

    std::cout << "  " << kThreads << " 个线程各累加 " << kIterations
              << " 次，结果 = " << counter
              << "（期望 " << static_cast<long long>(kThreads) * kIterations
              << "）\n\n";
}

// ------------------------------------------------------------------
// 2. 递归锁 std::recursive_mutex
//    同一线程在已持有锁的情况下可以再次加锁，必须成对解锁。
//    如果这里换成 std::mutex，递归调用会直接死锁。
// ------------------------------------------------------------------
void recursive_accumulate(std::recursive_mutex& mtx, int depth, int& result) {
    std::lock_guard<std::recursive_mutex> lock(mtx);
    ++result;
    if (depth > 0) {
        // 同一线程再次加锁：recursive_mutex 允许，普通 mutex 会死锁
        recursive_accumulate(mtx, depth - 1, result);
    }
}

void demo_recursive_mutex() {
    std::cout << "===== 2. 递归锁 std::recursive_mutex =====\n";

    std::recursive_mutex mtx;
    int result = 0;

    std::vector<std::thread> threads;
    threads.reserve(4);
    for (int i = 0; i < 4; ++i) {
        threads.emplace_back([&mtx, &result] {
            recursive_accumulate(mtx, 4, result); // 每层递归加锁一次
        });
    }
    for (auto& t : threads) {
        t.join();
    }

    std::cout << "  4 个线程各自递归 5 层（每层加锁一次），结果 = " << result
              << "（期望 20）\n\n";
}

// ------------------------------------------------------------------
// 3. 读写锁 std::shared_mutex
//    多个读者可同时持有共享锁（shared_lock），
//    写者持有独占锁（unique_lock）时其他读写者都会被阻塞。
// ------------------------------------------------------------------
void demo_shared_mutex() {
    std::cout << "===== 3. 读写锁 std::shared_mutex =====\n";

    std::shared_mutex rw_mtx;
    int payload = 0;

    constexpr int kReaders = 3;
    std::vector<std::thread> threads;
    threads.reserve(kReaders + 1);

    // 读者：共享锁，多个读者可以并发读取
    for (int i = 0; i < kReaders; ++i) {
        threads.emplace_back([&rw_mtx, &payload, i] {
            for (int j = 0; j < 3; ++j) {
                {
                    std::shared_lock<std::shared_mutex> lock(rw_mtx);
                    std::cout << "  读者 " << i << " 读取 payload = " << payload
                              << "\n";
                }
                std::this_thread::sleep_for(std::chrono::milliseconds(10));
            }
        });
    }

    // 写者：独占锁，同一时刻只允许一个写者
    threads.emplace_back([&rw_mtx, &payload] {
        for (int v = 1; v <= 3; ++v) {
            {
                std::unique_lock<std::shared_mutex> lock(rw_mtx);
                payload = v;
                std::cout << "  写者 写入 payload = " << payload << "\n";
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(15));
        }
    });

    for (auto& t : threads) {
        t.join();
    }

    std::cout << "  读写完成，最终 payload = " << payload << "\n\n";
}

// ------------------------------------------------------------------
// 4. 自旋锁 SpinLock
//    用 std::atomic_flag 实现：拿不到锁时忙等待（不睡眠），
//    适合临界区极短、线程数不多的场景。
// ------------------------------------------------------------------
class SpinLock {
public:
    SpinLock() = default;
    SpinLock(const SpinLock&) = delete;
    SpinLock& operator=(const SpinLock&) = delete;

    void lock() {
        // test_and_set 返回 true 表示已被别人持有，自旋重试
        while (flag_.test_and_set(std::memory_order_acquire)) {
        }
    }

    void unlock() {
        flag_.clear(std::memory_order_release);
    }

private:
    std::atomic_flag flag_ = ATOMIC_FLAG_INIT;
};

void demo_spinlock() {
    std::cout << "===== 4. 自旋锁 SpinLock =====\n";

    SpinLock spin_lock;
    long long counter = 0;

    std::vector<std::thread> threads;
    threads.reserve(kThreads);
    for (int i = 0; i < kThreads; ++i) {
        threads.emplace_back([&spin_lock, &counter] {
            for (int j = 0; j < kIterations; ++j) {
                // SpinLock 满足 BasicLockable，可以直接配合 lock_guard 使用
                std::lock_guard<SpinLock> lock(spin_lock);
                ++counter;
            }
        });
    }
    for (auto& t : threads) {
        t.join();
    }

    std::cout << "  " << kThreads << " 个线程各累加 " << kIterations
              << " 次，结果 = " << counter
              << "（期望 " << static_cast<long long>(kThreads) * kIterations
              << "）\n";
}

} // namespace

int main() {
    demo_mutex();
    demo_recursive_mutex();
    demo_shared_mutex();
    demo_spinlock();
    return 0;
}
