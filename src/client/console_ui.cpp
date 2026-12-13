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
