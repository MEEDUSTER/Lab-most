// =====================================================================
//  Rules.h — правила гри.
//
//  НАСЛІДУВАННЯ: є загальний (абстрактний) клас Rule — "якесь правило".
//  Конкретні правила (класичне, HighLife, Насіння) наслідують його.
//
//  ПОЛІМОРФІЗМ: симуляція працює з будь-яким правилом однаково —
//  просто викликає rule->willLive(...). Яке саме правило спрацює,
//  визначається вже під час роботи програми.
// =====================================================================
#pragma once
#include <string>
#include <memory>

// Загальне правило. "= 0" означає: метод тут не написаний,
// кожен клас-нащадок зобов'язаний написати його сам.
class Rule {
public:
    virtual ~Rule() {}
    virtual bool willLive(bool aliveNow, int neighbors) const = 0;  // головне питання правила
    virtual std::string getName() const = 0;                         // назва для людини
    virtual std::string getId() const = 0;                           // коротка назва для програми
};

// Класичне правило Конвея B3/S23:
// народжується при 3 сусідах, виживає при 2 або 3.
class ClassicRule : public Rule {
public:
    bool willLive(bool aliveNow, int neighbors) const override {
        if (aliveNow) return neighbors == 2 || neighbors == 3;
        return neighbors == 3;
    }
    std::string getName() const override { return "Класичне Життя (B3/S23)"; }
    std::string getId() const override { return "classic"; }
};

// HighLife B36/S23: як класичне, але народжується ще й при 6 сусідах.
class HighLifeRule : public Rule {
public:
    bool willLive(bool aliveNow, int neighbors) const override {
        if (aliveNow) return neighbors == 2 || neighbors == 3;
        return neighbors == 3 || neighbors == 6;
    }
    std::string getName() const override { return "HighLife (B36/S23)"; }
    std::string getId() const override { return "highlife"; }
};

// Насіння B2/S: народжується при 2 сусідах, а жива завжди помирає.
class SeedsRule : public Rule {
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
inline std::unique_ptr<Rule> createRule(const std::string& id) {
    if (id == "classic") return std::make_unique<ClassicRule>();
    if (id == "highlife") return std::make_unique<HighLifeRule>();
    if (id == "seeds") return std::make_unique<SeedsRule>();
    return nullptr;
}
