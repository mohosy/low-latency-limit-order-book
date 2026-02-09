#include "order_book.hpp"

#include <algorithm>
#include <limits>

namespace {
int64_t clamp_non_negative(int64_t value) {
    return value < 0 ? 0 : value;
}
} // namespace

int64_t OrderBook::min_price_tick() {
    return 1;
}

OrderResult OrderBook::add_order(const Order& order) {
    if (order.id.empty()) {
        return {{}, 0, false, "empty-order-id"};
    }
    if (index_.count(order.id) > 0) {
        return {{}, 0, false, "duplicate-order-id"};
    }
    if (order.quantity <= 0) {
        return {{}, 0, false, "invalid-quantity"};
    }

    Order incoming = order;
    incoming.sequence = ++sequence_;

    if (incoming.type == OrderType::Market) {
        return route_market(incoming);
    }

    if (incoming.price_ticks < min_price_tick()) {
        return {{}, incoming.quantity, false, "invalid-price"};
    }
    return route_limit(incoming);
}

OrderResult OrderBook::route_limit(Order order) {
    std::vector<Trade> trades;
    if (order.side == Side::Buy) {
        trades = match_buy(order);
    } else {
        trades = match_sell(order);
    }

    if (order.quantity > 0) {
        add_resting(order);
    }

    return {trades, order.quantity, true, "ok"};
}

OrderResult OrderBook::route_market(Order order) {
    std::vector<Trade> trades;
    if (order.side == Side::Buy) {
        order.price_ticks = std::numeric_limits<int64_t>::max();
        trades = match_buy(order);
    } else {
        order.price_ticks = min_price_tick();
        trades = match_sell(order);
    }

    return {trades, order.quantity, true, "ok"};
}

void OrderBook::add_resting(const Order& order) {
    if (order.side == Side::Buy) {
        auto& level = bids_[order.price_ticks];
        level.fifo.push_back(order);
        level.total_qty += order.quantity;
        index_[order.id] = OrderLocator{order.side, order.price_ticks, level.fifo.size() - 1};
        return;
    }

    auto& level = asks_[order.price_ticks];
    level.fifo.push_back(order);
    level.total_qty += order.quantity;
    index_[order.id] = OrderLocator{order.side, order.price_ticks, level.fifo.size() - 1};
}

std::vector<Trade> OrderBook::match_buy(Order& incoming) {
    std::vector<Trade> trades;

    while (incoming.quantity > 0 && !asks_.empty()) {
        auto ask_it = asks_.begin();
        int64_t best_ask = ask_it->first;
        if (best_ask > incoming.price_ticks) {
            break;
        }

        auto& level = ask_it->second;
        while (incoming.quantity > 0 && !level.fifo.empty()) {
            Order& resting = level.fifo.front();
            int64_t fill = std::min(incoming.quantity, resting.quantity);

            trades.push_back(Trade{incoming.id, resting.id, best_ask, fill});

            incoming.quantity -= fill;
            resting.quantity -= fill;
            level.total_qty -= fill;

            if (resting.quantity == 0) {
                index_.erase(resting.id);
                level.fifo.pop_front();
            }
        }

        if (level.fifo.empty()) {
            asks_.erase(ask_it);
        }
    }

    return trades;
}

std::vector<Trade> OrderBook::match_sell(Order& incoming) {
    std::vector<Trade> trades;

    while (incoming.quantity > 0 && !bids_.empty()) {
        auto bid_it = bids_.begin();
        int64_t best_bid = bid_it->first;
        if (best_bid < incoming.price_ticks) {
            break;
        }

        auto& level = bid_it->second;
        while (incoming.quantity > 0 && !level.fifo.empty()) {
            Order& resting = level.fifo.front();
            int64_t fill = std::min(incoming.quantity, resting.quantity);

            trades.push_back(Trade{resting.id, incoming.id, best_bid, fill});

            incoming.quantity -= fill;
            resting.quantity -= fill;
            level.total_qty -= fill;

            if (resting.quantity == 0) {
                index_.erase(resting.id);
                level.fifo.pop_front();
            }
        }

        if (level.fifo.empty()) {
            bids_.erase(bid_it);
        }
    }

    return trades;
}

