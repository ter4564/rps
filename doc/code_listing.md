# Листинг программного кода

Файл создан автоматически скриптом `doc/gen_listing.sh`. Описание архитектуры — в [multithread_calculator_server.md](multithread_calculator_server.md).

## `CMakeLists.txt`

```cmake
cmake_minimum_required(VERSION 3.10)
project(calculator-application LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wall -Wextra")
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

## Для std::thread необходима библиотека потоков (-pthread).
set(THREADS_PREFER_PTHREAD_FLAG ON)
find_package(Threads REQUIRED)

## Пути поиска заголовочных файлов.
include_directories(
  src
)

## Общие части клиента и сервера.
add_library(calculator-common STATIC
  src/common/net_utils.cpp
)

## Модель: разбор выражений и хранилище пользователей.
add_library(calculator-model STATIC
  src/model/expression_parser.cpp
  src/model/user_store.cpp
)
target_link_libraries(calculator-model Threads::Threads)

## Server executable file.
add_executable(multithread-calculator-server
  src/server/command_processor.cpp
  src/server/multithread_calculator_server.cpp
  src/server/server_main.cpp
)
target_link_libraries(multithread-calculator-server calculator-model calculator-common Threads::Threads)

## Client executable file.
add_executable(client
  src/client/client.cpp
  src/client/console_ui.cpp
  src/client/client_main.cpp
)
target_link_libraries(client calculator-common)
```

## `server-test.sh`

```bash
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
```

## `src/common/protocol.hpp`

```cpp
/*! @file protocol.hpp
Описание сетевого протокола прикладного уровня сетевого калькулятора: константы, названия команд и кодов ошибок.
@details Протокол текстовый, работает поверх TCP. Каждое сообщение (запрос клиента или ответ сервера) — одна строка
в кодировке UTF-8, завершающаяся символом перевода строки `\n`. Подробное описание — в файле `doc/protocol.md`.
@date 2026.12.10 */

#ifndef PROTOCOL_HPP
#define PROTOCOL_HPP

#include <string>


#define DEFAULT_HOST "localhost"  ///< Адрес сервера по умолчанию (для клиента).
#define DEFAULT_PORT 1024u        ///< Порт сервера по умолчанию.
#define MAX_LINE_LENGTH 4096      ///< Максимальная длина одного сообщения протокола (без символа `\n`), байт.
#define MAX_NAME_LENGTH 32        ///< Максимальная длина имени пользователя, байт.


/// Пространство имён учебных примеров дисциплины "Разработка программных систем".
namespace ssd {

  /// Пространство имён элементов сетевого протокола прикладного уровня.
  namespace protocol {

    // Команды клиента (запросы).
    const char* const CMD_HELLO = "HELLO"; ///< `HELLO <имя>` — представиться серверу.
    const char* const CMD_SET   = "SET";   ///< `SET <переменная> <выражение>` — присвоить значение переменной.
    const char* const CMD_CALC  = "CALC";  ///< `CALC <выражение>` — вычислить выражение.
    const char* const CMD_SHOW  = "SHOW";  ///< `SHOW` — получить значения всех переменных.
    const char* const CMD_PERF  = "PERF";  ///< `PERF [данные]` — режим тестирования производительности.
    const char* const CMD_BYE   = "BYE";   ///< `BYE` — завершить сеанс.

    // Префиксы ответов сервера.
    const char* const RESP_OK  = "OK";  ///< Префикс успешного ответа.
    const char* const RESP_ERR = "ERR"; ///< Префикс ответа с ошибкой: `ERR <КОД> <текст>`.

    // Коды ошибок.
    const char* const ERR_SYNTAX         = "SYNTAX";         ///< Синтаксическая ошибка в выражении.
    const char* const ERR_UNDEFINED_VAR  = "UNDEFINED_VAR";  ///< В выражении использована неопределённая переменная.
    const char* const ERR_DIV_ZERO       = "DIV_ZERO";       ///< Деление на ноль.
    const char* const ERR_OVERFLOW       = "OVERFLOW";       ///< Переполнение 64-битного целого числа.
    const char* const ERR_BAD_VARIABLE   = "BAD_VARIABLE";   ///< Имя переменной не X, Y или Z.
    const char* const ERR_BAD_COMMAND    = "BAD_COMMAND";    ///< Неизвестная или пустая команда.
    const char* const ERR_BAD_NAME       = "BAD_NAME";       ///< Недопустимое имя пользователя.
    const char* const ERR_NO_HELLO       = "NO_HELLO";       ///< Команда получена до `HELLO`.
    const char* const ERR_ALREADY_HELLO  = "ALREADY_HELLO";  ///< Повторная команда `HELLO`.
    const char* const ERR_TOO_LONG       = "TOO_LONG";       ///< Сообщение длиннее @ref MAX_LINE_LENGTH.
    const char* const ERR_INTERNAL       = "INTERNAL";       ///< Внутренняя ошибка сервера.

    /*! Проверяет допустимость имени пользователя.
    @details Имя должно содержать от 1 до @ref MAX_NAME_LENGTH байт, среди которых нет пробелов, управляющих
    символов (коды меньше 0x21) и символа 0x7F. Байты с кодами 0x80 и выше допускаются (имена на кириллице в UTF-8).
    @param name Проверяемое имя.
    @return `true`, если имя допустимо. */
    bool isValidUserName(const std::string& name);

  } // protocol namespace

} // ssd namespace


#endif // PROTOCOL_HPP
```

## `src/common/net_utils.hpp`

```cpp
/*! @file net_utils.hpp
Заголовочный файл общих сетевых вспомогательных средств клиента и сервера: подготовка адреса, надёжная отправка данных
и буферизованное чтение сообщений из TCP-потока.
@date 2026.12.10 */

#ifndef NET_UTILS_HPP
#define NET_UTILS_HPP

#include <cstring>
#include <stdexcept>
#include <string>
#include <netdb.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <unistd.h>

#include "common/protocol.hpp"

#ifndef MSG_NOSIGNAL
#define MSG_NOSIGNAL 0 ///< На системах без флага (например, macOS) защита от SIGPIPE обеспечивается `signal(2)`.
#endif


/// Пространство имён учебных примеров дисциплины "Разработка программных систем".
namespace ssd {

  /*! Ошибка протокола прикладного уровня (например, слишком длинное сообщение). */
  class ProtocolError : public std::runtime_error {
  public:
    /*! Создаёт исключение.
    @param what Описание ошибки. */
    explicit ProtocolError(const std::string& what) : std::runtime_error(what) {}
  };

  /*! Преобразует название хоста и порт в сетевой адрес `sockaddr_in`.
  @warning Использует `gethostbyname(3)`, который не потокобезопасен: функцию нельзя вызывать из нескольких потоков
  одновременно (в приложении она вызывается только при создании сервера и клиента).
  @throw std::runtime_error Если название хоста не удалось преобразовать в IP-адрес.
  @param h Название хоста или IP-адрес в текстовом виде.
  @param p Порт.
  @return Заполненная структура адреса. */
  sockaddr_in makeAddress(const std::string& h, const unsigned short p);

  /*! Отправляет все данные через сокет.
  @details TCP-сокет может отправить за один вызов `send(2)` только часть данных, поэтому отправка выполняется в цикле
  до полной передачи. Прерывание системного вызова сигналом (`EINTR`) обрабатывается повторной попыткой.
  @throw std::runtime_error При ошибке отправки (в том числе при разрыве соединения).
  @param s Сокет.
  @param data Отправляемые данные. */
  void sendAll(const int s, const std::string& data);

  /*! Отправляет одно сообщение протокола: строку и завершающий символ `\n`.
  @throw std::runtime_error При ошибке отправки.
  @param s Сокет.
  @param line Сообщение без завершающего перевода строки. */
  void sendLine(const int s, const std::string& line);

  /*! Читатель сообщений протокола из TCP-потока.
  @details TCP не сохраняет границы сообщений: одно сообщение может прийти несколькими порциями, а несколько
  сообщений — одной. Класс накапливает принятые байты во внутреннем буфере и выдаёт по одной строке, завершённой
  символом `\n`. Объект не потокобезопасен и предназначен для использования в одном потоке (у каждого соединения
  свой читатель). */
  class LineReader {
  public:

    /*! Создаёт читатель для сокета.
    @param s Сокет (владение сокетом не передаётся). */
    explicit LineReader(const int s);

    /*! Считывает следующее сообщение.
    @details Метод блокируется до получения полной строки. Завершающие `\n` и `\r` в результат не входят.
    @throw ProtocolError Если длина сообщения превысила @ref MAX_LINE_LENGTH.
    @throw std::runtime_error При ошибке `recv(2)`.
    @param line Результат: полученная строка.
    @return `true`, если строка получена; `false`, если соединение закрыто другой стороной (недописанная последняя
    строка без `\n` отбрасывается). */
    bool readLine(std::string& line);

  protected:

    int _socket;         ///< Сокет для чтения.
    std::string _buffer; ///< Принятые, но ещё не выданные данные.
  };

} // ssd namespace


#endif // NET_UTILS_HPP
```

