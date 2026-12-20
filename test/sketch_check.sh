#!/bin/sh
# Compiles every .ino/.cpp in an Arduino sketch folder on a PC (g++) and runs loop() 200 times.
# Purpose: catch syntax and type errors. Use the Arduino IDE to run on a real board.
# Usage: ./sketch_check.sh ../sketch_folder
set -e
SKETCH=$(cd "$1" && pwd)
STUB=$(cd "$(dirname "$0")/arduino_stub" && pwd)
TMP=$(mktemp -d)
for f in "$SKETCH"/*.ino; do
  printf '#include <Arduino.h>\n' > "$TMP/$(basename "$f" .ino)_ino.cpp"
  cat "$f" >> "$TMP/$(basename "$f" .ino)_ino.cpp"
done
cat > "$TMP/host_main.cpp" <<'C'
void setup(); void loop();
int main(){ setup(); for(int i=0;i<200;i++) loop(); return 0; }
C
g++ -std=c++17 -Wall -Wno-unused-variable -Wno-unused-function -Wno-format-truncation -I"$STUB" -I"$SKETCH" \
    $(find "$SKETCH" -maxdepth 1 -name "*.cpp") "$TMP"/*.cpp "$STUB/stub.cpp" -o "$TMP/sketch" 2>&1
"$TMP/sketch" > /dev/null
rm -rf "$TMP"
echo "Build and 200 loop() iterations: OK"
