#ifndef SAVE_H
#define SAVE_H

#include "player.h"

#define SAVE_LINE_LEN 512
#define DEFAULT_SAVE_FILE "save.txt"

int save_player_to_file(const Player* p, int day, int hour, const char* filename);
Player* load_player_from_file(const char* filename, int* out_day, int* out_hour);

#endif
