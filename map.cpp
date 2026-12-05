#include "map.h"
#include "constants.h"
#include <cstdlib>
#include <cstdio>
#include <ctime>
#include <iostream>

// ---- Выделение памяти ----
bool allocateMap(GameMap& map, int w, int h) {
    map.width  = w;
    map.height = h;
    map.heroX  = 0;
    map.heroY  = 0;
    map.under_hero = TILE_FLOOR; 
    map.floor  = 1;            
    map.startX = -1;             
    map.startY = -1;              

    map.cells = (char**)malloc(h * sizeof(char*));
    if (!map.cells) return false;

    for (int i = 0; i < h; ++i) {
        map.cells[i] = (char*)malloc(w * sizeof(char));
        if (!map.cells[i]) {
            for (int k = 0; k < i; k++) free(map.cells[k]);
            free(map.cells);
            map.cells = nullptr;
            map.width = map.height = 0;
            return false;
        }
    }
    return true;
}

// ---- Освобождение в обратном порядке ----
void freeMap(GameMap& map) {
    if (!map.cells) return;
    for (int i = 0; i < map.height; i++) {
        free(map.cells[i]);
    }
    free(map.cells);
    map.cells  = nullptr;
    map.width  = 0;
    map.height = 0;
    map.heroX  = 0;
    map.heroY  = 0;
    map.under_hero = TILE_FLOOR;   
    map.floor  = 0;                
    map.startX = -1;              
    map.startY = -1;             
}

// ---- Проверки границ / проходимости ----
bool isInside(const GameMap& map, int x, int y) {
    return x >= 0 && x < map.width && y >= 0 && y < map.height;
}

bool isWalkable(const GameMap& map, int x, int y) {
    if (!isInside(map, x, y)) return false;
    char c = map.cells[y][x];
    // Стрелки ветра проходимы - они не в списке запрещённых
    // U и D тоже проходимы - их здесь нет                                
    return c != TILE_WALL && c != TILE_TREE && c != TILE_ROCK;
}

// ---- Поиск случайной свободной клетки (только TILE_FLOOR) ----
void findFreeCell(const GameMap& map, int& outX, int& outY) {
    for (int attempt = 0; attempt < MAX_GENERATION_TRIES; attempt++) {
        int x = rand() % map.width;
        int y = rand() % map.height;
        if (map.cells[y][x] == TILE_FLOOR) {
            outX = x;
            outY = y;
            return;
        }
    }
    for (int y = 1; y < map.height - 1; y++) {
        for (int x = 1; x < map.width - 1; x++) {
            if (map.cells[y][x] == TILE_FLOOR) {
                outX = x;
                outY = y;
                return;
            }
        }
    }
    outX = 1;
    outY = 1;
}

// ---- Генерация с явными размерами ----
bool generateMapWithSize(GameMap& map, int w, int h) {
    freeMap(map);   // безопасно, если карты нет

    if (!allocateMap(map, w, h)) {
        std::cout << "Ошибка: не удалось выделить память под карту.\n";
        return false;
    }

    int chance = OBSTACLE_PERCENT_MIN +
                rand() % (OBSTACLE_PERCENT_MAX - OBSTACLE_PERCENT_MIN + 1);

    // 1) Границы - стены, внутри - препятствия T/R с шансом chance%
    for (int y = 0; y < h; y++) {
        for (int x = 0; x < w; x++) {
            if (x == 0 || y == 0 || x == w - 1 || y == h - 1) {
                map.cells[y][x] = TILE_WALL;
            } else {
                int roll = rand() % 100;
                if (roll < chance) {
                    map.cells[y][x] =
                        (rand() % 2 == 0) ? TILE_TREE : TILE_ROCK;
                } else {
                    map.cells[y][x] = TILE_FLOOR;
                }
            }
        }
    }

    // 2) Сквозняк: расставляем стрелки ветра на свободных клетках
    for (int y = 1; y < h - 1; y++) {
        for (int x = 1; x < w - 1; x++) {
            if (map.cells[y][x] != TILE_FLOOR) continue;
            if (rand() % 100 >= WIND_PERCENT)  continue;

            switch (rand() % 4) {
                case 0: map.cells[y][x] = TILE_WIND_UP;    break;
                case 1: map.cells[y][x] = TILE_WIND_DOWN;  break;
                case 2: map.cells[y][x] = TILE_WIND_LEFT;  break;
                case 3: map.cells[y][x] = TILE_WIND_RIGHT; break;
            }
        }
    }

    // 3) Герой - на случайную свободную клетку (TILE_FLOOR, не на стрелку)
    int hx, hy;
    findFreeCell(map, hx, hy);
    map.cells[hy][hx] = TILE_HERO;
    map.heroX = hx;
    map.heroY = hy;

    // 3a) Башня: под героем - лестница вниз D, запоминаем координаты  
    map.under_hero = TILE_STAIRS_DOWN;                                
    map.startX = hx;                                                   
    map.startY = hy;                                                

    // 3b) Башня: минимум одна лестница вверх U на этаже               
    int ux = -1, uy = -1;                                             
    for (int attempt = 0; attempt < MAX_GENERATION_TRIES; attempt++) { 
        int x = 1 + rand() % (map.width  - 2);                        
        int y = 1 + rand() % (map.height - 2);                         
        if (map.cells[y][x] == TILE_FLOOR) { ux = x; uy = y; break; } 
    }                                                                 
    if (ux < 0) {                                                      
        // Детерминированный запас: ищем первый же TILE_FLOOR        
        for (int y = 1; y < map.height - 1 && ux < 0; y++)            
            for (int x = 1; x < map.width - 1 && ux < 0; x++)         
                if (map.cells[y][x] == TILE_FLOOR) { ux = x; uy = y; } 
    }                                                               
    if (ux >= 0) map.cells[uy][ux] = TILE_STAIRS_UP;                   

    return true;
}

