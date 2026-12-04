#ifndef ENTITY_H
#define ENTITY_H

#include "player.h"

typedef enum {
    ENT_TREE,
    ENT_ROCK,
    ENT_HEAL,
    ENT_MONSTER
} EntityType;

typedef struct Entity {
    EntityType type;
    char symbol;
    int x;
    int y;
    int hp;
    int max_hp;
    int attack;
    int defense;
    int drop_item_id;
    int is_alive;
} Entity;

struct Map;
int generate_entities(struct Map *map);
void free_entities(struct Map *map);
Entity* find_entity(struct Map *map, int x, int y);
int gather_resource(struct Map *map, Entity *entity, Player *player,
                    const char item_names[MAX_ITEMS][MAX_NAME_LEN], char event[MAX_LINE_LEN]);
void collect_heal(struct Map *map, Entity *entity, Player *player, char event[MAX_LINE_LEN]);
int fight_monster(struct Map *map, Entity *entity, Player *player,
                  const char item_names[MAX_ITEMS][MAX_NAME_LEN], char event[MAX_LINE_LEN]);

#endif // ENTITY_H
