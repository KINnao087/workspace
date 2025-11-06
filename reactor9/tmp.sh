#!/usr/bin/env bash
set -e

for i in $(seq 500); do
  ./tcpclient &
done

wait
echo "All runs finished."
