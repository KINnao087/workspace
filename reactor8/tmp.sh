#!/usr/bin/env bash
set -e

for i in $(seq 5000); do
  ./tcpclient &
done

wait
echo "All 5000 runs finished."
