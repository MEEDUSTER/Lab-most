// =====================================================================
//  Logger.h — журнал подій (логування).
//
//  ILogger — ІНТЕРФЕЙС: "хтось, хто вміє записувати події".
//  FileLogger — справжній журнал, який пише у файл life.log.
//
//  Решта програми знає лише про ILogger. Тому в тестах замість
//  FileLogger можна підставити "тихий" журнал, що нічого не пише у файл.
// =====================================================================
#pragma once
#include <string>
#include <vector>
#include <fstream>
#include <iostream>
#include <ctime>

// Інтерфейс журналу: лише список методів, без коду.
class ILogger {
public:
    virtual ~ILogger() {}
    virtual void info(const std::string& message) = 0;      // звичайна подія
    virtual void warning(const std::string& message) = 0;   // щось не так, але працюємо далі
    virtual void error(const std::string& message) = 0;     // серйозна проблема
    virtual std::vector<std::string> getRecentLines() const = 0;  // останні записи
};

// Журнал, який дописує кожну подію в кінець текстового файлу.
class FileLogger : public ILogger {
private:
    std::ofstream file;
    std::vector<std::string> recentLines;   // останні записи — для панелі на сторінці
    const int MAX_RECENT_LINES = 200;

    // Поточні дата й час, наприклад "2026-12-11 13:45:07".
    std::string currentTime() const {
        std::time_t now = std::time(nullptr);
        char text[32];
        std::strftime(text, sizeof(text), "%Y-%m-%d %H:%M:%S", std::localtime(&now));
        return text;
    }

    // Спільна частина для info/warning/error: сформувати рядок і записати.
    void write(const std::string& level, const std::string& message) {
        std::string line = currentTime() + " [" + level + "] " + message;
        file << line << std::endl;            // endl одразу зберігає рядок на диск
        recentLines.push_back(line);
        if ((int)recentLines.size() > MAX_RECENT_LINES) {
            recentLines.erase(recentLines.begin());   // найстаріший запис прибираємо
        }
        if (level != "INFO") std::cout << line << std::endl;  // важливе — ще й у консоль
    }

public:
    // Відкриває файл журналу. Режим app — дописувати в кінець, а не стирати.
    explicit FileLogger(const std::string& fileName) {
        file.open(fileName, std::ios::app);
        if (!file.is_open()) std::cout << "Увага: не вдалося відкрити " << fileName << std::endl;
    }

    void info(const std::string& message) override { write("INFO", message); }
    void warning(const std::string& message) override { write("WARNING", message); }
    void error(const std::string& message) override { write("ERROR", message); }
    std::vector<std::string> getRecentLines() const override { return recentLines; }
};
