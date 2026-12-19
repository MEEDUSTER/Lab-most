// =====================================================================
//  Лабораторна робота 2. Гра «Життя» Конвея — ООП.
//
//  Програма поділена на класи:
//    Grid       (Grid.h)       — поле з клітинками       → інкапсуляція
//    Rule і     (Rules.h)      — правила гри              → наслідування
//    нащадки                                              → поліморфізм
//    Simulation (Simulation.h) — сама гра: поле + правило
//  Тут, у main.cpp, — лише відповіді на команди з браузера.
//  Технічна частина (веб-сервер) схована у файлі ServerSetup.h.
// =====================================================================
#include "ServerSetup.h"
#include "Simulation.h"
#include <ctime>

using namespace std;

// Наша гра: поле 64 × 40 клітинок.
Simulation game(64, 40);

// Перетворює стан гри на текст JSON для браузера.
string gameToJson() {
    const Grid& grid = game.getGrid();
    return "{\"width\":" + to_string(grid.getWidth()) +
           ",\"height\":" + to_string(grid.getHeight()) +
           ",\"generation\":" + to_string(game.getGeneration()) +
           ",\"alive\":" + to_string(grid.countAlive()) +
           ",\"rule\":\"" + game.getRuleName() + "\"" +
           ",\"ruleId\":\"" + game.getRuleId() + "\"" +
           ",\"cells\":\"" + grid.toText() + "\"}";
}

// ---------------------------------------------------------------------
//  Відповіді на команди з браузера.
//  Кожна функція: прочитати запит -> виконати дію -> повернути стан гри.
// ---------------------------------------------------------------------

// GET /state — поточний стан.
void handleState(const Request&, Response& response) {
    sendJson(response, gameToJson());
}

// POST /step — один крок.
void handleStep(const Request&, Response& response) {
    game.step();
    sendJson(response, gameToJson());
}

// POST /toggle?x=5&y=7 — клік по клітинці.
void handleToggle(const Request& request, Response& response) {
    int x = 0;
    int y = 0;
    if (!readNumber(request, "x", x) || !readNumber(request, "y", y)) {
        sendError(response, "Координати x і y мають бути числами");
        return;
    }
    if (!game.toggleCell(x, y)) {
        sendError(response, "Клітинка за межами поля");
        return;
    }
    sendJson(response, gameToJson());
}

// POST /random?density=25 — випадкове поле.
void handleRandom(const Request& request, Response& response) {
    int percent = 25;
    if (request.has_param("density") && !readNumber(request, "density", percent)) {
        sendError(response, "Щільність має бути числом");
        return;
    }
    if (percent < 0 || percent > 100) {
        sendError(response, "Щільність має бути від 0 до 100");
        return;
    }
    game.fillRandom(percent);
    sendJson(response, gameToJson());
}

// POST /clear — очистити поле.
void handleClear(const Request&, Response& response) {
    game.clear();
    sendJson(response, gameToJson());
}

// POST /rule?id=seeds — змінити правило гри.
void handleRule(const Request& request, Response& response) {
    string ruleId = request.get_param_value("id");
    if (!game.changeRule(ruleId)) {
        sendError(response, "Невідоме правило: " + ruleId);
        return;
    }
    sendJson(response, gameToJson());
}

// POST /pattern?id=glider&x=5&y=5 — поставити готову фігуру.
void handlePattern(const Request& request, Response& response) {
    string name = request.get_param_value("id");
    int x = 0;
    int y = 0;
    if (!readNumber(request, "x", x) || !readNumber(request, "y", y)) {
        sendError(response, "Координати x і y мають бути числами");
        return;
    }
    if (!game.placePattern(name, x, y)) {
        sendError(response, "Невідома фігура: " + name);
        return;
    }
    sendJson(response, gameToJson());
}

// ---------------------------------------------------------------------
//  Головна функція: з'єднуємо адреси з функціями і запускаємо сервер.
// ---------------------------------------------------------------------
int main() {
    srand(time(nullptr));
    game.fillRandom(25);

    httplib::Server server;
    addGet(server, "/state", handleState);
    addPost(server, "/step", handleStep);
    addPost(server, "/toggle", handleToggle);
    addPost(server, "/random", handleRandom);
    addPost(server, "/clear", handleClear);
    addPost(server, "/rule", handleRule);
    addPost(server, "/pattern", handlePattern);

    return startServer(server);
}
