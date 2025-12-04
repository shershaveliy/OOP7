#include "include/npc.h"
#include "include/outlaw.h"
#include "include/orc.h"
#include "include/werewolf.h"
#include <sstream>
#include <thread>
#include <mutex>
#include <chrono>
#include <queue>
#include <optional>
#include <array>
#include <ctime>
#include <unordered_map>
#include <atomic>      // Для атомарного флага
#include <shared_mutex> // Для shared_lock/unique_lock

using namespace std::chrono_literals;
std::mutex print_mutex;


const int GAME_DURATION_SECONDS = 30;// Требование: игра 30 секунд
const int MAP_WIDTH = 100;// Требование: размер карты 100x100
const int MAP_HEIGHT = 100;

// ТАБЛИЦА УБИВАЕМОСТИ
// Кто нагоняет | Расстояние хода | Расстояние убийства
// Орк          | 20              | 10
// Разбойник    | 10              | 10
// Оборотень    | 40              | 5

const std::unordered_map<NpcType, int> MOVE_DISTANCES = {
    {OutlawType, 10},
    {OrcType, 20},
    {WerewolfType, 40}
};

const std::unordered_map<NpcType, int> KILL_DISTANCES = {
    {OutlawType, 10},
    {OrcType, 10},
    {WerewolfType, 5}
};


// Получить максимальное расстояние хода для типа NPC
int get_move_distance(NpcType type) {
    auto it = MOVE_DISTANCES.find(type);
    if (it != MOVE_DISTANCES.end()) {
        return it->second;
    }
    return 10; // Значение по умолчанию
}

// Получить расстояние убийства для типа NPC
int get_kill_distance(NpcType type) {
    auto it = KILL_DISTANCES.find(type);
    if (it != KILL_DISTANCES.end()) {
        return it->second;
    }
    return 10;
}

// Функция броска 6-гранного кубика
int roll_dice() {
    return (std::rand() % 6) + 1; // Возвращает 1-6
}


// Text Observer для вывода на экран
class TextObserver : public IFightObserver
{
private:
    TextObserver() {};

public:
    static std::shared_ptr<IFightObserver> get(){
        static TextObserver instance;
        return std::shared_ptr<IFightObserver>(&instance, [](IFightObserver *) {});
    }

    void on_fight(const std::shared_ptr<NPC> attacker, const std::shared_ptr<NPC> defender, bool win) override{
        if (win){
            std::lock_guard<std::mutex> lck(print_mutex);
            std::cout << std::endl
                      << "Murder --------" << std::endl;
            attacker->print();
            defender->print();
        }
    }
};

// Добавить эти функции перед классом FileObserver:

// Функция для получения имени типа NPC (для лога)
std::string get_npc_type_name(std::shared_ptr<NPC> npc) {
    if (dynamic_cast<Outlaw*>(npc.get()))
        return "outlaw";
    else if (dynamic_cast<Orc*>(npc.get()))
        return "orc";
    else if (dynamic_cast<Werewolf*>(npc.get()))
        return "werewolf";
    return "unknown";
}

// Функция для расчета расстояния между NPC
double calculate_distance(std::pair<int, int> pos1, std::pair<int, int> pos2) {
    int dx = pos1.first - pos2.first;
    int dy = pos1.second - pos2.second;
    return std::sqrt(dx*dx + dy*dy);
}

// File Observer для записи в файл
class FileObserver : public IFightObserver{
private:
    std::ofstream log_file;
    
    FileObserver() : log_file("log.txt", std::ios::trunc){
        if (!log_file.is_open()){
            std::cerr << "Cannot open log.txt" << std::endl;
        }
        else
        {
            log_file << "=== NPC Battle Simulation Log ===\n";
            log_file << "Started: " << __DATE__ << " " << __TIME__ << "\n";
            log_file << "Rules:\n";
            log_file << "- Бой определяется броском 6-гранных кубиков\n";
            log_file << "- Атакующий и защищающийся бросают кубики\n";
            log_file << "- Побеждает тот, у кого больше значение\n";
            log_file << "======================\n\n";
            log_file.flush();
        }
    }

    // Вспомогательная функция для записи типа NPC
    std::string get_npc_type_name(std::shared_ptr<NPC> npc) {
        if (dynamic_cast<Outlaw*>(npc.get()))
            return "outlaw";
        else if (dynamic_cast<Orc*>(npc.get()))
            return "orc";
        else if (dynamic_cast<Werewolf*>(npc.get()))
            return "werewolf";
        return "unknown";
    }

