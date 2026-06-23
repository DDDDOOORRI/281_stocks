// Project Identifier: 0E04A31E0D60C01986ACB20081C9D8722A2519B6

#ifndef MARKET_HPP
#define MARKET_HPP

#include <iostream>
#include <vector>
#include <queue>
#include <getopt.h>
#include <limits>
#include <cstdint>

struct Order {
    int32_t price;
    uint32_t quantity;
    uint32_t orderid;
    uint32_t traderid;
    
    Order(int32_t p, uint32_t q, uint32_t oid, uint32_t tid)
        : price(p), quantity(q), orderid(oid), traderid(tid) {}
};

struct SellCompare {
    bool operator()(const Order* a, const Order* b) const {
        if (a->price != b->price) return a->price > b->price;
        return a->orderid > b->orderid;
    }
};

struct BuyCompare {
    bool operator()(const Order* a, const Order* b) const {
        if (a->price != b->price) return a->price < b->price;
        return a->orderid > b->orderid;
    }
};

class MedianTracker {
private:
    std::priority_queue<int32_t> lower;
    std::priority_queue<int32_t, std::vector<int32_t>, std::greater<int32_t>> upper;
    
public:
    void add(int32_t val) {
        if (lower.empty() || val <= lower.top()) {
            lower.push(val);
        } else {
            upper.push(val);
        }
        
        if (lower.size() > upper.size() + 1) {
            upper.push(lower.top());
            lower.pop();
        } else if (upper.size() > lower.size()) {
            lower.push(upper.top());
            upper.pop();
        }
    }
    
    int32_t getMedian() const {
        if (lower.empty()) return 0;
        return (lower.size() == upper.size()) 
            ? (lower.top() + upper.top()) / 2 
            : lower.top();
    }
    
    bool empty() const { return lower.empty(); }
};

struct TTData {
    int32_t min_sell_price = std::numeric_limits<int32_t>::max();
    int32_t min_sell_time = -1;
    int32_t max_profit = 0;
    int32_t best_buy_time = -1;
    int32_t best_sell_time = -1;
    int32_t best_buy_price = 0;
    int32_t best_sell_price = 0;
};

class StockMarket {
private:
    bool verbose = false;
    bool median = false;
    bool trader_info = false;
    bool time_travelers = false;
    
    uint32_t numoftraders = 0;
    uint32_t numofstocks = 0;
    int32_t current_timestamp = -1;
    uint32_t order_counter = 0;
    uint32_t trades_completed = 0;
    
    std::vector<std::priority_queue<Order*, std::vector<Order*>, BuyCompare>> buy_queues;
    std::vector<std::priority_queue<Order*, std::vector<Order*>, SellCompare>> sell_queues;
    
    std::vector<MedianTracker>* medians = nullptr;
    std::vector<uint32_t>* bought = nullptr;
    std::vector<uint32_t>* sold = nullptr;
    std::vector<long long>* net_transfer = nullptr;
    std::vector<TTData>* tt_data = nullptr;
    
    bool processOrder(std::istream& is); 
    void matchOrders(uint32_t stockid);
    void printMedian(int32_t ts);
    void updateTimeTraveler(uint32_t stockid, int32_t ts, int32_t price, bool realbuy);
    void printTimeTravelers();
    
public:
    StockMarket() = default;
    ~StockMarket();
    
    void parseArgs(int argc, char* argv[]);
    void run();
};

#endif
// i need to improve me memory for about 5%. but i donnt know waht to do