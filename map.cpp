#include "map.h"
#include "constants.h"
#include <cstdlib>
#include <iostream>

static bool allocateCells(Map* m, int w, int h) {
    m->cells = (char**)malloc(h * sizeof(char*));
    if (!m->cells) return false;
    for (int i = 0; i < h; i++) {
        m->cells[i] = (char*)malloc(w * sizeof(char));
        if (!m->cells[i]) {
            for (int k = 0; k < i; k++) free(m->cells[k]);
            free(m->cells);
            m->cells = nullptr;
            return false;
        }
    }
    m->width = w;
    m->height = h;
    return true;
}

bool isInside(const Map& m, int x, int y) {
    return x >= 0 && x < m.width && y >= 0 && y < m.height;
}

bool isWalkable(const Map& m, int x, int y) {
    if (!isInside(m, x, y)) return false;
    char c = m.cells[y][x];
    return c != TILE_WALL && c != TILE_TREE && c != TILE_ROCK;
}

bool findFreeCell(const Map& m, int& outX, int& outY) {
    for (int attempt = 0; attempt < MAX_GENERATION_TRIES; attempt++) {
        int x = rand() % m.width;
        int y = rand() % m.height;
        if (m.cells[y][x] == TILE_FLOOR) { outX = x; outY = y; return true; }
    }
    for (int y = 1; y < m.height - 1; y++)
        for (int x = 1; x < m.width - 1; x++)
            if (m.cells[y][x] == TILE_FLOOR) { outX = x; outY = y; return true; }
    return false;
}

static bool generateContents(Map* m) {
    int chance = OBSTACLE_PERCENT_MIN +
                 rand() % (OBSTACLE_PERCENT_MAX - OBSTACLE_PERCENT_MIN + 1);

    for (int y = 0; y < m->height; y++) {
        for (int x = 0; x < m->width; x++) {
            if (x == 0 || y == 0 || x == m->width - 1 || y == m->height - 1) {
                m->cells[y][x] = TILE_WALL;
            } else if (rand() % 100 < chance) {
                m->cells[y][x] = (rand() % 2 == 0) ? TILE_TREE : TILE_ROCK;
            } else {
                m->cells[y][x] = TILE_FLOOR;
            }
        }
    }

    for (int y = 1; y < m->height - 1; y++) {
        for (int x = 1; x < m->width - 1; x++) {
            if (m->cells[y][x] != TILE_FLOOR) continue;
            if (rand() % 100 >= WIND_PERCENT) continue;
            switch (rand() % 4) {
                case 0: m->cells[y][x] = TILE_WIND_UP;    break;
                case 1: m->cells[y][x] = TILE_WIND_DOWN;  break;
                case 2: m->cells[y][x] = TILE_WIND_LEFT;  break;
                case 3: m->cells[y][x] = TILE_WIND_RIGHT; break;
            }
        }
    }

    int hx, hy;
    if (!findFreeCell(*m, hx, hy)) {
        std::cout << "Ошибка: нет свободной клетки под героя.\n";
        return false;
    }
    m->cells[hy][hx] = TILE_HERO;
    m->heroX = hx;
    m->heroY = hy;
    m->under_hero = TILE_STAIRS_DOWN;
    m->startX = hx;
    m->startY = hy;

    int ux = -1, uy = -1;
    for (int attempt = 0; attempt < MAX_GENERATION_TRIES; attempt++) {
        int x = 1 + rand() % (m->width - 2);
        int y = 1 + rand() % (m->height - 2);
        if (m->cells[y][x] == TILE_FLOOR) { ux = x; uy = y; break; }
    }
    if (ux < 0) {
        for (int y = 1; y < m->height - 1 && ux < 0; y++)
            for (int x = 1; x < m->width - 1 && ux < 0; x++)
                if (!(x == m->startX && y == m->startY)) { ux = x; uy = y; }
    }
    if (ux < 0) {
        std::cout << "Ошибка: не удалось поставить лестницу U.\n";
        return false;
    }
    m->cells[uy][ux] = TILE_STAIRS_UP;
    return true;
}

