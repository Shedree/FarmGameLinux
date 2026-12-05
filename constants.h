#pragma once

// ---- Старые константы (не трогаем) ----
constexpr int MAX_ITEMS       = 10;
constexpr int INVENTORY_SIZE  = 10;
constexpr int HOURS_IN_DAY    = 24;
constexpr int MAX_NAME_LEN    = 64;
constexpr int FARMER_NAME_LEN = 64;
constexpr int MAX_WORK_HOURS  = 8;
constexpr int INPUT_FLUSH_LIMIT = 10000;

constexpr int ID_nothing = 0;
constexpr int ID_wood    = 1;
constexpr int ID_stone   = 2;
constexpr int ID_seed    = 3;
constexpr int ID_iron    = 4;
constexpr int ID_bread   = 5;
constexpr int ID_gold    = 6;
constexpr int ID_diamond = 7;
constexpr int ID_coal    = 8;
constexpr int ID_torch   = 9;

// ---- Карта ----
constexpr int MAP_MIN_SIZE         = 5;
constexpr int MAP_MAX_SIZE         = 30;
constexpr int OBSTACLE_PERCENT_MIN = 15;
constexpr int OBSTACLE_PERCENT_MAX = 30;
constexpr int MAX_GENERATION_TRIES = 1000;

constexpr char TILE_WALL      = '#';
constexpr char TILE_FLOOR     = '.';
constexpr char TILE_TREE      = 'T';
constexpr char TILE_ROCK      = 'R';
constexpr char TILE_HERO      = '@';

// ---- Сквозняк ----
constexpr char TILE_WIND_UP    = '^';
constexpr char TILE_WIND_DOWN  = 'v';
constexpr char TILE_WIND_LEFT  = '<';
constexpr char TILE_WIND_RIGHT = '>';
constexpr int  WIND_PUSH_DIST  = 3;
constexpr int  WIND_PERCENT    = 10;

// ---- Башня ----
constexpr char TILE_STAIRS_UP   = 'U';
constexpr char TILE_STAIRS_DOWN = 'D';
constexpr int  MAX_TOWER_FLOORS = 10;

// ---- Меню ----
constexpr int MENU_ITEMS_COUNT = 10;

// ---- Стартовые значения игрока ----
constexpr int PLAYER_START_HP      = 100;
constexpr int PLAYER_START_STAMINA = 50;
constexpr int PLAYER_START_GOLD    = 0;

// ---- Реликвии (вариант 5) ----
constexpr int RELIC_FIND_CHANCE_PERCENT = 20;
constexpr int RELIC_SELL_PRICE          = 25;
constexpr int RELIC_NAME_LEN            = 64;
constexpr int RELIC_DESC_LEN            = 128;

// ---- Приключение ----
constexpr int GOLD_PER_FLOOR_BASE = 10;
constexpr int FLOOR_STAMINA_COST  = 5;
constexpr int STEP_STAMINA_COST   = 1;
constexpr int HOUR_NIGHT_START    = 2;
constexpr int REST_START_HOUR     = 8;