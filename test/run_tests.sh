#!/bin/sh
set -e
cd "$(dirname "$0")"
g++ -std=c++17 -Wall -I../smart_parking test_parking.cpp ../smart_parking/ParkingLot.cpp -o /tmp/parking_test
/tmp/parking_test
./sketch_check.sh ../smart_parking