bool OrderBook::cancel_order(const std::string& id) {
    auto idx_it = index_.find(id);
    if (idx_it == index_.end()) {
        return false;
    }

    const auto locator = idx_it->second;
    if (locator.side == Side::Buy) {
        auto level_it = bids_.find(locator.price_ticks);
        if (level_it == bids_.end()) {
            index_.erase(idx_it);
            return false;
        }

        auto& fifo = level_it->second.fifo;
        for (auto it = fifo.begin(); it != fifo.end(); ++it) {
            if (it->id == id) {
                level_it->second.total_qty -= it->quantity;
                fifo.erase(it);
                index_.erase(idx_it);
                if (fifo.empty()) {
                    bids_.erase(level_it);
                }
                return true;
            }
        }
        index_.erase(idx_it);
        return false;
    }

    auto level_it = asks_.find(locator.price_ticks);
    if (level_it == asks_.end()) {
        index_.erase(idx_it);
        return false;
    }

    auto& fifo = level_it->second.fifo;
    for (auto it = fifo.begin(); it != fifo.end(); ++it) {
        if (it->id == id) {
            level_it->second.total_qty -= it->quantity;
            fifo.erase(it);
            index_.erase(idx_it);
            if (fifo.empty()) {
                asks_.erase(level_it);
            }
            return true;
        }
    }

    index_.erase(idx_it);
    return false;
}

bool OrderBook::modify_order(const std::string& id, int64_t new_price_ticks, int64_t new_qty) {
    if (new_qty <= 0 || new_price_ticks < min_price_tick()) {
        return false;
    }

    auto idx_it = index_.find(id);
    if (idx_it == index_.end()) {
        return false;
    }

    auto locator = idx_it->second;
    if (locator.side == Side::Buy) {
        auto level_it = bids_.find(locator.price_ticks);
        if (level_it == bids_.end()) {
            return false;
        }
        for (const auto& resting : level_it->second.fifo) {
            if (resting.id == id) {
                Order replacement = resting;
                replacement.price_ticks = new_price_ticks;
                replacement.quantity = new_qty;
                cancel_order(id);
                add_order(replacement);
                return true;
            }
        }
        return false;
    }

    auto level_it = asks_.find(locator.price_ticks);
    if (level_it == asks_.end()) {
        return false;
    }
    for (const auto& resting : level_it->second.fifo) {
        if (resting.id == id) {
            Order replacement = resting;
            replacement.price_ticks = new_price_ticks;
            replacement.quantity = new_qty;
            cancel_order(id);
            add_order(replacement);
            return true;
        }
    }
    return false;
}

std::optional<BookSnapshot> OrderBook::snapshot() const {
    if (bids_.empty() && asks_.empty()) {
        return std::nullopt;
    }

    const int64_t best_bid = bids_.empty() ? 0 : bids_.begin()->first;
    const int64_t best_ask = asks_.empty() ? 0 : asks_.begin()->first;

    int64_t total_bid = 0;
    for (const auto& [_, level] : bids_) {
        total_bid += level.total_qty;
    }

    int64_t total_ask = 0;
    for (const auto& [_, level] : asks_) {
        total_ask += level.total_qty;
    }

    return BookSnapshot{best_bid, best_ask, total_bid, total_ask};
}

int64_t OrderBook::mid_price_ticks() const {
    if (bids_.empty() || asks_.empty()) {
        return 0;
    }
    return (bids_.begin()->first + asks_.begin()->first) / 2;
}

int64_t OrderBook::spread_ticks() const {
    if (bids_.empty() || asks_.empty()) {
        return 0;
    }
    return clamp_non_negative(asks_.begin()->first - bids_.begin()->first);
}

int64_t OrderBook::total_depth(Side side) const {
    int64_t total = 0;
    if (side == Side::Buy) {
        for (const auto& [_, level] : bids_) {
            total += level.total_qty;
        }
        return total;
    }

    for (const auto& [_, level] : asks_) {
        total += level.total_qty;
    }
    return total;
}
