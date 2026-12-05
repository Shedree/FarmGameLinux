#include "adventure.h"
#include "map.h"
#include "console.h"
#include "constants.h"
#include "player.h"
#include "game_time.h"
#include <iostream>
#include <string>
#include <cctype>
#include <cstdlib>
#include <ctime>

using std::cout;

static bool isNightTime(int hour) {
    return hour >= HOUR_NIGHT_START && hour < REST_START_HOUR;
}

static char readAdventureInput(int hour, int floor) {
    while (true) {
        cout << "[Время: " << formatClock(hour) << "] ";
        cout << "[Этаж " << floor << "/" << MAX_TOWER_FLOORS << "] ";
        cout << "Действие (W/A/S/D, Q на D): ";
        std::string line;
        if (!std::getline(std::cin, line)) return 'Q';
        if (line.empty()) continue;
        char c = (char)std::toupper((unsigned char)line[0]);
        if (c == 'W' || c == 'A' || c == 'S' || c == 'D' || c == 'Q') return c;
        cout << "Неверный ввод. Допустимо: W, A, S, D, Q.\n";
    }
}

static void printHud(const Player* p, int floor) {
    cout << "\n--- HP: " << p->hp << "/" << p->max_hp
         << " | Выносливость: " << p->stamina << "/" << p->max_stamina
         << " | Золото: " << p->gold
         << " | Этаж: " << floor << " ---\n";
    if (p->has_relic)
        cout << "Реликвия: " << p->active_relic.name
             << " (" << p->active_relic.description << ")\n";
}

static int stepCost(const Player* p) {
    if (p->has_relic && p->active_relic.effect == RELIC_GREED_RING)
        return STEP_STAMINA_COST * 2;
    return STEP_STAMINA_COST;
}

static int floorCost(const Player* p) {
    if (p->has_relic && p->active_relic.effect == RELIC_SPEED_BOOTS)
        return 1;
    return FLOOR_STAMINA_COST;
}

static int floorGold(const Player* p, int floor) {
    int g = GOLD_PER_FLOOR_BASE * floor;
    if (p->has_relic && p->active_relic.effect == RELIC_GREED_RING)
        g *= 2;
    return g;
}

static void onStepEffects(Player* p) {
    if (p->has_relic && p->active_relic.effect == RELIC_TROLL_STONE) {
        if (p->hp < p->max_hp) p->hp++;
    }
}

static void offerRelic(Player* p) {
    if (rand() % 100 >= RELIC_FIND_CHANCE_PERCENT) return;
    Relic r = makeRandomRelic();
    cout << "\n=== Найдена реликвия: " << r.name << " ===\n";
    cout << r.description << "\n";
    if (p->has_relic)
        cout << "Текущая: " << p->active_relic.name << "\n";
    int choice = readInt(1, 2,
        "1 - надеть (текущая пропадёт), 2 - продать за 25 золота: ");
    if (choice == 1) {
        p->active_relic = r;
        p->has_relic = true;
        cout << "Вы надели: " << r.name << "\n";
    } else {
        p->gold += RELIC_SELL_PRICE;
        cout << "Продано за " << RELIC_SELL_PRICE << " золота.\n";
    }
}

static void placePlayerAt(Map* m, int x, int y, char under) {
    m->cells[y][x] = TILE_HERO;
    m->heroX = x;
    m->heroY = y;
    m->under_hero = under;
}