## `src/common/net_utils.cpp`

```cpp
/*! @file net_utils.cpp
Исходный файл общих сетевых вспомогательных средств клиента и сервера.
@date 2026.12.10 */

#include "common/net_utils.hpp"

#include <cerrno>
#include <sys/types.h>


using namespace ssd;

// Проверка имени пользователя.
bool protocol::isValidUserName(const std::string& name) {
  if (name.empty() || name.size() > MAX_NAME_LENGTH) {
    return false;
  }
  for (std::string::size_type i = 0; i < name.size(); i++) {
    const unsigned char c = static_cast<unsigned char>(name[i]);
    if (c < 0x21 || c == 0x7F) {
      return false;
    }
  }
  return true;
}

// Подготовка сетевого адреса.
sockaddr_in ssd::makeAddress(const std::string& h, const unsigned short p) {
  sockaddr_in address;
  memset(reinterpret_cast<char*>(&address), '\0', sizeof(address));
  address.sin_family = AF_INET;
  hostent* host_name;
  host_name = gethostbyname(h.c_str()); // Преобразование названия хоста в IP-адрес.
  if (host_name == nullptr) {
    throw std::runtime_error("[makeAddress] gethostbyname(3) call error for host '" + h + "'");
  }
  address.sin_port = htons(p);
  memcpy(&address.sin_addr.s_addr, host_name->h_addr, host_name->h_length);
  return address;
}

// Надёжная отправка данных.
void ssd::sendAll(const int s, const std::string& data) {
  std::string::size_type sent = 0;
  while (sent < data.size()) {
    ssize_t length = send(s, data.data() + sent, data.size() - sent, MSG_NOSIGNAL);
    if (length < 0) {
      if (errno == EINTR) {
        continue;
      }
      throw std::runtime_error(std::string("[sendAll] send(2) call error: ") + strerror(errno));
    }
    sent += static_cast<std::string::size_type>(length);
  }
}

// Отправка одного сообщения протокола.
void ssd::sendLine(const int s, const std::string& line) {
  sendAll(s, line + "\n"); // Одним вызовом, чтобы сообщение не разбивалось на два TCP-сегмента.
}

// Конструктор читателя.
LineReader::LineReader(const int s) : _socket(s) {}

// Чтение следующего сообщения.
bool LineReader::readLine(std::string& line) {
  std::string::size_type position;
  while ((position = _buffer.find('\n')) == std::string::npos) {
    if (_buffer.size() > MAX_LINE_LENGTH) {
      throw ProtocolError("[LineReader::readLine] message is too long");
    }
    char chunk[BUFSIZ];
    ssize_t length = recv(_socket, chunk, sizeof(chunk), 0);
    if (length < 0) {
      if (errno == EINTR) {
        continue;
      }
      throw std::runtime_error(std::string("[LineReader::readLine] recv(2) call error: ") + strerror(errno));
    } else if (length == 0) {
      // Для TCP-соединения получение 0 байт означает разрыв соединения.
      return false;
    }
    _buffer.append(chunk, static_cast<std::string::size_type>(length));
  }
  if (position > MAX_LINE_LENGTH) {
    throw ProtocolError("[LineReader::readLine] message is too long");
  }
  line = _buffer.substr(0, position);
  _buffer.erase(0, position + 1);
  if (!line.empty() && line[line.size() - 1] == '\r') {
    line.erase(line.size() - 1);
  }
  return true;
}
```

## `src/model/variables.hpp`

```cpp
/*! @file variables.hpp
Заголовочный файл структуры переменных пользователя калькулятора.
@date 2026.12.10 */

#ifndef VARIABLES_HPP
#define VARIABLES_HPP


/// Пространство имён учебных примеров дисциплины "Разработка программных систем".
namespace ssd {

  /// Тип чисел калькулятора: знаковое 64-битное целое.
  typedef long long Number;

  /*! Значения трёх переменных пользователя: X, Y, Z.
  @details Переменная может быть не определена (пока ей ничего не присвоили). Структура хранит значения в массивах,
  индексы 0, 1, 2 соответствуют переменным X, Y, Z. */
  struct Variables {
    enum { COUNT = 3 }; ///< Число переменных.

    bool defined[COUNT]; ///< Признаки того, что переменная определена.
    Number value[COUNT]; ///< Значения переменных (имеют смысл, только если соответствующий признак равен `true`).

    /*! Создаёт набор из трёх неопределённых переменных. */
    Variables() {
      for (int i = 0; i < COUNT; i++) {
        defined[i] = false;
        value[i] = 0;
      }
    }

    /*! Определяет индекс переменной по её имени.
    @param c Символ имени (допускаются `X`, `Y`, `Z` в любом регистре).
    @return Индекс 0..2 или -1, если такой переменной нет. */
    static int indexOf(const char c) {
      switch (c) {
      case 'X': case 'x': return 0;
      case 'Y': case 'y': return 1;
      case 'Z': case 'z': return 2;
      default: return -1;
      }
    }

    /*! Возвращает имя переменной по индексу.
    @param i Индекс 0..2.
    @return Символ `X`, `Y` или `Z`. */
    static char nameOf(const int i) {
      return "XYZ"[i];
    }
  };

} // ssd namespace


#endif // VARIABLES_HPP
```

## `src/model/expression_parser.hpp`

```cpp
/*! @file expression_parser.hpp
Заголовочный файл разборщика и вычислителя арифметических выражений.
@date 2026.12.10 */

#ifndef EXPRESSION_PARSER_HPP
#define EXPRESSION_PARSER_HPP

#include <stdexcept>
#include <string>

#include "model/variables.hpp"

#define MAX_EXPRESSION_DEPTH 200 ///< Максимальная глубина вложенности скобок и унарных операций.


/// Пространство имён учебных примеров дисциплины "Разработка программных систем".
namespace ssd {

  /*! Ошибка вычисления выражения.
  @details Хранит код ошибки (одна из констант `ssd::protocol::ERR_*`) и понятное пользователю сообщение на русском
  языке. Сообщение не содержит символов перевода строки. */
  class CalculationError : public std::runtime_error {
  public:

    /*! Создаёт исключение.
    @param c Код ошибки протокола.
    @param m Сообщение для пользователя. */
    CalculationError(const std::string& c, const std::string& m) : std::runtime_error(m), _code(c) {}

    /*! Возвращает код ошибки.
    @return Код ошибки протокола. */
    const std::string& code() const { return _code; }

  protected:
    std::string _code; ///< Код ошибки протокола.
  };

  /*! Вычислитель арифметических выражений над целыми числами.
  @details Поддерживает целые десятичные числа, переменные X, Y, Z, бинарные операции `+ - * /`, унарные `+ -` и
  круглые скобки. Разбор выполняется методом рекурсивного спуска по грамматике:
  @code
  expression = term { ("+" | "-") term }
  term       = unary { ("*" | "/") unary }
  unary      = ("-" | "+") unary | primary
  primary    = number | variable | "(" expression ")"
  @endcode
  Деление целочисленное (с отсечением дробной части к нулю, как в C++). Все операции проверяются на переполнение
  64-битного целого. Объект не хранит состояния между вычислениями, но не потокобезопасен: в каждом потоке
  создаётся свой экземпляр. */
  class ExpressionParser {
  public:

    /*! Создаёт вычислитель.
    @param v Значения переменных, используемые при вычислении (хранится ссылка, объект должен пережить вычислитель). */
    explicit ExpressionParser(const Variables& v);

    /*! Вычисляет выражение.
    @throw CalculationError При синтаксической ошибке, использовании неопределённой переменной, делении на ноль или
    переполнении.
    @param e Текст выражения.
    @return Значение выражения. */
    Number evaluate(const std::string& e);

  protected:

    Number parseExpression();
    Number parseTerm();
    Number parseUnary();
    Number parsePrimary();

    void skipSpaces();
    bool peekIs(const char c);
    std::string describePosition() const;

    const Variables& _variables; ///< Значения переменных.
    std::string _text;           ///< Разбираемый текст.
    std::string::size_type _pos; ///< Текущая позиция разбора.
    int _depth;                  ///< Текущая глубина рекурсии.
  };

} // ssd namespace


#endif // EXPRESSION_PARSER_HPP
```

## `src/model/expression_parser.cpp`

