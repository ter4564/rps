#!/bin/bash
# Тестирование производительности сервера калькулятора (режим PERF) множеством одновременных клиентов.
# Использование: ./server-test.sh <путь к клиенту> [хост] [порт] [число клиентов] [запросов на клиента]
# Пример:        ./server-test.sh build/client localhost 1024 200 1000

if [[ $# -lt 1 ]]; then
  echo "no client path!"
  echo "usage: $0 <client> [host] [port] [clients] [requests]"
  exit 1
fi
CLIENT=$1
HOST=${2:-localhost}
PORT=${3:-1024}
CLIENTS=${4:-200}
REQUESTS=${5:-1000}
TMP=$(mktemp -d)

echo "== Тест производительности (режим PERF): $CLIENTS клиентов x $REQUESTS запросов =="
START=$(date +%s.%N)
COUNTER=0
while [[ $COUNTER -lt $CLIENTS ]]; do
  ./$CLIENT -h $HOST -p $PORT -t $REQUESTS -s 64 > $TMP/perf_$COUNTER.log 2>&1 &
  COUNTER=$((COUNTER + 1))
done
wait
END=$(date +%s.%N)
OK=$(cat $TMP/perf_*.log | grep -c "requests: $REQUESTS")
TOTAL=$((CLIENTS * REQUESTS))
ELAPSED=$(echo "$END - $START" | bc)
echo "успешно завершили работу: $OK из $CLIENTS клиентов"
echo "время: $ELAPSED с, суммарно запросов: $TOTAL, ~$(echo "$TOTAL / $ELAPSED" | bc) запросов/с"
rm -rf $TMP
echo "finish"
