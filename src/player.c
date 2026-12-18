#include "player.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define BASE_ATTACK 5
#define BASE_DEFENSE 2
#define EXP_PER_LEVEL 20
#define LEVEL_ATTACK_BONUS 1
#define LEVEL_DEFENSE_BONUS 1
#define LEVEL_HP_BONUS 10

const char* get_profession_name(Profession prof) {
    switch (prof) {
        case PROF_FARMER:
            return "Фермер";
        case PROF_LUMBERJACK:
            return "Лесоруб";
        case PROF_MINER:
            return "Шахтёр";
        case PROF_SCOUT:
            return "Разведчик";
        default:
            return "Неизвестно";
    }
}

const char* get_profession_desc(Profession prof) {
    switch (prof) {
        case PROF_FARMER:
            return "Сбалансированный труженик (HP: 100, Стамина: 50, Золото: 20)";
        case PROF_LUMBERJACK:
            return "Крепкий лесоруб (HP: 110, Стамина: 60, Золото: 15)";
        case PROF_MINER:
            return "Закалённый шахтёр (HP: 130, Стамина: 45, Золото: 30) - повышенное здоровье";
        case PROF_SCOUT:
            return "Быстрый разведчик (HP: 90, Стамина: 70, Золото: 10) - 50% шанс бесплатного шага";
        default:
            return "Обычный житель";
    }
}

Player* create_player(const char *name, Profession prof) {
    Player *player = (Player*)malloc(sizeof(Player));
    if (player == NULL) {
        printf("Ошибка выделения памяти под структуру Player!\n");
        return NULL;
    }

    strncpy(player->name, name, MAX_NAME_LEN - 1);
    player->name[MAX_NAME_LEN - 1] = '\0';
    player->profession = prof;
    player->attack = BASE_ATTACK;
    player->defense = BASE_DEFENSE;
    player->exp = 0;
    player->level = 1;
    player->stats = (Stats){0};
    player->session_start = time(NULL);

    switch (prof) {
        case PROF_FARMER:
            player->hp = 100;
            player->max_hp = 100;
            player->stamina = 50;
            player->max_stamina = 50;
            player->gold = 20;
            break;
        case PROF_LUMBERJACK:
            player->hp = 110;
            player->max_hp = 110;
            player->stamina = 60;
            player->max_stamina = 60;
            player->gold = 15;
            break;
        case PROF_MINER:
            player->hp = 130;
            player->max_hp = 130;
            player->stamina = 45;
            player->max_stamina = 45;
            player->gold = 30;
            break;
        case PROF_SCOUT:
            player->hp = 90;
            player->max_hp = 90;
            player->stamina = 70;
            player->max_stamina = 70;
            player->gold = 10;
            break;
        default:
            player->hp = 100;
            player->max_hp = 100;
            player->stamina = 50;
            player->max_stamina = 50;
            player->gold = 20;
            break;
    }

    player->x = 0;
    player->y = 0;

    int default_inv[INVENTORY_SIZE] = {1, 2, 1, 3, 0, 2, 4, 1, 5, 4};
    for (int i = 0; i < INVENTORY_SIZE; i++) {
        player->inventory[i] = default_inv[i];
    }

    return player;
}

long long get_play_time(const Player *player) {
    double elapsed = difftime(time(NULL), player->session_start);
    return player->stats.total_seconds + (elapsed > 0 ? (long long)elapsed : 0);
}

void print_stats(const Player *player) {
    const Stats *stats = &player->stats;
    printf("\n========================================\n");
    printf("    СТАТИСТИКА: %s\n", player->name);
    printf("========================================\n");
    printf("Шагов в походах: %d\n", stats->steps);
    printf("Добыто ресурсов: %d\n", stats->resources);
    printf("Собрано аптечек: %d\n", stats->heals);
    printf("Побеждено монстров: %d\n", stats->monsters);
    printf("Максимальный этаж: %d\n", stats->max_floor);
    printf("Максимальный нанесённый урон: %d\n", stats->max_damage_dealt);
    printf("Максимальный полученный урон: %d\n", stats->max_damage_taken);
    if (stats->max_floor > 1) {
        printf("Лучшее время этажа: %lld сек.\n", stats->best_floor_seconds);
    } else {
        printf("Лучшее время этажа: нет пройденных этажей\n");
    }
    printf("Время в игре: %lld сек.\n", get_play_time(player));
    printf("========================================\n");
}

void free_player(Player **player_ptr) {
    if (player_ptr != NULL && *player_ptr != NULL) {
        print_stats(*player_ptr);
        printf("Память структуры по адресу %p освобождена\n", (void*)*player_ptr);
        free(*player_ptr);
        *player_ptr = NULL;
    }
}