    // Вспомогательная функция для получения дистанций NPC
    std::string get_npc_distances(std::shared_ptr<NPC> npc) {
        NpcType type = npc->get_type();
        int move_dist = get_move_distance(type);
        int kill_dist = get_kill_distance(type);
        return "(ход:" + std::to_string(move_dist) + 
               ", убийство:" + std::to_string(kill_dist) + ")";
    }

public:
    static std::shared_ptr<IFightObserver> get(){
        static FileObserver instance;
        return std::shared_ptr<IFightObserver>(&instance, [](IFightObserver *) {});
    }

    void on_fight(const std::shared_ptr<NPC> attacker, 
                  const std::shared_ptr<NPC> defender, 
                  bool win) override{
        if (win && log_file.is_open()){
            std::lock_guard<std::mutex> lck(print_mutex);
            
            // Получаем текущее время
            auto now = std::chrono::system_clock::now();
            auto time_t_now = std::chrono::system_clock::to_time_t(now);
            char time_str[100];
            std::strftime(time_str, sizeof(time_str), "%H:%M:%S", std::localtime(&time_t_now));
            
            // Генерируем результаты бросков кубиков для записи в лог
            // Требование: каждый NPC "кидает 6-гранный кубик"
            int attack_power = roll_dice();   // Сила атаки атакующего
            int defense_power = roll_dice();  // Сила защиты защищающегося
            
            // Записываем информацию о бое с результатами кубиков
            log_file << "[" << time_str << "] БОЙ ========\n";
            
            // Информация об атакующем
            log_file << "АТАКУЮЩИЙ: " << get_npc_type_name(attacker) << " "
                     << get_npc_distances(attacker) << "\n";
            log_file << "Позиция: (" << attacker->position().first 
                     << "," << attacker->position().second << ")\n";
            log_file << "Бросок кубика (атака): " << attack_power << " (из 6)\n";
            
            // Информация о защищающемся
            log_file << "ЗАЩИЩАЮЩИЙСЯ: " << get_npc_type_name(defender) << " "
                     << get_npc_distances(defender) << "\n";
            log_file << "Позиция: (" << defender->position().first 
                     << "," << defender->position().second << ")\n";
            log_file << "Бросок кубика (защита): " << defense_power << " (из 6)\n";
            
            // Результат боя
            log_file << "РЕЗУЛЬТАТ: ";
            if (attack_power > defense_power) {
                log_file << "ПОБЕДА атакующего! (" 
                         << attack_power << " > " << defense_power << ")\n";
                log_file << "-> " << get_npc_type_name(defender) << " УБИТ\n";
            } else if (attack_power < defense_power) {
                log_file << "ПОБЕДА защищающегося! (" 
                         << attack_power << " < " << defense_power << ")\n";
                log_file << "-> Атака отражена\n";
            } else {
                log_file << "НИЧЬЯ! (" << attack_power << " = " << defense_power << ")\n";
                log_file << "-> Оба выживают\n";
            }
            
            log_file << "Расстояние между NPC: ";
            auto [ax, ay] = attacker->position();
            auto [dx, dy] = defender->position();
            int distance = static_cast<int>(std::sqrt((ax-dx)*(ax-dx) + (ay-dy)*(ay-dy)));
            log_file << distance << " единиц\n";
            
            log_file << "==========================\n\n";
            log_file.flush();
        }
    }
    
    ~FileObserver(){
        if (log_file.is_open()){
            log_file << "\n=== End of log ===\n";
            log_file.close();
        }
    }
};


// бой определяется броском 6-гранных кубиков
class DiceAttackerVisitor : public IVisitor {
private:
    std::shared_ptr<NPC> attacker;
    
public:
    DiceAttackerVisitor(std::shared_ptr<NPC> attacker) : attacker(attacker) {}
    
    // Метод для всех типов NPC одинаковый - бросок кубиков
    template<typename T>
    bool perform_fight(std::shared_ptr<T> other) {
        // Проверяем дистанцию убийства из таблицы
        if (!attacker->is_close(other, get_kill_distance(attacker->get_type()))) {
            return false;
        }
        
        //каждый NPC "кидает 6-гранный кубик"
        int attack_power = roll_dice();   // Сила атаки атакующего
        int defense_power = roll_dice();  // Сила защиты защищающегося
        
        
        bool win = (attack_power > defense_power);
        
        // Уведомляем наблюдателей о результате боя
        attacker->fight_notify(other, win);
        
        return win;
    }
    
    // Перегруженные методы для разных типов NPC
    bool visit(std::shared_ptr<Outlaw> other) override {
        return perform_fight(other);
    }
    
    bool visit(std::shared_ptr<Orc> other) override {
        return perform_fight(other);
    }
    
