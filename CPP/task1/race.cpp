#include <algorithm>
#include <atomic>
#include <barrier>
#include <charconv>
#include <chrono>
#include <condition_variable>
#include <cstdint>
#include <iostream>
#include <mutex>
#include <semaphore>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

using namespace std;
using Clock = chrono::steady_clock;

enum Mode { Mutex, Semaphore, Barrier, SpinLock, SpinWait, Monitor };
const vector<string> names{"Mutex", "Semaphore", "Barrier", "SpinLock", "SpinWait", "Monitor"};

// Одинаковые начальные состояния в C++ и Rust позволяют сверить каждую дорожку.
char symbol(uint32_t &x) {
  x ^= x << 13;
  x ^= x >> 17;
  x ^= x << 5;
  return static_cast<char>(33 + x % 94);
}

class Race {
  const size_t players, steps;
  const Mode mode;
  vector<uint32_t> buffer;
  vector<size_t> finish;
  size_t used = 0;
  atomic<size_t> finished{0};
  mutex gate, monitor;
  condition_variable turn;
  size_t ticket = 0, serving = 0;
  binary_semaphore permit{1};
  barrier<> phase;
  atomic_flag busy = ATOMIC_FLAG_INIT;
  atomic<int> start{0};

  void write(size_t id, size_t step, char c) {
    const auto item = static_cast<uint32_t>(id * 256 + c);
    auto append = [&] { buffer[used++] = item; };
    switch (mode) {
    case Mutex: {
      lock_guard lock(gate);
      append();
      break;
    }
    case Semaphore:
      permit.acquire();
      append();
      permit.release();
      break;
    case Barrier:
      // В раунде у каждого участника своя ячейка общего буфера.
      buffer[step * players + id] = item;
      phase.arrive_and_wait();
      break;
    case SpinLock:
      while (busy.test_and_set(memory_order_acquire))
        this_thread::yield();
      append();
      busy.clear(memory_order_release);
      break;
    case SpinWait: {
      unsigned delay = 1;
      while (busy.test_and_set(memory_order_acquire)) {
        if (delay < 64) {
          for (unsigned j = 0; j < delay; ++j) {
#if defined(__i386__) || defined(__x86_64__)
            __builtin_ia32_pause();
#else
            atomic_signal_fence(memory_order_seq_cst);
#endif
          }
          delay *= 2;
        } else {
          this_thread::yield();
        }
      }
      append();
      busy.clear(memory_order_release);
      break;
    }
    case Monitor: {
      unique_lock lock(monitor);
      const auto number = ticket++;
      turn.wait(lock, [&] { return number == serving; });
      lock.unlock();
      append();
      lock.lock();
      ++serving;
      lock.unlock();
      turn.notify_all();
      break;
    }
    }
  }

public:
  Race(size_t n, size_t k, Mode m)
      : players(n), steps(k), mode(m), buffer(n * k), finish(n), phase(n) {}

  void run(bool show) {
    vector<jthread> workers;
    workers.reserve(players);
    auto begin = Clock::now();
    try {
      for (size_t id = 0; id < players; ++id) {
        workers.emplace_back([&, id] {
          uint32_t state = 100 + id;
          start.wait(0);
          if (start.load() < 0)
            return;
          for (size_t i = 0; i < steps; ++i)
            write(id, i, symbol(state));
          finish[finished.fetch_add(1)] = id;
        });
      }
    } catch (...) {
      start.store(-1);
      start.notify_all();
      throw;
    }
    start.store(1);
    start.notify_all();
    for (auto &worker : workers)
      worker.join();
    auto us = chrono::duration_cast<chrono::microseconds>(Clock::now() - begin);

    vector<string> tracks(players);
    for (auto item : buffer) {
      auto id = item >> 8, c = item & 255;
      if (id >= players || c < 33 || c > 126)
        throw runtime_error("invalid ASCII or owner");
      tracks[id].push_back(static_cast<char>(c));
    }
    for (size_t id = 0; id < players; ++id) {
      if (tracks[id].size() != steps)
        throw runtime_error("lost symbols");
      uint32_t state = 100 + id;
      for (char c : tracks[id])
        if (c != symbol(state))
          throw runtime_error("wrong sequence");
    }
    cout << names[mode] << " " << players << "x" << steps << " = "
         << buffer.size() << " ASCII OK  " << us.count() << " us\n";
    if (show)
      for (size_t i = 0; i < players; ++i)
        cout << i + 1 << ". #" << finish[i] + 1 << " "
             << tracks[finish[i]].substr(0, 40) << '\n';
  }
};

size_t number(string s, size_t cap) {
  size_t value = 0;
  auto result = from_chars(s.data(), s.data() + s.size(), value);
  if (result.ec != errc{} || result.ptr != s.data() + s.size() || !value || value > cap)
    throw invalid_argument("invalid size");
  return value;
}

int main(int argc, char **argv) try {
  if (argc < 3 || argc > 5 || (argc == 5 && string(argv[4]) != "--show"))
    throw invalid_argument("race_cpp players steps [mode|all] [--show]");
  auto n = number(argv[1], 64), k = number(argv[2], 100000);
  string mode = argc > 3 ? argv[3] : "all";
  bool ran = false;
  for (size_t i = 0; i < names.size(); ++i)
    if (mode == "all" || mode == names[i]) {
      Race(n, k, static_cast<Mode>(i)).run(argc == 5);
      ran = true;
    }
  if (!ran)
    throw invalid_argument("unknown mode");
} catch (const exception &e) {
  cerr << e.what() << '\n';
  return 1;
}
