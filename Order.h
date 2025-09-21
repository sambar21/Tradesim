#ifndef ORDER_H
#define ORDER_H

#include <string>

enum OrderType { BUY, SELL };

struct Order {
    int timestamp;
    std::string client_name;
    OrderType type;
    std::string symbol;
    int price;
    int quantity;
    int duration;
    int id;
    
    Order() = default;
    Order(int ts, const std::string& client, OrderType t, const std::string& sym,
          int p, int q, int dur, int order_id)
        : timestamp(ts), client_name(client), type(t), symbol(sym),
          price(p), quantity(q), duration(dur), id(order_id) {}
    
    bool is_expired(int current_time) const {
        if (duration == -1) return false; // Never expires
        if (duration == 0) return false;  // IOC orders handled separately
        return current_time >= timestamp + duration;
    }
    
    bool is_ioc() const {
        return duration == 0;
    }
};

// Comparators for priority queues
struct BuyOrderComparator {
    bool operator()(const Order& a, const Order& b) const {
        if (a.price != b.price) return a.price < b.price; // Max heap by price
        return a.id > b.id; // Min heap by ID for ties
    }
};

struct SellOrderComparator {
    bool operator()(const Order& a, const Order& b) const {
        if (a.price != b.price) return a.price > b.price; // Min heap by price
        return a.id > b.id; // Min heap by ID for ties
    }
};

#endif