#!/bin/sh
set -e
cd "$(dirname "$0")"
g++ -std=c++17 -Wall -I../akilli_otopark test_otopark.cpp ../akilli_otopark/Otopark.cpp -o /tmp/otopark_test
/tmp/otopark_test
./sketch_check.sh ../akilli_otopark 2>&1 | grep -v "Wformat-truncation" | grep -v "^ *|" | grep -v "snprintf" || true