int get_level_exp(const Player *player) {
    return player->level * EXP_PER_LEVEL;
}

int add_player_exp(Player *player, int exp) {
    int old_level = player->level;
    player->exp += exp;
    while (player->exp >= get_level_exp(player)) {
        player->exp -= get_level_exp(player);
        player->level++;
        player->attack += LEVEL_ATTACK_BONUS;
        player->defense += LEVEL_DEFENSE_BONUS;
        player->max_hp += LEVEL_HP_BONUS;
        player->hp = player->max_hp;
        player->stamina = player->max_stamina;
    }
    return player->level > old_level;
}

void print_player_card(const Player *player, int current_day, int current_hour, const char item_names[MAX_ITEMS][MAX_NAME_LEN]) {
    if (player == NULL) {
        printf("\n----------------------------------------\n");
        printf("Персонаж ещё не создан! Выберите пункт [1] в меню.\n");
        printf("----------------------------------------\n");
        return;
    }

    printf("\n========================================\n");
    printf("           КАРТОЧКА ПЕРСОНАЖА           \n");
    printf("========================================\n");
    printf("Имя:         %s\n", player->name);
    printf("Профессия:   %s\n", get_profession_name(player->profession));
    printf("Особенность: %s\n", get_profession_desc(player->profession));
    printf("Здоровье:    %d / %d HP\n", player->hp, player->max_hp);
    printf("Энергия:     %d / %d\n", player->stamina, player->max_stamina);
    printf("Атака:       %d\n", player->attack);
    printf("Защита:      %d\n", player->defense);
    printf("Уровень:     %d (опыт: %d / %d)\n", player->level, player->exp, get_level_exp(player));
    printf("Золото:      %d монет\n", player->gold);
    printf("Мировое время: День %d, %02d:00\n", current_day, current_hour);
    printf("----------------------------------------\n");
    printf("Инвентарь (%d слотов):\n", INVENTORY_SIZE);
    for (int i = 0; i < INVENTORY_SIZE; i++) {
        if (player->inventory[i] == 0) {
            printf("  [%d] Пусто\n", i);
        } else {
            printf("  [%d] [%d] %s\n", i, player->inventory[i], get_item_name(player->inventory[i], item_names));
        }
    }
    printf("========================================\n");
}

Player* handle_create_or_recreate_player(Player *current_player) {
    if (current_player != NULL) {
        printf("\n----------------------------------------\n");
        printf("Внимание: персонаж '%s' уже существует!\n", current_player->name);
        printf("Точно хотите удалить его и создать заново? (1 - Да, 0 - Отмена): ");
        int confirm = 0;
        if (read_number(&confirm) != 1 || confirm != 1) {
            printf("Пересоздание отменено.\n");
            printf("----------------------------------------\n");
            return current_player;
        }
        free_player(&current_player);
    }

    char name_buf[MAX_NAME_LEN];
    printf("\nВведите имя персонажа: ");
    if (fgets(name_buf, sizeof(name_buf), stdin) == NULL) {
        return NULL;
    }
    size_t len = strlen(name_buf);
    if (len > 0 && name_buf[len - 1] == '\n') {
        name_buf[len - 1] = '\0';
    } else {
        clear_input_buffer();
    }
    if (strlen(name_buf) == 0) {
        strcpy(name_buf, "Герой");
    }

    int prof_choice = 0;
    while (prof_choice < 1 || prof_choice > 4) {
        printf("\nВыберите класс персонажа:\n");
        printf("[1] Фермер    - Сбалансированный труженик (HP: 100, Стамина: 50, Золото: 20)\n");
        printf("[2] Лесоруб   - Крепкий дровосек        (HP: 110, Стамина: 60, Золото: 15)\n");
        printf("[3] Шахтёр    - Закалённый горняк       (HP: 130, Стамина: 45, Золото: 30)\n");
        printf("[4] Разведчик - Ловкий следопыт         (HP: 90,  Стамина: 70, Золото: 10, 50%% бесплатный шаг)\n");
        printf("Ваш выбор (1-4): ");
        int read_result = read_number(&prof_choice);
        if (read_result == EOF) {
            return NULL;
        }
        if (read_result != 1) {
            printf("Ошибка ввода! Введите число от 1 до 4.\n");
            prof_choice = 0;
            continue;
        }
        if (prof_choice < 1 || prof_choice > 4) {
            printf("Неверный номер класса! Повторите ввод.\n");
        }
    }

    Player *new_player = create_player(name_buf, (Profession)prof_choice);
    if (new_player != NULL) {
        printf("\n----------------------------------------\n");
        printf("Персонаж '%s' класса '%s' успешно создан!\n", new_player->name, get_profession_name(new_player->profession));
        printf("----------------------------------------\n");
    }
    return new_player;
}
