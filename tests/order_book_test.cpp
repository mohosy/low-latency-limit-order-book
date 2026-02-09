#include "engine.hpp"

#include <cassert>
#include <iostream>

void test_price_time_priority() {
    MatchingEngine engine;

    assert(engine.apply(Command{"add", "b1", "buy", "limit", 10000, 5}));
    assert(engine.apply(Command{"add", "b2", "buy", "limit", 10000, 4}));
    assert(engine.apply(Command{"add", "s1", "sell", "limit", 9990, 6}));

    const auto& trades = engine.trades();
    assert(trades.size() == 2);
    assert(trades[0].buy_order_id == "b1");
    assert(trades[0].quantity == 5);
    assert(trades[1].buy_order_id == "b2");
    assert(trades[1].quantity == 1);
}

void test_cancel_and_modify() {
    MatchingEngine engine;

    assert(engine.apply(Command{"add", "a1", "sell", "limit", 10100, 7}));
    assert(engine.apply(Command{"modify", "a1", "", "", 10080, 5}));
    assert(engine.apply(Command{"cancel", "a1", "", "", 0, 0}));

    auto stats = engine.stats();
    assert(stats.final_ask_depth == 0);
}

void test_market_order_does_not_rest() {
    MatchingEngine engine;

    assert(engine.apply(Command{"add", "s1", "sell", "limit", 10100, 3}));
    assert(engine.apply(Command{"add", "m1", "buy", "market", 0, 10}));

    auto stats = engine.stats();
    assert(stats.trade_count == 1);
    assert(stats.final_ask_depth == 0);
    assert(stats.final_bid_depth == 0);
}

int main() {
    test_price_time_priority();
    test_cancel_and_modify();
    test_market_order_does_not_rest();

    std::cout << "all tests passed\n";
    return 0;
}
