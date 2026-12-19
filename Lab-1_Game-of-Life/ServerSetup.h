// =====================================================================
//  ServerSetup.h — ТЕХНІЧНА ЧАСТИНА. Щоб зрозуміти гру, її можна не читати.
//
//  Тут зібрано все "нудне": запуск маленького веб-сервера, відкриття
//  браузера та відправка відповідей у форматі JSON.
//  Уся цікава логіка гри лежить у main.cpp.
// =====================================================================
#pragma once
#include "httplib.h"   // готова бібліотека веб-сервера (cpp-httplib)
#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <mutex>
#include <functional>
#ifdef _WIN32
#include <windows.h>
#include <shellapi.h>
#else
#include <unistd.h>
#endif

using Request = httplib::Request;    // запит, що прийшов від браузера
using Response = httplib::Response;  // відповідь, яку ми повертаємо
using Handler = std::function<void(const Request&, Response&)>;

// Сервер може отримати кілька запитів одночасно.
// Цей "замок" змушує їх виконуватися по черзі, щоб вони не заважали один одному.
inline std::mutex oneRequestAtATime;

// Робить так, щоб у рядку JSON не зламалися лапки та інші спецсимволи.
inline std::string escapeJson(const std::string& text) {
    std::string result;
    for (char symbol : text) {
        if (symbol == '"') result += "\\\"";
        else if (symbol == '\\') result += "\\\\";
        else if (symbol == '\n') result += "\\n";
        else if (symbol == '\r') result += "";
        else result += symbol;
    }
    return result;
}

// Надсилає браузеру відповідь у форматі JSON.
inline void sendJson(Response& response, const std::string& json) {
    response.set_content(json, "application/json; charset=utf-8");
}

// Надсилає браузеру повідомлення про помилку (код 400 = "поганий запит").
inline void sendError(Response& response, const std::string& message) {
    response.status = 400;
    sendJson(response, "{\"error\":\"" + escapeJson(message) + "\"}");
}

// Читає число з адреси запиту, наприклад x=5 з "/toggle?x=5&y=7".
// Повертає false, якщо такого параметра немає або там не число.
inline bool readNumber(const Request& request, const std::string& name, int& value) {
    if (!request.has_param(name)) return false;
    std::string text = request.get_param_value(name);
    try {
        size_t usedSymbols = 0;
        value = std::stoi(text, &usedSymbols);
        return usedSymbols == text.size();
    } catch (...) {
        return false;
    }
}

// Реєструє обробник GET-запиту (запити виконуються по черзі).
inline void addGet(httplib::Server& server, const std::string& path, Handler handler) {
    server.Get(path, [handler](const Request& request, Response& response) {
        std::lock_guard<std::mutex> lock(oneRequestAtATime);
        handler(request, response);
    });
}

// Реєструє обробник POST-запиту (запити виконуються по черзі).
inline void addPost(httplib::Server& server, const std::string& path, Handler handler) {
    server.Post(path, [handler](const Request& request, Response& response) {
        std::lock_guard<std::mutex> lock(oneRequestAtATime);
        handler(request, response);
    });
}

// Робить теку з exe-файлом поточною, щоб програма знайшла index.html.
inline void goToProgramFolder() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);  // українські літери в консолі
    wchar_t path[MAX_PATH];
    DWORD length = GetModuleFileNameW(nullptr, path, MAX_PATH);
    while (length > 0 && path[length - 1] != L'\\') length--;
    path[length] = L'\0';
    SetCurrentDirectoryW(path);
#else
    char path[4096];
    ssize_t length = readlink("/proc/self/exe", path, sizeof(path) - 1);
    if (length <= 0) return;
    std::string folder(path, length);
    folder = folder.substr(0, folder.find_last_of('/'));
    if (chdir(folder.c_str()) != 0) std::cout << "Не вдалося перейти в теку програми\n";
#endif
}

// Читає весь текстовий файл. Якщо файлу немає — повертає порожній рядок.
inline std::string readWholeFile(const std::string& fileName) {
    std::ifstream file(fileName, std::ios::binary);
    std::stringstream content;
    content << file.rdbuf();
    return content.str();
}

// Відкриває адресу в браузері (на Windows).
inline void openBrowser(const std::string& address) {
#ifdef _WIN32
    ShellExecuteA(nullptr, "open", address.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
#else
    std::cout << "Відкрийте в браузері: " << address << "\n";
#endif
}

// Віддає браузеру сторінку index.html за адресою "/".
inline void handleMainPage(const Request&, Response& response) {
    std::string page = readWholeFile("index.html");
    if (page.empty()) {
        response.status = 500;
        response.set_content("Файл index.html не знайдено поруч із програмою", "text/plain; charset=utf-8");
        return;
    }
    response.set_content(page, "text/html; charset=utf-8");
}

// Запускає сервер на порту 8080 (або 8081, 8082..., якщо 8080 зайнятий)
// і відкриває браузер. Працює, доки не закрити вікно консолі.
inline int startServer(httplib::Server& server) {
    goToProgramFolder();
    server.Get("/", handleMainPage);
    int port = 8080;
    while (port < 8090 && !server.bind_to_port("127.0.0.1", port)) port++;
    if (port == 8090) {
        std::cout << "Помилка: порти 8080-8089 зайняті. Натисніть Enter.\n";
        std::cin.get();
        return 1;
    }
    std::string address = "http://localhost:" + std::to_string(port);
    std::cout << "Гра \"Життя\" запущена: " << address << "\n";
    std::cout << "Щоб зупинити програму, закрийте це вікно.\n" << std::flush;
    openBrowser(address);
    server.listen_after_bind();
    return 0;
}
