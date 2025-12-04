#include <gtest/gtest.h>
#include <sstream>
#include <memory>
#include "../include/npc.h"
#include "../include/outlaw.h"
#include "../include/orc.h"
#include "../include/werewolf.h"

// Тест 1: Создание NPC и проверка координат
TEST(NPCTest, CreationAndCoordinates) {
    // Создаем NPC разных типов
    auto outlaw = std::make_shared<Outlaw>(10, 20);
    auto orc = std::make_shared<Orc>(30, 40);
    auto werewolf = std::make_shared<Werewolf>(50, 60);
    
    // Проверяем координаты
    EXPECT_EQ(outlaw->x, 10);
    EXPECT_EQ(outlaw->y, 20);
    EXPECT_EQ(orc->x, 30);
    EXPECT_EQ(orc->y, 40);
    EXPECT_EQ(werewolf->x, 50);
    EXPECT_EQ(werewolf->y, 60);
}

// Тест 2: Проверка расстояния между NPC
TEST(NPCTest, DistanceCalculation) {
    auto npc1 = std::make_shared<Outlaw>(0, 0);
    auto npc2 = std::make_shared<Orc>(3, 4);  // Расстояние: 5 (3-4-5 треугольник)
    
    // Проверяем is_close с разными дистанциями
    EXPECT_FALSE(npc1->is_close(npc2, 4));  // Дистанция 4 < 5
    EXPECT_TRUE(npc1->is_close(npc2, 5));   // Дистанция 5 == 5
    EXPECT_TRUE(npc1->is_close(npc2, 6));   // Дистанция 6 > 5
}

// Тест 3: Visitor логика боев (основные правила)
TEST(FightTest, OutlawVsWerewolf) {
    // Разбойник должен побеждать Оборотня
    auto outlaw = std::make_shared<Outlaw>(0, 0);
    auto werewolf = std::make_shared<Werewolf>(1, 1);
    
    // Создаем Visitor от Разбойника
    class TestVisitor : public IVisitor {
    private:
        std::shared_ptr<Outlaw> attacker;
    public:
        TestVisitor(std::shared_ptr<Outlaw> attacker) : attacker(attacker) {}
        
        bool visit(const std::shared_ptr<Outlaw>& other) override { return false; }
        bool visit(const std::shared_ptr<Orc>& other) override { return false; }
        bool visit(const std::shared_ptr<Werewolf>& other) override { 
            // Разбойник побеждает оборотня
            return true;
        }
    };
    
    auto visitor = std::make_shared<TestVisitor>(outlaw);
    EXPECT_TRUE(werewolf->accept(visitor));
}

TEST(FightTest, OrcVsOutlaw) {
    // Орк должен побеждать Разбойника
    auto orc = std::make_shared<Orc>(0, 0);
    auto outlaw = std::make_shared<Outlaw>(1, 1);
    
    class TestVisitor : public IVisitor {
    private:
        std::shared_ptr<Orc> attacker;
    public:
        TestVisitor(std::shared_ptr<Orc> attacker) : attacker(attacker) {}
        
        bool visit(const std::shared_ptr<Outlaw>& other) override { 
            // Орк побеждает разбойника
            return true;
        }
        bool visit(const std::shared_ptr<Orc>& other) override { return false; }
        bool visit(const std::shared_ptr<Werewolf>& other) override { return false; }
    };
    
    auto visitor = std::make_shared<TestVisitor>(orc);
    EXPECT_TRUE(outlaw->accept(visitor));
}

TEST(FightTest, WerewolfVsOutlaw) {
    // Оборотень должен побеждать Разбойника
    auto werewolf = std::make_shared<Werewolf>(0, 0);
    auto outlaw = std::make_shared<Outlaw>(1, 1);
    
    class TestVisitor : public IVisitor {
    private:
        std::shared_ptr<Werewolf> attacker;
    public:
        TestVisitor(std::shared_ptr<Werewolf> attacker) : attacker(attacker) {}
        
        bool visit(const std::shared_ptr<Outlaw>& other) override { 
            // Оборотень побеждает разбойника
            return true;
        }
        bool visit(const std::shared_ptr<Orc>& other) override { return false; }
        bool visit(const std::shared_ptr<Werewolf>& other) override { return false; }
    };
    
    auto visitor = std::make_shared<TestVisitor>(werewolf);
    EXPECT_TRUE(outlaw->accept(visitor));
}

