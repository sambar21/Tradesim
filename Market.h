#ifndef MARKET_H
#define MARKET_H

#include "OrderBook.h"
#include <unordered_map>
#include <vector>
#include <string>
#include <iostream>

using std::vector;
using std::string;
using std::cout;
using std::unordered_map;

struct ClientInfo {
    int total_bought = 0;
    int total_sold = 0;
    int net_transfer = 0;
};

class Market {
private:
    unordered_map<string, OrderBook> books;
    unordered_map<string, ClientInfo> clients;
    
    int current_time;
    int commission_total;
    int money_transferred;
    int total_trades;
    int total_shares;
    
    bool verbose_enabled;
    bool median_enabled;
    bool midpoint_enabled;
    bool transfers_enabled;
    vector<string> ttt_symbols;
    
    unordered_map<string, vector<TTTEvent>> ttt_sells;
    unordered_map<string, vector<TTTEvent>> ttt_buys;
    
    unordered_map<string, vector<std::pair<int, int>>> trade_history;
    
public:
    Market();
    
    void process_order(const Order& order);
    void update_timestamp(int new_time);
    
    void execute_trade(Order& buy, Order& sell);
    
    void print_median(int current_time) const;
    void print_midpoint(int current_time) const;
    void print_transfers() const;
    void print_ttt() const;
    void print_end_of_day() const;
    
    void enable_verbose();
    void enable_median();
    void enable_midpoint();
    void enable_transfers();
    void enable_ttt(const vector<string>& symbols);
    
    bool is_median_enabled() const;
    bool is_midpoint_enabled() const;
    
    void finalize();
    
    
    void record_ttt_event(const string& symbol, int timestamp, int price, OrderType type, int id);
};

#endif