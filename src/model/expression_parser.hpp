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