// ---- Генерация со случайным размером 5..30 ----
bool generateMap(GameMap& map) {
    int w = MAP_MIN_SIZE + rand() % (MAP_MAX_SIZE - MAP_MIN_SIZE + 1);
    int h = MAP_MIN_SIZE + rand() % (MAP_MAX_SIZE - MAP_MIN_SIZE + 1);
    return generateMapWithSize(map, w, h);
}

// ---- Печать карты ----
void printMap(const GameMap& map) {
    if (!map.cells) {
        std::cout << "Карта пуста.\n";
        return;
    }
    std::cout << "\n   ";
    for (int x = 0; x < map.width; x++) {
        if (x < 10) std::cout << x << " ";
        else        std::cout << (x % 10) << " ";
    }
    std::cout << "\n";

    for (int y = 0; y < map.height; y++) {
        if (y < 10) std::cout << y << "  ";
        else        std::cout << y << " ";
        for (int x = 0; x < map.width; x++) {
            std::cout << map.cells[y][x] << " ";
        }
        std::cout << "\n";
    }
}

// ---- Один шаг героя. Возвращает символ клетки, на которую встали ('\0' - нельзя) ----
// ВАЖНО: возвращаем ИМЕННО то, что было на клетке (стрелку или '.'), потому что
// после шага в map.cells[heroY][heroX] уже стоит '@'.
// (under_hero запоминает, что под героем - чтобы D не терялась.)
static char stepHero(GameMap& map, int dx, int dy) {
    int nx = map.heroX + dx;
    int ny = map.heroY + dy;
    if (!isWalkable(map, nx, ny)) return '\0';

    char target = map.cells[ny][nx];          // запоминаем: '.', '^', 'v', '<', '>', 'U', 'D'
    map.cells[map.heroY][map.heroX] = map.under_hero;   // возвращаем что было под нами
    map.heroX = nx;
    map.heroY = ny;
    map.cells[ny][nx] = TILE_HERO;
    map.under_hero = target;
    return target;
}

// ---- Применение сквозняка с цепочкой. wind - символ, на который встал герой ----
static bool applyWind(GameMap& map, char wind) {
    int dx = 0, dy = 0;
    bool anyWind = false;
    int safety = 100;   // страховка от зацикливания

    while (safety-- > 0) {
        dx = dy = 0;
        switch (wind) {
            case TILE_WIND_UP:    dy = -1; break;
            case TILE_WIND_DOWN:  dy =  1; break;
            case TILE_WIND_LEFT:  dx = -1; break;
            case TILE_WIND_RIGHT: dx =  1; break;
            default: return anyWind;   // не стрелка - выходим
        }

        // цепной сквозняк: печатаем пометку, если это уже не первая стрелка
        if (anyWind) std::cout << "Цепной сквозняк! ";
        else         std::cout << "Сквозняк! ";
        std::cout << "Героя сдувает";
        if (dy == -1) std::cout << " вверх";
        if (dy ==  1) std::cout << " вниз";
        if (dx == -1) std::cout << " влево";
        if (dx ==  1) std::cout << " вправо";
        std::cout << "!\n";
        anyWind = true;

        map.under_hero = TILE_FLOOR;   // стрелка под героем сгорает

        for (int i = 0; i < WIND_PUSH_DIST; i++) {
            int nx = map.heroX + dx;
            int ny = map.heroY + dy;

            if (!isWalkable(map, nx, ny)) {
                std::cout << "Ветер ударяет в препятствие — герой остановлен.\n";
                return true;
            }

            char nextUnder = map.cells[ny][nx];
            map.cells[map.heroY][map.heroX] = map.under_hero;
            map.heroX = nx;
            map.heroY = ny;
            map.cells[ny][nx] = TILE_HERO;
            map.under_hero = nextUnder;
        }

        // если приземлились на новую стрелку - сдуваем ещё раз
        if (map.under_hero == TILE_WIND_UP    ||
            map.under_hero == TILE_WIND_DOWN  ||
            map.under_hero == TILE_WIND_LEFT  ||
            map.under_hero == TILE_WIND_RIGHT) {
            wind = map.under_hero;
            continue;
        }
        break;
    }
    return anyWind;
}

// ---- Ход героя: шаг если встал на стрелку, применяем ветер ----
// Переход на другой этаж теперь делает adventure.cpp - moveHero только двигает.
bool moveHero(GameMap& map, int dx, int dy) {
    char landed = stepHero(map, dx, dy);
    if (landed == '\0') {
        std::cout << "Туда нельзя пройти.\n";
        return false;
    }
    applyWind(map, landed);   // передаём символ ЯВНО, не читаем из cells
    return true;
}

// ---- Башня: герой стоит на лестнице вниз? ----    
bool heroOnStairsDown(const GameMap& map) {                    
    if (!map.cells) return false;                                     
    return map.under_hero == TILE_STAIRS_DOWN;                    
}                                                                  