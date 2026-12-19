// =====================================================================
//  Rules.h — правила гри.
//
//  ІНТЕРФЕЙС IRule — це "договір": будь-яке правило повинно вміти
//  відповісти, чи житиме клітинка, і назвати себе. Як саме — вирішує
//  кожен клас окремо. В інтерфейсі немає ні даних, ні коду — лише
//  перелік методів з "= 0" (чисто віртуальні методи).
//
//  Симуляція знає лише про IRule, а не про конкретні класи, тому
//  нове правило можна додати, не змінюючи симуляцію (поліморфізм).
// =====================================================================
#pragma once
#include <string>
#include <memory>

// Інтерфейс правила. "= 0" означає: метод тут не написаний,
// кожен клас, що реалізує інтерфейс, зобов'язаний написати його сам.
class IRule {
public:
    virtual ~IRule() {}
    virtual bool willLive(bool aliveNow, int neighbors) const = 0;  // головне питання правила
    virtual std::string getName() const = 0;                         // назва для людини
    virtual std::string getId() const = 0;                           // коротка назва для програми
};

// Класичне правило Конвея B3/S23:
// народжується при 3 сусідах, виживає при 2 або 3.
class ClassicRule : public IRule {
public:
    bool willLive(bool aliveNow, int neighbors) const override {
        if (aliveNow) return neighbors == 2 || neighbors == 3;
        return neighbors == 3;
    }
    std::string getName() const override { return "Класичне Життя (B3/S23)"; }
    std::string getId() const override { return "classic"; }
};

// HighLife B36/S23: як класичне, але народжується ще й при 6 сусідах.
class HighLifeRule : public IRule {
public:
    bool willLive(bool aliveNow, int neighbors) const override {
        if (aliveNow) return neighbors == 2 || neighbors == 3;
        return neighbors == 3 || neighbors == 6;
    }
    std::string getName() const override { return "HighLife (B36/S23)"; }
    std::string getId() const override { return "highlife"; }
};

// Насіння B2/S: народжується при 2 сусідах, а жива завжди помирає.
class SeedsRule : public IRule {
public:
    bool willLive(bool aliveNow, int neighbors) const override {
        if (aliveNow) return false;
        return neighbors == 2;
    }
    std::string getName() const override { return "Насіння (B2/S)"; }
    std::string getId() const override { return "seeds"; }
};

// Створює правило за його короткою назвою.
// Якщо назва невідома — повертає nullptr (тобто "нічого").
inline std::unique_ptr<IRule> createRule(const std::string& id) {
    if (id == "classic") return std::make_unique<ClassicRule>();
    if (id == "highlife") return std::make_unique<HighLifeRule>();
    if (id == "seeds") return std::make_unique<SeedsRule>();
    return nullptr;
}
