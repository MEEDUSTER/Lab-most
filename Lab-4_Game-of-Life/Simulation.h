// =====================================================================
//  Simulation.h — клас Simulation: сама гра.
//
//  ВПРОВАДЖЕННЯ ЗАЛЕЖНОСТЕЙ (Dependency Injection):
//  симуляція НЕ створює собі журнал, правило і сховище сама.
//  Вона отримує їх готовими через конструктор. Причому знає лише
//  інтерфейси (ILogger, IRule, IFieldStorage), а не конкретні класи.
//  Тому в програмі їй дають справжній файловий журнал, а в тестах —
//  "тихий" журнал, і самій симуляції від цього нічого не змінюється.
// =====================================================================
#pragma once
#include "Grid.h"
#include "Rules.h"
#include "Patterns.h"
#include "Logger.h"
#include "FieldStorage.h"
#include <memory>
#include <string>
#include <stdexcept>
#include <map>

// Результат аналізу: чи стабілізувалось поле, коли і з яким періодом.
// period = 1 — поле застигло зовсім, 2 — мигає між двома станами, і т. д.
struct AnalysisResult {
    bool isStable = false;
    int stableAfter = 0;
    int period = 0;
    int aliveAtEnd = 0;
};

class Simulation {
private:
    Grid grid;
    std::unique_ptr<IRule> rule;   // правило (будь-яке, що реалізує IRule)
    ILogger& logger;               // журнал (будь-який, що реалізує ILogger)
    IFieldStorage& storage;        // сховище (будь-яке, що реалізує IFieldStorage)
    int generation = 0;
    std::vector<int> populationHistory;   // скільки було живих після кожного кроку
    const int MAX_HISTORY = 100;          // зберігаємо лише останні 100 значень

    // Рахує наступне покоління для будь-якого поля (не змінюючи його).
    Grid computeNextGrid(const Grid& current) const {
        Grid nextGrid = current;
        for (int y = 0; y < current.getHeight(); y++) {
            for (int x = 0; x < current.getWidth(); x++) {
                bool aliveNow = current.isAlive(x, y);
                int neighbors = current.countNeighbors(x, y);
                nextGrid.setAlive(x, y, rule->willLive(aliveNow, neighbors));
            }
        }
        return nextGrid;
    }

    // Починає історію населення заново (після очищення, завантаження...).
    void restartHistory() {
        populationHistory.clear();
        populationHistory.push_back(grid.countAlive());
    }

    // Перевіряє, що клітинка всередині поля. Інакше — виняток з поясненням.
    void checkInside(int x, int y) const {
        if (!grid.isInside(x, y)) {
            throw std::invalid_argument("Клітинка (" + std::to_string(x) + ", " +
                std::to_string(y) + ") за межами поля");
        }
    }

public:
    // КОНСТРУКТОР: сюди "впроваджують" усі залежності ззовні.
    Simulation(int width, int height, std::unique_ptr<IRule> startRule,
               ILogger& logger, IFieldStorage& storage)
        : grid(width, height), rule(std::move(startRule)), logger(logger), storage(storage) {
        restartHistory();
        logger.info("Створено гру " + std::to_string(width) + " x " + std::to_string(height) +
                    ", правило " + rule->getName());
    }

    // Один крок гри.
    void step() {
        grid = computeNextGrid(grid);
        generation++;
        populationHistory.push_back(grid.countAlive());
        if ((int)populationHistory.size() > MAX_HISTORY) {
            populationHistory.erase(populationHistory.begin());
        }
        logger.info("Покоління " + std::to_string(generation) + ": живих клітинок " +
                    std::to_string(grid.countAlive()));
    }

    // Клік по клітинці.
    void toggleCell(int x, int y) {
        checkInside(x, y);
        grid.setAlive(x, y, !grid.isAlive(x, y));
        logger.info("Клік по клітинці (" + std::to_string(x) + ", " + std::to_string(y) + ")");
    }

