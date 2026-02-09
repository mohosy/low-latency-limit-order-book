# Low Latency Limit Order Book (C++)

![Language](https://img.shields.io/badge/language-C%2B%2B17-00599C)
![Domain](https://img.shields.io/badge/domain-Market%20Microstructure-0ea5e9)
![Build](https://img.shields.io/badge/build-Makefile-22c55e)
![License](https://img.shields.io/badge/license-MIT-blue)

A price-time priority matching engine in C++17 designed to demonstrate core exchange mechanics and low-latency-friendly data structures used in quant software engineering.

![Demo](docs/demo.svg)

## Why This Impresses Quant Teams
- Implements deterministic FIFO matching at each price level.
- Separates matching logic, command parsing, and runtime analytics.
- Provides replayable market sessions from CSV for backtesting-style workflows.
- Computes execution metrics (VWAP, depth, spread, trade count) directly from event flow.

## Features
- Limit + market order support.
- Add, cancel, modify operations.
- Price-time priority matching.
- Trade ledger generation.
- Session summary analytics:
  - `VWAP`
  - `final spread`
  - `final depth`
  - `accepted/rejected order counts`

## Architecture
```mermaid
flowchart LR
  A[CSV Commands] --> B[Command Parser]
  B --> C[MatchingEngine]
  C --> D[OrderBook]
  D --> E[Trade Ledger]
  C --> F[Session Stats]
```

Core files:
- `/Users/mo/Downloads/low-latency-limit-order-book/include/order_book.hpp`
- `/Users/mo/Downloads/low-latency-limit-order-book/src/order_book.cpp`
- `/Users/mo/Downloads/low-latency-limit-order-book/include/engine.hpp`
- `/Users/mo/Downloads/low-latency-limit-order-book/src/engine.cpp`
- `/Users/mo/Downloads/low-latency-limit-order-book/src/main.cpp`

## Build
```bash
cd /Users/mo/Downloads/low-latency-limit-order-book
make
```

## Run
```bash
./bin/lob samples/session.csv --print-trades
```

CSV schema:
```text
add,<id>,<side>,<type>,<price_ticks>,<quantity>
cancel,<id>
modify,<id>,<new_price_ticks>,<new_quantity>
```

## Test
```bash
make test
```

## Complexity
- Book insert/cancel/modify: `O(log N)` level lookup + `O(1)` average level operations.
- Match loop: proportional to executed queue depth at touched price levels.
- Top-of-book access: `O(1)` using ordered maps.

## Author
Mo Shirmohammadi
- GitHub: [github.com/mohosy](https://github.com/mohosy)
