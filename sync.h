// Our own lock and semaphore (no std::mutex)
#pragma once
#include <atomic>
#include <thread>

// Lock made with the hardware instruction "test and set"
class SpinLock {
    std::atomic_flag flag = ATOMIC_FLAG_INIT;
public:
    void lock() {
        while (flag.test_and_set())      // already locked? keep trying
            std::this_thread::yield();   // let another thread run
    }
    void unlock() { flag.clear(); }
};

// Counting semaphore built using our SpinLock
class Semaphore {
    int value;
    SpinLock guard;
public:
    Semaphore(int v) : value(v) {}

    void wait() {                        // P operation
        while (true) {
            guard.lock();
            if (value > 0) {
                value--;
                guard.unlock();
                return;
            }
            guard.unlock();
            std::this_thread::yield();
        }
    }
    void signal() {                      // V operation
        guard.lock();
        value++;
        guard.unlock();
    }
};