    void clear() {
        grid.clear();
        generation = 0;
        restartHistory();
        logger.info("Поле очищено");
    }

    // Випадкове поле. percent — від 0 до 100, інакше виняток.
    void fillRandom(int percent) {
        if (percent < 0 || percent > 100) {
            throw std::invalid_argument("Щільність має бути від 0 до 100, а отримано " + std::to_string(percent));
        }
        grid.fillRandom(percent);
        generation = 0;
        restartHistory();
        logger.info("Випадкове поле, щільність " + std::to_string(percent) + "%");
    }

    // Змінює правило на нове (його створюють ззовні і передають сюди).
    void changeRule(std::unique_ptr<IRule> newRule) {
        if (newRule == nullptr) throw std::invalid_argument("Правило не задано");
        logger.info("Правило: " + rule->getName() + " -> " + newRule->getName());
        rule = std::move(newRule);
    }

    // Ставить готову фігуру з лівим верхнім кутом у (x, y).
    void placePattern(const std::string& name, int x, int y) {
        checkInside(x, y);
        std::vector<std::string> drawing = getPattern(name);
        if (drawing.empty()) throw std::invalid_argument("Невідома фігура: " + name);
        grid.placeDrawing(drawing, x, y);
        logger.info("Фігура «" + name + "» у (" + std::to_string(x) + ", " + std::to_string(y) + ")");
    }

    // Зберігає поле у сховище (файл).
    void saveField() {
        storage.save(grid.toDrawing());
        logger.info("Поле збережено у " + storage.getName() + ", живих " + std::to_string(grid.countAlive()));
    }

    // Завантажує поле зі сховища. Малюнок не може бути більшим за поле.
    void loadField() {
        std::vector<std::string> drawing = storage.load();
        for (const std::string& row : drawing) {
            if ((int)row.size() > grid.getWidth()) {
                throw std::runtime_error("У файлі задовгий рядок (поле має ширину " + std::to_string(grid.getWidth()) + ")");
            }
        }
        if ((int)drawing.size() > grid.getHeight()) {
            throw std::runtime_error("У файлі забагато рядків (поле має висоту " + std::to_string(grid.getHeight()) + ")");
        }
        grid.clear();
        grid.placeDrawing(drawing, 0, 0);
        generation = 0;
        restartHistory();
        logger.info("Поле завантажено з " + storage.getName() + ", живих " + std::to_string(grid.countAlive()));
    }

    // АНАЛІЗ: через скільки поколінь поле "застигне" — тобто почне повторюватись.
    // Рахуємо на КОПІЇ поля, тому сама гра не змінюється.
    // Кожен стан запам'ятовуємо в словнику "стан -> номер покоління".
    // Щойно стан повторився — знайшли: з якого покоління і з яким періодом.
    AnalysisResult analyze(int maxGenerations) const {
        if (maxGenerations < 1 || maxGenerations > 2000) {
            throw std::invalid_argument("Кількість поколінь для аналізу має бути від 1 до 2000");
        }
        AnalysisResult result;
        std::map<std::string, int> seenStates;
        Grid copy = grid;
        for (int step = 0; step <= maxGenerations; step++) {
            std::string state = copy.toText();
            if (seenStates.count(state) > 0) {
                result.isStable = true;
                result.stableAfter = seenStates[state];
                result.period = step - seenStates[state];
                result.aliveAtEnd = copy.countAlive();
                return result;
            }
            seenStates[state] = step;
            copy = computeNextGrid(copy);
        }
        result.aliveAtEnd = copy.countAlive();
        return result;
    }

    std::vector<int> getPopulationHistory() const { return populationHistory; }

    // "Геттери" — дозволяють прочитати дані, але не змінити їх.
    const Grid& getGrid() const { return grid; }
    int getGeneration() const { return generation; }
    std::string getRuleName() const { return rule->getName(); }
    std::string getRuleId() const { return rule->getId(); }
};
