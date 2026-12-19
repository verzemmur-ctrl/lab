#ifndef MAP_H
#define MAP_H
#include "entity.h"

#define WALL '#'
#define FLOOR '.'
#define PLAYER '@'
#define TRAP '^'
#define UP 'U'
#define DOWN 'D'

#define MAP_SIZE_MIN 7
#define MAP_SIZE_MAX 15
#define MAX_TRAPS 3
#define EVENT_MSG_LEN 128

typedef struct {
    char **grid;
    int w, h;
    int exit_x, exit_y;
    int floor_num;
} Map;

Map* create_map(int w, int h, int floor_num);
void free_map(Map* m);
void start_adventure(Player* p, int* current_day, int* current_time, char item_names[MAX_ITEMS][NAME_LEN]);

#endif
