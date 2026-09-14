#ifndef TRADESIM_THREADED_ENGINE_H
#define TRADESIM_THREADED_ENGINE_H

#include "../OrderBook.h"
#include "SpscOrderQueue.h"
#include <cstddef>
#include <memory>
#include <string>
#include <thread>
#include <unordered_map>
#include <vector>

struct ThreadedFill {
    int incoming_order_id;
    int buy_order_id;
    int sell_order_id;
    int quantity;
    int price;
    std::string symbol;
};

struct ThreadedResult {
    long long orders_processed = 0;
    long long trades = 0;
    long long shares = 0;
    long long notional = 0;
    std::vector<ThreadedFill> fills;
};

class ThreadedEngine {
public:
    ThreadedEngine(std::size_t worker_count, std::size_t queue_capacity);
    ~ThreadedEngine();

    ThreadedResult run(const std::vector<Order>& orders);

private:
    struct Worker {
        explicit Worker(std::size_t capacity) : queue(capacity) {}
        SpscOrderQueue queue;
        std::unordered_map<std::string, OrderBook> books;
        std::vector<ThreadedFill> fills;
        std::thread thread;
    };

    std::vector<std::unique_ptr<Worker>> workers_;
    std::size_t route(const std::string& symbol) const;
    void consume(Worker& worker);
    void stop_workers();
};

#endif
