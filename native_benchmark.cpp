#include "Market.h"
#include "threaded/ThreadedEngine.h"
#include <algorithm>
#include <chrono>
#include <cstdint>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

std::vector<Order> load_orders() {
    std::vector<Order> orders;
    std::string line;
    int order_id = 0;
    while (std::getline(std::cin, line)) {
        if (line.empty()) continue;
        std::istringstream input(line);
        int timestamp;
        std::string client;
        std::string side;
        std::string symbol;
        std::string price_text;
        std::string quantity_text;
        int duration;
        if (!(input >> timestamp >> client >> side >> symbol >> price_text
              >> quantity_text >> duration)) {
            throw std::runtime_error("malformed benchmark input: " + line);
        }
        if ((side != "BUY" && side != "SELL") || price_text.size() < 2 ||
            quantity_text.size() < 2 || price_text[0] != '$' || quantity_text[0] != '#') {
            throw std::runtime_error("invalid benchmark input: " + line);
        }
        const int price = std::stoi(price_text.substr(1));
        const int quantity = std::stoi(quantity_text.substr(1));
        if (price <= 0 || quantity <= 0) {
            throw std::runtime_error("non-positive benchmark order: " + line);
        }
        orders.emplace_back(timestamp, client, side == "BUY" ? BUY : SELL,
                            symbol, price, quantity, duration, order_id++);
    }
    return orders;
}

std::uint64_t add_digest(std::uint64_t digest, std::int64_t value) {
    for (int shift = 0; shift < 64; shift += 8) {
        digest ^= static_cast<std::uint8_t>((value >> shift) & 0xff);
        digest *= 1099511628211ULL;
    }
    return digest;
}

std::uint64_t digest_fills(const std::vector<FillEvent>& fills) {
    std::uint64_t digest = 1469598103934665603ULL;
    for (const auto& fill : fills) {
        digest = add_digest(digest, fill.incoming_order_id);
        digest = add_digest(digest, fill.buy_order_id);
        digest = add_digest(digest, fill.sell_order_id);
        digest = add_digest(digest, fill.quantity);
        digest = add_digest(digest, fill.price);
        for (unsigned char character : fill.symbol) {
            digest = add_digest(digest, character);
        }
    }
    return digest;
}

std::uint64_t digest_threaded(const std::vector<ThreadedFill>& fills) {
    std::uint64_t digest = 1469598103934665603ULL;
    for (const auto& fill : fills) {
        digest = add_digest(digest, fill.incoming_order_id);
        digest = add_digest(digest, fill.buy_order_id);
        digest = add_digest(digest, fill.sell_order_id);
        digest = add_digest(digest, fill.quantity);
        digest = add_digest(digest, fill.price);
        for (unsigned char character : fill.symbol) {
            digest = add_digest(digest, character);
        }
    }
    return digest;
}

struct Config {
    std::string mode = "reference";
    int workers = 4;
    std::size_t queue_capacity = 65536;
    int warmups = 1;
    int repeats = 3;
};

Config parse_args(int argc, char* argv[]) {
    Config config;
    for (int index = 1; index < argc; ++index) {
        const std::string argument = argv[index];
        if (argument == "--mode" && index + 1 < argc) {
            config.mode = argv[++index];
        } else if (argument == "--workers" && index + 1 < argc) {
            config.workers = std::stoi(argv[++index]);
        } else if (argument == "--queue-capacity" && index + 1 < argc) {
            config.queue_capacity = static_cast<std::size_t>(std::stoull(argv[++index]));
        } else if (argument == "--warmups" && index + 1 < argc) {
            config.warmups = std::stoi(argv[++index]);
        } else if (argument == "--repeats" && index + 1 < argc) {
            config.repeats = std::stoi(argv[++index]);
        } else {
            throw std::runtime_error("unknown or incomplete benchmark option: " + argument);
        }
    }
    if (config.mode != "reference" && config.mode != "threaded") {
        throw std::runtime_error("mode must be reference or threaded");
    }
    if (config.workers <= 0 || config.warmups < 0 || config.repeats <= 0 ||
        config.queue_capacity == 0) {
        throw std::runtime_error("benchmark counts and capacities must be valid");
    }
    return config;
}

double median(std::vector<double> values) {
    std::sort(values.begin(), values.end());
    const std::size_t middle = values.size() / 2;
    if (values.size() % 2 != 0) return values[middle];
    return (values[middle - 1] + values[middle]) / 2.0;
}

}

int main(int argc, char* argv[]) {
    try {
        const Config config = parse_args(argc, argv);
        const std::vector<Order> orders = load_orders();
        std::vector<double> throughput;
        std::uint64_t expected_digest = 0;
        long long trades = 0;

        auto run_once = [&]() {
            const auto started = std::chrono::steady_clock::now();
            std::uint64_t digest;
            if (config.mode == "reference") {
                Market market;
                for (const Order& order : orders) market.process_order(order);
                digest = digest_fills(market.fills());
                trades = static_cast<long long>(market.fills().size());
            } else {
                ThreadedEngine engine(static_cast<std::size_t>(config.workers),
                                      config.queue_capacity);
                const ThreadedResult result = engine.run(orders);
                digest = digest_threaded(result.fills);
                trades = result.trades;
            }
            const auto finished = std::chrono::steady_clock::now();
            const double seconds = std::chrono::duration<double>(finished - started).count();
            if (expected_digest == 0) expected_digest = digest;
            if (expected_digest != digest) {
                throw std::runtime_error("fill digest changed between benchmark repetitions");
            }
            return static_cast<double>(orders.size()) / seconds;
        };

        for (int index = 0; index < config.warmups; ++index) run_once();
        for (int index = 0; index < config.repeats; ++index) throughput.push_back(run_once());

        std::cout << std::fixed << std::setprecision(3);
        std::cout << "{\"mode\":\"" << config.mode
                  << "\",\"orders\":" << orders.size()
                  << ",\"workers\":" << config.workers
                  << ",\"median_orders_per_second\":" << median(throughput)
                  << ",\"trades\":" << trades
                  << ",\"fill_digest\":\"" << std::hex << expected_digest
                  << "\"}\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "Native benchmark failed: " << error.what() << '\n';
        return 1;
    }
}
