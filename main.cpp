#include "Market.h"
#include <iostream>
#include <string>
#include <sstream>
#include <getopt.h>

using namespace std;

int main(int argc, char* argv[]) {
    ios::sync_with_stdio(false);
    cin.tie(0);
    
    Market market;
    vector<string> ttt_symbols;
    
    // Parse command line options
    int opt;
    static struct option long_options[] = {
        {"verbose", no_argument, 0, 'v'},
        {"median", no_argument, 0, 'm'},
        {"midpoint", no_argument, 0, 'p'},
        {"transfers", no_argument, 0, 't'},
        {"ttt", required_argument, 0, 'g'},
        {0, 0, 0, 0}
    };
    
    while ((opt = getopt_long(argc, argv, "vmp t g:", long_options, nullptr)) != -1) {
        switch (opt) {
            case 'v':
                market.enable_verbose();
                break;
            case 'm':
                market.enable_median();
                break;
            case 'p':
                market.enable_midpoint();
                break;
            case 't':
                market.enable_transfers();
                break;
            case 'g':
                ttt_symbols.push_back(string(optarg));
                break;
            default:
                cerr << "Unknown option" << endl;
                return 1;
        }
    }
    
    if (!ttt_symbols.empty()) {
        market.enable_ttt(ttt_symbols);
    }
    
    // Process input
    string line;
    int order_id = 0;
    int last_timestamp = -1;
    
    while (getline(cin, line)) {
        if (line.empty()) continue;
        
        istringstream iss(line);
        int timestamp;
        string client_name, buy_or_sell, equity_symbol, price_str, quantity_str;
        int duration;
        
        iss >> timestamp >> client_name >> buy_or_sell >> equity_symbol >> price_str >> quantity_str >> duration;
        
        // Parse price 
        int price = stoi(price_str.substr(1));
        
        // Parse quantity 
        int quantity = stoi(quantity_str.substr(1));
        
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