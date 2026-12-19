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

class Simulation {
private:
    Grid grid;
    std::unique_ptr<IRule> rule;   // правило (будь-яке, що реалізує IRule)
    ILogger& logger;               // журнал (будь-який, що реалізує ILogger)
    IFieldStorage& storage;        // сховище (будь-яке, що реалізує IFieldStorage)
    int generation = 0;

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
        logger.info("Створено гру " + std::to_string(width) + " x " + std::to_string(height) +
                    ", правило " + rule->getName());
    }

    // Один крок. Нове поле рахуємо в копії, щоб не зіпсувати підрахунок сусідів.
    void step() {
        Grid nextGrid = grid;
        for (int y = 0; y < grid.getHeight(); y++) {
            for (int x = 0; x < grid.getWidth(); x++) {
                bool aliveNow = grid.isAlive(x, y);
                int neighbors = grid.countNeighbors(x, y);
                nextGrid.setAlive(x, y, rule->willLive(aliveNow, neighbors));
            }
        }
        grid = nextGrid;
        generation++;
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
        logger.info("Поле очищено");
    }

    // Випадкове поле. percent — від 0 до 100, інакше виняток.
    void fillRandom(int percent) {
        if (percent < 0 || percent > 100) {
            throw std::invalid_argument("Щільність має бути від 0 до 100, а отримано " + std::to_string(percent));
        }
        grid.fillRandom(percent);
        generation = 0;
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
        logger.info("Поле завантажено з " + storage.getName() + ", живих " + std::to_string(grid.countAlive()));
    }

    // "Геттери" — дозволяють прочитати дані, але не змінити їх.
    const Grid& getGrid() const { return grid; }
    int getGeneration() const { return generation; }
    std::string getRuleName() const { return rule->getName(); }
    std::string getRuleId() const { return rule->getId(); }
};
