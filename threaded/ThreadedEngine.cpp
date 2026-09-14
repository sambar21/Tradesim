#include "ThreadedEngine.h"
#include <algorithm>
#include <functional>
#include <stdexcept>

namespace {
struct ThreadedFillSink {
    std::vector<ThreadedFill>* fills;
    const std::string* symbol;
};

void collect_threaded_fill(const Order& buy, const Order& sell, void* context) {
    auto* sink = static_cast<ThreadedFillSink*>(context);
    const int quantity = std::min(buy.quantity, sell.quantity);
    sink->fills->push_back({std::max(buy.id, sell.id), buy.id, sell.id, quantity,
                            buy.id < sell.id ? buy.price : sell.price,
                            *sink->symbol});
}
}

ThreadedEngine::ThreadedEngine(std::size_t worker_count, std::size_t queue_capacity) {
    if (worker_count == 0 || queue_capacity == 0) {
        throw std::invalid_argument("worker count and queue capacity must be positive");
    }
    workers_.reserve(worker_count);
    for (std::size_t i = 0; i < worker_count; ++i) {
        workers_.push_back(std::unique_ptr<Worker>(new Worker(queue_capacity)));
    }
}

ThreadedEngine::~ThreadedEngine() {
    stop_workers();
}

std::size_t ThreadedEngine::route(const std::string& symbol) const {
    return std::hash<std::string>{}(symbol) % workers_.size();
}

void ThreadedEngine::consume(Worker& worker) {
    Order incoming;
    while (worker.queue.pop(incoming)) {
        Order copy = incoming;
        ThreadedFillSink sink{&worker.fills, &incoming.symbol};
        worker.books[incoming.symbol].match_orders_direct(
            copy, incoming.timestamp, collect_threaded_fill, &sink);
        if (copy.quantity > 0 && !copy.is_ioc()) {
            worker.books[incoming.symbol].add_order(copy);
        }
    }
}

void ThreadedEngine::stop_workers() {
    for (auto& worker : workers_) {
        worker->queue.close();
    }
    for (auto& worker : workers_) {
        if (worker->thread.joinable()) worker->thread.join();
    }
}

ThreadedResult ThreadedEngine::run(const std::vector<Order>& orders) {
    for (auto& worker : workers_) {
        worker->fills.clear();
    }
    for (auto& worker : workers_) {
        worker->thread = std::thread(&ThreadedEngine::consume, this, std::ref(*worker));
    }
    for (const Order& order : orders) {
        const std::size_t worker_index = route(order.symbol);
        if (!workers_[worker_index]->queue.push(order)) {
            throw std::runtime_error("worker queue closed before dispatch completed");
        }
    }
    stop_workers();

    std::vector<ThreadedFill> fills;
    for (const auto& worker : workers_) {
        fills.insert(fills.end(), worker->fills.begin(), worker->fills.end());
    }

    std::stable_sort(fills.begin(), fills.end(), [](const ThreadedFill& left, const ThreadedFill& right) {
        if (left.incoming_order_id != right.incoming_order_id) {
            return left.incoming_order_id < right.incoming_order_id;
        }
        return false;
    });

    ThreadedResult result;
    result.orders_processed = static_cast<long long>(orders.size());
    result.fills = fills;
    result.trades = static_cast<long long>(fills.size());
    for (const ThreadedFill& fill : fills) {
        result.shares += fill.quantity;
        result.notional += static_cast<long long>(fill.price) * fill.quantity;
    }
    return result;
}