Map* createMap(int floor_num) {
    Map* m = (Map*)malloc(sizeof(Map));
    if (!m) return nullptr;
    m->cells = nullptr;
    m->width = 0;
    m->height = 0;
    m->heroX = 0;
    m->heroY = 0;
    m->under_hero = TILE_FLOOR;
    m->floor = floor_num;
    m->startX = -1;
    m->startY = -1;

    int w = MAP_MIN_SIZE + rand() % (MAP_MAX_SIZE - MAP_MIN_SIZE + 1);
    int h = MAP_MIN_SIZE + rand() % (MAP_MAX_SIZE - MAP_MIN_SIZE + 1);

    if (!allocateCells(m, w, h)) { free(m); return nullptr; }
    if (!generateContents(m)) {
        for (int i = 0; i < m->height; i++) free(m->cells[i]);
        free(m->cells);
        free(m);
        return nullptr;
    }
    return m;
}

void destroyMap(Map* m) {
    if (!m) return;
    if (m->cells) {
        for (int i = 0; i < m->height; i++) free(m->cells[i]);
        free(m->cells);
    }
    std::cout << "Память структуры по адресу " << (void*)m << " освобождена\n";
    free(m);
}

void printMap(const Map& m) {
    if (!m.cells) { std::cout << "Карта пуста.\n"; return; }
    std::cout << "\n   ";
    for (int x = 0; x < m.width; x++)
        std::cout << (x < 10 ? x : x % 10) << " ";
    std::cout << "\n";
    for (int y = 0; y < m.height; y++) {
        if (y < 10) std::cout << y << "  ";
        else        std::cout << y << " ";
        for (int x = 0; x < m.width; x++)
            std::cout << m.cells[y][x] << " ";
        std::cout << "\n";
    }
}

static char stepHero(Map& m, int dx, int dy) {
    int nx = m.heroX + dx;
    int ny = m.heroY + dy;
    if (!isWalkable(m, nx, ny)) return '\0';
    char target = m.cells[ny][nx];
    m.cells[m.heroY][m.heroX] = m.under_hero;
    m.heroX = nx;
    m.heroY = ny;
    m.cells[ny][nx] = TILE_HERO;
    m.under_hero = target;
    return target;
}

static void applyWind(Map& m, char wind) {
    int dx = 0, dy = 0;
    int safety = 100;
    while (safety-- > 0) {
        dx = dy = 0;
        switch (wind) {
            case TILE_WIND_UP:    dy = -1; break;
            case TILE_WIND_DOWN:  dy =  1; break;
            case TILE_WIND_LEFT:  dx = -1; break;
            case TILE_WIND_RIGHT: dx =  1; break;
            default: return;
        }
        m.under_hero = TILE_FLOOR;
        for (int i = 0; i < WIND_PUSH_DIST; i++) {
            int nx = m.heroX + dx;
            int ny = m.heroY + dy;
            if (!isWalkable(m, nx, ny)) {
                std::cout << "Ветер ударяет в препятствие.\n";
                return;
            }
            char nextUnder = m.cells[ny][nx];
            m.cells[m.heroY][m.heroX] = m.under_hero;
            m.heroX = nx;
            m.heroY = ny;
            m.cells[ny][nx] = TILE_HERO;
            m.under_hero = nextUnder;
        }
        if (m.under_hero == TILE_WIND_UP    || m.under_hero == TILE_WIND_DOWN ||
            m.under_hero == TILE_WIND_LEFT  || m.under_hero == TILE_WIND_RIGHT) {
            wind = m.under_hero;
            continue;
        }
        break;
    }
}

bool moveHero(Map& m, int dx, int dy) {
    char landed = stepHero(m, dx, dy);
    if (landed == '\0') {
        std::cout << "Туда нельзя пройти.\n";
        return false;
    }
    applyWind(m, landed);
    return true;
}