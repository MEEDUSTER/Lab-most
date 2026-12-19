// =====================================================================
//  Лабораторна робота 4. Гра «Життя» — клієнт-сервер.
//
//  Схема роботи:
//    браузер (HTML + JavaScript)  --- запит JSON --->  сервер (C++)
//    браузер малює результат     <--- відповідь JSON --- сервер рахує
//
//  УСЯ логіка гри — тут, на сервері. JavaScript лише надсилає запити
//  і малює відповіді. Кожна адреса — це POST /api/... з JSON у тілі.
//  Кожен обробник має три кроки:
//    1) прочитати запит   2) обробити   3) повернути відповідь
//
//  Як і в ЛР 3: інтерфейси ILogger, IRule, IFieldStorage, впровадження
//  залежностей через конструктор Simulation, журнал life.log,
//  файл field.txt, обробка помилок (runSafely) і тести (tests.cpp).
//  Нове: аналіз стабілізації (/api/analyze) та історія населення (/api/history).
// =====================================================================
#include "ServerSetup.h"
#include "Simulation.h"
#include "Json.h"
#include <ctime>

using namespace std;

// ---------------------------------------------------------------------
//  Перетворення відповідей у JSON
// ---------------------------------------------------------------------

// Стан гри: розмір, покоління, кількість живих, правило і клітинки.
string gameToJson(const Simulation& game) {
    const Grid& grid = game.getGrid();
    return "{\"width\":" + to_string(grid.getWidth()) +
           ",\"height\":" + to_string(grid.getHeight()) +
           ",\"generation\":" + to_string(game.getGeneration()) +
           ",\"alive\":" + to_string(grid.countAlive()) +
           ",\"rule\":\"" + game.getRuleName() + "\"" +
           ",\"ruleId\":\"" + game.getRuleId() + "\"" +
           ",\"cells\":\"" + grid.toText() + "\"}";
}

// Список рядків у вигляді JSON-масиву: ["...","..."].
string linesToJson(const vector<string>& lines) {
    string json = "[";
    for (int i = 0; i < (int)lines.size(); i++) {
        if (i > 0) json += ",";
        json += "\"" + escapeJson(lines[i]) + "\"";
    }
    return json + "]";
}

// Список чисел у вигляді JSON-масиву: [5,7,9].
string numbersToJson(const vector<int>& numbers) {
    string json = "[";
    for (int i = 0; i < (int)numbers.size(); i++) {
        if (i > 0) json += ",";
        json += to_string(numbers[i]);
    }
    return json + "]";
}

// Результат аналізу + коротке пояснення українською.
string analysisToJson(const AnalysisResult& result, int maxGenerations) {
    string text;
    if (!result.isStable) {
        text = "За " + to_string(maxGenerations) + " поколінь поле не стабілізувалось";
    } else if (result.aliveAtEnd == 0) {
        text = "Усі клітинки вимруть через " + to_string(result.stableAfter) + " поколінь";
    } else if (result.period == 1) {
        text = "Поле застигне через " + to_string(result.stableAfter) + " поколінь";
    } else {
        text = "Через " + to_string(result.stableAfter) + " пок. поле повторюватиметься з періодом " +
               to_string(result.period);
    }
    return "{\"stable\":" + string(result.isStable ? "true" : "false") +
           ",\"stableAfter\":" + to_string(result.stableAfter) +
           ",\"period\":" + to_string(result.period) +
           ",\"aliveAtEnd\":" + to_string(result.aliveAtEnd) +
           ",\"text\":\"" + text + "\"}";
}

// ---------------------------------------------------------------------
//  ОБРОБНИКИ ЗАПИТІВ (API). Кожен: 1) прочитати 2) обробити 3) повернути.
//  Якщо дані неправильні — виняток, його ловить runSafely (ServerSetup.h)
//  і повертає браузеру {"error": "..."} з кодом 400.
// ---------------------------------------------------------------------

// POST /api/step   запит: {"count": 1}   відповідь: стан гри
void handleStep(Simulation& game, const Request& request, Response& response) {
    checkIsJsonObject(request.body);                      // 1) прочитати запит
    int count = readJsonNumber(request.body, "count");
    if (count < 1 || count > 100) throw invalid_argument("count має бути від 1 до 100");
    for (int i = 0; i < count; i++) game.step();          // 2) обробити
    sendJson(response, gameToJson(game));                 // 3) повернути відповідь
}

// POST /api/toggle   запит: {"x": 5, "y": 7}   відповідь: стан гри
void handleToggle(Simulation& game, const Request& request, Response& response) {
    checkIsJsonObject(request.body);                      // 1) прочитати запит
    int x = readJsonNumber(request.body, "x");
    int y = readJsonNumber(request.body, "y");
    game.toggleCell(x, y);                                // 2) обробити
    sendJson(response, gameToJson(game));                 // 3) повернути відповідь
}

