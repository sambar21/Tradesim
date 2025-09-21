#include "Market.h"
#include <algorithm>
#include <climits>

Market::Market()
    : current_time(0), commission_total(0), money_transferred(0),
      total_trades(0), total_shares(0), verbose_enabled(false),
      median_enabled(false), midpoint_enabled(false), transfers_enabled(false) {}

void Market::process_order(const Order& order) {
    // Initialize client if not exists
    if (clients.find(order.client_name) == clients.end()) {
        clients[order.client_name] = ClientInfo{};
    }
    
    // Initialize order book if not exists
    if (books.find(order.symbol) == books.end()) {
        books[order.symbol] = OrderBook();
    }
    
    // Record TTT event if needed
    if (std::find(ttt_symbols.begin(), ttt_symbols.end(), order.symbol) != ttt_symbols.end()) {
        record_ttt_event(order.symbol, order.timestamp, order.price, order.type, order.id);
    }
    
    Order copy = order;
    
    std::vector<std::pair<Order, Order>> matches = books[order.symbol].match_orders(copy, order.timestamp);
    
    // Execute all trades
    for (auto& pair : matches) {
        Order buy = (pair.first.type == BUY) ? pair.first : pair.second;
        Order sell = (pair.first.type == SELL) ? pair.first : pair.second;
        execute_trade(buy, sell);
    }
    
    // If order not completely filled and not IOC  add to book
    if (copy.quantity > 0 && !copy.is_ioc()) {
        books[copy.symbol].add_order(copy);
    }
}

void Market::update_timestamp(int new_time) {
    // Print median and midpoint if enabled
    if (median_enabled) {
        print_median(current_time);
    }
    if (midpoint_enabled) {
        print_midpoint(current_time);
    }
    
    current_time = new_time;
    
    
}

void Market::execute_trade(Order& buy, Order& sell) {
    int quantity = std::min(buy.quantity, sell.quantity);
    int match_price = (buy.id < sell.id) ? buy.price : sell.price;
    
    // Calculate commissions 
    int buyer_fee = (match_price * quantity) / 100;
    int seller_fee = (match_price * quantity) / 100;
    
    // Update client statistics
    clients[buy.client_name].total_bought += quantity;
    clients[buy.client_name].net_transfer -= (match_price * quantity);
    
    clients[sell.client_name].total_sold += quantity;
    clients[sell.client_name].net_transfer += (match_price * quantity);
    
    // Update market statistics
    commission_total += buyer_fee + seller_fee;
    money_transferred += match_price * quantity;
    total_trades++;
    total_shares += quantity;
    
    // Update order quantities
    buy.quantity -= quantity;
    sell.quantity -= quantity;
    
    // Verbose output
    if (verbose_enabled) {
        cout << buy.client_name << " purchased " << quantity << " shares of "
             << buy.symbol << " from " << sell.client_name
             << " for $" << match_price << "/share\n";
    }
}

void Market::print_median(int current_time) const {
    std::vector<std::string> symbols;
    for (const auto& kv : books) {
        if (kv.second.has_median()) {
            symbols.push_back(kv.first);
        }
    }
    std::sort(symbols.begin(), symbols.end());
    
    for (const auto& sym : symbols) {
        int med = books.at(sym).current_median();
        cout << "Median match price of " << sym
             << " at time " << current_time << " is $" << med << '\n';
    }
}

void Market::print_midpoint(int current_time) const {
    std::vector<std::string> symbols;
    for (const auto& kv : books) {
        symbols.push_back(kv.first);
    }
    std::sort(symbols.begin(), symbols.end());
    
    for (const auto& symbol : symbols) {
        const OrderBook& book = books.at(symbol);
        OrderBook& mutable_book = const_cast<OrderBook&>(book);
        
        if (mutable_book.has_buy_orders(current_time) && mutable_book.has_sell_orders(current_time)) {
            int midpoint = (mutable_book.highest_buy(current_time) + mutable_book.lowest_sell(current_time)) / 2;
            cout << "Midpoint of " << symbol << " at time "
                 << current_time << " is $" << midpoint << "\n";
        } else {
            cout << "Midpoint of " << symbol << " at time "
                 << current_time << " is undefined\n";
        }
    }
}

