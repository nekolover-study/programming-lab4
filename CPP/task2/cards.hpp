#pragma once
#include <chrono>
#include <iostream>
#include <numeric>
#include <sstream>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

namespace task2 {
using namespace std;

struct Service {
  string name, card, date, op;
  long long amount;
};
inline void cards() {
  size_t n, k;
  string op, from, to, line;
  if (!(cin >> n >> k >> op >> from >> to) || !k || k > 256 || from > to)
    throw invalid_argument("parameters");
  getline(cin, line);
  vector<Service> rows(n);
  for (auto &x : rows) {
    getline(cin, line);
    istringstream ss(line);
    if (!getline(ss, x.name, '|') || !getline(ss, x.card, '|') ||
        !getline(ss, x.date, '|') || !getline(ss, x.op, '|') ||
        !(ss >> x.amount) || x.amount < 0 || x.amount > 1000000000000LL)
      throw invalid_argument("row");
  }
  auto sum = [&](size_t l, size_t r) {
    long long value = 0;
    for (size_t i = l; i < r; ++i) {
      auto &x = rows[i];
      if (x.op == op && from <= x.date && x.date <= to)
        value += x.amount;
    }
    return value;
  };
  using Clock = chrono::steady_clock;
  auto t = Clock::now();
  auto seq = sum(0, n);
  auto mid = Clock::now();
  vector<long long> part(k);
  vector<thread> workers;
  for (size_t i = 0; i < k; ++i)
    workers.emplace_back([&, i] { part[i] = sum(n * i / k, n * (i + 1) / k); });
  for (auto &thread : workers)
    thread.join();
  auto par = accumulate(part.begin(), part.end(), 0LL);
  auto end = Clock::now();
  if (seq != par)
    throw logic_error("mismatch");
  cout << "sequential " << seq << " kopecks "
       << chrono::duration_cast<chrono::nanoseconds>(mid - t).count()
       << " ns\nparallel " << par << " kopecks "
       << chrono::duration_cast<chrono::nanoseconds>(end - mid).count()
       << " ns\n";
}
} // namespace task2
