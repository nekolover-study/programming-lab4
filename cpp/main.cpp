#include <algorithm>
#include <chrono>
#include <iostream>
#include <numeric>
#include <sstream>
#include <string>
#include <thread>
#include <vector>
using namespace std;
struct Service {
  string name, card, date, op;
  long long amount;
};
void cards() {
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
using Row = vector<long long>;
bool fits(const Row &a, const Row &b) {
  for (size_t i = 0; i < a.size(); ++i)
    if (a[i] > b[i])
      return false;
  return true;
}
void banker() {
  size_t n, m, p;
  if (!(cin >> n >> m) || !n || !m || n > 10000 || m > 1000)
    throw invalid_argument("dimensions");
  auto read = [&]() {
    Row r(m);
    for (auto &x : r)
      if (!(cin >> x) || x < 0 || x > 1000000000)
        throw invalid_argument("resource");
    return r;
  };
  auto free = read();
  vector<Row> alloc(n), need(n);
  for (auto &r : alloc)
    r = read();
  for (size_t i = 0; i < n; ++i) {
    need[i] = read();
    if (!fits(alloc[i], need[i]))
      throw invalid_argument("max");
    for (size_t j = 0; j < m; ++j)
      need[i][j] -= alloc[i][j];
  }
  if (!(cin >> p) || p >= n)
    throw invalid_argument("process");
  auto req = read();
  if (!fits(req, need[p])) {
    cout << "EXCEEDS NEED\n";
    return;
  }
  if (!fits(req, free)) {
    cout << "WAIT\n";
    return;
  }
  // Проверка копии состояния. Отказ не меняет исходные данные.
  for (size_t j = 0; j < m; ++j) {
    free[j] -= req[j];
    alloc[p][j] += req[j];
    need[p][j] -= req[j];
  }
  vector<bool> done(n);
  vector<size_t> order;
  while (order.size() < n) {
    size_t before = order.size();
    for (size_t i = 0; i < n; ++i)
      if (!done[i] && fits(need[i], free)) {
        for (size_t j = 0; j < m; ++j)
          free[j] += alloc[i][j];
        done[i] = true;
        order.push_back(i);
      }
    if (before == order.size()) {
      cout << "UNSAFE\n";
      return;
    }
  }
  cout << "SAFE";
  for (auto i : order)
    cout << " P" << i;
  cout << endl;
}
int main(int argc, char **argv) try {
  string mode = argc > 1 ? argv[1] : "";
  if (mode == "cards")
    cards();
  else if (mode == "banker")
    banker();
  else
    throw invalid_argument("cards | banker");
} catch (const exception &e) {
  cerr << e.what() << endl;
  return 1;
}