```cpp
/*! @file expression_parser.cpp
Исходный файл разборщика и вычислителя арифметических выражений.
@date 2026.12.10 */

#include "model/expression_parser.hpp"

#include <climits>

#include "common/protocol.hpp"


using namespace ssd;

namespace {

  /// Класс-«страж» глубины рекурсии: увеличивает счётчик при создании и уменьшает при удалении.
  class DepthGuard {
  public:
    explicit DepthGuard(int& d) : _depth(d) {
      if (++_depth > MAX_EXPRESSION_DEPTH) {
        --_depth;
        throw CalculationError(protocol::ERR_SYNTAX, "слишком глубокая вложенность выражения");
      }
    }
    ~DepthGuard() { --_depth; }
  private:
    int& _depth;
  };

  bool isDigit(const char c) { return c >= '0' && c <= '9'; }
  bool isLetter(const char c) { return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_'; }

} // anonymous namespace

// Конструктор.
ExpressionParser::ExpressionParser(const Variables& v) : _variables(v), _pos(0), _depth(0) {}

// Вычисление выражения.
Number ExpressionParser::evaluate(const std::string& e) {
  _text = e;
  _pos = 0;
  _depth = 0;
  skipSpaces();
  if (_pos >= _text.size()) {
    throw CalculationError(protocol::ERR_SYNTAX, "пустое выражение");
  }
  Number result = parseExpression();
  skipSpaces();
  if (_pos < _text.size()) {
    // Остался неразобранный «хвост»: лишняя закрывающая скобка, два числа подряд и т. п.
    throw CalculationError(protocol::ERR_SYNTAX, "неожиданный символ " + describePosition());
  }
  return result;
}

// expression = term { ("+" | "-") term }
Number ExpressionParser::parseExpression() {
  DepthGuard guard(_depth);
  Number left = parseTerm();
  while (true) {
    skipSpaces();
    if (peekIs('+')) {
      _pos++;
      Number right = parseTerm();
      if (__builtin_add_overflow(left, right, &left)) {
        throw CalculationError(protocol::ERR_OVERFLOW, "переполнение при сложении");
      }
    } else if (peekIs('-')) {
      _pos++;
      Number right = parseTerm();
      if (__builtin_sub_overflow(left, right, &left)) {
        throw CalculationError(protocol::ERR_OVERFLOW, "переполнение при вычитании");
      }
    } else {
      return left;
    }
  }
}

// term = unary { ("*" | "/") unary }
Number ExpressionParser::parseTerm() {
  Number left = parseUnary();
  while (true) {
    skipSpaces();
    if (peekIs('*')) {
      _pos++;
      Number right = parseUnary();
      if (__builtin_mul_overflow(left, right, &left)) {
        throw CalculationError(protocol::ERR_OVERFLOW, "переполнение при умножении");
      }
    } else if (peekIs('/')) {
      _pos++;
      Number right = parseUnary();
      if (right == 0) {
        throw CalculationError(protocol::ERR_DIV_ZERO, "деление на ноль");
      }
      if (left == LLONG_MIN && right == -1) {
        throw CalculationError(protocol::ERR_OVERFLOW, "переполнение при делении");
      }
      left /= right;
    } else {
      return left;
    }
  }
}

// unary = ("-" | "+") unary | primary
Number ExpressionParser::parseUnary() {
  DepthGuard guard(_depth);
  skipSpaces();
  if (peekIs('-')) {
    _pos++;
    Number value = parseUnary();
    if (value == LLONG_MIN) {
      throw CalculationError(protocol::ERR_OVERFLOW, "переполнение при смене знака");
    }
    return -value;
  } else if (peekIs('+')) {
    _pos++;
    return parseUnary();
  }
  return parsePrimary();
}

// primary = number | variable | "(" expression ")"
Number ExpressionParser::parsePrimary() {
  skipSpaces();
  if (_pos >= _text.size()) {
    throw CalculationError(protocol::ERR_SYNTAX, "неожиданный конец выражения, ожидалось число, переменная или '('");
  }
  const char c = _text[_pos];
  if (isDigit(c)) {
    Number value = 0;
    while (_pos < _text.size() && isDigit(_text[_pos])) {
      const int digit = _text[_pos] - '0';
      if (__builtin_mul_overflow(value, static_cast<Number>(10), &value) ||
          __builtin_add_overflow(value, static_cast<Number>(digit), &value)) {
        throw CalculationError(protocol::ERR_OVERFLOW, "число слишком велико для 64-битного целого");
      }
      _pos++;
    }
    return value;
  } else if (isLetter(c)) {
    // Идентификатор: последовательность букв и цифр. Допустимы только X, Y, Z.
    const std::string::size_type begin = _pos;
    while (_pos < _text.size() && (isLetter(_text[_pos]) || isDigit(_text[_pos]))) {
      _pos++;
    }
    const std::string name = _text.substr(begin, _pos - begin);
    const int index = (name.size() == 1) ? Variables::indexOf(name[0]) : -1;
    if (index < 0) {
      throw CalculationError(protocol::ERR_SYNTAX, "неизвестный идентификатор '" + name + "', допустимы только X, Y, Z");
    }
    if (!_variables.defined[index]) {
      throw CalculationError(protocol::ERR_UNDEFINED_VAR,
                             std::string("переменная ") + Variables::nameOf(index) + " не определена");
    }
    return _variables.value[index];
  } else if (c == '(') {
    _pos++;
    Number value = parseExpression();
    skipSpaces();
    if (!peekIs(')')) {
      throw CalculationError(protocol::ERR_SYNTAX, "ожидалась закрывающая скобка " + describePosition());
    }
    _pos++;
    return value;
  }
  throw CalculationError(protocol::ERR_SYNTAX, "ожидалось число, переменная или '(' " + describePosition());
}

// Пропуск пробельных символов.
void ExpressionParser::skipSpaces() {
  while (_pos < _text.size() && (_text[_pos] == ' ' || _text[_pos] == '\t')) {
    _pos++;
  }
}

// Проверка текущего символа.
bool ExpressionParser::peekIs(const char c) {
  return _pos < _text.size() && _text[_pos] == c;
}

// Описание текущей позиции для сообщений об ошибках (только безопасные для вывода символы).
std::string ExpressionParser::describePosition() const {
  std::string result;
  if (_pos < _text.size()) {
    const unsigned char c = static_cast<unsigned char>(_text[_pos]);
    if (c > 0x20 && c < 0x7F) {
      result = std::string("'") + static_cast<char>(c) + "' ";
    }
  } else {
    result = "(конец выражения) ";
  }
  return result + "в позиции " + std::to_string(_pos + 1);
}
```

## `src/model/user_store.hpp`

```cpp
/*! @file user_store.hpp
Заголовочный файл потокобезопасного хранилища переменных пользователей.
@date 2026.12.10 */

#ifndef USER_STORE_HPP
#define USER_STORE_HPP

#include <functional>
#include <map>
#include <mutex>
#include <string>

#include "model/variables.hpp"


/// Пространство имён учебных примеров дисциплины "Разработка программных систем".
namespace ssd {

  /*! Хранилище переменных всех пользователей.
  @details Хранит для каждого имени пользователя набор переменных X, Y, Z. Все публичные методы потокобезопасны:
  доступ к данным защищён одним мьютексом (критические секции очень короткие — вычисление выражения из нескольких
  операций и запись небольшого файла). При создании с непустым именем файла данные загружаются из него, а после
  каждого изменения сохраняются обратно, поэтому значения переживают как отключение клиента, так и перезапуск
  сервера.

  Формат файла — текст, одна строка на пользователя: `имя X Y Z`, где каждое из трёх значений — целое число или
  символ `-` (переменная не определена). Запись выполняется во временный файл с последующим переименованием
  (`rename(2)`), поэтому при аварии не остаётся наполовину записанного файла. */
  class UserStore {
  public:

    /*! Создаёт хранилище.
    @throw std::runtime_error Если файл существует, но его не удалось прочитать.
    @param f Имя файла для сохранения данных; пустая строка — хранить данные только в памяти. */
    explicit UserStore(const std::string& f = "");

    /*! Проверяет, известен ли пользователь (есть ли сохранённые данные).
    @param name Имя пользователя.
    @return `true`, если пользователь есть в хранилище. */
    bool contains(const std::string& name);

    /*! Возвращает копию переменных пользователя.
    @param name Имя пользователя.
    @return Переменные пользователя; если пользователя нет — три неопределённые переменные. */
    Variables get(const std::string& name);

    /*! Атомарно изменяет переменные пользователя.
    @details Под защитой мьютекса создаёт рабочую копию переменных пользователя, вызывает над ней функцию @a f и,
    если функция вернула `true`, записывает копию в хранилище и сохраняет файл. Если функция выбросила исключение,
    данные не изменяются, а исключение передаётся вызывающему коду. Такой подход делает цепочку «прочитать —
    вычислить — записать» неделимой, когда один пользователь работает из нескольких соединений.
    @param name Имя пользователя (создаётся, если его не было и функция вернула `true`).
    @param f Функция изменения; возвращает `true`, если данные были изменены. */
    void modify(const std::string& name, const std::function<bool(Variables&)>& f);

    /*! Возвращает число пользователей в хранилище.
    @return Число пользователей. */
    std::size_t size();

  protected:

    /*! Загружает данные из файла. */
    void load();

    /*! Сохраняет данные в файл (мьютекс должен быть захвачен вызывающим кодом). */
    void save();

    std::string _file;                       ///< Имя файла данных (пусто — без сохранения).
    std::map<std::string, Variables> _users; ///< Переменные пользователей по их именам.
    std::mutex _mutex;                       ///< Мьютекс, защищающий @ref _users и файл.
  };

} // ssd namespace


#endif // USER_STORE_HPP
```

