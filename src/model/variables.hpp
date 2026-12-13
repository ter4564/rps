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
