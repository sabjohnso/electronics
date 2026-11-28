#include "Vand_gate.h"

int main() {
  Vand_gate gate;
  int failures = 0;
  for (int a = 0; a < 2; ++a) {
    for (int b = 0; b < 2; ++b) {
      gate.a = a;
      gate.b = b;
      gate.eval();
      failures += gate.y != (a & b);
    }
  }
  return failures;
}
