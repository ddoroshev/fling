#!/usr/bin/env bash

set -ex

cp tests/gen-data/file-100M.dat tests/gen-data/test1.dat
cp tests/gen-data/file-100M.dat tests/gen-data/test2.dat
cp tests/gen-data/file-100M.dat tests/gen-data/test3.dat

./bin/fling send tests/gen-data/test1.dat 127.0.0.1 54321 &
./bin/fling send tests/gen-data/test2.dat 127.0.0.1 54321 &
./bin/fling send tests/gen-data/test3.dat 127.0.0.1 54321 &

wait

rm tests/gen-data/test1.dat tests/gen-data/test2.dat tests/gen-data/test3.dat

echo "Done"
