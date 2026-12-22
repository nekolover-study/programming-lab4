#pragma once
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace task3 {
using namespace std;

using Row = vector<long long>;
inline bool fits(const Row &a, const Row &b) {
  for (size_t i = 0; i < a.size(); ++i)
    if (a[i] > b[i])
      return false;
  return true;
}
inline void banker() {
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
} // namespace task3