## `src/model/user_store.cpp`

```cpp
/*! @file user_store.cpp
Исходный файл потокобезопасного хранилища переменных пользователей.
@date 2026.12.10 */

#include "model/user_store.hpp"

#include <cstdio>
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>


using namespace ssd;

// Конструктор.
UserStore::UserStore(const std::string& f) : _file(f) {
  if (!_file.empty()) {
    load();
  }
}

// Проверка наличия пользователя.
bool UserStore::contains(const std::string& name) {
  std::lock_guard<std::mutex> lock(_mutex);
  return _users.find(name) != _users.end();
}

// Получение копии переменных.
Variables UserStore::get(const std::string& name) {
  std::lock_guard<std::mutex> lock(_mutex);
  std::map<std::string, Variables>::const_iterator it = _users.find(name);
  return (it == _users.end()) ? Variables() : it->second;
}

// Атомарное изменение переменных.
void UserStore::modify(const std::string& name, const std::function<bool(Variables&)>& f) {
  std::lock_guard<std::mutex> lock(_mutex);
  std::map<std::string, Variables>::iterator it = _users.find(name);
  Variables work = (it == _users.end()) ? Variables() : it->second; // Рабочая копия.
  if (f(work)) { // Исключение из f покидает метод, хранилище остаётся нетронутым.
    _users[name] = work;
    try {
      save();
    } catch (const std::exception& e) {
      // Значение в памяти уже изменено; ошибка записи на диск не должна ломать ответ клиенту.
      std::cerr << "[UserStore::modify] " << e.what() << std::endl;
    }
  }
}

// Число пользователей.
std::size_t UserStore::size() {
  std::lock_guard<std::mutex> lock(_mutex);
  return _users.size();
}

// Загрузка из файла.
void UserStore::load() {
  std::ifstream in(_file.c_str());
  if (!in.is_open()) {
    return; // Файла ещё нет — это нормально для первого запуска.
  }
  std::string line;
  unsigned line_number = 0;
  while (std::getline(in, line)) {
    line_number++;
    if (line.empty()) {
      continue;
    }
    std::istringstream stream(line);
    std::string name;
    std::string tokens[Variables::COUNT];
    Variables vars;
    bool correct = static_cast<bool>(stream >> name);
    for (int i = 0; correct && i < Variables::COUNT; i++) {
      if (!(stream >> tokens[i])) {
        correct = false;
      } else if (tokens[i] != "-") {
        try {
          std::size_t used = 0;
          vars.value[i] = std::stoll(tokens[i], &used);
          vars.defined[i] = true;
          correct = (used == tokens[i].size());
        } catch (const std::exception&) {
          correct = false;
        }
      }
    }
    if (!correct) {
      std::cerr << "[UserStore::load] " << _file << ":" << line_number << ": skipped malformed line" << std::endl;
      continue;
    }
    _users[name] = vars;
  }
}

// Сохранение в файл.
void UserStore::save() {
  if (_file.empty()) {
    return;
  }
  const std::string temporary = _file + ".tmp";
  {
    std::ofstream out(temporary.c_str(), std::ios::trunc);
    if (!out.is_open()) {
      throw std::runtime_error("[UserStore::save] cannot open " + temporary);
    }
    for (std::map<std::string, Variables>::const_iterator it = _users.begin(); it != _users.end(); ++it) {
      out << it->first;
      for (int i = 0; i < Variables::COUNT; i++) {
        if (it->second.defined[i]) {
          out << ' ' << it->second.value[i];
        } else {
          out << " -";
        }
      }
      out << '\n';
    }
    out.flush();
    if (!out) {
      throw std::runtime_error("[UserStore::save] write error to " + temporary);
    }
  }
  if (std::rename(temporary.c_str(), _file.c_str()) != 0) {
    throw std::runtime_error("[UserStore::save] rename(2) call error for " + _file);
  }
}
```

## `src/server/command_processor.hpp`

```cpp
/*! @file command_processor.hpp
Заголовочный файл обработчика команд протокола на стороне сервера.
@date 2026.12.10 */

#ifndef COMMAND_PROCESSOR_HPP
#define COMMAND_PROCESSOR_HPP

#include <string>

#include "model/user_store.hpp"


/// Пространство имён учебных примеров дисциплины "Разработка программных систем".
namespace ssd {

  /*! Обработчик команд протокола одного соединения.
  @details Класс реализует «прикладную логику» сервера и ничего не знает о сокетах и потоках: принимает строку-запрос,
  возвращает строку-ответ. Благодаря этому логику можно проверять модульными тестами без сети. У каждого соединения
  свой экземпляр обработчика (он хранит имя пользователя, представившегося командой `HELLO`), общим для всех
  соединений является только хранилище @ref UserStore, которое потокобезопасно. */
  class CommandProcessor {
  public:

    /*! Создаёт обработчик.
    @param s Хранилище переменных пользователей (общее для всех соединений). */
    explicit CommandProcessor(UserStore& s);

    /*! Обрабатывает одну команду клиента.
    @param request Строка запроса без завершающего `\n`.
    @param finished Результат: `true`, если после отправки ответа соединение нужно закрыть (команда `BYE`).
    @return Строка ответа без завершающего `\n`: `OK ...` или `ERR <КОД> <текст>`. */
    std::string process(const std::string& request, bool& finished);

    /*! Возвращает имя пользователя.
    @return Имя пользователя или пустая строка, если `HELLO` ещё не выполнялась. */
    const std::string& userName() const { return _user; }

  protected:

    std::string handleHello(const std::string& argument);
    std::string handleSet(const std::string& argument);
    std::string handleCalc(const std::string& argument);
    std::string handleShow();

    /*! Формирует ответ об ошибке.
    @param code Код ошибки.
    @param message Текст сообщения.
    @return Строка `ERR <код> <сообщение>`. */
    static std::string error(const std::string& code, const std::string& message);

    UserStore& _store; ///< Хранилище пользователей.
    std::string _user; ///< Имя пользователя этого соединения.
  };

} // ssd namespace


#endif // COMMAND_PROCESSOR_HPP
```

## `src/server/command_processor.cpp`

```cpp
/*! @file command_processor.cpp
Исходный файл обработчика команд протокола на стороне сервера.
@date 2026.12.10 */

#include "server/command_processor.hpp"

#include "common/protocol.hpp"
#include "model/expression_parser.hpp"


using namespace ssd;

namespace {

  /*! Разделяет строку на первое слово и остаток (без ведущих пробелов).
  @param line Исходная строка.
  @param word Результат: первое слово.
  @param rest Результат: остаток строки. */
  void splitFirstWord(const std::string& line, std::string& word, std::string& rest) {
    const std::string::size_type end = line.find(' ');
    if (end == std::string::npos) {
      word = line;
      rest.clear();
      return;
    }
    word = line.substr(0, end);
    const std::string::size_type begin = line.find_first_not_of(' ', end);
    rest = (begin == std::string::npos) ? std::string() : line.substr(begin);
  }

} // anonymous namespace

// Конструктор.
CommandProcessor::CommandProcessor(UserStore& s) : _store(s) {}

// Основной метод обработки.
std::string CommandProcessor::process(const std::string& request, bool& finished) {
  finished = false;
  std::string command, argument;
  splitFirstWord(request, command, argument);

  // Режим тестирования производительности: никаких проверок и вычислений.
  if (command == protocol::CMD_PERF) {
    return protocol::RESP_OK;
  }
  if (command.empty()) {
    return error(protocol::ERR_BAD_COMMAND, "пустая команда");
  }
  if (command == protocol::CMD_BYE) {
    finished = true;
    return std::string(protocol::RESP_OK) + " BYE";
  }
  if (command == protocol::CMD_HELLO) {
    return handleHello(argument);
  }
  if (command == protocol::CMD_SET || command == protocol::CMD_CALC || command == protocol::CMD_SHOW) {
    if (_user.empty()) {
      return error(protocol::ERR_NO_HELLO, "сначала нужно представиться командой HELLO <имя>");
    }
    if (command == protocol::CMD_SET) {
      return handleSet(argument);
    } else if (command == protocol::CMD_CALC) {
      return handleCalc(argument);
    }
    return handleShow();
  }
  return error(protocol::ERR_BAD_COMMAND, "неизвестная команда");
}

// HELLO <имя>
std::string CommandProcessor::handleHello(const std::string& argument) {
  if (!_user.empty()) {
    return error(protocol::ERR_ALREADY_HELLO, "имя пользователя уже задано: " + _user);
  }
  if (!protocol::isValidUserName(argument)) {
    return error(protocol::ERR_BAD_NAME,
                 "имя должно содержать от 1 до " + std::to_string(MAX_NAME_LENGTH) +
                 " символов без пробелов и управляющих символов");
  }
  _user = argument;
  return std::string(protocol::RESP_OK) + (_store.contains(_user) ? " KNOWN" : " NEW");
}

// SET <переменная> <выражение>
std::string CommandProcessor::handleSet(const std::string& argument) {
  std::string name, expression;
  splitFirstWord(argument, name, expression);
  const int index = (name.size() == 1) ? Variables::indexOf(name[0]) : -1;
  if (index < 0) {
    return error(protocol::ERR_BAD_VARIABLE, "присваивать можно только переменным X, Y, Z");
  }
  try {
    Number result = 0;
    _store.modify(_user, [&](Variables& variables) -> bool {
      result = ExpressionParser(variables).evaluate(expression); // Выражение вычисляется при текущих значениях.
      variables.value[index] = result;
      variables.defined[index] = true;
      return true;
    });
    return std::string(protocol::RESP_OK) + " " + std::to_string(result);
  } catch (const CalculationError& e) {
    return error(e.code(), e.what());
  } catch (const std::exception& e) {
    return error(protocol::ERR_INTERNAL, e.what());
  }
}

// CALC <выражение>
std::string CommandProcessor::handleCalc(const std::string& argument) {
  try {
    const Variables variables = _store.get(_user); // Копия: вычисление идёт без захваченного мьютекса.
    return std::string(protocol::RESP_OK) + " " + std::to_string(ExpressionParser(variables).evaluate(argument));
  } catch (const CalculationError& e) {
    return error(e.code(), e.what());
  } catch (const std::exception& e) {
    return error(protocol::ERR_INTERNAL, e.what());
  }
}

// SHOW
std::string CommandProcessor::handleShow() {
  const Variables variables = _store.get(_user);
  std::string response = protocol::RESP_OK;
  for (int i = 0; i < Variables::COUNT; i++) {
    response += std::string(" ") + Variables::nameOf(i) + "=";
    response += variables.defined[i] ? std::to_string(variables.value[i]) : "undef";
  }
  return response;
}

// Формирование ответа об ошибке.
std::string CommandProcessor::error(const std::string& code, const std::string& message) {
  return std::string(protocol::RESP_ERR) + " " + code + " " + message;
}
```

