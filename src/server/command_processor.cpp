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
