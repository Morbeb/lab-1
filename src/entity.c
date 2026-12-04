#include "map.h"
#include <stdio.h>
#include <stdlib.h>

#define ENTITY_PERCENT 25
#define FLOOR_STAT_GROWTH_PERCENT 50
#define ITEM_WOOD 1
#define ITEM_STONE 2
#define ITEM_TROPHY 8
#define HEAL_HP 15
#define HEAL_STAMINA 10

int generate_entities(Map *map) {
    const Entity samples[] = {
        { .type = ENT_TREE, .symbol = 'T', .max_hp = 8, .drop_item_id = ITEM_WOOD },
        { .type = ENT_ROCK, .symbol = 'R', .max_hp = 12, .drop_item_id = ITEM_STONE },
        { .type = ENT_HEAL, .symbol = '+', .max_hp = 1 },
        { .type = ENT_MONSTER, .symbol = 'M', .max_hp = 12, .attack = 4,
          .defense = 2, .drop_item_id = ITEM_TROPHY }
    };
    const int type_count = sizeof(samples) / sizeof(samples[0]);
    int empty_count = 0;
    for (int y = 1; y < map->height - 1; y++) {
        for (int x = 1; x < map->width - 1; x++) {
            if (map->grid[y][x] == '.') {
                empty_count++;
            }
        }
    }

    int count = empty_count * ENTITY_PERCENT / 100;
    if (count < type_count) {
        count = type_count;
    }
    if (count >= empty_count) {
        count = empty_count - 1;
    }
    if (count <= 0) {
        return 1;
    }

    map->entities = (Entity*)malloc(count * sizeof(Entity));
    if (map->entities == NULL) {
        return 0;
    }

    int index = 0;
    int multiplier = 100 + (map->current_floor - 1) * FLOOR_STAT_GROWTH_PERCENT;
    for (int y = 1; y < map->height - 1 && index < count; y++) {
        for (int x = 1; x < map->width - 1 && index < count; x++) {
            if (map->grid[y][x] != '.') {
                continue;
            }
            if (rand() % empty_count < count - index) {
                Entity *entity = &map->entities[index];
                *entity = samples[index % type_count];
                entity->x = x;
                entity->y = y;
                entity->is_alive = 1;
                if (entity->type != ENT_HEAL) {
                    entity->max_hp = entity->max_hp * multiplier / 100;
                }
                if (entity->type == ENT_MONSTER) {
                    entity->attack = entity->attack * multiplier / 100;
                    entity->defense = entity->defense * multiplier / 100;
                }
                entity->hp = entity->max_hp;
                map->grid[y][x] = entity->symbol;
                index++;
            }
            empty_count--;
        }
    }
    map->entity_count = index;
    return 1;
}

void free_entities(Map *map) {
    if (map->entities != NULL) {
        printf("Память массива сущностей по адресу %p освобождена\n", (void*)map->entities);
        free(map->entities);
        map->entities = NULL;
        map->entity_count = 0;
    }
}

Entity* find_entity(Map *map, int x, int y) {
    for (int i = 0; i < map->entity_count; i++) {
        Entity *entity = &map->entities[i];
        if (entity->is_alive && entity->x == x && entity->y == y) {
            return entity;
        }
    }
    return NULL;
}

static void remove_entity(Map *map, Entity *entity) {
    entity->is_alive = 0;
    map->grid[entity->y][entity->x] = '.';
}

static int add_drop(Player *player, int item_id) {
    for (int i = 0; i < INVENTORY_SIZE; i++) {
        if (player->inventory[i] == 0) {
            player->inventory[i] = item_id;
            return 1;
        }
    }
    return 0;
}

int gather_resource(Map *map, Entity *entity, Player *player,
                    const char item_names[MAX_ITEMS][MAX_NAME_LEN], char event[MAX_LINE_LEN]) {
    entity->hp -= player->attack;
    if (entity->hp > 0) {
        snprintf(event, MAX_LINE_LEN, "Урон ресурсу: %d. Осталось прочности: %d.",
                 player->attack, entity->hp);
        return 0;
    }

    remove_entity(map, entity);
    if (add_drop(player, entity->drop_item_id)) {
        snprintf(event, MAX_LINE_LEN, "Урон ресурсу: %d. Вы добыли: %s!",
                 player->attack, get_item_name(entity->drop_item_id, item_names));
    } else {
        snprintf(event, MAX_LINE_LEN, "Урон ресурсу: %d. Ресурс разрушен. Рюкзак полон!", player->attack);
    }
    return 1;
}

void collect_heal(Map *map, Entity *entity, Player *player, char event[MAX_LINE_LEN]) {
    int hp_gain = player->max_hp - player->hp;
    int stamina_gain = player->max_stamina - player->stamina;
    if (hp_gain > HEAL_HP) {
        hp_gain = HEAL_HP;
    }
    if (stamina_gain > HEAL_STAMINA) {
        stamina_gain = HEAL_STAMINA;
    }
    player->hp += hp_gain;
    player->stamina += stamina_gain;
    remove_entity(map, entity);
    snprintf(event, MAX_LINE_LEN, "Вы подобрали аптечку: +%d HP, +%d выносливости.", hp_gain, stamina_gain);
}