void Market::print_transfers() const {
    vector<string> client_names;
    for (const auto& it : clients) {
        client_names.push_back(it.first);
    }
    std::sort(client_names.begin(), client_names.end());
    
    for (const string& name : client_names) {
        const ClientInfo& info = clients.at(name);
        cout << name << " bought " << info.total_bought
             << " and sold " << info.total_sold
             << " for a net transfer of $" << info.net_transfer << "\n";
    }
}

void Market::print_ttt() const {
    for (const string& sym : ttt_symbols) {
        auto it_sells = ttt_sells.find(sym);
        auto it_buys = ttt_buys.find(sym);
        
        if (it_sells == ttt_sells.end() || it_buys == ttt_buys.end()) {
            cout << "Time travelers would buy " << sym
                 << " at time: -1 and sell it at time: -1\n";
            continue;
        }
        
        const auto& sells = it_sells->second;
        const auto& buys = it_buys->second;
        
        bool found = false;
        long best_profit = LONG_MIN;
        int best_sell_id = 0, best_buy_id = 0;
        int best_sell_ts = -1, best_buy_ts = -1;
        
        for (const auto& s : sells) {
            for (const auto& b : buys) {
                if (b.ts <= s.ts) continue; // Buy must be after sell
                
                long profit = (long)b.price - (long)s.price;
                
                if (!found ||
                    profit > best_profit ||
                    (profit == best_profit &&
                     (s.id < best_sell_id ||
                      (s.id == best_sell_id && b.id < best_buy_id)))) {
                    found = true;
                    best_profit = profit;
                    best_sell_id = s.id;
                    best_buy_id = b.id;
                    best_sell_ts = s.ts;
                    best_buy_ts = b.ts;
                }
            }
        }
        
        if (!found) {
            cout << "Time travelers would buy " << sym
                 << " at time: -1 and sell it at time: -1\n";
        } else {
            cout << "Time travelers would buy " << sym
                 << " at time: " << best_sell_ts
                 << " and sell it at time: " << best_buy_ts << "\n";
        }
    }
}

void Market::print_end_of_day() const {
    cout << "---End of Day---\n";
    cout << "Commission Earnings: $" << commission_total << "\n";
    cout << "Total Amount of Money Transferred: $" << money_transferred << "\n";
    cout << "Number of Completed Trades: " << total_trades << "\n";
    cout << "Number of Shares Traded: " << total_shares << "\n";
}

void Market::enable_verbose() { verbose_enabled = true; }
void Market::enable_median() { median_enabled = true; }
void Market::enable_midpoint() { midpoint_enabled = true; }
void Market::enable_transfers() { transfers_enabled = true; }
void Market::enable_ttt(const vector<string>& symbols) { ttt_symbols = symbols; }

bool Market::is_median_enabled() const { return median_enabled; }
bool Market::is_midpoint_enabled() const { return midpoint_enabled; }

void Market::finalize() {
    // Final median and midpoint output
    if (median_enabled) {
        print_median(current_time);
    }
    if (midpoint_enabled) {
        print_midpoint(current_time);
    }
    
    // Always print end of day
    print_end_of_day();
    
    // Optional outputs
    if (transfers_enabled) {
        print_transfers();
    }
    
    if (!ttt_symbols.empty()) {
        print_ttt();
    }
}

void Market::record_ttt_event(const string& symbol, int timestamp, int price, OrderType type, int id) {
    TTTEvent event;
    event.ts = timestamp;
    event.price = price;
    event.id = id;
    
    if (type == BUY) {
        ttt_buys[symbol].push_back(event);
    } else {
        ttt_sells[symbol].push_back(event);
    }
}