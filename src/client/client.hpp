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
