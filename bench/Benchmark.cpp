#include "../src/LimitOrderBook.hpp"

#include <algorithm>
#include <chrono>
#include <functional>
#include <map>
#include <random>
#include <sstream>
#include <vector>

class MapOrderBook {
private:
  map<double, int, greater<double>> bids;
  map<double, int> asks;

public:
  void addOrder(double price, int qty, bool isBuy) {
    if (isBuy) {
      bids[price] += qty;
    } else {
      asks[price] += qty;
    }
  }

  void matchOrders() {
    while (!bids.empty() && !asks.empty() &&
           bids.begin()->first >= asks.begin()->first) {
      auto bestBid = bids.begin();
      auto bestAsk = asks.begin();
      int tradedQty = min(bestBid->second, bestAsk->second);

      cout << "TRADE: " << tradedQty << " @ " << bestAsk->first << "\n";

      bestBid->second -= tradedQty;
      bestAsk->second -= tradedQty;

      if (bestBid->second == 0) {
        bids.erase(bestBid);
      }

      if (bestAsk->second == 0) {
        asks.erase(bestAsk);
      }
    }
  }
};

struct Order {
  double price;
  int qty;
  bool isBuy;
};

vector<Order> randomOrders(int count) {
  mt19937 rng(42);
  uniform_int_distribution<int> side(0, 1);
  uniform_int_distribution<int> ticks(0, 550);
  uniform_int_distribution<int> qty(1, 100);
  vector<Order> orders;
  orders.reserve(count);

  for (int i = 0; i < count; i++) {
    bool isBuy = side(rng) == 1;
    int tick = isBuy ? 9500 + ticks(rng) : 9950 + ticks(rng);
    orders.push_back({tick / 100.0, qty(rng), isBuy});
  }

  return orders;
}

template <typename Book> string trades(const vector<Order> &orders) {
  ostringstream out;
  streambuf *original = cout.rdbuf(out.rdbuf());
  Book book;

  for (const Order &order : orders) {
    book.addOrder(order.price, order.qty, order.isBuy);
    book.matchOrders();
  }

  cout.rdbuf(original);
  return out.str();
}

template <typename Book> double milliseconds(const vector<Order> &orders) {
  auto start = chrono::steady_clock::now();
  trades<Book>(orders);
  chrono::duration<double, milli> elapsed = chrono::steady_clock::now() - start;
  return elapsed.count();
}

template <typename Book>
void report(const string &name, const vector<Order> &orders, int runs) {
  vector<double> times;

  for (int i = 0; i < runs; i++) {
    times.push_back(milliseconds<Book>(orders));
  }

  vector<double> sorted = times;
  sort(sorted.begin(), sorted.end());
  cout << name << ": median " << sorted[runs / 2] << " ms, min "
       << sorted.front() << " ms, max " << sorted.back() << " ms over " << runs
       << " runs\n";
}

int main(int argc, char **argv) {
  int count = argc > 1 ? stoi(argv[1]) : 1000000;
  int runs = 5;
  vector<Order> orders = randomOrders(count);
  string rbTrades = trades<LimitOrderBook>(orders);
  string mapTrades = trades<MapOrderBook>(orders);

  if (rbTrades != mapTrades) {
    cerr << "The two books produced different trades\n";
    return 1;
  }

  cout << count << " orders, "
       << std::count(rbTrades.begin(), rbTrades.end(), '\n')
       << " trades, identical in both books\n";
  report<LimitOrderBook>("Red-black tree", orders, runs);
  report<MapOrderBook>("std::map", orders, runs);
}
