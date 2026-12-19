// =====================================================================
//  tests.cpp — модульні (unit) тести без жодних бібліотек.
//
//  Кожен тест створює гру, щось робить і перевіряє результат
//  функцією check(), яка друкує OK або FAIL.
//
//  Тут добре видно, навіщо Dependency Injection: замість справжнього
//  журналу у файл ми "підсовуємо" грі MemoryLogger, який просто
//  запам'ятовує повідомлення. Код самої гри при цьому не змінюється.
// =====================================================================
#include "Simulation.h"
#include "Json.h"
#include <iostream>
#include <cstdio>   // std::remove — видалити тимчасовий файл

using namespace std;

int failedChecks = 0;

// Головний помічник: друкує OK, якщо умова правдива, інакше FAIL.
void check(bool condition, const string& description) {
    if (condition) {
        cout << "OK   " << description << endl;
    } else {
        cout << "FAIL " << description << endl;
        failedChecks++;
    }
}

// "Тихий" журнал для тестів: нічого не пише у файл, лише запам'ятовує.
class MemoryLogger : public ILogger {
public:
    vector<string> lines;
    void info(const string& message) override { lines.push_back("INFO " + message); }
    void warning(const string& message) override { lines.push_back("WARNING " + message); }
    void error(const string& message) override { lines.push_back("ERROR " + message); }
    vector<string> getRecentLines() const override { return lines; }

    // Чи є в журналі запис, що містить такий текст.
    bool contains(const string& text) const {
        for (const string& line : lines) {
            if (line.find(text) != string::npos) return true;
        }
        return false;
    }
};

// Спільні "декорації" для тестів: журнал, сховище і гра 20 × 20.
const string TEST_FILE = "test_field.txt";
MemoryLogger testLogger;
TextFileStorage testStorage(TEST_FILE);

Simulation makeTestGame() {
    return Simulation(20, 20, make_unique<ClassicRule>(), testLogger, testStorage);
}

// Блінкер: три клітинки в ряд мигають з періодом 2.
void testBlinkerHasPeriodTwo() {
    Simulation game = makeTestGame();
    game.placePattern("blinker", 5, 5);              // горизонтальна лінія
    string start = game.getGrid().toText();
    game.step();
    bool vertical = game.getGrid().isAlive(6, 4) && game.getGrid().isAlive(6, 6);
    check(vertical, "блінкер після 1 кроку стає вертикальним");
    game.step();
    check(game.getGrid().toText() == start, "блінкер після 2 кроків повертається (період 2)");
}

// Глайдер за 4 кроки зсувається на 1 клітинку вправо і вниз.
void testGliderMoves() {
    Simulation game = makeTestGame();
    game.placePattern("glider", 2, 2);
    for (int i = 0; i < 4; i++) game.step();

    Simulation expected = makeTestGame();
    expected.placePattern("glider", 3, 3);
    check(game.getGrid().toText() == expected.getGrid().toText(), "глайдер за 4 кроки зсунувся на (1, 1)");
    check(game.getGeneration() == 4, "лічильник поколінь = 4");
}

// Зміна правила: у "Насінні" пара клітинок народжує 4 нові, а сама зникає.
void testRuleSwitching() {
    Simulation game = makeTestGame();
    game.changeRule(createRule("seeds"));
    check(game.getRuleId() == "seeds", "правило змінилось на seeds");
    game.toggleCell(5, 5);
    game.toggleCell(6, 5);
    game.step();
    check(game.getGrid().countAlive() == 4, "Насіння: з пари народилось 4 клітинки");
    check(!game.getGrid().isAlive(5, 5), "Насіння: стара клітинка померла");
    check(testLogger.contains("Правило:"), "зміна правила записана в журнал");
}

// Зберегли у файл -> очистили -> завантажили -> поле таке саме.
void testSaveAndLoad() {
    Simulation game = makeTestGame();
    game.placePattern("glider", 4, 4);
    string before = game.getGrid().toText();
    game.saveField();
    game.clear();
    check(game.getGrid().countAlive() == 0, "після очищення поле порожнє");
    game.loadField();
    check(game.getGrid().toText() == before, "після завантаження поле таке саме, як до збереження");
}