static bool handleFloorTransition(Player* player, Map*& current,
                                  int& floor, int& day, int& hour,
                                  bool going_up) {
    int new_floor = going_up ? floor + 1 : floor - 1;

    player->stamina -= floorCost(player);
    advanceTime(day, hour, 1);

    int g = floorGold(player, new_floor);
    player->gold += g;

    if (going_up)
        cout << "\n>>> ПОДЪЁМ НА ЭТАЖ " << new_floor << "/" << MAX_TOWER_FLOORS << " <<<\n";
    else
        cout << "\n<<< СПУСК НА ЭТАЖ " << new_floor << " >>>\n";
    cout << "Награда за этаж: +" << g << " золота\n";

    if (player->stamina <= 0) {
        cout << "Выносливость на нуле!\n";
        return true;
    }
    if (isNightTime(hour)) {
        cout << "Наступила ночь (02:00). Пора спать.\n";
        return true;
    }

    floor = new_floor;
    destroyMap(current);
    current = createMap(floor);
    if (!current) {
        cout << "Ошибка генерации этажа.\n";
        return true;
    }

    if (going_up) {
        placePlayerAt(current, current->startX, current->startY, TILE_STAIRS_DOWN);
    } else {
        int ux = -1, uy = -1;
        for (int y = 0; y < current->height && ux < 0; y++)
            for (int x = 0; x < current->width && ux < 0; x++)
                if (current->cells[y][x] == TILE_STAIRS_UP) { ux = x; uy = y; }
        if (ux >= 0)
            placePlayerAt(current, ux, uy, TILE_STAIRS_UP);
        else
            placePlayerAt(current, current->startX, current->startY, TILE_STAIRS_DOWN);
    }
    player->x = current->heroX;
    player->y = current->heroY;

    offerRelic(player);
    return false;
}

void runAdventure(Player* player, int& day, int& hour) {
    if (!player) {
        cout << "Сначала создайте персонажа.\n";
        return;
    }
    if (player->stamina <= 0) {
        cout << "Нельзя отправиться: выносливость на нуле. Отдохните.\n";
        return;
    }
    if (isNightTime(hour)) {
        cout << "Нельзя отправиться ночью. Ложитесь спать.\n";
        return;
    }

    std::srand((unsigned)std::time(nullptr));

    int floor = 1;
    Map* current = createMap(floor);
    if (!current) {
        cout << "Не удалось создать карту.\n";
        return;
    }
    placePlayerAt(current, current->startX, current->startY, TILE_STAIRS_DOWN);
    player->x = current->heroX;
    player->y = current->heroY;

    cout << "\n=== ПРИКЛЮЧЕНИЕ НАЧАЛОСЬ ===\n";
    cout << "W/A/S/D — шаг. Шаг тратит " << STEP_STAMINA_COST << " выносливости.\n";
    cout << "U — подъём на этаж (−" << FLOOR_STAMINA_COST << " стамины, +1 час, +золото).\n";
    cout << "Q на D — выйти домой (с 1 этажа) или спуститься (с любого).\n";
    cout << "Если стамина 0 или время дойдёт до 02:00 — обморок, −50% золота.\n";

    bool faint = false;

    while (!faint) {
        printHud(player, floor);
        printMap(*current);

        char cmd = readAdventureInput(hour, floor);
        bool stepped = false;
        bool gameEnded = false;

        switch (cmd) {
            case 'W': stepped = moveHero(*current,  0, -1); break;
            case 'S': stepped = moveHero(*current,  0,  1); break;
            case 'A': stepped = moveHero(*current, -1,  0); break;
            case 'D': stepped = moveHero(*current,  1,  0); break;
            case 'Q':
                if (current->under_hero == TILE_STAIRS_DOWN) {
                    if (floor == 1) {
                        cout << "\nВозвращаемся на ферму...\n";
                        gameEnded = true;
                    } else {
                        faint = handleFloorTransition(player, current, floor, day, hour, false);
                        gameEnded = faint;
                    }
                } else {
                    cout << "Q работает только на D (лестница вниз).\n";
                }
                break;
        }

        if (gameEnded || faint) break;

        if (stepped) {
            player->stamina -= stepCost(player);
            onStepEffects(player);
            player->x = current->heroX;
            player->y = current->heroY;

            if (player->stamina <= 0) {
                cout << "\nВыносливость на нуле!\n";
                faint = true;
                break;
            }

            if (current->under_hero == TILE_STAIRS_UP) {
                if (floor >= MAX_TOWER_FLOORS) {
                    cout << "Максимальная высота башни (" << MAX_TOWER_FLOORS << ")!\n";
                } else {
                    faint = handleFloorTransition(player, current, floor, day, hour, true);
                }
            }
        }
    }

    if (faint) {
        cout << "\n!!! Герой падает без сил !!!\n";
        cout << "Спасатели доставили домой. За услуги забирают половину золота.\n";
        player->gold /= 2;
        cout << "Осталось золота: " << player->gold << "\n";
    } else {
        cout << "\nВы вернулись домой! Всё заработанное золото при вас.\n";
    }

    destroyMap(current);
}