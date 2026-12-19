// =====================================================================
//  FieldStorage.h — збереження поля у файл і завантаження з файлу.
//
//  IFieldStorage — ІНТЕРФЕЙС: "сховище, куди можна покласти поле".
//  TextFileStorage — сховище у звичайному текстовому файлі, де
//  кожен рядок — рядок поля: '#' — жива клітинка, '.' — мертва.
//  Такий файл можна відкрити й навіть намалювати в Блокноті.
// =====================================================================
#pragma once
#include <string>
#include <vector>
#include <fstream>
#include <stdexcept>

// Інтерфейс сховища.
class IFieldStorage {
public:
    virtual ~IFieldStorage() {}
    virtual void save(const std::vector<std::string>& drawing) = 0;
    virtual std::vector<std::string> load() = 0;
    virtual std::string getName() const = 0;
};

// Сховище в текстовому файлі.
// Якщо щось пішло не так — "кидає" виняток runtime_error зі зрозумілим текстом.
class TextFileStorage : public IFieldStorage {
private:
    std::string fileName;

    // Перевіряє один рядок файлу: дозволені лише '.' і '#'.
    void checkRow(const std::string& row, int rowNumber) const {
        for (char symbol : row) {
            if (symbol != '.' && symbol != '#') {
                throw std::runtime_error("Файл " + fileName + " пошкоджений: у рядку " +
                    std::to_string(rowNumber) + " є символ «" + std::string(1, symbol) +
                    "». Дозволені лише '.' і '#'");
            }
        }
    }

public:
    explicit TextFileStorage(const std::string& fileName) {
        this->fileName = fileName;
    }

    std::string getName() const override { return fileName; }

    // Записує малюнок поля у файл, рядок за рядком.
    void save(const std::vector<std::string>& drawing) override {
        std::ofstream file(fileName);
        if (!file.is_open()) {
            throw std::runtime_error("Не вдалося створити файл " + fileName);
        }
        for (const std::string& row : drawing) {
            file << row << "\n";
        }
    }

    // Читає малюнок поля з файлу і перевіряє, що він правильний.
    std::vector<std::string> load() override {
        std::ifstream file(fileName);
        if (!file.is_open()) {
            throw std::runtime_error("Файл " + fileName + " не знайдено. Спочатку натисніть «Зберегти»");
        }
        std::vector<std::string> drawing;
        std::string row;
        while (std::getline(file, row)) {
            if (!row.empty() && row.back() == '\r') row.pop_back();  // кінці рядків Windows
            checkRow(row, (int)drawing.size() + 1);
            drawing.push_back(row);
        }
        if (drawing.empty()) {
            throw std::runtime_error("Файл " + fileName + " порожній");
        }
        return drawing;
    }
};