// Допоміжна: чи "кидає" дія виняток. Дію передаємо як функцію.
bool throwsError(void (*action)(Simulation&)) {
    Simulation game = makeTestGame();
    try {
        action(game);
    } catch (const exception& problem) {
        cout << "     (повідомлення: " << problem.what() << ")" << endl;
        return true;
    }
    return false;
}

void clickOutside(Simulation& game) { game.toggleCell(999, 1); }
void densityTooBig(Simulation& game) { game.fillRandom(500); }
void unknownPattern(Simulation& game) { game.placePattern("dragon", 1, 1); }
void loadFile(Simulation& game) { game.loadField(); }

// Неправильні дані мають давати зрозумілу помилку, а не ламати програму.
void testBadInput() {
    check(throwsError(clickOutside), "клік за межами поля -> помилка");
    check(throwsError(densityTooBig), "щільність 500% -> помилка");
    check(throwsError(unknownPattern), "невідома фігура -> помилка");
    check(createRule("nope") == nullptr, "невідоме правило -> nullptr");

    remove(TEST_FILE.c_str());
    check(throwsError(loadFile), "файлу немає -> помилка");

    ofstream broken(TEST_FILE);
    broken << "..#..\n.xx..\n";
    broken.close();
    check(throwsError(loadFile), "у файлі чужі символи -> помилка");

    ofstream tooBig(TEST_FILE);
    for (int i = 0; i < 30; i++) tooBig << "#\n";
    tooBig.close();
    check(throwsError(loadFile), "у файлі забагато рядків -> помилка");
    remove(TEST_FILE.c_str());
}

// Гра сама пише події в журнал, який їй передали.
void testLogging() {
    Simulation game = makeTestGame();
    game.step();
    check(testLogger.contains("Покоління 1"), "крок записано в журнал");
}

// Аналіз: блінкер повторюється з періодом 2, порожнє поле — застигле.
void testAnalyze() {
    Simulation game = makeTestGame();
    game.placePattern("blinker", 5, 5);
    AnalysisResult blinker = game.analyze(100);
    check(blinker.isStable && blinker.period == 2, "аналіз: блінкер має період 2");
    check(game.getGeneration() == 0, "аналіз не змінює саму гру");

    Simulation empty = makeTestGame();
    AnalysisResult nothing = empty.analyze(100);
    check(nothing.isStable && nothing.period == 1 && nothing.aliveAtEnd == 0, "аналіз: порожнє поле застигле");
}

// Історія населення росте з кожним кроком.
void testHistory() {
    Simulation game = makeTestGame();
    game.placePattern("glider", 2, 2);
    game.step();
    game.step();
    vector<int> history = game.getPopulationHistory();
    check(history.size() == 3 && history[2] == 5, "історія: 3 значення, у глайдера 5 клітинок");
}

// Читання JSON-запитів.
void testJsonReading() {
    string request = "{\"x\": 12, \"rule\": \"seeds\"}";
    check(readJsonNumber(request, "x") == 12, "JSON: прочитано число x = 12");
    check(readJsonText(request, "rule") == "seeds", "JSON: прочитано текст rule = seeds");
    bool failed = false;
    try {
        readJsonNumber("{\"x\": \"abc\"}", "x");
    } catch (const invalid_argument& problem) {
        failed = true;
    }
    check(failed, "JSON: x = \"abc\" -> помилка");
}

int main() {
#ifdef _WIN32
    system("chcp 65001 > nul");   // українські літери у вікні консолі Windows
#endif
    cout << "=== Модульні тести гри «Життя» ===" << endl;
    testBlinkerHasPeriodTwo();
    testGliderMoves();
    testRuleSwitching();
    testSaveAndLoad();
    testBadInput();
    testLogging();
    testAnalyze();
    testHistory();
    testJsonReading();
    cout << "==================================" << endl;
    if (failedChecks == 0) {
        cout << "Усі тести пройдено!" << endl;
        return 0;
    }
    cout << "Невдалих перевірок: " << failedChecks << endl;
    return 1;
}
