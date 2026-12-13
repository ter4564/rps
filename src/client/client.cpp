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
