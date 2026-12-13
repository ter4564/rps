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
