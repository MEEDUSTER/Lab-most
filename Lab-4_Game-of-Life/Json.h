// =====================================================================
//  Json.h — маленькі помічники, щоб прочитати дані з JSON-запиту.
//
//  Браузер надсилає запит, наприклад:  {"x": 5, "y": 7}
//  Нам потрібно лише дістати з нього окремі значення за назвою.
//  Повний розбір JSON тут не потрібен, тому все зроблено вручну,
//  найпростішим способом: знайти "назва", потім двокрапку, потім значення.
// =====================================================================
#pragma once
#include <string>
#include <stdexcept>
#include <cctype>

// Знаходить, де в JSON починається значення для ключа name.
// Повертає позицію або -1, якщо такого ключа немає.
inline int findJsonValue(const std::string& json, const std::string& name) {
    size_t keyPosition = json.find("\"" + name + "\"");
    if (keyPosition == std::string::npos) return -1;
    size_t colon = json.find(':', keyPosition);
    if (colon == std::string::npos) return -1;
    size_t position = colon + 1;
    while (position < json.size() && json[position] == ' ') position++;   // пропускаємо пробіли
    return (int)position;
}

// Перевіряє, що тіло запиту схоже на JSON-об'єкт {...}.
inline void checkIsJsonObject(const std::string& json) {
    if (json.empty() || json[0] != '{' || json.back() != '}') {
        throw std::invalid_argument("Тіло запиту має бути JSON-об'єктом, наприклад {\"x\": 5}");
    }
}

// Читає ціле число: readJsonNumber("{\"x\": 5}", "x") поверне 5.
inline int readJsonNumber(const std::string& json, const std::string& name) {
    int position = findJsonValue(json, name);
    if (position < 0) throw std::invalid_argument("У запиті немає поля \"" + name + "\"");
    std::string digits;
    if (json[position] == '-') {
        digits += '-';
        position++;
    }
    while (position < (int)json.size() && std::isdigit((unsigned char)json[position])) {
        digits += json[position];
        position++;
    }
    if (digits.empty() || digits == "-" || digits.size() > 9) {
        throw std::invalid_argument("Поле \"" + name + "\" має бути цілим числом");
    }
    return std::stoi(digits);
}

// Читає текст: readJsonText("{\"rule\": \"seeds\"}", "rule") поверне seeds.
inline std::string readJsonText(const std::string& json, const std::string& name) {
    int position = findJsonValue(json, name);
    if (position < 0) throw std::invalid_argument("У запиті немає поля \"" + name + "\"");
    if (json[position] != '"') throw std::invalid_argument("Поле \"" + name + "\" має бути текстом у лапках");
    size_t end = json.find('"', position + 1);
    if (end == std::string::npos) throw std::invalid_argument("Поле \"" + name + "\" не закрите лапками");
    return json.substr(position + 1, end - position - 1);
}