## `src/server/multithread_calculator_server.hpp`

```cpp
/*! @file multithread_calculator_server.hpp
Заголовочный файл многопоточного сервера сетевого калькулятора на базе сокетов Беркли.
@date 2026.12.10 */

#ifndef MULTITHREAD_CALCULATOR_SERVER_HPP
#define MULTITHREAD_CALCULATOR_SERVER_HPP

#include <atomic>
#include <iostream>
#include <mutex>
#include <stdexcept>
#include <string>
#include <netdb.h>
#include <arpa/inet.h>
#include <unistd.h>

#include "model/user_store.hpp"

#define CONNECTION_QUEUE_SIZE 512 ///< Размер очереди ожидания подключения.


/// Пространство имён учебных примеров дисциплины "Разработка программных систем".
namespace ssd {

  /*! Класс многопоточного сервера калькулятора с использованием сокетов Беркли (протокол TCP). */
  class MultithreadCalculatorServer {
  public:

    /*! Создаёт экземпляр сервера.
    @details Конструктор загружает хранилище пользователей, принимает адрес и порт для связывания с ними сокета,
    создаёт сетевой сокет (`AF_INET`), требующий установки соединения (`SOCK_STREAM`), включает повторное использование
    адреса (`SO_REUSEADDR`) и связывает сокет с адресом. В случае ошибки вызывает исключение.
    @throw std::runtime_error При ошибке создания или связывания сокета, загрузки данных.
    @param h Адрес (название хоста) сервера.
    @param p Порт сервера для подключения клиентов.
    @param f Файл для хранения переменных пользователей (пустая строка — только в памяти).
    @param v Выводить ли сообщения о подключениях (при `false` выводятся только ошибки). */
    explicit MultithreadCalculatorServer(const std::string& h = "0.0.0.0", const unsigned short p = 1024u,
                                         const std::string& f = "users.db", const bool v = true);

    /*! Удаляет экземпляр сервера (закрывает серверный сокет). */
    ~MultithreadCalculatorServer();

    /*! Запускает сервер.
    @details Метод запускает процесс прослушивания сокета на наличие запросов подключения. При наличии запроса
    создаёт новый поток (`std::thread`), который работает с подключившимся клиентом, и сразу возвращается к
    ожиданию следующих подключений. Потоки отсоединяются (`detach`) и завершаются самостоятельно при отключении клиента.
    @warning Метод не возвращает управление, пока не произойдёт ошибка!
    @throw std::runtime_error При ошибке прослушивания или приёма подключения. */
    void run();

  protected:

    /*! Обрабатывает подключение одного клиента (выполняется в отдельном потоке).
    @details Метод создаёт читатель сообщений и обработчик команд, после чего в цикле читает запрос, получает от
    обработчика ответ и отправляет его клиенту. Цикл завершается при команде `BYE`, разрыве соединения или ошибке
    протокола. Все исключения перехватываются внутри метода (непойманное исключение в потоке завершило бы весь
    процесс), клиентский сокет закрывается всегда.
    @param s Клиентский сокет (метод становится его владельцем и закрывает его).
    @param peer Адрес клиента в виде строки `ip:порт` для сообщений журнала. */
    void handleConnection(const int s, const std::string peer);

    /*! Выводит информационное сообщение (если включён подробный вывод). Потокобезопасно.
    @param message Сообщение. */
    void log(const std::string& message);

    /*! Выводит сообщение об ошибке (всегда). Потокобезопасно.
    @param message Сообщение. */
    void logError(const std::string& message);

    int _server_socket;                    ///< Серверный сокет для подключения клиентов.
    UserStore _store;                      ///< Хранилище переменных пользователей, общее для всех потоков.
    bool _verbose;                         ///< Подробный вывод в журнал.
    std::mutex _log_mutex;                 ///< Мьютекс, не дающий потокам перемешивать строки журнала.
    std::atomic<unsigned> _active_clients; ///< Число клиентов, обслуживаемых в данный момент.
  };

} // ssd namespace


#endif // MULTITHREAD_CALCULATOR_SERVER_HPP
```

## `src/server/multithread_calculator_server.cpp`

