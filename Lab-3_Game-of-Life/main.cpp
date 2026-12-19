// =====================================================================
//  Лабораторна робота 3. Гра «Життя» — інтерфейси, DI, логування,
//  файли, обробка помилок і модульні тести.
//
//  Що нового порівняно з ЛР 2:
//    ILogger / FileLogger            (Logger.h)       — журнал life.log
//    IRule і правила                 (Rules.h)        — правило як інтерфейс
//    IFieldStorage / TextFileStorage (FieldStorage.h) — поле у файлі field.txt
//    Simulation (Simulation.h) отримує все це через КОНСТРУКТОР (DI)
//    помилки — винятки (throw), які ловить runSafely у ServerSetup.h
//    tests.cpp — модульні тести
// =====================================================================
#include "ServerSetup.h"
#include "Simulation.h"
#include <ctime>

using namespace std;

// Перетворює стан гри на текст JSON для браузера.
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

// Перетворює останні записи журналу на JSON: {"lines":["...","..."]}.
string logToJson(const ILogger& logger) {
    string json = "{\"lines\":[";
    vector<string> lines = logger.getRecentLines();
    for (int i = 0; i < (int)lines.size(); i++) {
        if (i > 0) json += ",";
        json += "\"" + escapeJson(lines[i]) + "\"";
    }
    return json + "]}";
}

// ---------------------------------------------------------------------
//  Відповіді на команди з браузера.
//  Кожна функція: прочитати запит -> виконати дію -> повернути стан гри.
//  Якщо дані неправильні, Simulation або readNumber "кидають" виняток,
//  і його акуратно ловить runSafely (ServerSetup.h).
// ---------------------------------------------------------------------

// POST /toggle?x=5&y=7 — клік по клітинці.
void handleToggle(Simulation& game, const Request& request, Response& response) {
    int x = readNumber(request, "x");
    int y = readNumber(request, "y");
    game.toggleCell(x, y);
    sendJson(response, gameToJson(game));
}

// POST /random?density=25 — випадкове поле.
void handleRandom(Simulation& game, const Request& request, Response& response) {
    int percent = readNumber(request, "density");
    game.fillRandom(percent);
    sendJson(response, gameToJson(game));
}

// POST /rule?id=seeds — змінити правило.
void handleRule(Simulation& game, const Request& request, Response& response) {
    string ruleId = readText(request, "id");
    unique_ptr<IRule> newRule = createRule(ruleId);
    if (newRule == nullptr) throw invalid_argument("Невідоме правило: " + ruleId);
    game.changeRule(move(newRule));
    sendJson(response, gameToJson(game));
}

// POST /pattern?id=glider&x=5&y=5 — поставити фігуру.
void handlePattern(Simulation& game, const Request& request, Response& response) {
    string name = readText(request, "id");
    int x = readNumber(request, "x");
    int y = readNumber(request, "y");
    game.placePattern(name, x, y);
    sendJson(response, gameToJson(game));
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

    // З'єднуємо адреси з діями. Запис [&] означає, що коротка функція
    // всередині може користуватися змінними game і logger з main.
    httplib::Server server;
    addGet(server, "/state", logger, [&](const Request&, Response& response) {
        sendJson(response, gameToJson(game));
    });
    addGet(server, "/log", logger, [&](const Request&, Response& response) {
        sendJson(response, logToJson(logger));
    });
    addPost(server, "/step", logger, [&](const Request&, Response& response) {
        game.step();
        sendJson(response, gameToJson(game));
    });
    addPost(server, "/clear", logger, [&](const Request&, Response& response) {
        game.clear();
        sendJson(response, gameToJson(game));
    });
    addPost(server, "/save", logger, [&](const Request&, Response& response) {
        game.saveField();
        sendJson(response, gameToJson(game));
    });
    addPost(server, "/load", logger, [&](const Request&, Response& response) {
        game.loadField();
        sendJson(response, gameToJson(game));
    });
    addPost(server, "/toggle", logger, [&](const Request& request, Response& response) {
        handleToggle(game, request, response);
    });
    addPost(server, "/random", logger, [&](const Request& request, Response& response) {
        handleRandom(game, request, response);
    });
    addPost(server, "/rule", logger, [&](const Request& request, Response& response) {
        handleRule(game, request, response);
    });
    addPost(server, "/pattern", logger, [&](const Request& request, Response& response) {
        handlePattern(game, request, response);
    });

    return startServer(server, logger);
}
