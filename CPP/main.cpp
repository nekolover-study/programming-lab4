#include "task2/cards.hpp"
#include "task3/banker.hpp"

using namespace std;
int main(int argc, char **argv) try {
  string mode = argc > 1 ? argv[1] : "";
  if (mode == "cards")
    task2::cards();
  else if (mode == "banker")
    task3::banker();
  else
    throw invalid_argument("cards | banker");
} catch (const exception &e) {
  cerr << e.what() << endl;
  return 1;
}
