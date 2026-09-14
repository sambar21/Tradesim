#ifndef TRADESIM_SPSC_ORDER_QUEUE_H
#define TRADESIM_SPSC_ORDER_QUEUE_H

#include "../Order.h"
#include <atomic>
#include <cstddef>
#include <thread>
#include <vector>

class SpscOrderQueue {
public:
    explicit SpscOrderQueue(std::size_t capacity)
        : buffer_(capacity), capacity_(capacity), read_index_(0),
          write_index_(0), closed_(false) {}

    bool push(const Order& order) {
        for (;;) {
            if (closed_.load(std::memory_order_acquire)) return false;
            const std::size_t write = write_index_.load(std::memory_order_relaxed);
            const std::size_t read = read_index_.load(std::memory_order_acquire);
            if (write - read < capacity_) {
                buffer_[write % capacity_] = order;
                write_index_.store(write + 1, std::memory_order_release);
                return true;
            }
            std::this_thread::yield();
        }
    }

    bool pop(Order& order) {
        for (;;) {
            const std::size_t read = read_index_.load(std::memory_order_relaxed);
            const std::size_t write = write_index_.load(std::memory_order_acquire);
            if (read < write) {
                order = buffer_[read % capacity_];
                read_index_.store(read + 1, std::memory_order_release);
                return true;
            }
            if (closed_.load(std::memory_order_acquire)) return false;
            std::this_thread::yield();
        }
    }

    void close() {
        closed_.store(true, std::memory_order_release);
    }

private:
    std::vector<Order> buffer_;
    const std::size_t capacity_;
    std::atomic<std::size_t> read_index_;
    std::atomic<std::size_t> write_index_;
    std::atomic<bool> closed_;
};

#endif
