// Project Identifier: 0E04A31E0D60C01986ACB20081C9D8722A2519B6

#include "market.hpp"
#include "P2random.h"
#include <sstream>
#include <string>
#include <algorithm>
#include <limits>

using namespace std;

StockMarket::~StockMarket() {
    for (auto& q : buy_queues) {
        while (!q.empty()) {
            delete q.top();
            q.pop();
        }
    }
    for (auto& q : sell_queues) {
        while (!q.empty()) {
            delete q.top();
            q.pop();
        }
    }
    
    delete medians;
    delete bought;
    delete sold;
    delete net_transfer;
    delete tt_data;
}

void StockMarket::parseArgs(int argc, char* argv[]) {
    static option opts[] = {
        {"help", no_argument, nullptr, 'h'},
        {"verbose", no_argument, nullptr, 'v'},
        {"median", no_argument, nullptr, 'm'},
        {"trader_info", no_argument, nullptr, 'i'},
        {"time_travelers", no_argument, nullptr, 't'},
        {nullptr, 0, nullptr, 0}
    };
    
    int opt;
    while ((opt = getopt_long(argc, argv, "hvmit", opts, nullptr)) != -1) {
        switch (opt) {
            case 'h':
                cout << "Stock Market Simulator\n"
                     << "Usage: ./market [options] < input\n"
                     << "  -h, --help          Show help\n"
                     << "  -v, --verbose       Verbose output\n"
                     << "  -m, --median        Median output\n"
                     << "  -i, --trader_info   Trader info\n"
                     << "  -t, --time_travelers Time travelers\n";
                exit(0);
            case 'v': verbose = true; break;
            case 'm': median = true; break;
            case 'i': trader_info = true; break;
            case 't': time_travelers = true; break;
        }
    }
}
//from project 1 and 0, just do the command line

//gsi said to try change int to unint32 or int32. but no improvement. also mention try float, but no improve.


bool StockMarket::processOrder(std::istream& is) {
    int32_t timestamp;
    uint32_t traderid;
    uint32_t stockid;
    int32_t price;
    uint32_t quantitywant;

    char action_str[5], c;
    
    if (!(is >> timestamp >> action_str >> c >> traderid >> c >> stockid >> c >> price >> c >> quantitywant)) {
        return false;
    }
    
    if (timestamp < 0 || timestamp < current_timestamp || traderid >= numoftraders || stockid >= numofstocks || price <= 0 || quantitywant <= 0) {
        cerr << "Invalid input\n";
        exit(1);
    }
    
    if (median && timestamp != current_timestamp && current_timestamp != -1) {
        printMedian(current_timestamp);
    }

    current_timestamp = timestamp;

    bool realbuy = (action_str[0] == 'B');
    
    if (time_travelers) {
        updateTimeTraveler(stockid, timestamp, price, realbuy);
    }
    
    uint32_t orderid = order_counter++;
    Order* order = new Order(price, quantitywant, orderid, traderid);
    
    if (realbuy) {
        buy_queues[stockid].push(order);
    } else {
        sell_queues[stockid].push(order);
    }
    
    matchOrders(stockid);
    return true;
}

void StockMarket::matchOrders(uint32_t stockid) {
    auto& buys = buy_queues[stockid];
    auto& sells = sell_queues[stockid];
    
    while (!buys.empty() && !sells.empty()) {
        Order* buy = buys.top();
        Order* sell = sells.top();
        
        if (sell->price > buy->price) break;
        
        int32_t tradingprice = (buy->orderid < sell->orderid) ? buy->price : sell->price;
        uint32_t quantity = std::min(buy->quantity, sell->quantity);
        
        buy->quantity -= quantity;
        sell->quantity -= quantity;
        
        if (trader_info) {
            (*bought)[buy -> traderid] += quantity;
            (*sold)[sell -> traderid] += quantity;
            (*net_transfer)[buy -> traderid] -= static_cast<long long>(quantity) * tradingprice;
            (*net_transfer)[sell -> traderid] += static_cast<long long>(quantity) * tradingprice;
        }
        
        if (median) {
            (*medians)[stockid].add(tradingprice);
        }
        
        if (verbose) {
            cout << "Trader " << buy->traderid << " purchased " 
                 << quantity << " shares of Stock " << stockid 
                 << " from Trader " << sell->traderid 
                 << " for $" << tradingprice << "/share\n";
        }
        
        trades_completed++;
        
        if (buy->quantity == 0) {
            buys.pop();
            delete buy;
        }
        if (sell->quantity == 0) {
            sells.pop();
            delete sell;
        }
    }
}

