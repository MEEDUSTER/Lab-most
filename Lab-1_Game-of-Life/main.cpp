// =====================================================================
//  Лабораторна робота 1. Гра «Життя» Конвея — проста симуляція.
//
//  Як це працює:
//   * поле — це таблиця клітинок, кожна клітинка жива або мертва;
//   * за один крок кожна клітинка рахує живих сусідів (їх до 8)
//     і за правилами Конвея вирішує, жити їй далі чи ні;
//   * браузер показує поле і надсилає команди: "крок", "очистити"...
//
//  Стиль процедурний: дані лежать у звичайних змінних,
//  а дії з ними — це звичайні функції.
//  Технічна частина (веб-сервер) схована у файлі ServerSetup.h.
// =====================================================================
#include "ServerSetup.h"
#include <vector>
#include <string>
#include <cstdlib>   // rand(), srand()
#include <ctime>     // time() — щоб випадкові числа щоразу були різні

using namespace std;

// ---------------------------------------------------------------------
//  1. ДАНІ ГРИ
// ---------------------------------------------------------------------
const int WIDTH = 64;    // клітинок по горизонталі
const int HEIGHT = 40;   // клітинок по вертикалі

// Поле: field[y][x] == true означає, що клітинка (x, y) жива.
vector<vector<bool>> field(HEIGHT, vector<bool>(WIDTH, false));

// Номер поточного покоління (скільки кроків уже зроблено).
int generation = 0;

// ---------------------------------------------------------------------
//  2. ПРАВИЛА ГРИ
// ---------------------------------------------------------------------

// Чи жива клітинка (x, y)? Усе, що за краєм поля, вважаємо мертвим.
bool isAlive(int x, int y) {
    if (x < 0 || x >= WIDTH) return false;
    if (y < 0 || y >= HEIGHT) return false;
    return field[y][x];
}

// Скільки живих сусідів має клітинка (перевіряємо 8 клітинок довкола).
int countNeighbors(int x, int y) {
    int count = 0;
    for (int dy = -1; dy <= 1; dy++) {
        for (int dx = -1; dx <= 1; dx++) {
            bool isItself = (dx == 0 && dy == 0);
            if (!isItself && isAlive(x + dx, y + dy)) {
                count++;
            }
        }
    }
    return count;
}

// Правило Конвея: чи буде клітинка живою в наступному поколінні.
bool willLive(bool aliveNow, int neighbors) {
    if (aliveNow) {
        return neighbors == 2 || neighbors == 3;  // жива виживає при 2 або 3 сусідах
    }
    return neighbors == 3;                        // мертва оживає при рівно 3 сусідах
}

// Один крок симуляції.
// Нове поле рахуємо в окремій копії: так зміна однієї клітинки
// не вплине на підрахунок сусідів для інших.
void makeStep() {
    vector<vector<bool>> nextField = field;
    for (int y = 0; y < HEIGHT; y++) {
        for (int x = 0; x < WIDTH; x++) {
            nextField[y][x] = willLive(field[y][x], countNeighbors(x, y));
        }
    }
    field = nextField;
    generation++;
}

// ---------------------------------------------------------------------
//  3. ДІЇ З ПОЛЕМ
// ---------------------------------------------------------------------

// Робить усі клітинки мертвими і починає відлік поколінь заново.
void clearField() {
    for (int y = 0; y < HEIGHT; y++) {
        for (int x = 0; x < WIDTH; x++) {
            field[y][x] = false;
        }
    }
    generation = 0;
}

// Заповнює поле випадково: percent — скільки відсотків клітинок оживити.
void fillRandom(int percent) {
    clearField();
    for (int y = 0; y < HEIGHT; y++) {
        for (int x = 0; x < WIDTH; x++) {
            field[y][x] = (rand() % 100) < percent;
        }
    }
}

// Рахує, скільки клітинок зараз живі.
int countAlive() {
    int count = 0;
    for (int y = 0; y < HEIGHT; y++) {
        for (int x = 0; x < WIDTH; x++) {
            if (field[y][x]) count++;
        }
    }
    return count;
}

// Перетворює поле на текст JSON, який зрозуміє браузер.
// Клітинки записуємо одним рядком: '1' — жива, '0' — мертва.
string fieldToJson() {
    string cells;
    for (int y = 0; y < HEIGHT; y++) {
        for (int x = 0; x < WIDTH; x++) {
            cells += field[y][x] ? '1' : '0';
        }
    }
    return "{\"width\":" + to_string(WIDTH) +
           ",\"height\":" + to_string(HEIGHT) +
           ",\"generation\":" + to_string(generation) +
           ",\"alive\":" + to_string(countAlive()) +
           ",\"cells\":\"" + cells + "\"}";
}

// ---------------------------------------------------------------------
//  4. ВІДПОВІДІ НА КОМАНДИ З БРАУЗЕРА
//  Кожна функція: прочитати запит -> змінити поле -> повернути поле.
// ---------------------------------------------------------------------

// GET /state — просто показати поточне поле.
void handleState(const Request&, Response& response) {
    sendJson(response, fieldToJson());
}

// POST /step — зробити один крок.
void handleStep(const Request&, Response& response) {
    makeStep();
    sendJson(response, fieldToJson());
}

// POST /toggle?x=5&y=7 — клік по клітинці: жива стає мертвою і навпаки.
void handleToggle(const Request& request, Response& response) {
    int x = 0;
    int y = 0;
    if (!readNumber(request, "x", x) || !readNumber(request, "y", y)) {
        sendError(response, "Координати x і y мають бути числами");
        return;
    }
    if (x < 0 || x >= WIDTH || y < 0 || y >= HEIGHT) {
        sendError(response, "Клітинка за межами поля");
        return;
    }
    field[y][x] = !field[y][x];
    sendJson(response, fieldToJson());
}

// POST /random?density=25 — випадкове поле (25% живих).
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
    fillRandom(percent);
    sendJson(response, fieldToJson());
}

// POST /clear — очистити поле.
void handleClear(const Request&, Response& response) {
    clearField();
    sendJson(response, fieldToJson());
}

// ---------------------------------------------------------------------
//  5. ГОЛОВНА ФУНКЦІЯ: з'єднуємо адреси з функціями і запускаємо сервер
// ---------------------------------------------------------------------
int main() {
    srand(time(nullptr));
    fillRandom(25);

    httplib::Server server;
    addGet(server, "/state", handleState);
    addPost(server, "/step", handleStep);
    addPost(server, "/toggle", handleToggle);
    addPost(server, "/random", handleRandom);
    addPost(server, "/clear", handleClear);

    return startServer(server);
}