```cpp
/*! @file multithread_calculator_server.cpp
Исходный файл многопоточного сервера сетевого калькулятора на базе сокетов Беркли.
@date 2026.12.10 */

#include "server/multithread_calculator_server.hpp"

#include <cerrno>
#include <system_error>
#include <thread>

#include "common/net_utils.hpp"
#include "server/command_processor.hpp"


//using namespace std; // Вызывает неопределённость при работе с системными вызовами `bind(2)`, `open(2)`!
using namespace ssd;

namespace {

  /// Заменяет управляющие символы на `?`, чтобы данные клиента не могли испортить вывод в терминал сервера.
  std::string sanitize(std::string s) {
    for (std::string::size_type i = 0; i < s.size(); i++) {
      const unsigned char c = static_cast<unsigned char>(s[i]);
      if (c < 0x20 || c == 0x7F) {
        s[i] = '?';
      }
    }
    return s;
  }

} // anonymous namespace

// Конструктор.
MultithreadCalculatorServer::MultithreadCalculatorServer(const std::string& h, const unsigned short p,
                                                         const std::string& f, const bool v)
  : _server_socket(-1), _store(f), _verbose(v), _active_clients(0) {
  // Создание сокета.
  _server_socket = socket(AF_INET, SOCK_STREAM, 0);
  if (_server_socket < 0) {
    throw std::runtime_error("[MultithreadCalculatorServer::MultithreadCalculatorServer] socket(2) call error");
  }
  // Разрешение повторного связывания адреса сразу после перезапуска сервера (иначе bind(2) может завершиться ошибкой
  // из-за соединений в состоянии TIME_WAIT).
  int enable = 1;
  setsockopt(_server_socket, SOL_SOCKET, SO_REUSEADDR, &enable, sizeof(enable));
  // Подготовка сетевого адреса для связывания.
  sockaddr_in server_address;
  try {
    server_address = makeAddress(h, p); // Преобразование названия хоста в IP-адрес.
  } catch (...) {
    close(_server_socket);
    throw;
  }
  // Связывание сокета с заданным сетевым адресом.
  if (bind(_server_socket, reinterpret_cast<const sockaddr*>(&server_address), sizeof(server_address)) != 0) {
    close(_server_socket);
    throw std::runtime_error(std::string("[MultithreadCalculatorServer::MultithreadCalculatorServer] "
                                         "bind(2) call error: ") + strerror(errno));
  }
  std::cout << "[MultithreadCalculatorServer::MultithreadCalculatorServer] Ready on " << h << ":" << p
            << ", users loaded: " << _store.size() << (f.empty() ? " (data is not saved)" : ", data file: " + f)
            << std::endl;
}

// Деструктор.
MultithreadCalculatorServer::~MultithreadCalculatorServer() {
  if (_server_socket >= 0) {
    close(_server_socket);
  }
}

// Основной метод.
void MultithreadCalculatorServer::run() {
  if (listen(_server_socket, CONNECTION_QUEUE_SIZE) != 0) {
    throw std::runtime_error("[MultithreadCalculatorServer::run] listen(2) call error");
  }
  while (1) {
    sockaddr_in client_address;
    socklen_t address_size = sizeof(client_address);
    // Ожидание запроса подключения клиента для обработки.
    int client_socket = accept(_server_socket, reinterpret_cast<sockaddr*>(&client_address), &address_size);
    if (client_socket < 0) {
      if (errno == EINTR || errno == ECONNABORTED) {
        continue; // Прерывание сигналом или отказ клиента до завершения подключения — не фатально.
      }
      if (errno == EMFILE || errno == ENFILE) {
        logError("[MultithreadCalculatorServer::run] too many open files, waiting");
        usleep(100000);
        continue;
      }
      throw std::runtime_error(std::string("[MultithreadCalculatorServer::run] accept(2) call error: ") +
                               strerror(errno));
    }
    char client_host[INET_ADDRSTRLEN];
    inet_ntop(AF_INET, &client_address.sin_addr, client_host, sizeof(client_host)); // Потокобезопасная версия.
    const std::string peer = std::string(client_host) + ":" + std::to_string(ntohs(client_address.sin_port));
    log("[MultithreadCalculatorServer::run] New connection from " + peer);
    try {
      // Поток-потомок работает с клиентом через новый сокет, серверный сокет принадлежит основному потоку.
      std::thread(&MultithreadCalculatorServer::handleConnection, this, client_socket, peer).detach();
    } catch (const std::system_error& e) {
      logError(std::string("[MultithreadCalculatorServer::run] cannot create thread: ") + e.what());
      close(client_socket); // Поток не создан — сокет закрываем сами, сервер продолжает работать.
    }
  }
}

// Обработка подключения клиента.
void MultithreadCalculatorServer::handleConnection(const int s, const std::string peer) {
  _active_clients++;
  try {
    LineReader reader(s);
    CommandProcessor processor(_store);
    std::string request;
    while (reader.readLine(request)) {
      bool finished = false;
      const std::string response = processor.process(request, finished);
      if (_verbose && request.compare(0, 4, protocol::CMD_PERF) != 0) { // Запросы PERF не выводим: их тысячи.
        log("[" + peer + "] " + (processor.userName().empty() ? "?" : processor.userName()) + ": " + sanitize(request) +
            " -> " + response);
      }
      sendLine(s, response);
      if (finished) {
        break;
      }
    }
    log("[MultithreadCalculatorServer::handleConnection] Connection closed: " + peer);
  } catch (const ProtocolError& e) {
    logError("[" + peer + "] protocol error: " + e.what());
    try {
      sendLine(s, std::string(protocol::RESP_ERR) + " " + protocol::ERR_TOO_LONG + " сообщение слишком длинное");
    } catch (...) {}
  } catch (const std::exception& e) {
    logError("[" + peer + "] " + e.what());
  } catch (...) {
    logError("[" + peer + "] unexpected error");
  }
  shutdown(s, SHUT_RDWR);
  close(s);
  _active_clients--;
}

// Вывод информационного сообщения.
void MultithreadCalculatorServer::log(const std::string& message) {
  if (!_verbose) {
    return;
  }
  std::lock_guard<std::mutex> lock(_log_mutex);
  std::cout << message << std::endl;
}

// Вывод сообщения об ошибке.
void MultithreadCalculatorServer::logError(const std::string& message) {
  std::lock_guard<std::mutex> lock(_log_mutex);
  std::cerr << message << std::endl;
}
```

## `src/server/server_main.cpp`

```cpp
/*! @file server_main.cpp
Главный файл приложения сервера сетевого калькулятора на базе сокетов Беркли.
@date 2026.12.10 */

#include <iostream>
#include <string>
#include <signal.h>
#include <unistd.h>

#include "server/multithread_calculator_server.hpp"


/*! Главная функция создаёт экземпляр @p ssd::MultithreadCalculatorServer и запускает его основной метод.
@details Функция проверяет аргументы запуска для поиска ключей `-h`, `-p`, `-f`, `-q`, отключает сигнал `SIGPIPE`
(запись в закрытое клиентом соединение должна приводить к ошибке `send(2)`, а не к завершению процесса), создаёт
экземпляр сервера @p ssd::MultithreadCalculatorServer и запускает его работу вызовом
@p ssd::MultithreadCalculatorServer::run . Далее следует блок обработки исключений c последующим выходом из программы.
@dot
  digraph main {
    ranksep=0.25;
    node [shape=box,fontsize="10",fixedsize=true,width=2,height=0.3] # для всех по-умолчанию
    edge [arrowsize=0.5] # для всех по-умолчанию
    Beg [label="Начало",shape=ellipse]
    End [label="Конец",shape=ellipse]
    A [label="Проверка аргументов"]
    B [label="Игнорирование SIGPIPE"]
    C [label="Создание сервера"]
    D [label="Запуск работы сервера"]
    E [label="Обработка исключений"]
    Beg->A->B->C->D->End
    C->E
    D->E->End
  }
@enddot */
int main(int argc, char** argv) {
  // Обработка аргументов.
  int opt;
  std::string host = "0.0.0.0";
  short unsigned port = 1024u;
  std::string data_file = "users.db";
  bool verbose = true;
  while ((opt = getopt(argc, argv, "h:p:f:q")) != -1) {
    switch (opt) {
    case 'h':
      host = optarg;
      break;
    case 'p':
      port = static_cast<unsigned short>(atoi(optarg));
      break;
    case 'f':
      data_file = optarg;
      break;
    case 'q':
      verbose = false;
      break;
    default:
      std::cerr << "Usage: " << argv[0] << " [-h host] [-p port] [-f data_file] [-q]" << std::endl;
      return 1;
    }
  }
  // Запись в разорванное клиентом соединение не должна завершать сервер.
  signal(SIGPIPE, SIG_IGN);
  // Создание сервера и запуск его работы.
  try {
    ssd::MultithreadCalculatorServer server(host, port, data_file, verbose);
    server.run();
  } catch(const std::runtime_error& e) {
    std::cerr << "CalculatorServer application error: " << e.what() << std::endl;
    return 1;
  } catch(...) {
    std::cerr << "CalculatorServer application error: unexpected error" << std::endl;
    return 2;
  }
  // Корректное завершение работы.
  std::cout << "CalculatorServer application finished" << std::endl;
  return 0;
}
```

## `src/client/client.hpp`

```cpp
/*! @file client.hpp
Заголовочный файл сетевой части клиента калькулятора на базе сокетов Беркли.
@date 2026.12.10 */

#ifndef CLIENT_HPP
#define CLIENT_HPP

#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>
#include <sys/socket.h>
#include <netdb.h>
#include <unistd.h>

#include "common/net_utils.hpp"


/// Пространство имён учебных примеров дисциплины "Разработка программных систем".
namespace ssd {

  /*! Класс сетевой части клиента с использованием сокетов Беркли (протокол TCP).
  @details Класс отвечает только за обмен сообщениями с сервером: подключение, отправку запроса и получение ответа.
  Взаимодействие с пользователем вынесено в класс @ref ConsoleUI. */
  class Client {
  public:

    /*! Создаёт экземпляр клиента.
    @details Конструктор создаёт сокет клиента. Связывание с локальным адресом не требуется: операционная система
    выберет адрес и порт автоматически при вызове `connect(2)`. В случае ошибки вызывает исключение.
    @throw std::runtime_error При ошибке создания сокета. */
    Client();

    /*! Закрывает сокет при удалении экземпляра клиента. */
    ~Client();

    /*! Устанавливает соединение с сервером.
    @throw std::runtime_error При ошибке разрешения имени или подключения.
    @param h Адрес (название хоста) сервера.
    @param p Порт сервера. */
    void connectTo(const std::string& h, const unsigned short p);

    /*! Отправляет запрос серверу и ждёт ответа.
    @throw std::runtime_error При ошибке отправки или приёма, а также если сервер закрыл соединение.
    @param request Запрос без завершающего `\n`.
    @return Ответ сервера без завершающего `\n`. */
    std::string exchange(const std::string& request);

    /*! Выполняет тестирование производительности сервера.
    @details Отправляет @a n запросов `PERF` с «полезной нагрузкой» из @a size символов, каждый раз ожидая ответа
    `OK`. Измеряет общее время и время ожидания ответа на один запрос, выводит результаты на стандартный вывод.
    @throw std::runtime_error При ошибке обмена или неожиданном ответе сервера.
    @param n Число запросов.
    @param size Размер данных в каждом запросе, байт. */
    void performanceTest(const unsigned n, const unsigned size);

  protected:

    int _socket;                         ///< Сокет для подключения к серверу.
    std::unique_ptr<LineReader> _reader; ///< Читатель ответов сервера (создаётся после подключения).
  };

} // ssd namespace


#endif // CLIENT_HPP
```

