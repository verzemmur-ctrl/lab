#ifndef PLAYER_H
#define PLAYER_H
#include "utils.h"

#define INV_SIZE 10
#define START_HP 100
#define START_STAMINA 50
#define START_ATTACK 10
#define START_DEFENSE 2

// эффекты
#define STAMINA_COST_STEP 1
#define STAMINA_COST_STRAIN 2
#define STAMINA_COST_VIGOR 0
#define POISON_DAMAGE 2
#define DEBUFF_CHANCE 5
#define DEBUFF_DURATION 10

// бой и движ
#define STAMINA_COST_ACTION 2
#define STAMINA_COST_FLOOR 5
#define TIME_PER_FLOOR 1
#define FAINT_PENALTY_DIV 2

#define INF_FLOOR_TIME 1e9

typedef enum {
    DIR_NONE = 0, DIR_UP, DIR_DOWN, DIR_LEFT, DIR_RIGHT, DIR_QUIT
} Direction;

typedef enum { EFFECT_NONE, EFFECT_STRAIN, EFFECT_POISON, EFFECT_VIGOR } StatusEffect;
typedef struct { StatusEffect type; int duration; } Buff;

typedef struct {
    unsigned long total_steps;
    unsigned long trees_gathered;
    unsigned long rocks_gathered;
    unsigned long medkits_collected;
    unsigned long monsters_defeated;
    int max_depth;
    int max_dmg_dealt;
    int max_dmg_taken;
    double min_floor_time;
    double total_play_time;
} Stats;

typedef struct {
    char name[NAME_LEN];
    int hp, max_hp;
    int stamina, max_stamina;
    int gold;
    int x, y;
    int attack, defense;
    int inventory[INV_SIZE];
    Buff active_buff;
    Stats stats;
} Player;

Player* create_player();
void free_player(Player* p);
void reset_stats(Stats* s);
void print_stats(const Stats* s);
void show_inventory(Player* p, char item_names[MAX_ITEMS][NAME_LEN]);
void find_item(Player* p, char item_names[MAX_ITEMS][NAME_LEN]);
void invert_inventory(Player* p, char item_names[MAX_ITEMS][NAME_LEN]);
void put_item_in_slot(Player* p);
const char* get_effect_name(StatusEffect effect);
int add_item_to_inventory(Player* p, int item_id);
void print_player_card(Player* p, int day, int time, char item_names[MAX_ITEMS][NAME_LEN]);

#endif
