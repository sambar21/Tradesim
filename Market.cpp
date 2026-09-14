#include "Market.h"
#include <algorithm>
#include <climits>
#include <chrono>
#include <cstdlib>
#include <fstream>
#include <stdexcept>

Market::Market()
    : current_time(0), commission_total(0), money_transferred(0),
      total_trades(0), total_shares(0), position_limit(0), notional_limit(0),
      risk_rejections(0), verbose_enabled(false), median_enabled(false),
      midpoint_enabled(false), transfers_enabled(false), latency_enabled(false),
      risk_report_enabled(false), pnl_enabled(false), verification_enabled(false),
      fills_enabled(false), next_fill_id(0) {}

void Market::process_order(const Order& order) {
    const auto started = std::chrono::steady_clock::now();
    auto record_latency = [&]() {
        if (latency_enabled) {
            const auto finished = std::chrono::steady_clock::now();
            const auto elapsed = std::chrono::duration_cast<std::chrono::nanoseconds>(
                finished - started).count();
            order_latencies.emplace_back(order.id, elapsed);
        }
    };

    // Initialize client if not exists
    if (clients.find(order.client_name) == clients.end()) {
        clients[order.client_name] = ClientInfo{};
    }
    
    // Initialize order book if not exists
    if (books.find(order.symbol) == books.end()) {
        books[order.symbol] = OrderBook();
    }

    if (position_limit > 0) {
        const long long signed_quantity = order.type == BUY
            ? static_cast<long long>(order.quantity)
            : -static_cast<long long>(order.quantity);
        const long long current_position = clients[order.client_name].positions[order.symbol];
        const long long projected_position = current_position + signed_quantity;
        if (std::llabs(projected_position) > position_limit) {
            record_risk_rejection("position_limit");
            record_latency();
            return;
        }
    }

    if (notional_limit > 0) {
        const long long estimated_notional =
            static_cast<long long>(order.price) * order.quantity;
        if (money_transferred + estimated_notional > notional_limit) {
            record_risk_rejection("aggregate_notional_limit");
            record_latency();
            return;
        }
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

    record_latency();
    if (verification_enabled) {
        verify_invariants();
    }
}

bool Market::cancel_order(int order_id) {
    for (auto& book : books) {
        if (book.second.cancel_order(order_id)) return true;
    }
    return false;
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
    const long long notional = static_cast<long long>(match_price) * quantity;
    long long buyer_fee = notional / 100;
    long long seller_fee = notional / 100;
    
    // Update client statistics
    clients[buy.client_name].total_bought += quantity;
    clients[buy.client_name].net_transfer -= notional;
    clients[buy.client_name].cash -= notional;
    clients[buy.client_name].positions[buy.symbol] += quantity;
    
    clients[sell.client_name].total_sold += quantity;
    clients[sell.client_name].net_transfer += notional;
    clients[sell.client_name].cash += notional;
    clients[sell.client_name].positions[sell.symbol] -= quantity;
    
    // Update market statistics
    commission_total += buyer_fee + seller_fee;
    money_transferred += notional;
    total_trades++;
    total_shares += quantity;
    mark_prices[buy.symbol] = match_price;
    fill_events.push_back({std::max(buy.id, sell.id), buy.id, sell.id, buy.symbol,
                           quantity, match_price});

    record_pnl_event(buy.client_name, buy.symbol);
    record_pnl_event(sell.client_name, sell.symbol);
    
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

    if (latency_enabled) {
        write_latency_csv();
    }
    if (pnl_enabled) {
        write_pnl_csv();
    }
    if (fills_enabled) {
        write_fills_csv();
    }
    if (verification_enabled) {
        verify_invariants();
    }
    if (risk_report_enabled) {
        cout << "Risk Rejections: " << risk_rejections << '\n';
        for (const auto& entry : rejection_counts) {
            cout << "Risk Rejection " << entry.first << ": " << entry.second << '\n';
        }
    }
}

void Market::enable_latency(const string& output_path) {
    latency_enabled = true;
    latency_output = output_path;
}

void Market::write_latency_csv() const {
    std::ofstream output(latency_output);
    if (!output) {
        std::cerr << "Unable to open latency output: " << latency_output << '\n';
        return;
    }
    output << "order_id,latency_ns\n";
    for (const auto& sample : order_latencies) {
        output << sample.first << ',' << sample.second << '\n';
    }
}

void Market::set_position_limit(long long limit) {
    position_limit = limit;
}

void Market::set_notional_limit(long long limit) {
    notional_limit = limit;
}

void Market::enable_risk_report() {
    risk_report_enabled = true;
}

void Market::enable_pnl_csv(const string& output_path) {
    pnl_enabled = true;
    pnl_output = output_path;
}

void Market::enable_fills_csv(const string& output_path) {
    fills_enabled = true;
    fills_output = output_path;
}

void Market::enable_verification() {
    verification_enabled = true;
}

void Market::record_risk_rejection(const string& reason) {
    ++risk_rejections;
    ++rejection_counts[reason];
}

long long Market::mark_to_market(const ClientInfo& client, const string& symbol) const {
    auto position = client.positions.find(symbol);
    if (position == client.positions.end()) return client.cash;
    auto mark = mark_prices.find(symbol);
    if (mark == mark_prices.end()) return client.cash;
    return client.cash + position->second * static_cast<long long>(mark->second);
}

void Market::record_pnl_event(const string& client, const string& symbol) {
    if (!pnl_enabled) return;
    const ClientInfo& info = clients.at(client);
    const long long position = info.positions.count(symbol) ? info.positions.at(symbol) : 0;
    const int mark = mark_prices.at(symbol);
    pnl_events.push_back({next_fill_id++, client, symbol, mark, position,
                          info.cash, mark_to_market(info, symbol)});
}

void Market::write_pnl_csv() const {
    std::ofstream output(pnl_output);
    if (!output) {
        std::cerr << "Unable to open P&L output: " << pnl_output << '\n';
        return;
    }
    output << "fill_id,client,symbol,mark_price,position,cash,mark_to_market_pnl\n";
    for (const auto& event : pnl_events) {
        output << event.fill_id << ',' << event.client << ',' << event.symbol << ','
               << event.mark_price << ',' << event.position << ',' << event.cash << ','
               << event.mark_to_market_pnl << '\n';
    }
}

void Market::write_fills_csv() const {
    std::ofstream output(fills_output);
    if (!output) {
        std::cerr << "Unable to open fills output: " << fills_output << '\n';
        return;
    }
    output << "incoming_order_id,buy_order_id,sell_order_id,symbol,quantity,price\n";
    for (const auto& fill : fill_events) {
        output << fill.incoming_order_id << ',' << fill.buy_order_id << ','
               << fill.sell_order_id << ',' << fill.symbol << ',' << fill.quantity
               << ',' << fill.price << '\n';
    }
}

const vector<FillEvent>& Market::fills() const {
    return fill_events;
}

void Market::verify_invariants() const {
    long long cash_total = 0;
    unordered_map<string, long long> net_positions;
    for (const auto& client : clients) {
        cash_total += client.second.cash;
        for (const auto& position : client.second.positions) {
            net_positions[position.first] += position.second;
        }
    }
    if (cash_total != 0) {
        throw std::runtime_error("cash conservation invariant failed");
    }
    for (const auto& position : net_positions) {
        if (position.second != 0) {
            throw std::runtime_error("position conservation invariant failed for " + position.first);
        }
    }
    if (total_trades < 0 || total_shares < 0 || money_transferred < 0) {
        throw std::runtime_error("negative aggregate accounting invariant failed");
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
