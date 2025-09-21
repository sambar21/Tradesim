#ifndef ORDERBOOK_H
#define ORDERBOOK_H

#include "Order.h"
#include <queue>
#include <vector>

struct TTTEvent {
    int ts;
    int price;
    int id;
};

class OrderBook {
private:
    std::priority_queue<Order, std::vector<Order>, BuyOrderComparator> buy_heap;
    std::priority_queue<Order, std::vector<Order>, SellOrderComparator> sell_heap;
    
    std::priority_queue<int> low;  
    std::priority_queue<int, std::vector<int>, std::greater<int>> high; 
    
public:
    OrderBook();
    
    void add_order(const Order& order);
    
    std::vector<std::pair<Order, Order>> match_orders(Order& incoming, int current_time);
    
    std::vector<std::pair<Order, Order>> match_resting();
    
    void purge_expired_tops(int current_time);
    
    bool has_buy_orders(int current_time);
    bool has_sell_orders(int current_time);
    
   
    int highest_buy(int current_time);
    int lowest_sell(int current_time);
    
    
    void record_trade_price(int price);
    int current_median() const;
    bool has_median() const;
};

#endif