#include "adventure.h"
#include "map.h"
#include "console.h"
#include "constants.h"   // ← для WIND_PUSH_DIST
#include <iostream>
#include <cctype>
#include <cstdlib>
#include <ctime>

// ← добавлено: подпись меняется в зависимости от этажа
static char readDirection(int floor, bool isFirst) {
    while (true) {
        std::cout << "[Этаж " << floor << "/" << MAX_TOWER_FLOORS << "] ";
        if (isFirst)
            std::cout << "Действие (W - вверх, A - влево, S - вниз, D - вправо, Q на D - выйти домой): ";
        else
            std::cout << "Действие (W - вверх, A - влево, S - вниз, D - вправо, Q на D - спуститься): ";
        std::string line;
        if (!std::getline(std::cin, line)) return 'Q';
        if (line.empty()) continue;
        char c = (char)std::toupper((unsigned char)line[0]);
        if (c == 'W' || c == 'A' || c == 'S' || c == 'D' || c == 'Q') return c;
        std::cout << "Неверный ввод. Допустимо: W, A, S, D, Q.\n";
    }
}

// ← добавлено: поднять героя на следующий этаж (с сохранением текущего)
static void ascend(GameMap* floors, int& current) {
    GameMap& map = floors[current];
    map.cells[map.heroY][map.heroX] = map.under_hero;

    const int next = current + 1;
    if (floors[next].cells == nullptr) {
        if (!generateMap(floors[next])) {
            std::cout << "Ошибка генерации этажа.\n";
            map.cells[map.heroY][map.heroX] = TILE_HERO;
            return;
        }
        floors[next].floor = next + 1;
    }

    GameMap& nxt = floors[next];
    nxt.cells[nxt.startY][nxt.startX] = TILE_HERO;
    nxt.heroX = nxt.startX;
    nxt.heroY = nxt.startY;
    nxt.under_hero = TILE_STAIRS_DOWN;
    current = next;

    std::cout << "\n>>> ПОДЪЁМ НА ЭТАЖ " << nxt.floor << " из "
              << MAX_TOWER_FLOORS << " <<<\n";
}

// ← добавлено: спустить героя на предыдущий этаж
// (герой появляется на U — лестнице, по которой поднимался,
//  а не на D, как при входе сверху)
static void descend(GameMap* floors, int& current) {
    GameMap& map = floors[current];
    map.cells[map.heroY][map.heroX] = map.under_hero;

    const int prev = current - 1;
    GameMap& pr = floors[prev];

    // ← добавлено: ищем U на нижнем этаже — там, откуда поднимались
    int ux = -1, uy = -1;
    for (int y = 0; y < pr.height && ux < 0; ++y)
        for (int x = 0; x < pr.width && ux < 0; ++x)
            if (pr.cells[y][x] == TILE_STAIRS_UP) { ux = x; uy = y; }

    if (ux >= 0) {
        pr.cells[uy][ux] = TILE_HERO;
        pr.heroX = ux;
        pr.heroY = uy;
        pr.under_hero = TILE_STAIRS_UP;
    } else {
        // Запасной вариант — на D (если U почему-то нет)
        pr.cells[pr.startY][pr.startX] = TILE_HERO;
        pr.heroX = pr.startX;
        pr.heroY = pr.startY;
        pr.under_hero = TILE_STAIRS_DOWN;
    }
    current = prev;

    std::cout << "\n<<< СПУСК НА ЭТАЖ " << pr.floor << " из "
              << MAX_TOWER_FLOORS << " >>>\n";
    std::cout << "(ты стоишь на U — лестница, по которой поднимался; "
                 "шагни и вернись, чтобы снова подняться)\n";
}

void runAdventure() {
    std::srand((unsigned)std::time(nullptr));

    // массив этажей (все сохраняются между переходами)
    GameMap floors[MAX_TOWER_FLOORS] = {};
    int current = 0;

    if (!generateMap(floors[0])) {
        std::cout << "Не удалось создать карту.\n";
        return;
    }
    floors[0].floor = 1;

    std::cout << "\n=== ПРИКЛЮЧЕНИЕ НАЧАЛОСЬ ===\n";
    std::cout << "Стрелки ^ v < > — сквозняк: сдувает на "
              << WIND_PUSH_DIST << " клетки. Попадёшь на стрелку — сдует ещё раз.\n";
    std::cout << "U — лестница вверх. D — лестница вниз.\n";
    std::cout << "Q на D — выйти домой (с 1 этажа) или спуститься (с любого другого).\n";
    std::cout << "Максимум " << MAX_TOWER_FLOORS << " этажей.\n";
    std::cout << "Домой можно вернуться только с 1 этажа (Q на D).\n";

    bool active = true;
    while (active) {
        GameMap& map = floors[current];

        // ← добавлено: крупная плашка этажа перед картой
        std::cout << "\n";
        std::cout << "=========================================\n";
        std::cout << "   ЭТАЖ " << map.floor << " из " << MAX_TOWER_FLOORS
                  << "   (под тобой: ";
        if (map.under_hero == TILE_STAIRS_DOWN)      std::cout << "D — лестница вниз";
        else if (map.under_hero == TILE_STAIRS_UP)   std::cout << "U — лестница вверх";
        else if (map.under_hero == TILE_WIND_UP)     std::cout << "^ — сквозняк вверх";
        else if (map.under_hero == TILE_WIND_DOWN)   std::cout << "v — сквозняк вниз";
        else if (map.under_hero == TILE_WIND_LEFT)   std::cout << "< — сквозняк влево";
        else if (map.under_hero == TILE_WIND_RIGHT)  std::cout << "> — сквозняк вправо";
        else                                          std::cout << ". — пол";
        std::cout << ")\n";
        std::cout << "=========================================\n";
        printMap(map);

        char cmd = readDirection(map.floor, current == 0);
        switch (cmd) {
            case 'W': moveHero(map,  0, -1); break;
            case 'S': moveHero(map,  0,  1); break;
            case 'A': moveHero(map, -1,  0); break;
            case 'D': moveHero(map,  1,  0); break;
            case 'Q':
                // Башня: Q на D — выход (этаж 1) или спуск (этаж >1)
                if (map.under_hero == TILE_STAIRS_DOWN) {
                    if (current == 0) {
                        std::cout << "Возвращаемся на ферму с этажа 1...\n";
                        active = false;
                    } else {
                        descend(floors, current);
                    }
                } else {
                    if (current == 0)
                        std::cout << "Выход домой доступен только на лестнице вниз (D).\n";
                    else
                        std::cout << "Спуск доступен только на лестнице вниз (D).\n";
                }
                break;
            default: break;
        }

        // ← добавлено: после хода проверяем, не встал ли герой на U
        if (active && (cmd == 'W' || cmd == 'S' || cmd == 'A' || cmd == 'D')) {
            GameMap& m = floors[current];
            if (m.under_hero == TILE_STAIRS_UP) {
                if (current >= MAX_TOWER_FLOORS - 1) {
                    std::cout << "Максимальная высота башни ("
                              << MAX_TOWER_FLOORS << " этажей)!\n";
                } else {
                    ascend(floors, current);
                }
            }
        }
    }

    // ← добавлено: освобождаем все этажи
    for (int i = 0; i < MAX_TOWER_FLOORS; ++i) {
        freeMap(floors[i]);
    }
    std::cout << "=== ПРИКЛЮЧЕНИЕ ЗАВЕРШЕНО ===\n";
}