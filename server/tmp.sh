#!/bin/sh
i=1
while [ "$i" -le 100 ]; do
  ./tcpclient || { echo "第 $i 次运行失败"; exit 1; }
  i=$((i + 1))
done
