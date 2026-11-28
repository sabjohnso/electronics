#include "Vlookup.h"

// Links the model; the fixture test passes when the program builds.
int main() {
  Vlookup table;
  table.index = 3;
  table.eval();
  return 0;
}
