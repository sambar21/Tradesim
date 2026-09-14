#ifndef MARKET_H
#define MARKET_H

#include "OrderBook.h"
#include <unordered_map>
#include <vector>
#include <string>
#include <cstdint>
#include <iostream>

using std::vector;
using std::string;
using std::cout;
using std::unordered_map;

struct ClientInfo {
    long long total_bought = 0;
    long long total_sold = 0;
    long long net_transfer = 0;
    long long cash = 0;
    unordered_map<string, long long> positions;
};

struct PnlEvent {
    long long fill_id;
    string client;
    string symbol;
    int mark_price;
    long long position;
    long long cash;
    long long mark_to_market_pnl;
};

struct FillEvent {
    int incoming_order_id;
    int buy_order_id;
    int sell_order_id;
    string symbol;
    int quantity;
    int price;
};

class Market {
private:
    unordered_map<string, OrderBook> books;
    unordered_map<string, ClientInfo> clients;
    
    int current_time;
    long long commission_total;
    long long money_transferred;
    long long total_trades;
    long long total_shares;
    long long position_limit;
    long long notional_limit;
    long long risk_rejections;
    unordered_map<string, long long> rejection_counts;
    unordered_map<string, int> mark_prices;
    vector<PnlEvent> pnl_events;
    vector<FillEvent> fill_events;
    
    bool verbose_enabled;
    bool median_enabled;
    bool midpoint_enabled;
    bool transfers_enabled;
    vector<string> ttt_symbols;

    bool latency_enabled;
    string latency_output;
    vector<std::pair<int, std::int64_t>> order_latencies;
    bool risk_report_enabled;
    bool pnl_enabled;
    bool verification_enabled;
    string pnl_output;
    bool fills_enabled;
    string fills_output;
    long long next_fill_id;
    
    unordered_map<string, vector<TTTEvent>> ttt_sells;
    unordered_map<string, vector<TTTEvent>> ttt_buys;
    
    unordered_map<string, vector<std::pair<int, int>>> trade_history;
    
public:
    Market();
    
    void process_order(const Order& order);
    bool cancel_order(int order_id);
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

    void enable_latency(const string& output_path);
    void write_latency_csv() const;
    void set_position_limit(long long limit);
    void set_notional_limit(long long limit);
    void enable_risk_report();
    void enable_pnl_csv(const string& output_path);
    void write_pnl_csv() const;
    void enable_fills_csv(const string& output_path);
    void write_fills_csv() const;
    const vector<FillEvent>& fills() const;
    void enable_verification();
    
    
    void record_ttt_event(const string& symbol, int timestamp, int price, OrderType type, int id);

private:
    void record_risk_rejection(const string& reason);
    long long mark_to_market(const ClientInfo& client, const string& symbol) const;
    void record_pnl_event(const string& client, const string& symbol);
    void verify_invariants() const;
};

#endif
