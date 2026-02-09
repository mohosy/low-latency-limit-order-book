#pragma once

#include "order_book.hpp"

#include <cstdint>
#include <string>
#include <vector>

struct Command {
    std::string op;
    std::string id;
    std::string side;
    std::string type;
    int64_t price_ticks = 0;
    int64_t quantity = 0;
};

struct EngineStats {
    int64_t total_orders = 0;
    int64_t accepted_orders = 0;
    int64_t rejected_orders = 0;
    int64_t cancels = 0;
    int64_t modifies = 0;
    int64_t trade_count = 0;
    int64_t traded_quantity = 0;
    double vwap = 0.0;
    int64_t final_best_bid = 0;
    int64_t final_best_ask = 0;
    int64_t final_spread = 0;
    int64_t final_bid_depth = 0;
    int64_t final_ask_depth = 0;
};

class MatchingEngine {
public:
    bool apply(const Command& cmd);
    const std::vector<Trade>& trades() const;
    EngineStats stats() const;

private:
    OrderBook book_;
    std::vector<Trade> trades_;

    int64_t total_orders_ = 0;
    int64_t accepted_orders_ = 0;
    int64_t rejected_orders_ = 0;
    int64_t cancels_ = 0;
    int64_t modifies_ = 0;

    int64_t traded_qty_ = 0;
    int64_t traded_notional_ticks_ = 0;

    static bool parse_side(const std::string& raw, Side& side);
    static bool parse_type(const std::string& raw, OrderType& type);
};

bool parse_csv_line(const std::string& line, Command& out);
