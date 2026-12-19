// =====================================================================
//  Grid.h — клас Grid: поле з клітинками.
//
//  ІНКАПСУЛЯЦІЯ: самі клітинки сховані (private). Змінити їх можна
//  лише через методи класу, тому поле не можна "зламати" ззовні,
//  наприклад записати клітинку за межами поля.
// =====================================================================
#pragma once
#include <vector>
#include <string>
#include <cstdlib>

class Grid {
private:
    int width;
    int height;
    std::vector<std::vector<bool>> cells;   // cells[y][x] == true — клітинка жива

public:
    // Створює порожнє поле заданого розміру.
    Grid(int width, int height) {
        this->width = width;
        this->height = height;
        cells = std::vector<std::vector<bool>>(height, std::vector<bool>(width, false));
    }

    int getWidth() const { return width; }
    int getHeight() const { return height; }

    // Чи лежить клітинка (x, y) всередині поля.
    bool isInside(int x, int y) const {
        return x >= 0 && x < width && y >= 0 && y < height;
    }

    // Чи жива клітинка. Усе, що за краєм поля, вважаємо мертвим.
    bool isAlive(int x, int y) const {
        if (!isInside(x, y)) return false;
        return cells[y][x];
    }

    // Оживляє або "вбиває" клітинку. Поза полем — нічого не робить.
    void setAlive(int x, int y, bool alive) {
        if (isInside(x, y)) cells[y][x] = alive;
    }

    // Скільки живих сусідів має клітинка (з 8 можливих).
    int countNeighbors(int x, int y) const {
        int count = 0;
        for (int dy = -1; dy <= 1; dy++) {
            for (int dx = -1; dx <= 1; dx++) {
                bool isItself = (dx == 0 && dy == 0);
                if (!isItself && isAlive(x + dx, y + dy)) count++;
            }
        }
        return count;
    }

    // Скільки всього живих клітинок.
    int countAlive() const {
        int count = 0;
        for (int y = 0; y < height; y++) {
            for (int x = 0; x < width; x++) {
                if (cells[y][x]) count++;
            }
        }
        return count;
    }

    // Робить усі клітинки мертвими.
    void clear() {
        for (int y = 0; y < height; y++) {
            for (int x = 0; x < width; x++) {
                cells[y][x] = false;
            }
        }
    }

    // Випадково оживляє приблизно percent відсотків клітинок.
    void fillRandom(int percent) {
        for (int y = 0; y < height; y++) {
            for (int x = 0; x < width; x++) {
                cells[y][x] = (std::rand() % 100) < percent;
            }
        }
    }

    // Ставить на поле "малюнок" з рядків, де '#' — жива клітинка, '.' — мертва.
    // (left, top) — де буде лівий верхній кут малюнка.
    void placeDrawing(const std::vector<std::string>& drawing, int left, int top) {
        for (int row = 0; row < (int)drawing.size(); row++) {
            for (int column = 0; column < (int)drawing[row].size(); column++) {
                if (drawing[row][column] == '#') setAlive(left + column, top + row, true);
            }
        }
    }

    // Перетворює поле на "малюнок": рядки з '.' і '#'. Так поле зберігається у файл.
    std::vector<std::string> toDrawing() const {
        std::vector<std::string> drawing;
        for (int y = 0; y < height; y++) {
            std::string row;
            for (int x = 0; x < width; x++) {
                row += cells[y][x] ? '#' : '.';
            }
            drawing.push_back(row);
        }
        return drawing;
    }

    // Записує поле одним рядком: '1' — жива клітинка, '0' — мертва.
    std::string toText() const {
        std::string text;
        for (int y = 0; y < height; y++) {
            for (int x = 0; x < width; x++) {
                text += cells[y][x] ? '1' : '0';
            }
        }
        return text;
    }
};
