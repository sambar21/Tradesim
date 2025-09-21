#include "OrderBook.h"
#include <algorithm>

OrderBook::OrderBook() {}

void OrderBook::add_order(const Order& order) {
    if (order.type == BUY) {
        buy_heap.push(order);
    } else {
        sell_heap.push(order);
    }
}

std::vector<std::pair<Order, Order>> OrderBook::match_orders(Order& incoming, int current_time) {
    std::vector<std::pair<Order, Order>> trades;
    
    // Temporarily blocked orders for same-client handling
    std::vector<Order> blocked;
    
    auto restore_blocked = [&]() {
        for (auto& o : blocked) {
            if (o.type == BUY) {
                buy_heap.push(o);
            } else {
                sell_heap.push(o);
            }
        }
        blocked.clear();
    };
    
    if (incoming.type == BUY) {
        // Incoming buy order tries to match against sell orders
        while (incoming.quantity > 0) {
            purge_expired_tops(current_time);
            if (sell_heap.empty()) break;
            
            Order top = sell_heap.top();
            if (incoming.price < top.price) break; 
            
            if (incoming.client_name == top.client_name) {
                sell_heap.pop();
                blocked.push_back(top);
                continue; 
            }
            
            // Execute trade
            sell_heap.pop();
            int qty = std::min(incoming.quantity, top.quantity);
            int match_price = (incoming.id < top.id) ? incoming.price : top.price;
            
            record_trade_price(match_price);
            
            Order buy_part = incoming;
            buy_part.quantity = qty;
            Order sell_part = top;
            sell_part.quantity = qty;
            
            trades.emplace_back(buy_part, sell_part);
            
            incoming.quantity -= qty;
            top.quantity -= qty;
            
            if (top.quantity > 0) {
                sell_heap.push(top);
            }
        }
        restore_blocked();
        
    } else { 
        while (incoming.quantity > 0) {
            purge_expired_tops(current_time);
            if (buy_heap.empty()) break;
            
            Order top = buy_heap.top();
            if (top.price < incoming.price) break; 
            
            if (incoming.client_name == top.client_name) {
                buy_heap.pop();
                blocked.push_back(top);
                continue; 
            }
            
            // Execute trade
            buy_heap.pop();
            int qty = std::min(incoming.quantity, top.quantity);
            int match_price = (incoming.id < top.id) ? incoming.price : top.price;
            
            record_trade_price(match_price);
            
            Order buy_part = top;
            buy_part.quantity = qty;
            Order sell_part = incoming;
            sell_part.quantity = qty;
            
            trades.emplace_back(buy_part, sell_part);
            
            incoming.quantity -= qty;
            top.quantity -= qty;
            
            if (top.quantity > 0) {
                buy_heap.push(top);
            }
        }
        restore_blocked();
    }
    
    return trades;
}

std::vector<std::pair<Order, Order>> OrderBook::match_resting() {
    std::vector<std::pair<Order, Order>> trades;
    
    while (!buy_heap.empty() && !sell_heap.empty()) {
        Order top_buy = buy_heap.top();
        Order top_sell = sell_heap.top();
        
        // Price not crossable
        if (top_buy.price < top_sell.price) break;
        
        // Same client  stop matching 
        if (top_buy.client_name == top_sell.client_name) break;
        
        buy_heap.pop();
        sell_heap.pop();
        
        int qty = std::min(top_buy.quantity, top_sell.quantity);
        int match_price = (top_buy.id < top_sell.id) ? top_buy.price : top_sell.price;
        
        record_trade_price(match_price);
        
        Order buy_part = top_buy;
        buy_part.quantity = qty;
        Order sell_part = top_sell;
        sell_part.quantity = qty;
        
        trades.emplace_back(buy_part, sell_part);
        
        top_buy.quantity -= qty;
        top_sell.quantity -= qty;
        
        if (top_buy.quantity > 0) {
            buy_heap.push(top_buy);
        }
        if (top_sell.quantity > 0) {
            sell_heap.push(top_sell);
        }
    }
    
    return trades;
}

void OrderBook::purge_expired_tops(int current_time) {
    while (!buy_heap.empty() && buy_heap.top().is_expired(current_time)) {
        buy_heap.pop();
    }
    while (!sell_heap.empty() && sell_heap.top().is_expired(current_time)) {
        sell_heap.pop();
    }
}

bool OrderBook::has_buy_orders(int current_time) {
    purge_expired_tops(current_time);
    return !buy_heap.empty();
}

bool OrderBook::has_sell_orders(int current_time) {
    purge_expired_tops(current_time);
    return !sell_heap.empty();
}

int OrderBook::highest_buy(int current_time) {
    purge_expired_tops(current_time);
    return buy_heap.empty() ? -1 : buy_heap.top().price;
}

int OrderBook::lowest_sell(int current_time) {
    purge_expired_tops(current_time);
    return sell_heap.empty() ? -1 : sell_heap.top().price;
}

void OrderBook::record_trade_price(int price) {
    if (low.empty() || price <= low.top()) {
        low.push(price);
    } else {
        high.push(price);
    }
    
    // Rebalance heaps
    if (low.size() > high.size() + 1) {
        high.push(low.top());
        low.pop();
    } else if (high.size() > low.size()) {
        low.push(high.top());
        high.pop();
    }
}

int OrderBook::current_median() const {
    if (low.empty()) return -1;
    if (low.size() == high.size()) {
        return (low.top() + high.top()) / 2;
    }
    return low.top();
}

bool OrderBook::has_median() const {
    return !low.empty();
}