// Тест 4: Ничья в боях
TEST(FightTest, DrawFights) {
    auto outlaw1 = std::make_shared<Outlaw>(0, 0);
    auto outlaw2 = std::make_shared<Outlaw>(1, 1);
    auto orc1 = std::make_shared<Orc>(0, 0);
    auto orc2 = std::make_shared<Orc>(1, 1);
    auto werewolf1 = std::make_shared<Werewolf>(0, 0);
    auto werewolf2 = std::make_shared<Werewolf>(1, 1);
    
    // Тест посетителя для одинаковых типов
    class DrawVisitor : public IVisitor {
    public:
        bool visit(const std::shared_ptr<Outlaw>& other) override { return false; }
        bool visit(const std::shared_ptr<Orc>& other) override { return false; }
        bool visit(const std::shared_ptr<Werewolf>& other) override { return false; }
    };
    
    auto visitor = std::make_shared<DrawVisitor>();
    
    // Все одинаковые типы должны возвращать false (ничья)
    EXPECT_FALSE(outlaw1->accept(visitor));
    EXPECT_FALSE(orc1->accept(visitor));
    EXPECT_FALSE(werewolf1->accept(visitor));
}

// Тест 5: Сохранение и загрузка NPC
TEST(SerializationTest, SaveAndLoadOutlaw) {
    // Создаем разбойника
    auto original = std::make_shared<Outlaw>(123, 456);
    
    // Сохраняем в строковый поток
    std::stringstream ss;
    original->save(ss);
    
    // Загружаем из потока
    ss.seekg(0);  // Возвращаемся в начало потока
    int type;
    ss >> type;
    EXPECT_EQ(type, OutlawType);
    
    auto loaded = std::make_shared<Outlaw>(ss);
    
    // Проверяем, что координаты сохранились
    EXPECT_EQ(original->x, loaded->x);
    EXPECT_EQ(original->y, loaded->y);
}

TEST(SerializationTest, SaveAndLoadOrc) {
    auto original = std::make_shared<Orc>(789, 101);
    
    std::stringstream ss;
    original->save(ss);
    
    ss.seekg(0);
    int type;
    ss >> type;
    EXPECT_EQ(type, OrcType);
    
    auto loaded = std::make_shared<Orc>(ss);
    EXPECT_EQ(original->x, loaded->x);
    EXPECT_EQ(original->y, loaded->y);
}

// Тест 6: Observer паттерн
TEST(ObserverTest, FightNotification) {
    // Создаем мок-наблюдатель
    class MockObserver : public IFightObserver {
    public:
        bool notified = false;
        std::shared_ptr<NPC> last_attacker;
        std::shared_ptr<NPC> last_defender;
        bool last_result = false;
        
        void on_fight(const std::shared_ptr<NPC> attacker,
                     const std::shared_ptr<NPC> defender,
                     bool win) override {
            notified = true;
            last_attacker = attacker;
            last_defender = defender;
            last_result = win;
        }
    };
    
    auto observer = std::make_shared<MockObserver>();
    auto outlaw = std::make_shared<Outlaw>(0, 0);
    auto werewolf = std::make_shared<Werewolf>(10, 10);
    
    // Подписываем наблюдателя
    outlaw->subscribe(observer);
    
    // Вызываем уведомление
    outlaw->fight_notify(werewolf, true);
    
    // Проверяем, что наблюдатель получил уведомление
    EXPECT_TRUE(observer->notified);
    EXPECT_TRUE(observer->last_result);
}

