// arduino-cli finds a library only by a header at the root of its src/
// directory, so <greeting/greeting.h> would not be found.
#include <greeting.h>

void setup() {
  Serial.begin(9600);
  Serial.println(greeting::message());
}

void loop() {}