## `src/client/client.cpp`

```cpp
/*! @file client.cpp
Исходный файл сетевой части клиента калькулятора на базе сокетов Беркли.
@date 2026.12.10 */

#include "client/client.hpp"

#include <chrono>
#include <cerrno>


//using namespace std; // Вызывает неопределённость при работе с системными вызовами `bind(2)`, `open(2)`!
using namespace ssd;

// Конструктор.
Client::Client() {
  // Создание сокета.
  _socket = socket(AF_INET, SOCK_STREAM, 0);
  if (_socket < 0) {
    throw std::runtime_error("[Client::Client] socket(2) call error");
  }
}

// Деструктор.
Client::~Client() {
  // Закрытие сокета.
  shutdown(_socket, SHUT_RDWR);
  close(_socket);
}

// Подключение к серверу.
void Client::connectTo(const std::string& h, const unsigned short p) {
  // Подготовка сетевого адреса для подключения.
  sockaddr_in server_address = makeAddress(h, p);
  // Запрос на подключение (установку соединения) к серверу.
  if (connect(_socket, reinterpret_cast<const sockaddr*>(&server_address), sizeof(server_address)) != 0) {
    throw std::runtime_error(std::string("[Client::connectTo] connect(2) call error: ") + strerror(errno));
  }
  _reader.reset(new LineReader(_socket));
}

// Обмен сообщениями.
std::string Client::exchange(const std::string& request) {
  if (!_reader) {
    throw std::runtime_error("[Client::exchange] not connected");
  }
  sendLine(_socket, request);
  std::string response;
  if (!_reader->readLine(response)) {
    throw std::runtime_error("[Client::exchange] connection closed by server");
  }
  return response;
}

// Тестирование производительности.
void Client::performanceTest(const unsigned n, const unsigned size) {
  typedef std::chrono::steady_clock Clock;
  const std::string request = std::string(protocol::CMD_PERF) + (size > 0 ? " " + std::string(size, 'x') : "");
  std::chrono::duration<double> max_latency(0);
  const Clock::time_point begin = Clock::now();
  for (unsigned i = 0; i < n; i++) {
    const Clock::time_point start = Clock::now();
    const std::string response = exchange(request);
    const std::chrono::duration<double> latency = Clock::now() - start;
    if (latency > max_latency) {
      max_latency = latency;
    }
    if (response != protocol::RESP_OK) {
      throw std::runtime_error("[Client::performanceTest] unexpected response: " + response);
    }
  }
  const std::chrono::duration<double> total = Clock::now() - begin;
  std::cout << "[Client::performanceTest] requests: " << n << ", payload: " << size << " b"
            << ", total: " << total.count() << " s"
            << ", rate: " << (total.count() > 0 ? n / total.count() : 0) << " req/s"
            << ", average latency: " << (n > 0 ? total.count() / n * 1000. : 0) << " ms"
            << ", max latency: " << max_latency.count() * 1000. << " ms" << std::endl;
}
```

## `src/client/console_ui.hpp`

```cpp
/*! @file console_ui.hpp
Заголовочный файл консольного интерфейса клиента калькулятора.
@date 2026.12.10 */

#ifndef CONSOLE_UI_HPP
#define CONSOLE_UI_HPP

#include <iostream>
#include <string>
#include <vector>

#include "client/client.hpp"


/// Пространство имён учебных примеров дисциплины "Разработка программных систем".
namespace ssd {

  /*! Консольный интерфейс пользователя калькулятора.
  @details Класс читает команды пользователя на русском (или английском) языке, переводит их в запросы сетевого
  протокола, отправляет через @ref Client и выводит ответ в понятном виде. Хранит историю выполненных команд.

  Команды пользователя:
  - `X = <выражение>` (также `Y`, `Z`) — присвоить значение переменной;
  - `вычислить <выражение>` (`calc`) — вычислить выражение, не меняя переменных;
  - `показать` (`show`) — показать значения переменных;
  - `история` (`history`) — показать историю команд; `!N` — повторить команду номер N из истории;
  - `помощь` (`help`) — справка;
  - `выход` (`exit`, `quit`) — завершить работу. */
  class ConsoleUI {
  public:

    /*! Создаёт интерфейс.
    @param c Сетевая часть клиента (уже подключённая к серверу).
    @param u Имя пользователя; если пустое, оно будет запрошено у пользователя.
    @param v Выводить ли служебные строки протокола (`>>` запрос, `<<` ответ). */
    ConsoleUI(Client& c, const std::string& u = "", const bool v = false);

    /*! Запускает диалог с пользователем.
    @details Выполняет представление серверу командой `HELLO`, затем в цикле читает команды со стандартного ввода
    до команды выхода или конца ввода, после чего отправляет `BYE`.
    @throw std::runtime_error При сетевой ошибке. */
    void run();

  protected:

    /// Запись истории команд.
    struct HistoryItem {
      std::string command; ///< Команда в том виде, как её ввёл пользователь.
      std::string result;  ///< Краткий результат выполнения.
    };

    /*! Обрабатывает одну введённую строку.
    @param line Строка, введённая пользователем.
    @return `false`, если нужно завершить работу. */
    bool handleLine(const std::string& line);

    /*! Отправляет запрос серверу и выводит ответ.
    @param request Запрос протокола.
    @param command Команда пользователя для записи в историю.
    @param variable Имя переменной для команд присваивания (для красивого вывода), иначе `0`. */
    void sendRequest(const std::string& request, const std::string& command, const char variable);

    /*! Выводит справку. */
    void printHelp() const;

    /*! Выводит историю команд. */
    void printHistory() const;

    /*! Преобразует ответ с ошибкой в читаемую строку.
    @param response Ответ сервера вида `ERR <КОД> <текст>`.
    @return Строка для вывода пользователю. */
    static std::string describeError(const std::string& response);

    Client& _client;                    ///< Сетевая часть клиента.
    std::string _user;                  ///< Имя пользователя.
    bool _verbose;                      ///< Выводить служебные строки протокола.
    bool _interactive;                  ///< Ввод выполняется с терминала.
    std::vector<HistoryItem> _history;  ///< История команд.
  };

} // ssd namespace


#endif // CONSOLE_UI_HPP
```

## `src/client/console_ui.cpp`

