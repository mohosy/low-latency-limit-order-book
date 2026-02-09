#include "engine.hpp"

#include <fstream>
#include <iomanip>
#include <iostream>
#include <string>

namespace {
void print_usage() {
    std::cout << "Usage: lob <commands.csv> [--print-trades]\n";
}

void print_stats(const EngineStats& stats) {
    std::cout << "orders_total           : " << stats.total_orders << "\n";
    std::cout << "orders_accepted        : " << stats.accepted_orders << "\n";
    std::cout << "orders_rejected        : " << stats.rejected_orders << "\n";
    std::cout << "cancel_ops             : " << stats.cancels << "\n";
    std::cout << "modify_ops             : " << stats.modifies << "\n";
    std::cout << "trade_count            : " << stats.trade_count << "\n";
    std::cout << "traded_quantity        : " << stats.traded_quantity << "\n";
    std::cout << "vwap_ticks             : " << std::fixed << std::setprecision(4) << stats.vwap << "\n";
    std::cout << "final_best_bid_ticks   : " << stats.final_best_bid << "\n";
    std::cout << "final_best_ask_ticks   : " << stats.final_best_ask << "\n";
    std::cout << "final_spread_ticks     : " << stats.final_spread << "\n";
    std::cout << "final_bid_depth        : " << stats.final_bid_depth << "\n";
    std::cout << "final_ask_depth        : " << stats.final_ask_depth << "\n";
}
} // namespace

int main(int argc, char** argv) {
    if (argc < 2) {
        print_usage();
        return 1;
    }

    const std::string path = argv[1];
    const bool print_trades = (argc >= 3 && std::string(argv[2]) == "--print-trades");

    std::ifstream input(path);
    if (!input.is_open()) {
        std::cerr << "Could not open file: " << path << "\n";
        return 1;
    }

    MatchingEngine engine;
    std::string line;
    int64_t line_no = 0;

    while (std::getline(input, line)) {
        line_no += 1;
        Command cmd;
        if (!parse_csv_line(line, cmd)) {
            continue;
        }
        if (!engine.apply(cmd)) {
            std::cerr << "warning: command failed at line " << line_no << "\n";
        }
    }

    const auto stats = engine.stats();
    print_stats(stats);

    if (print_trades) {
        std::cout << "\ntrades:\n";
        for (const auto& trade : engine.trades()) {
            std::cout << trade.buy_order_id << ','
                      << trade.sell_order_id << ','
                      << trade.price_ticks << ','
                      << trade.quantity << '\n';
        }
    }

    return 0;
}
