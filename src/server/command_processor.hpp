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
