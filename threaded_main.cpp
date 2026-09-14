#include "threaded/ThreadedEngine.h"
#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

int main(int argc, char* argv[]) {
    std::size_t workers = 2;
    std::size_t queue_capacity = 4096;
    std::string fills_output;
    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        if (arg == "--workers" && i + 1 < argc) {
            workers = static_cast<std::size_t>(std::stoull(argv[++i]));
        } else if (arg == "--queue-capacity" && i + 1 < argc) {
            queue_capacity = static_cast<std::size_t>(std::stoull(argv[++i]));
        } else if (arg == "--fills-csv" && i + 1 < argc) {
            fills_output = argv[++i];
        } else {
            std::cerr << "Unknown or incomplete option: " << arg << '\n';
            return 1;
        }
    }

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
            std::cerr << "Malformed threaded input: " << line << '\n';
            return 1;
        }
        if ((side != "BUY" && side != "SELL") || price_text.size() < 2 ||
            quantity_text.size() < 2 || price_text[0] != '$' || quantity_text[0] != '#') {
            std::cerr << "Invalid threaded input: " << line << '\n';
            return 1;
        }
        const int price = std::stoi(price_text.substr(1));
        const int quantity = std::stoi(quantity_text.substr(1));
        if (price <= 0 || quantity <= 0) {
            std::cerr << "Non-positive threaded order: " << line << '\n';
            return 1;
        }
        orders.emplace_back(timestamp, client, side == "BUY" ? BUY : SELL,
                            symbol, price, quantity, duration, order_id++);
    }

    try {
        ThreadedEngine engine(workers, queue_capacity);
        const ThreadedResult result = engine.run(orders);
        std::cout << "Orders Processed: " << result.orders_processed << '\n';
        std::cout << "Number of Completed Trades: " << result.trades << '\n';
        std::cout << "Number of Shares Traded: " << result.shares << '\n';
        std::cout << "Total Amount of Money Transferred: " << result.notional << '\n';
        if (!fills_output.empty()) {
            std::ofstream output(fills_output);
            if (!output) {
                std::cerr << "Unable to open threaded fills output: " << fills_output << '\n';
                return 1;
            }
            output << "incoming_order_id,buy_order_id,sell_order_id,symbol,quantity,price\n";
            for (const ThreadedFill& fill : result.fills) {
                output << fill.incoming_order_id << ',' << fill.buy_order_id << ','
                       << fill.sell_order_id << ',' << fill.symbol << ','
                       << fill.quantity << ',' << fill.price << '\n';
            }
        }
    } catch (const std::exception& error) {
        std::cerr << "Threaded engine failed: " << error.what() << '\n';
        return 1;
    }
    return 0;
}