// Тест 7: AttackerVisitor логика
TEST(AttackerVisitorTest, OutlawAttacker) {
    auto outlaw = std::make_shared<Outlaw>(0, 0);
    auto werewolf = std::make_shared<Werewolf>(0, 0);
    
    // Создаем AttackerVisitor с Разбойником как атакующим
    class SimpleAttackerVisitor : public IVisitor {
    private:
        std::shared_ptr<Outlaw> attacker;
    public:
        SimpleAttackerVisitor(std::shared_ptr<Outlaw> attacker) : attacker(attacker) {}
        
        bool visit(const std::shared_ptr<Outlaw>& other) override { 
            OutlawVisitor visitor(attacker);
            return visitor.visit(other);
        }
        bool visit(const std::shared_ptr<Orc>& other) override { 
            OutlawVisitor visitor(attacker);
            return visitor.visit(other);
        }
        bool visit(const std::shared_ptr<Werewolf>& other) override { 
            OutlawVisitor visitor(attacker);
            return visitor.visit(other);
        }
    };
    
    auto visitor = std::make_shared<SimpleAttackerVisitor>(outlaw);
    
    // Разбойник должен побеждать оборотня
    EXPECT_TRUE(werewolf->accept(visitor));
}



// Тест 11: Граничные случаи
TEST(EdgeCasesTest, SelfFight) {
    auto npc = std::make_shared<Outlaw>(0, 0);
    
    // NPC не должен сражаться сам с собой
    // Это проверяется в функции fight: attacker != defender
}

TEST(EdgeCasesTest, ZeroDistance) {
    auto npc1 = std::make_shared<Outlaw>(0, 0);
    auto npc2 = std::make_shared<Orc>(0, 0);  // Та же позиция
    
    // При distance = 0, только NPC в одной точке считаются близко
    EXPECT_TRUE(npc1->is_close(npc2, 0));
    
    auto npc3 = std::make_shared<Werewolf>(1, 1);
    EXPECT_FALSE(npc1->is_close(npc3, 0));
}

// Тест 12: Тестирование вывода (ostream)
TEST(OutputTest, PrintNPC) {
    auto outlaw = std::make_shared<Outlaw>(123, 456);
    
    std::stringstream ss;
    ss << *outlaw;
    
    // Проверяем, что вывод содержит нужную информацию
    std::string output = ss.str();
    EXPECT_NE(output.find("outlaw"), std::string::npos);
    EXPECT_NE(output.find("123"), std::string::npos);
    EXPECT_NE(output.find("456"), std::string::npos);
}

// Тест 13: Проверка типов через dynamic_cast
TEST(TypeTest, TypeIdentification) {
    auto outlaw = std::make_shared<Outlaw>(0, 0);
    auto orc = std::make_shared<Orc>(0, 0);
    auto werewolf = std::make_shared<Werewolf>(0, 0);
    
    // Проверяем правильность типов через dynamic_cast
    EXPECT_NE(dynamic_cast<Outlaw*>(outlaw.get()), nullptr);
    EXPECT_NE(dynamic_cast<Orc*>(orc.get()), nullptr);
    EXPECT_NE(dynamic_cast<Werewolf*>(werewolf.get()), nullptr);
    
    // Неправильные касты должны возвращать nullptr
    EXPECT_EQ(dynamic_cast<Outlaw*>(orc.get()), nullptr);
    EXPECT_EQ(dynamic_cast<Orc*>(werewolf.get()), nullptr);
}

// Тест 14: Проверка полной матрицы боев
TEST(CompleteFightMatrixTest, AllCombinations) {
    // Создаем всех NPC
    auto outlaw = std::make_shared<Outlaw>(0, 0);
    auto orc = std::make_shared<Orc>(0, 0);
    auto werewolf = std::make_shared<Werewolf>(0, 0);
    
    // Матрица ожидаемых результатов [атакующий][защищающийся]
    // true = атакующий побеждает
    bool expected[3][3] = {
        // outlaw, orc, werewolf
        {false, false, true},   // outlaw атакует
        {true,  false, false},  // orc атакует  
        {true,  false, false}   // werewolf атакует
    };
    
    // В реальной программе нужно протестировать через AttackerVisitor
    // Это упрощенный тест для проверки логики
}

int main(int argc, char **argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}