# Limit order book on a red-black tree

A limit order book (LOB) simulator in C++ that keeps bid and ask price levels in red-black trees and matches orders when the best bid reaches the best ask. It is a case study in applying a balanced binary search tree to order matching, a domain where latency matters.

## Run

```bash
g++ -O2 -std=c++17 src/LimitOrderBook.cpp -o lob && ./lob
```

The demo adds three bids and three asks, prints the book, matches the crossing orders and prints the book again:

```
---- BIDS ----
101 : 30
100.5 : 50
99.5 : 40
---- ASKS ----
100 : 25
102 : 20
103.5 : 10
Best Bid: 101
Best Ask: 100

--- Matching Orders ---
TRADE: 25 @ 100

--- After Matching ---
---- BIDS ----
101 : 5
100.5 : 50
99.5 : 40
---- ASKS ----
102 : 20
103.5 : 10
```

## Benchmark

```bash
g++ -O2 -std=c++17 bench/Benchmark.cpp -o benchmark && ./benchmark
```

`bench/Benchmark.cpp` feeds 1,000,000 random orders (seed 42) into this book and into the same book built on `std::map`, matching after every order. Buys are priced from 95.00 to 100.50 and sells from 99.50 to 105.00 in 0.01 ticks, with quantities from 1 to 100. Both books produce the same 128,721 trades, which the benchmark checks before timing. The time includes formatting each trade into a string stream.

| Book | Median of 5 runs | Range |
| --- | --- | --- |
| Red-black tree | 215 ms | 210 to 245 ms |
| `std::map` | 136 ms | 128 to 173 ms |

Measured on an Apple M5 with Apple clang 21 and `-O2`. The hand-written tree is about 1.6 times slower than `std::map`.

## Why a red-black tree?

A limit order book must:

- insert price levels and orders fast,
- find the best bid (highest price) and best ask (lowest price) fast,
- remove price levels and rebalance when they empty.

A red-black tree keeps its height at O(log n), so insertions, deletions and lookups take O(log n) time in the worst case, not only on average. That predictability suits an educational order book.

> Real trading systems often use other structures, such as skip lists, heaps combined with hash maps or flat arrays indexed by price, along with kernel and OS tuning.

## Design

`src/LimitOrderBook.hpp` has three classes, and `src/LimitOrderBook.cpp` has the demo `main`.

1. **`Node`** is one price level: `price`, the aggregated `quantity`, a `color` and `left`, `right` and `parent` pointers.
2. **`RedBlackTree`** orders nodes by price and uses a `NIL` sentinel to simplify boundary checks. It provides `insert`, `deleteNode`, `search`, `minimum`, `maximum`, `successor` and `predecessor`, with `rotateLeft`, `rotateRight`, `fixInsert`, `fixDelete` and `transplant` restoring the red-black properties. Inserting an existing price adds to that level's quantity instead of creating a duplicate node.
3. **`LimitOrderBook`** holds two trees: `bids`, where the maximum is the best bid, and `asks`, where the minimum is the best ask. It provides `addOrder(price, qty, isBuy)`, `getBestBid()` and `getBestAsk()` (each returns -1 for an empty side), `matchOrders()` and `displayBook(depth)`.

## Matching

```cpp
void matchOrders() {
  Node *bestBid = bids.maximum();
  Node *bestAsk = asks.minimum();

  while (bestBid != bids.getNil() && bestAsk != asks.getNil() &&
         bestBid->price >= bestAsk->price) {
    int tradedQty = min(bestBid->quantity, bestAsk->quantity);

    cout << "TRADE: " << tradedQty << " @ " << bestAsk->price << "\n";

    bestBid->quantity -= tradedQty;
    bestAsk->quantity -= tradedQty;

    double bidPrice = bestBid->price;
    double askPrice = bestAsk->price;

    if (bestBid->quantity == 0) {
      bids.deleteNode(bidPrice);
    }

    if (bestAsk->quantity == 0) {
      asks.deleteNode(askPrice);
    }

    bestBid = bids.maximum();
    bestAsk = asks.minimum();
  }
}
```

While the best bid is at or above the best ask, each pass trades the smaller of the two quantities at the ask price and subtracts it from both levels. A level that reaches zero is deleted, and the loop looks up the new best bid and ask.

The book aggregates orders by price level, so it does not keep first-in, first-out order between orders at the same price. Matching costs O(k log n), where k is the number of price levels consumed.

## Complexity

| Operation | Time |
| --- | --- |
| Insert a price level | O(log n) |
| Search by price | O(log n) |
| Find the best bid or ask | O(log n) |
| Delete a price level | O(log n) |
| Print `depth` levels | O(depth log n) |

The book uses O(n) space, where n is the number of distinct price levels.
