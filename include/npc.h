#pragma once

#include <iostream>
#include <memory>
#include <cstring>
#include <string>
#include <random>
#include <fstream>
#include <set>
#include <cmath>
#include <vector>
#include <mutex>

// forward declarations
struct NPC;
struct Outlaw;
struct Orc;
struct Werewolf;
using set_t = std::set<std::shared_ptr<NPC>>;

enum NpcType
{
    Unknown = 0,
    OutlawType = 1,    // Разбойник
    OrcType = 2,       // Орк
    WerewolfType = 3   // Оборотень
};

struct IFightObserver{
    virtual void on_fight(const std::shared_ptr<NPC> attacker, const std::shared_ptr<NPC> defender, bool win) = 0;
    virtual ~IFightObserver() = default;
};

// Visitor интерфейс
class IVisitor {
public:
    virtual bool visit(std::shared_ptr<Outlaw> other) = 0;
    virtual bool visit(std::shared_ptr<Orc> other) = 0;
    virtual bool visit(std::shared_ptr<Werewolf> other) = 0;
    virtual ~IVisitor() = default;
};

class NPC : public std::enable_shared_from_this<NPC>{
private:
    std::mutex mtx;  // Мьютекс для защиты данных

    NpcType type;
    int x{0};
    int y{0};
    bool alive{true};  // Флаг жизни NPC

    std::vector<std::shared_ptr<IFightObserver>> observers;

public:
    NPC(NpcType t, int _x, int _y);
    NPC(NpcType t, std::istream &is);

    void subscribe(std::shared_ptr<IFightObserver> observer);
    void fight_notify(std::shared_ptr<NPC> defender, bool win);
    
    // Потокобезопасные методы
    virtual bool is_close(std::shared_ptr<NPC> other, size_t distance);
    void move(int shift_x, int shift_y, int max_x, int max_y);
    
    // Visitor pattern методы
    virtual bool accept(std::shared_ptr<IVisitor> visitor) = 0;
    
    virtual void print() = 0;
    virtual void save(std::ostream &os);
    
    // Геттеры
    std::pair<int, int> position() const;
    NpcType get_type() const;
    bool is_alive() const;
    void must_die();  // Пометить NPC как мертвого
    
    friend std::ostream &operator<<(std::ostream &os, NPC &npc);
};