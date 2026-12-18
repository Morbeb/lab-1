#ifndef PLAYER_H
#define PLAYER_H

#include "utils.h"
#include <time.h>

#define EXP_PER_LEVEL 20

typedef enum {
    PROF_FARMER = 1,
    PROF_LUMBERJACK = 2,
    PROF_MINER = 3,
    PROF_SCOUT = 4
} Profession;

typedef struct Stats {
    int steps;
    int resources;
    int heals;
    int monsters;
    int max_floor;
    int max_damage_dealt;
    int max_damage_taken;
    long long best_floor_seconds;
    long long total_seconds;
} Stats;

typedef struct Player {
    char name[MAX_NAME_LEN];
    Profession profession;
    int hp;
    int max_hp;
    int attack;
    int defense;
    int exp;
    int level;
    int stamina;
    int max_stamina;
    int gold;
    int x;
    int y;
    int inventory[INVENTORY_SIZE];
    Stats stats;
    time_t session_start;
} Player;

Player* create_player(const char *name, Profession prof);
void free_player(Player **player_ptr);
long long get_play_time(const Player *player);
void print_stats(const Player *player);
int get_level_exp(const Player *player);
int add_player_exp(Player *player, int exp);
const char* get_profession_name(Profession prof);
const char* get_profession_desc(Profession prof);
void print_player_card(const Player *player, int current_day, int current_hour, const char item_names[MAX_ITEMS][MAX_NAME_LEN]);
Player* handle_create_or_recreate_player(Player *current_player);

#endif // PLAYER_H
