#ifndef UTILS_H
#define UTILS_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#define MAX_ITEMS 10
#define NAME_LEN 32
#define STR_LEN 256
#define HOURS_PER_DAY 24

int getValidatedInput();
void clear_buf();
void clear_screen();
void load_items(char item_names[MAX_ITEMS][NAME_LEN]);
void parse_config();
void save_diary(const char* farmer_name, int day, int hour, int inv[], int inv_size, char item_names[MAX_ITEMS][NAME_LEN], int depth, int resources, int monsters);
void time_menu(int* current_day, int* current_time, int* hp, int* max_hp, int* stamina, int* max_stamina);

#endif