```cpp
/*! @file console_ui.cpp
Исходный файл консольного интерфейса клиента калькулятора.
@date 2026.12.10 */

#include "client/console_ui.hpp"

#include <sstream>
#include <unistd.h>

#include "common/protocol.hpp"


using namespace ssd;

namespace {

  /// Удаляет пробельные символы в начале и конце строки.
  std::string trim(const std::string& s) {
    const std::string::size_type begin = s.find_first_not_of(" \t\r\n");
    if (begin == std::string::npos) {
      return std::string();
    }
    const std::string::size_type end = s.find_last_not_of(" \t\r\n");
    return s.substr(begin, end - begin + 1);
  }

  /// Разделяет строку на первое слово и остаток.
  void splitFirstWord(const std::string& line, std::string& word, std::string& rest) {
    const std::string::size_type end = line.find_first_of(" \t");
    if (end == std::string::npos) {
      word = line;
      rest.clear();
    } else {
      word = line.substr(0, end);
      rest = trim(line.substr(end));
    }
  }

  /// Проверяет, совпадает ли слово с одним из вариантов (русские слова допускаются в нижнем регистре и с заглавной).
  bool isOneOf(const std::string& w, const char* const* variants) {
    for (; *variants != nullptr; variants++) {
      if (w == *variants) {
        return true;
      }
    }
    return false;
  }

  const char* const WORDS_EXIT[]    = {"выход", "Выход", "exit", "quit", "q", nullptr};
  const char* const WORDS_HELP[]    = {"помощь", "Помощь", "help", "?", nullptr};
  const char* const WORDS_HISTORY[] = {"история", "История", "history", nullptr};
  const char* const WORDS_SHOW[]    = {"показать", "Показать", "show", nullptr};
  const char* const WORDS_CALC[]    = {"вычислить", "Вычислить", "calc", nullptr};

} // anonymous namespace

// Конструктор.
ConsoleUI::ConsoleUI(Client& c, const std::string& u, const bool v)
  : _client(c), _user(u), _verbose(v), _interactive(isatty(STDIN_FILENO) != 0) {}

// Основной метод.
void ConsoleUI::run() {
  std::cout << "=== Сетевой калькулятор ===" << std::endl;
  while (_user.empty()) {
    std::cout << "Введите имя пользователя: " << std::flush;
    std::string name;
    if (!std::getline(std::cin, name)) {
      return;
    }
    _user = trim(name);
  }
  // Представление серверу.
  const std::string hello = std::string(protocol::CMD_HELLO) + " " + _user;
  if (_verbose) {
    std::cout << ">> " << hello << std::endl;
  }
  const std::string response = _client.exchange(hello);
  if (_verbose) {
    std::cout << "<< " << response << std::endl;
  }
  if (response.compare(0, 2, protocol::RESP_OK) != 0) {
    std::cout << describeError(response) << std::endl;
    return;
  }
  if (response == "OK KNOWN") {
    std::cout << "С возвращением, " << _user << "! Ваши переменные восстановлены (команда «показать»)." << std::endl;
  } else {
    std::cout << "Здравствуйте, " << _user << "! Вы подключились впервые." << std::endl;
  }
  std::cout << "Введите «помощь» для списка команд." << std::endl;
  // Основной цикл диалога.
  std::string line;
  while (true) {
    if (_interactive) {
      std::cout << "[" << _user << "]> " << std::flush;
    }
    if (!std::getline(std::cin, line)) {
      break; // Конец ввода (Ctrl+D или конец файла).
    }
    if (!_interactive) {
      std::cout << "[" << _user << "]> " << line << std::endl; // Эхо команды для читаемости журнала.
    }
    if (!handleLine(line)) {
      break;
    }
  }
  // Корректное завершение сеанса.
  try {
    const std::string bye = _client.exchange(protocol::CMD_BYE);
    if (_verbose) {
      std::cout << ">> " << protocol::CMD_BYE << std::endl << "<< " << bye << std::endl;
    }
  } catch (const std::exception&) {
    // Сервер мог уже закрыть соединение — для завершения это не важно.
  }
  std::cout << "До свидания!" << std::endl;
}

// Обработка введённой строки.
bool ConsoleUI::handleLine(const std::string& input) {
  std::string line = trim(input);
  if (line.empty()) {
    return true;
  }
  // Повтор команды из истории: !N
  if (line[0] == '!') {
    const std::string number = line.substr(1);
    unsigned index = 0;
    if (number.empty() || number.find_first_not_of("0123456789") != std::string::npos || number.size() > 6 ||
        (index = static_cast<unsigned>(std::stoul(number))) < 1 || index > _history.size()) {
      std::cout << "Ошибка: в истории нет команды с таким номером (см. «история»)." << std::endl;
      return true;
    }
    line = _history[index - 1].command;
    std::cout << "(повтор) " << line << std::endl;
  }
  std::string word, rest;
  splitFirstWord(line, word, rest);

  if (isOneOf(word, WORDS_EXIT)) {
    return false;
  } else if (isOneOf(word, WORDS_HELP)) {
    printHelp();
  } else if (isOneOf(word, WORDS_HISTORY)) {
    printHistory();
  } else if (isOneOf(word, WORDS_SHOW)) {
    sendRequest(protocol::CMD_SHOW, line, 0);
  } else if (isOneOf(word, WORDS_CALC)) {
    if (rest.empty()) {
      std::cout << "Ошибка: после «вычислить» нужно указать выражение." << std::endl;
    } else {
      sendRequest(std::string(protocol::CMD_CALC) + " " + rest, line, 0);
    }
  } else {
    // Присваивание: <буква> = <выражение>
    const std::string::size_type equal = line.find('=');
    const std::string left = (equal == std::string::npos) ? std::string() : trim(line.substr(0, equal));
    if (left.size() == 1 && ((left[0] >= 'a' && left[0] <= 'z') || (left[0] >= 'A' && left[0] <= 'Z'))) {
      const std::string expression = trim(line.substr(equal + 1));
      if (expression.empty()) {
        std::cout << "Ошибка: после знака «=» нужно указать выражение." << std::endl;
      } else {
        sendRequest(std::string(protocol::CMD_SET) + " " + left + " " + expression, line, left[0]);
      }
    } else {
      std::cout << "Ошибка: неизвестная команда. Введите «помощь» для списка команд." << std::endl;
    }
  }
  return true;
}

// Отправка запроса и вывод результата.
void ConsoleUI::sendRequest(const std::string& request, const std::string& command, const char variable) {
  if (_verbose) {
    std::cout << ">> " << request << std::endl;
  }
  const std::string response = _client.exchange(request);
  if (_verbose) {
    std::cout << "<< " << response << std::endl;
  }
  HistoryItem item;
  item.command = command;
  if (response.compare(0, 3, protocol::RESP_ERR) == 0) {
    const std::string text = describeError(response);
    std::cout << text << std::endl;
    item.result = text;
  } else if (request == protocol::CMD_SHOW) {
    // Ответ: OK X=1 Y=undef Z=3
    std::istringstream stream(response.substr(2));
    std::string token, summary;
    while (stream >> token) {
      const std::string::size_type eq = token.find('=');
      if (eq == std::string::npos) {
        continue;
      }
      const std::string value = (token.substr(eq + 1) == "undef") ? "не определена" : token.substr(eq + 1);
      std::cout << "  " << token.substr(0, eq) << " = " << value << std::endl;
      summary += (summary.empty() ? "" : ", ") + token.substr(0, eq) + "=" + token.substr(eq + 1);
    }
    item.result = summary;
  } else {
    const std::string value = trim(response.substr(2));
    if (variable != 0) {
      std::cout << "  " << static_cast<char>(toupper(variable)) << " = " << value << std::endl;
    } else {
      std::cout << "  = " << value << std::endl;
    }
    item.result = value;
  }
  _history.push_back(item);
}

// Справка.
void ConsoleUI::printHelp() const {
  std::cout << "Команды:\n"
            << "  X = <выражение>        присвоить значение переменной (X, Y или Z)\n"
            << "  вычислить <выражение>  вычислить выражение, не меняя переменных\n"
            << "  показать               показать значения X, Y, Z\n"
            << "  история                показать историю команд\n"
            << "  !N                     повторить команду номер N из истории\n"
            << "  помощь                 эта справка\n"
            << "  выход                  завершить работу\n"
            << "Выражение: целые числа, переменные X, Y, Z, операции + - * / и скобки.\n"
            << "Пример: X = 2 + 3 * 4   вычислить (X - 4) / 2" << std::endl;
}

// История команд.
void ConsoleUI::printHistory() const {
  if (_history.empty()) {
    std::cout << "История пуста." << std::endl;
    return;
  }
  for (std::vector<HistoryItem>::size_type i = 0; i < _history.size(); i++) {
    std::cout << "  " << (i + 1) << ". " << _history[i].command << "   -> " << _history[i].result << std::endl;
  }
}

// Описание ошибки.
std::string ConsoleUI::describeError(const std::string& response) {
  // Формат: ERR <КОД> <текст>
  std::istringstream stream(response);
  std::string prefix, code;
  stream >> prefix >> code;
  std::string text;
  std::getline(stream, text);
  return "Ошибка [" + code + "]: " + trim(text);
}
```

## `src/client/client_main.cpp`

```cpp
/*! @file client_main.cpp
Главный файл клиента сетевого калькулятора на базе сокетов Беркли.
@date 2026.12.10 */

#include <iostream>
#include <unistd.h>

#include "client/client.hpp"
#include "client/console_ui.hpp"

/*! Главная функция создаёт экземпляр @p ssd::Client, подключается к серверу и запускает диалог с пользователем
(@p ssd::ConsoleUI::run ) либо тестирование производительности (@p ssd::Client::performanceTest ).
@details Функция проверяет аргументы запуска для поиска ключей `-h`, `-p`, `-u`, `-t`, `-s`, `-v`. Далее следует блок
обработки исключений и выход из программы. */
int main(int argc, char** argv) {
  // Обработка аргументов.
  int opt;
  std::string host = "localhost";
  short unsigned port = 1024u;
  std::string user;
  unsigned requests = 0;   // 0 — обычный режим, >0 — тестирование производительности.
  unsigned payload = 16;
  bool verbose = false;
  while ((opt = getopt(argc, argv, "h:p:u:t:s:v")) != -1) {
    switch (opt) {
    case 'h':
      host = optarg;
      break;
    case 'p':
      port = static_cast<unsigned short>(atoi(optarg));
      break;
    case 'u':
      user = optarg;
      break;
    case 't':
      requests = static_cast<unsigned>(atoi(optarg));
      break;
    case 's':
      payload = static_cast<unsigned>(atoi(optarg));
      break;
    case 'v':
      verbose = true;
      break;
    default:
      std::cerr << "Usage: " << argv[0] << " [-h host] [-p port] [-u user] [-t requests [-s payload_bytes]] [-v]"
                << std::endl;
      return 1;
    }
  }
  // Создание клиента и запуск его работы.
  try {
    ssd::Client client;
    client.connectTo(host, port);
    if (requests > 0) {
      client.performanceTest(requests, payload);
      client.exchange(ssd::protocol::CMD_BYE);
    } else {
      ssd::ConsoleUI ui(client, user, verbose);
      ui.run();
    }
  } catch(const std::runtime_error& e) {
    std::cerr << "Client application error: " << e.what() << std::endl;
    return 1;
  } catch(...) {
    std::cerr << "Client application error: unexpected error" << std::endl;
    return 2;
  }
  // Корректное завершение работы.
  return 0;
}
```

