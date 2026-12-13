/*! @file user_store.cpp
Исходный файл потокобезопасного хранилища переменных пользователей.
@date 2026.12.10 */

#include "model/user_store.hpp"

#include <cstdio>
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>


using namespace ssd;

// Конструктор.
UserStore::UserStore(const std::string& f) : _file(f) {
  if (!_file.empty()) {
    load();
  }
}

// Проверка наличия пользователя.
bool UserStore::contains(const std::string& name) {
  std::lock_guard<std::mutex> lock(_mutex);
  return _users.find(name) != _users.end();
}

// Получение копии переменных.
Variables UserStore::get(const std::string& name) {
  std::lock_guard<std::mutex> lock(_mutex);
  std::map<std::string, Variables>::const_iterator it = _users.find(name);
  return (it == _users.end()) ? Variables() : it->second;
}

// Атомарное изменение переменных.
void UserStore::modify(const std::string& name, const std::function<bool(Variables&)>& f) {
  std::lock_guard<std::mutex> lock(_mutex);
  std::map<std::string, Variables>::iterator it = _users.find(name);
  Variables work = (it == _users.end()) ? Variables() : it->second; // Рабочая копия.
  if (f(work)) { // Исключение из f покидает метод, хранилище остаётся нетронутым.
    _users[name] = work;
    try {
      save();
    } catch (const std::exception& e) {
      // Значение в памяти уже изменено; ошибка записи на диск не должна ломать ответ клиенту.
      std::cerr << "[UserStore::modify] " << e.what() << std::endl;
    }
  }
}

// Число пользователей.
std::size_t UserStore::size() {
  std::lock_guard<std::mutex> lock(_mutex);
  return _users.size();
}

// Загрузка из файла.
void UserStore::load() {
  std::ifstream in(_file.c_str());
  if (!in.is_open()) {
    return; // Файла ещё нет — это нормально для первого запуска.
  }
  std::string line;
  unsigned line_number = 0;
  while (std::getline(in, line)) {
    line_number++;
    if (line.empty()) {
      continue;
    }
    std::istringstream stream(line);
    std::string name;
    std::string tokens[Variables::COUNT];
    Variables vars;
    bool correct = static_cast<bool>(stream >> name);
    for (int i = 0; correct && i < Variables::COUNT; i++) {
      if (!(stream >> tokens[i])) {
        correct = false;
      } else if (tokens[i] != "-") {
        try {
          std::size_t used = 0;
          vars.value[i] = std::stoll(tokens[i], &used);
          vars.defined[i] = true;
          correct = (used == tokens[i].size());
        } catch (const std::exception&) {
          correct = false;
        }
      }
    }
    if (!correct) {
      std::cerr << "[UserStore::load] " << _file << ":" << line_number << ": skipped malformed line" << std::endl;
      continue;
    }
    _users[name] = vars;
  }
}

// Сохранение в файл.
void UserStore::save() {
  if (_file.empty()) {
    return;
  }
  const std::string temporary = _file + ".tmp";
  {
    std::ofstream out(temporary.c_str(), std::ios::trunc);
    if (!out.is_open()) {
      throw std::runtime_error("[UserStore::save] cannot open " + temporary);
    }
    for (std::map<std::string, Variables>::const_iterator it = _users.begin(); it != _users.end(); ++it) {
      out << it->first;
      for (int i = 0; i < Variables::COUNT; i++) {
        if (it->second.defined[i]) {
          out << ' ' << it->second.value[i];
        } else {
          out << " -";
        }
      }
      out << '\n';
    }
    out.flush();
    if (!out) {
      throw std::runtime_error("[UserStore::save] write error to " + temporary);
    }
  }
  if (std::rename(temporary.c_str(), _file.c_str()) != 0) {
    throw std::runtime_error("[UserStore::save] rename(2) call error for " + _file);
  }
}
