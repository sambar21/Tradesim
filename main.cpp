#include "Market.h"
#include <iostream>
#include <string>
#include <sstream>

using namespace std;

int main(int argc, char* argv[]) {
    ios::sync_with_stdio(false);
    cin.tie(0);
    
    Market market;
    vector<string> ttt_symbols;
    string latency_output;
    string pnl_output;
    string fills_output;
    bool verify = false;
    
    // Parse command line options without platform-specific getopt.
    for (int i = 1; i < argc; ++i) {
        const string arg = argv[i];
        if (arg == "-v" || arg == "--verbose") {
            market.enable_verbose();
        } else if (arg == "-m" || arg == "--median") {
            market.enable_median();
        } else if (arg == "-p" || arg == "--midpoint") {
            market.enable_midpoint();
        } else if (arg == "-t" || arg == "--transfers") {
            market.enable_transfers();
        } else if (arg == "-g" || arg == "--ttt") {
            if (i + 1 >= argc) {
                cerr << "Missing symbol after " << arg << endl;
                return 1;
            }
            ttt_symbols.push_back(string(argv[++i]));
        } else if (arg == "--latency-csv") {
            if (i + 1 >= argc) {
                cerr << "Missing path after " << arg << endl;
                return 1;
            }
            latency_output = argv[++i];
        } else if (arg == "--position-limit") {
            if (i + 1 >= argc) {
                cerr << "Missing limit after " << arg << endl;
                return 1;
            }
            market.set_position_limit(stoll(argv[++i]));
        } else if (arg == "--notional-limit") {
            if (i + 1 >= argc) {
                cerr << "Missing limit after " << arg << endl;
                return 1;
            }
            market.set_notional_limit(stoll(argv[++i]));
        } else if (arg == "--risk-report") {
            market.enable_risk_report();
        } else if (arg == "--pnl-csv") {
            if (i + 1 >= argc) {
                cerr << "Missing path after " << arg << endl;
                return 1;
            }
            pnl_output = argv[++i];
        } else if (arg == "--fills-csv") {
            if (i + 1 >= argc) {
                cerr << "Missing path after " << arg << endl;
                return 1;
            }
            fills_output = argv[++i];
        } else if (arg == "--verify") {
            verify = true;
        } else {
            cerr << "Unknown option: " << arg << endl;
            return 1;
        }
    }
    
    if (!ttt_symbols.empty()) {
        market.enable_ttt(ttt_symbols);
    }
    if (!latency_output.empty()) {
        market.enable_latency(latency_output);
    }
    if (!pnl_output.empty()) {
        market.enable_pnl_csv(pnl_output);
    }
    if (!fills_output.empty()) {
        market.enable_fills_csv(fills_output);
    }
    if (verify) {
        market.enable_verification();
    }
    
    // Process input
    string line;
    int order_id = 0;
    int last_timestamp = -1;
    
    while (getline(cin, line)) {
        if (line.empty()) continue;
        
        istringstream iss(line);
        int timestamp;
        string command;
        iss >> timestamp >> command;
        if (!iss) {
            cerr << "Malformed input: " << line << endl;
            return 1;
        }
        if (command == "CANCEL") {
            int cancel_id;
            if (!(iss >> cancel_id)) {
                cerr << "Malformed cancellation: " << line << endl;
                return 1;
            }
            if (timestamp != last_timestamp) {
                market.update_timestamp(timestamp);
                last_timestamp = timestamp;
            }
            market.cancel_order(cancel_id);
            continue;
        }

        string client_name = command;
        string buy_or_sell, equity_symbol, price_str, quantity_str;
        int duration;
        
        if (!(iss >> buy_or_sell >> equity_symbol
              >> price_str >> quantity_str >> duration)) {
            cerr << "Malformed order input: " << line << endl;
            return 1;
        }
        
        // Parse price 
        if (price_str.size() < 2 || price_str[0] != '$' ||
            quantity_str.size() < 2 || quantity_str[0] != '#') {
            cerr << "Malformed price or quantity: " << line << endl;
            return 1;
        }

        int price = stoi(price_str.substr(1));
        
        // Parse quantity 
        int quantity = stoi(quantity_str.substr(1));
        if (price <= 0 || quantity <= 0) {
            cerr << "Price and quantity must be positive: " << line << endl;
            return 1;
        }
        if (buy_or_sell != "BUY" && buy_or_sell != "SELL") {
            cerr << "Unknown side: " << line << endl;
            return 1;
        }
        
        // Handle timestamp 
        if (timestamp != last_timestamp) {
            market.update_timestamp(timestamp);
            last_timestamp = timestamp;
        }
        
        // Create order
        OrderType type = (buy_or_sell == "BUY") ? BUY : SELL;
        Order order(timestamp, client_name, type, equity_symbol, price, quantity, duration, order_id++);
        
        // Process order
        market.process_order(order);
    }
    
    
    market.finalize();
    
    return 0;
}