    bool visit(std::shared_ptr<Werewolf> other) override {
        return perform_fight(other);
    }
};

std::shared_ptr<NPC> factory(std::istream &is){
    std::shared_ptr<NPC> result;
    int type{0};
    if (is >> type){
        switch (type){
        case OutlawType:
            result = std::make_shared<Outlaw>(is);
            break;
        case OrcType:
            result = std::make_shared<Orc>(is);
            break;
        case WerewolfType:
            result = std::make_shared<Werewolf>(is);
            break;
        }
    }
    else
        std::cerr << "unexpected NPC type:" << type << std::endl;

    if (result){
        result->subscribe(TextObserver::get());
        result->subscribe(FileObserver::get());
    }

    return result;
}

std::shared_ptr<NPC> factory(NpcType type, int x, int y){
    std::shared_ptr<NPC> result;
    switch (type){
    case OutlawType:
        result = std::make_shared<Outlaw>(x, y);
        break;
    case OrcType:
        result = std::make_shared<Orc>(x, y);
        break;
    case WerewolfType:
        result = std::make_shared<Werewolf>(x, y);
        break;
    default:
        break;
    }
    if (result){
        result->subscribe(TextObserver::get());
        result->subscribe(FileObserver::get());
    }

    return result;
}


// Структура события боя
struct FightEvent{
    std::shared_ptr<NPC> attacker;
    std::shared_ptr<NPC> defender;
};

// Менеджер боев
class FightManager{
private:
    std::queue<FightEvent> events;
    std::mutex mtx; //контроль доступа с помощью mutex
    FightManager() {}
    
public:
    static FightManager &get(){
        static FightManager instance;
        return instance;
    }

    // Добавление события в очередь
    void add_event(FightEvent &&event){
        std::lock_guard<std::mutex> lck(mtx);
        events.push(event);
    }

    // Оператор для запуска в отдельном потоке
    void operator()(std::atomic<bool>& game_running){
        while (game_running){
            std::optional<FightEvent> event;
            
            // Берем событие из очереди
            {
                std::lock_guard<std::mutex> lck(mtx);
                if (!events.empty()){
                    event = events.front();
                    events.pop();
                }
            }

            // Обрабатываем событие
            if (event){
                // Проверяем, что оба NPC живы
                if (event->attacker->is_alive() && event->defender->is_alive()){
                    // Проверяем дистанцию убийства
                    if (event->attacker->is_close(event->defender, get_kill_distance(event->attacker->get_type()))){
                        // Используем нового посетителя с кубиками
                        auto visitor = std::make_shared<DiceAttackerVisitor>(event->attacker);
                        if (event->defender->accept(visitor)){
                            //убийство происходит здесь
                            event->defender->must_die();
                        }
                    }
                }
            }
            
            std::this_thread::sleep_for(100ms);
        }
    }
};


