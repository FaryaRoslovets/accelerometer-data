#!/bin/bash
# Читает плату, показывает всё на экране и дописывает в лог.

PORT=$(ls /dev/cu.usbmodem* 2>/dev/null | head -n 1)   # найти порт платы
LOG=~/ei.log                                            # файл лога

if [ -z "$PORT" ]; then
  echo "Плата не найдена"
  exit 1
fi

if lsof "$PORT" >/dev/null 2>&1; then
  echo "Порт $PORT занят другой программой (например, screen). Закрой её."
  exit 1
fi

echo "=== $(date '+%Y-%m-%d %H:%M:%S') ===" >> "$LOG"   # метка начала записи
echo "Порт: $PORT, лог: $LOG. Остановить: Ctrl+C"

(stty 115200; cat) < "$PORT" | tee -a "$LOG"