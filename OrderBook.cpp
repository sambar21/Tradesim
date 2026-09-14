#include "OrderBook.h"
#include <algorithm>

OrderBook::OrderBook() {}

void OrderBook::add_order(const Order& order) {
    active_order_ids.insert(order.id);
    if (order.type == BUY) {
        buy_heap.push(order);
    } else {
        sell_heap.push(order);
    }
}

bool OrderBook::cancel_order(int order_id) {
    auto active = active_order_ids.find(order_id);
    if (active == active_order_ids.end()) return false;
    active_order_ids.erase(active);
    cancelled_order_ids.insert(order_id);
    return true;
}

std::vector<std::pair<Order, Order>> OrderBook::match_orders(Order& incoming, int current_time) {
    std::vector<std::pair<Order, Order>> trades;
    auto append_trade = [](const Order& buy, const Order& sell, void* context) {
        auto* output = static_cast<std::vector<std::pair<Order, Order>>*>(context);
        output->emplace_back(buy, sell);
    };
    match_orders_direct(incoming, current_time, append_trade, &trades);
    return trades;
}

void OrderBook::match_orders_direct(Order& incoming, int current_time,
                                    MatchCallback callback, void* context) {
    
    // Temporarily blocked orders for same-client handling
    std::vector<Order> blocked;
    
    auto restore_blocked = [&]() {
        for (auto& o : blocked) {
            active_order_ids.insert(o.id);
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
            purge_invalid_tops(current_time);
            if (sell_heap.empty()) break;
            
            Order top = sell_heap.top();
            if (incoming.price < top.price) break; 
            
            if (incoming.client_name == top.client_name) {
                sell_heap.pop();
                active_order_ids.erase(top.id);
                blocked.push_back(top);
                continue; 
            }
            
            // Execute trade
            sell_heap.pop();
            active_order_ids.erase(top.id);
            int qty = std::min(incoming.quantity, top.quantity);
            int match_price = (incoming.id < top.id) ? incoming.price : top.price;
            
            record_trade_price(match_price);
            
            Order buy_part = incoming;
            buy_part.quantity = qty;
            Order sell_part = top;
            sell_part.quantity = qty;
            
            callback(buy_part, sell_part, context);
            
            incoming.quantity -= qty;
            top.quantity -= qty;
            
            if (top.quantity > 0) {
                sell_heap.push(top);
                active_order_ids.insert(top.id);
            }
        }
        restore_blocked();
        
    } else { 
        while (incoming.quantity > 0) {
            purge_invalid_tops(current_time);
            if (buy_heap.empty()) break;
            
            Order top = buy_heap.top();
            if (top.price < incoming.price) break; 
            
            if (incoming.client_name == top.client_name) {
                buy_heap.pop();
                active_order_ids.erase(top.id);
                blocked.push_back(top);
                continue; 
            }
            
            // Execute trade
            buy_heap.pop();
            active_order_ids.erase(top.id);
            int qty = std::min(incoming.quantity, top.quantity);
            int match_price = (incoming.id < top.id) ? incoming.price : top.price;
            
            record_trade_price(match_price);
            
            Order buy_part = top;
            buy_part.quantity = qty;
            Order sell_part = incoming;
            sell_part.quantity = qty;
            
            callback(buy_part, sell_part, context);
            
            incoming.quantity -= qty;
            top.quantity -= qty;
            
            if (top.quantity > 0) {
                buy_heap.push(top);
                active_order_ids.insert(top.id);
            }
        }
        restore_blocked();
    }
    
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
        active_order_ids.erase(top_buy.id);
        active_order_ids.erase(top_sell.id);
        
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
            active_order_ids.insert(top_buy.id);
        }
        if (top_sell.quantity > 0) {
            sell_heap.push(top_sell);
            active_order_ids.insert(top_sell.id);
        }
    }
    
    return trades;
}

void OrderBook::purge_expired_tops(int current_time) {
    while (!buy_heap.empty() && buy_heap.top().is_expired(current_time)) {
        active_order_ids.erase(buy_heap.top().id);
        buy_heap.pop();
    }
    while (!sell_heap.empty() && sell_heap.top().is_expired(current_time)) {
        active_order_ids.erase(sell_heap.top().id);
        sell_heap.pop();
    }
}

void OrderBook::purge_invalid_tops(int current_time) {
    purge_expired_tops(current_time);
    while (!buy_heap.empty() && cancelled_order_ids.count(buy_heap.top().id) != 0) {
        cancelled_order_ids.erase(buy_heap.top().id);
        buy_heap.pop();
        purge_expired_tops(current_time);
    }
    while (!sell_heap.empty() && cancelled_order_ids.count(sell_heap.top().id) != 0) {
        cancelled_order_ids.erase(sell_heap.top().id);
        sell_heap.pop();
        purge_expired_tops(current_time);
    }
}

bool OrderBook::has_buy_orders(int current_time) {
    purge_invalid_tops(current_time);
    return !buy_heap.empty();
}

bool OrderBook::has_sell_orders(int current_time) {
    purge_invalid_tops(current_time);
    return !sell_heap.empty();
}

int OrderBook::highest_buy(int current_time) {
    purge_invalid_tops(current_time);
    return buy_heap.empty() ? -1 : buy_heap.top().price;
}

int OrderBook::lowest_sell(int current_time) {
    purge_invalid_tops(current_time);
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