int main(){
    std::srand(std::time(nullptr));
    
    // атомарный флаг для управления потоками
    std::atomic<bool> game_running{true};
    
    set_t array;
    
    //дистанция для обнаружения врагов
    const int DETECTION_DISTANCE = 50;
    
    // 50 NPC в случайных локациях
    std::cout << "Generating 50 NPCs ..." << std::endl;
    for (size_t i = 0; i < 50; ++i) {
        array.insert(factory(NpcType(std::rand() % 3 + 1),
                             std::rand() % MAP_WIDTH,
                             std::rand() % MAP_HEIGHT));
    }

    std::cout << "Starting list (" << array.size() << " NPCs):" << std::endl;
    
    std::cout << "\n=== Дистанции из таблицы ===" << std::endl;
    std::cout << "Разбойник: ход = 10, убийство = 10" << std::endl;
    std::cout << "Орк: ход = 20, убийство = 10" << std::endl;
    std::cout << "Оборотень: ход = 40, убийство = 5" << std::endl;
    std::cout << "=============================\n" << std::endl;

    
    // поток обработки боев
    std::thread fight_thread([&game_running](){
        FightManager::get()(game_running);
    });

    // поток движения
    std::thread move_thread([&array, &game_running](){
        while (game_running){
            //передвижение NPC на определенное расстояние
            for (const std::shared_ptr<NPC> & npc : array) {
                //  мертвые NPC не передвигаются
                if(npc->is_alive()){
                    // Получаем максимальное расстояние хода из таблицы
                    int max_move = get_move_distance(npc->get_type());
                    
                    // Генерируем смещение в пределах расстояния хода
                    int move_x = (std::rand() % (2 * max_move + 1)) - max_move;
                    int move_y = (std::rand() % (2 * max_move + 1)) - max_move;
                    
                    //NPC не могут покинуть карту
                    npc->move(move_x, move_y, MAP_WIDTH, MAP_HEIGHT);
                }
            }

            //определение, что два NPC находятся на расстоянии убийства
            for (const std::shared_ptr<NPC> & npc : array) {
                for (const std::shared_ptr<NPC> & other : array) {
                    if ((other != npc) && 
                        npc->is_alive() && 
                        other->is_alive() && 
                        npc->is_close(other, DETECTION_DISTANCE)) {
                        
                        //создание задачи для потока боев
                        if (npc->is_close(other, get_kill_distance(npc->get_type()))) {
                            FightManager::get().add_event({npc, other});
                        }
                    }
                }
            }
            
            std::this_thread::sleep_for(10ms);
        }
    });

    //таймер на 30 секунд
    std::thread timer_thread([&game_running](){
        std::this_thread::sleep_for(std::chrono::seconds(GAME_DURATION_SECONDS));
        game_running = false;
        std::cout << "\n=== Игра завершена (30 секунд истекли) ===" << std::endl;
    });

    
    //основной поток раз в секунду печатает карту
    const int grid{20}, step_x{MAP_WIDTH / grid}, step_y{MAP_HEIGHT / grid};
    std::array<char, grid * grid> fields{0};
    
    int seconds_elapsed = 0;
    
    while (game_running && seconds_elapsed < GAME_DURATION_SECONDS){
        // Очищаем поле
        fields.fill(0);
        
        // заполняем поле только живыми NPC
        for (const std::shared_ptr<NPC> &npc : array){
            // мертвые NPC на карте не отображаются
            if (npc->is_alive()){
                const auto [x, y] = npc->position();
                int i = x / step_x;
                int j = y / step_y;

                // Ограничиваем индексы
                if (i >= grid) i = grid - 1;
                if (j >= grid) j = grid - 1;
                if (i < 0) i = 0;
                if (j < 0) j = 0;

                switch (npc->get_type()){
                case OutlawType:
                    fields[i + grid * j] = 'R'; // Разбойник
                    break;
                case OrcType:
                    fields[i + grid * j] = 'O'; // Орк
                    break;
                case WerewolfType:
                    fields[i + grid * j] = 'W'; // Оборотень
                    break;
                default:
                    break;
                }
            }
        }

        // вывод карты с блокировкой cout
        {
            std::lock_guard<std::mutex> lck(print_mutex);
            std::cout << "\n================ Карта (" 
                      << seconds_elapsed << "/" << GAME_DURATION_SECONDS 
                      << " сек) ================\n";
            
            // Подсчет живых NPC
            int alive_count = 0;
            for (const auto& npc : array) {
                if (npc->is_alive()) alive_count++;
            }
            std::cout << "Живых NPC: " << alive_count << " из " << array.size() << "\n";
            
            // Вывод сетки карты
            for (int j = 0; j < grid; ++j){
                for (int i = 0; i < grid; ++i){
                    char c = fields[i + j * grid];
                    if (c != 0)
                        std::cout << "[" << c << "]";
                    else
                        std::cout << "[ ]";
                }
                std::cout << std::endl;
            }
            
            std::cout << "R - Разбойник (ход:10, убийство:10)" << std::endl;
            std::cout << "O - Орк (ход:20, убийство:10)" << std::endl;
            std::cout << "W - Оборотень (ход:40, убийство:5)" << std::endl;
            std::cout << "========================================\n";
        }
        
        // Требование: раз в секунду
        std::this_thread::sleep_for(1s);
        seconds_elapsed++;
    }

    
    // Ожидаем завершения таймера
    timer_thread.join();
    
    // Останавливаем потоки
    game_running = false;
    
    // Даем время потокам завершиться
    std::this_thread::sleep_for(500ms);
    
    //Вывод списка выживших
    {
        std::lock_guard<std::mutex> lck(print_mutex);
        std::cout << "\n=== ВЫЖИВШИЕ NPC ПОСЛЕ " << GAME_DURATION_SECONDS << " СЕКУНД ===\n";
        
        int survivor_count = 0;
        for (const auto& npc : array) {
            if (npc->is_alive()) {
                npc->print();
                survivor_count++;
            }
        }
        
        if (survivor_count == 0) {
            std::cout << "Нет выживших NPC.\n";
        } else {
            std::cout << "Всего выживших: " << survivor_count << " из " << array.size() << "\n";
        }
    }
    
    // Ожидаем завершения потоков
    if (move_thread.joinable()) move_thread.join();
    if (fight_thread.joinable()) fight_thread.join();

    return 0;
}