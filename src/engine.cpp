#include "engine.hpp"

#include <algorithm>
#include <cctype>
#include <sstream>

namespace {
std::string trim(std::string value) {
    value.erase(value.begin(), std::find_if(value.begin(), value.end(), [](unsigned char ch) {
        return !std::isspace(ch);
    }));
    value.erase(std::find_if(value.rbegin(), value.rend(), [](unsigned char ch) {
        return !std::isspace(ch);
    }).base(), value.end());
    return value;
}

std::string lower(std::string value) {
    std::transform(value.begin(), value.end(), value.begin(), [](unsigned char c) {
        return static_cast<char>(std::tolower(c));
    });
    return value;
}
} // namespace

bool MatchingEngine::parse_side(const std::string& raw, Side& side) {
    const std::string s = lower(trim(raw));
    if (s == "buy" || s == "bid" || s == "b") {
        side = Side::Buy;
        return true;
    }
    if (s == "sell" || s == "ask" || s == "s") {
        side = Side::Sell;
        return true;
    }
    return false;
}

bool MatchingEngine::parse_type(const std::string& raw, OrderType& type) {
    const std::string s = lower(trim(raw));
    if (s == "limit" || s == "l") {
        type = OrderType::Limit;
        return true;
    }
    if (s == "market" || s == "m") {
        type = OrderType::Market;
        return true;
    }
    return false;
}

bool MatchingEngine::apply(const Command& cmd) {
    const std::string op = lower(trim(cmd.op));
    if (op == "add") {
        total_orders_ += 1;

        Side side;
        OrderType type;
        if (!parse_side(cmd.side, side) || !parse_type(cmd.type, type)) {
            rejected_orders_ += 1;
            return false;
        }

        Order order{cmd.id, side, type, cmd.price_ticks, cmd.quantity, 0};
        const auto result = book_.add_order(order);
        if (!result.accepted) {
            rejected_orders_ += 1;
            return false;
        }

        accepted_orders_ += 1;
        for (const auto& trade : result.trades) {
            trades_.push_back(trade);
            traded_qty_ += trade.quantity;
            traded_notional_ticks_ += (trade.price_ticks * trade.quantity);
        }
        return true;
    }

    if (op == "cancel") {
        cancels_ += 1;
        return book_.cancel_order(cmd.id);
    }

    if (op == "modify") {
        modifies_ += 1;
        return book_.modify_order(cmd.id, cmd.price_ticks, cmd.quantity);
    }

    return false;
}

const std::vector<Trade>& MatchingEngine::trades() const {
    return trades_;
}

EngineStats MatchingEngine::stats() const {
    EngineStats out;
    out.total_orders = total_orders_;
    out.accepted_orders = accepted_orders_;
    out.rejected_orders = rejected_orders_;
    out.cancels = cancels_;
    out.modifies = modifies_;
    out.trade_count = static_cast<int64_t>(trades_.size());
    out.traded_quantity = traded_qty_;
    out.vwap = traded_qty_ > 0 ? static_cast<double>(traded_notional_ticks_) / static_cast<double>(traded_qty_) : 0.0;

    const auto snap = book_.snapshot();
    if (snap.has_value()) {
        out.final_best_bid = snap->best_bid_ticks;
        out.final_best_ask = snap->best_ask_ticks;
        out.final_bid_depth = snap->total_bid_qty;
        out.final_ask_depth = snap->total_ask_qty;
    }
    out.final_spread = book_.spread_ticks();

    return out;
}

bool parse_csv_line(const std::string& line, Command& out) {
    std::stringstream ss(line);
    std::string token;
    std::vector<std::string> fields;

    while (std::getline(ss, token, ',')) {
        fields.push_back(trim(token));
    }

    if (fields.empty() || fields[0].empty() || fields[0][0] == '#') {
        return false;
    }

    if (fields.size() < 2) {
        return false;
    }

    out = Command{};
    out.op = fields[0];
    out.id = fields[1];

    const std::string op = lower(out.op);
    if (op == "add") {
        if (fields.size() < 6) {
            return false;
        }
        out.side = fields[2];
        out.type = fields[3];
        out.price_ticks = std::stoll(fields[4]);
        out.quantity = std::stoll(fields[5]);
        return true;
    }

    if (op == "modify") {
        if (fields.size() < 4) {
            return false;
        }
        out.price_ticks = std::stoll(fields[2]);
        out.quantity = std::stoll(fields[3]);
        return true;
    }

    if (op == "cancel") {
        return true;
    }

    return false;
}
