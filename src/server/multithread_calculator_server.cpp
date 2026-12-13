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
