// =====================================================================
//  Simulation.h — клас Simulation: сама гра.
//
//  Він тримає поле (Grid), поточне правило (Rule) і номер покоління.
//  Усі ці дані приховані (private) — це знову ІНКАПСУЛЯЦІЯ.
// =====================================================================
#pragma once
#include "Grid.h"
#include "Rules.h"
#include "Patterns.h"
#include <memory>
#include <string>

class Simulation {
private:
    Grid grid;
    std::unique_ptr<Rule> rule;   // будь-яке правило-нащадок Rule
    int generation = 0;

public:
    // Нова гра: порожнє поле і класичне правило.
    Simulation(int width, int height) : grid(width, height) {
        rule = std::make_unique<ClassicRule>();
    }

    // Один крок. Нове поле рахуємо в копії, щоб не зіпсувати підрахунок сусідів.
    void step() {
        Grid nextGrid = grid;
        for (int y = 0; y < grid.getHeight(); y++) {
            for (int x = 0; x < grid.getWidth(); x++) {
                bool aliveNow = grid.isAlive(x, y);
                int neighbors = grid.countNeighbors(x, y);
                nextGrid.setAlive(x, y, rule->willLive(aliveNow, neighbors));  // поліморфізм!
            }
        }
        grid = nextGrid;
        generation++;
    }

    // Клік по клітинці. Повертає false, якщо клітинка за межами поля.
    bool toggleCell(int x, int y) {
        if (!grid.isInside(x, y)) return false;
        grid.setAlive(x, y, !grid.isAlive(x, y));
        return true;
    }

    void clear() {
        grid.clear();
        generation = 0;
    }

    void fillRandom(int percent) {
        grid.fillRandom(percent);
        generation = 0;
    }

    // Змінює правило. Повертає false, якщо такого правила немає.
    bool changeRule(const std::string& ruleId) {
        std::unique_ptr<Rule> newRule = createRule(ruleId);
        if (newRule == nullptr) return false;
        rule = std::move(newRule);   // move — передаємо правило у володіння симуляції
        return true;
    }

    // Ставить фігуру. Повертає false, якщо фігура невідома.
    bool placePattern(const std::string& name, int x, int y) {
        std::vector<std::string> drawing = getPattern(name);
        if (drawing.empty()) return false;
        grid.placeDrawing(drawing, x, y);
        return true;
    }

    // "Геттери" — дозволяють прочитати дані, але не змінити їх.
    const Grid& getGrid() const { return grid; }
    int getGeneration() const { return generation; }
    std::string getRuleName() const { return rule->getName(); }
    std::string getRuleId() const { return rule->getId(); }
};