void StockMarket::printMedian(int32_t ts) {
    for (uint32_t i = 0; i < numofstocks; ++i) {
        if (!(*medians)[i].empty()) {
            cout << "Median match price of Stock " << i 
                 << " at time " << ts << " is $" 
                 << (*medians)[i].getMedian() << "\n";
        }
    }
}

void StockMarket::updateTimeTraveler(uint32_t stockid, int32_t ts, int32_t price, bool realbuy) {
    TTData& tt = (*tt_data)[stockid];
    
    if (realbuy) {
        if (tt.min_sell_price != std::numeric_limits<int32_t>::max()) {
            long long profit = static_cast<long long>(price) - tt.min_sell_price;
            
            if (profit > tt.max_profit) {
                tt.max_profit = static_cast<int32_t>(profit);
                tt.best_buy_time = tt.min_sell_time;
                tt.best_sell_time = ts;
                tt.best_buy_price = tt.min_sell_price;
                tt.best_sell_price = price;
            }
        }
    } else {
        if (price < tt.min_sell_price) {
            tt.min_sell_price = price;
            tt.min_sell_time = ts;
        }
    }
}

void StockMarket::printTimeTravelers() {
    cout << "---Time Travelers---\n";
    for (uint32_t i = 0; i < numofstocks; ++i) {
        const TTData& tt = (*tt_data)[i];
        if (tt.max_profit > 0) {
            cout << "A time traveler would buy Stock " << i 
                 << " at time " << tt.best_buy_time << " for $" << tt.best_buy_price
                 << " and sell it at time " << tt.best_sell_time 
                 << " for $" << tt.best_sell_price << "\n";
        } else {
            cout << "A time traveler could not make a profit on Stock " 
                 << i << "\n";
        }
    }
}

void StockMarket::run() {
    ios_base::sync_with_stdio(false);
    cin.tie(nullptr);
    cout << "Processing orders...\n";
    
    string usingstr, mode;
    getline(cin, usingstr); 
    
    cin >> usingstr >> mode;
    cin >> usingstr >> numoftraders;
    cin >> usingstr >> numofstocks;
    
    buy_queues.resize(numofstocks);
    sell_queues.resize(numofstocks);
    
    if (trader_info) {
        bought = new vector<uint32_t>(numoftraders, 0);
        sold = new vector<uint32_t>(numoftraders, 0);
        net_transfer = new vector<long long>(numoftraders, 0);
    }
    if (median) {
        medians = new vector<MedianTracker>(numofstocks);
    }
    if (time_travelers) {
        tt_data = new vector<TTData>(numofstocks);
    }
    
    if (mode == "TL") {
        while (processOrder(cin));
    } else {
        uint32_t seed, num_orders, rate;
        cin >> usingstr >> seed;
        cin >> usingstr >> num_orders;
        cin >> usingstr >> rate;
        
        stringstream ss;
        P2random::PR_init(ss, seed, numoftraders, numofstocks, num_orders, rate);
        while (processOrder(ss));
    }
    
    if (median && current_timestamp != -1) {
        printMedian(current_timestamp);
    }
    
    cout << "---End of Day---\nTrades Completed: " << trades_completed << "\n";
    
    if (trader_info) {
        cout << "---Trader Info---\n";
        for (uint32_t i = 0; i < numoftraders; ++i) {
            cout << "Trader " << i << " bought " << (*bought)[i] 
                 << " and sold " << (*sold)[i] 
                 << " for a net transfer of $" << (*net_transfer)[i] << "\n";
        }
    }
    
    if (time_travelers) {
        printTimeTravelers();
    }
}

int main(int argc, char* argv[]) {
    StockMarket market;
    market.parseArgs(argc, argv);
    market.run();
    return 0;
}