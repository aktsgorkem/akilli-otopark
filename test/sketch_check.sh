#!/bin/sh
# Bir Arduino sketch klasöründeki bütün .ino/.cpp dosyalarını bilgisayarda (g++) derler.
# Amaç söz dizimi ve tip hatalarını yakalamak. Kartta çalıştırmak için Arduino IDE kullanılır.
# Kullanım: ./sketch_check.sh ../sketch_klasoru
set -e
KLASOR=$(cd "$1" && pwd)
STUB=$(cd "$(dirname "$0")/arduino_stub" && pwd)
TMP=$(mktemp -d)
for f in "$KLASOR"/*.ino; do
  printf '#include <Arduino.h>\n' > "$TMP/$(basename "$f" .ino)_ino.cpp"
  cat "$f" >> "$TMP/$(basename "$f" .ino)_ino.cpp"
done
cat > "$TMP/ana.cpp" <<'C'
void setup(); void loop();
int main(){ setup(); for(int i=0;i<200;i++) loop(); return 0; }
C
g++ -std=c++17 -Wall -Wno-unused-variable -Wno-unused-function -I"$STUB" -I"$KLASOR" \
    $(find "$KLASOR" -maxdepth 1 -name "*.cpp") "$TMP"/*.cpp "$STUB/stub.cpp" -o "$TMP/sketch" 2>&1
"$TMP/sketch" > /dev/null
rm -rf "$TMP"
echo "Derleme ve 200 loop() turu: OK"
