#!/bin/sh
# Генерирует doc/code_listing.md — листинг всего программного кода проекта.
# Запускать в корневой папке проекта: sh doc/gen_listing.sh
OUT=doc/code_listing.md
{
  echo "# Листинг программного кода"
  echo
  echo "Файл создан автоматически скриптом \`doc/gen_listing.sh\`. Описание архитектуры — в [multithread_calculator_server.md](multithread_calculator_server.md)."
  echo
  for f in CMakeLists.txt server-test.sh \
           src/common/protocol.hpp src/common/net_utils.hpp src/common/net_utils.cpp \
           src/model/variables.hpp src/model/expression_parser.hpp src/model/expression_parser.cpp \
           src/model/user_store.hpp src/model/user_store.cpp \
           src/server/command_processor.hpp src/server/command_processor.cpp \
           src/server/multithread_calculator_server.hpp src/server/multithread_calculator_server.cpp \
           src/server/server_main.cpp \
           src/client/client.hpp src/client/client.cpp \
           src/client/console_ui.hpp src/client/console_ui.cpp src/client/client_main.cpp; do
    case "$f" in
      *.sh) lang=bash ;;
      CMakeLists.txt) lang=cmake ;;
      *) lang=cpp ;;
    esac
    echo "## \`$f\`"
    echo
    echo "\`\`\`$lang"
    cat "$f"
    echo "\`\`\`"
    echo
  done
} > "$OUT"
echo "written $OUT ($(wc -l < "$OUT") lines)"
