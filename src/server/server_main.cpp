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