// POST /api/random   запит: {"density": 25}   відповідь: стан гри
void handleRandom(Simulation& game, const Request& request, Response& response) {
    checkIsJsonObject(request.body);                      // 1) прочитати запит
    int density = readJsonNumber(request.body, "density");
    game.fillRandom(density);                             // 2) обробити
    sendJson(response, gameToJson(game));                 // 3) повернути відповідь
}

// POST /api/rule   запит: {"rule": "seeds"}   відповідь: стан гри
void handleRule(Simulation& game, const Request& request, Response& response) {
    checkIsJsonObject(request.body);                      // 1) прочитати запит
    string ruleId = readJsonText(request.body, "rule");
    unique_ptr<IRule> newRule = createRule(ruleId);       // 2) обробити
    if (newRule == nullptr) throw invalid_argument("Невідоме правило: " + ruleId);
    game.changeRule(move(newRule));
    sendJson(response, gameToJson(game));                 // 3) повернути відповідь
}

// POST /api/pattern   запит: {"pattern": "glider", "x": 5, "y": 5}
void handlePattern(Simulation& game, const Request& request, Response& response) {
    checkIsJsonObject(request.body);                      // 1) прочитати запит
    string name = readJsonText(request.body, "pattern");
    int x = readJsonNumber(request.body, "x");
    int y = readJsonNumber(request.body, "y");
    game.placePattern(name, x, y);                        // 2) обробити
    sendJson(response, gameToJson(game));                 // 3) повернути відповідь
}

// POST /api/analyze   запит: {"maxGenerations": 500}   відповідь: результат аналізу
void handleAnalyze(Simulation& game, const Request& request, Response& response, ILogger& logger) {
    checkIsJsonObject(request.body);                      // 1) прочитати запит
    int maxGenerations = readJsonNumber(request.body, "maxGenerations");
    AnalysisResult result = game.analyze(maxGenerations); // 2) обробити
    string json = analysisToJson(result, maxGenerations);
    logger.info("Аналіз: стабільно=" + to_string(result.isStable) + ", після " +
                to_string(result.stableAfter) + ", період " + to_string(result.period));
    sendJson(response, json);                             // 3) повернути відповідь
}

// ---------------------------------------------------------------------
//  Головна функція.
// ---------------------------------------------------------------------
int main() {
    srand(time(nullptr));
    goToProgramFolder();   // щоб life.log і field.txt лежали поруч із програмою

    // ===== Тут ми впроваджуємо залежності (Dependency Injection) =====
    // Це ЄДИНЕ місце, де створюються конкретні класи. Далі всі
    // працюють лише через інтерфейси ILogger, IRule, IFieldStorage.
    FileLogger logger("life.log");
    TextFileStorage storage("field.txt");
    unique_ptr<IRule> startRule = make_unique<ClassicRule>();
    Simulation game(64, 40, move(startRule), logger, storage);
    // ==================================================================

    logger.info("Програму запущено");
    game.fillRandom(25);

    // З'єднуємо адреси з обробниками. Запис [&] означає, що коротка
    // функція всередині може користуватися змінними game і logger з main.
    // Прості команди без параметрів (запит {}) написані прямо тут.
    httplib::Server server;
    addPost(server, "/api/state", logger, [&](const Request&, Response& response) {
        sendJson(response, gameToJson(game));
    });
    addPost(server, "/api/clear", logger, [&](const Request&, Response& response) {
        game.clear();
        sendJson(response, gameToJson(game));
    });
    addPost(server, "/api/save", logger, [&](const Request&, Response& response) {
        game.saveField();
        sendJson(response, gameToJson(game));
    });
    addPost(server, "/api/load", logger, [&](const Request&, Response& response) {
        game.loadField();
        sendJson(response, gameToJson(game));
    });
    addPost(server, "/api/history", logger, [&](const Request&, Response& response) {
        sendJson(response, "{\"population\":" + numbersToJson(game.getPopulationHistory()) + "}");
    });
    addPost(server, "/api/log", logger, [&](const Request&, Response& response) {
        sendJson(response, "{\"lines\":" + linesToJson(logger.getRecentLines()) + "}");
    });
    addPost(server, "/api/step", logger, [&](const Request& request, Response& response) {
        handleStep(game, request, response);
    });
    addPost(server, "/api/toggle", logger, [&](const Request& request, Response& response) {
        handleToggle(game, request, response);
    });
    addPost(server, "/api/random", logger, [&](const Request& request, Response& response) {
        handleRandom(game, request, response);
    });
    addPost(server, "/api/rule", logger, [&](const Request& request, Response& response) {
        handleRule(game, request, response);
    });
    addPost(server, "/api/pattern", logger, [&](const Request& request, Response& response) {
        handlePattern(game, request, response);
    });
    addPost(server, "/api/analyze", logger, [&](const Request& request, Response& response) {
        handleAnalyze(game, request, response, logger);
    });

    return startServer(server, logger);
}
