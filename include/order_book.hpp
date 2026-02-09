#pragma once

#include <cstdint>
#include <deque>
#include <map>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

enum class Side {
    Buy,
    Sell
};

enum class OrderType {
    Limit,
    Market
};

struct Order {
    std::string id;
    Side side;
    OrderType type;
    int64_t price_ticks;
    int64_t quantity;
    uint64_t sequence;
};

struct Trade {
    std::string buy_order_id;
    std::string sell_order_id;
    int64_t price_ticks;
    int64_t quantity;
};

struct BookSnapshot {
    int64_t best_bid_ticks;
    int64_t best_ask_ticks;
    int64_t total_bid_qty;
    int64_t total_ask_qty;
};

struct OrderResult {
    std::vector<Trade> trades;
    int64_t remaining_qty;
    bool accepted;
    std::string reason;
};

class OrderBook {
public:
    OrderResult add_order(const Order& order);
    bool cancel_order(const std::string& id);
    bool modify_order(const std::string& id, int64_t new_price_ticks, int64_t new_qty);
    std::optional<BookSnapshot> snapshot() const;

    int64_t mid_price_ticks() const;
    int64_t spread_ticks() const;
    int64_t total_depth(Side side) const;

private:
    struct PriceLevel {
        std::deque<Order> fifo;
        int64_t total_qty = 0;
    };

    struct OrderLocator {
        Side side;
        int64_t price_ticks;
        std::size_t offset;
    };

    std::map<int64_t, PriceLevel, std::greater<int64_t>> bids_;
    std::map<int64_t, PriceLevel, std::less<int64_t>> asks_;
    std::unordered_map<std::string, OrderLocator> index_;
    uint64_t sequence_ = 0;

    OrderResult route_limit(Order order);
    OrderResult route_market(Order order);

    void add_resting(const Order& order);
    void erase_level_if_empty(Side side, int64_t price_ticks);

    std::vector<Trade> match_buy(Order& incoming);
    std::vector<Trade> match_sell(Order& incoming);

    static int64_t min_price_tick();
};
