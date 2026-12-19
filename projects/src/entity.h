#ifndef ENTITY_H
#define ENTITY_H
#include "player.h"

// из items.txt
#define ITEM_ID_TREE 1
#define ITEM_ID_ROCK 2
#define ITEM_ID_GOLD 5

// статы + шансы
#define MIMIC_CHANCE 30
#define MIMIC_DEPTH_BONUS 3
#define TREE_HP_BASE 10
#define ROCK_HP_BASE 15
#define MONSTER_HP_BASE 20
#define MONSTER_ATK_BASE 5
#define MONSTER_DEF_BASE 2
#define MONSTER_GOLD_MULT 10

#define HEAL_HP_AMOUNT 20
#define HEAL_STAMINA_AMOUNT 10
#define CHEST_GOLD_MULT 50
#define CHEST_HP_AMOUNT 10

// шансы спавна
#define PROB_TREE 35
#define PROB_ROCK 60
#define PROB_HEAL 75
#define PROB_MONSTER 90
#define ENTITY_DENSITY_DIV 4

typedef enum {
    ENT_TREE, ENT_ROCK, ENT_HEAL, ENT_MONSTER, ENT_CHEST
} EntityType;

typedef struct {
    EntityType type;
    char symbol;
    int x, y;
    int hp, max_hp;
    int attack, defense;
    int drop_item_id;
    int is_alive;
} Entity;

Entity* generate_entities(int w, int h, int depth, int* out_count);
void free_entities(Entity* entities);
void interact_entity(Player* p, Entity* e, int depth, int* res_count, int* mon_count, char* event_msg);

#endif
