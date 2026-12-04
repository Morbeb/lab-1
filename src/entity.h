#ifndef ENTITY_H
#define ENTITY_H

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

#endif // ENTITY_H
