#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <time.h>
#include "utils.h"
#include "player.h"
#include "map.h"
#include "save.h"

#define MENU_SAVE 101
#define MENU_LOAD 102
#define MENU_STATS 103

typedef struct {
    Player* player;
    int current_day;
    int current_time;
    char item_names[MAX_ITEMS][NAME_LEN];
    char save_path[STR_LEN];
    time_t session_tick;
} GameState;

static void sync_play_time(GameState* gs) {
    time_t now = time(NULL);
    if (gs->player) {
        double diff = difftime(now, gs->session_tick);
        if (diff > 0.0) {
            gs->player->stats.total_play_time += diff;
            gs->session_tick = now;
        }
    } else {
        gs->session_tick = now;
    }
}

static int read_menu_choice() {
    char buf[STR_LEN];
    while (fgets(buf, sizeof(buf), stdin)) {
        buf[strcspn(buf, "\r\n")] = '\0';
        if (strlen(buf) == 0) continue;

        if (strlen(buf) == 1) {
            char c = tolower((unsigned char)buf[0]);
            if (c == 's') return MENU_SAVE;
            if (c == 'l') return MENU_LOAD;
            if (c == 'p') return MENU_STATS;
        }

        char* end = NULL;
        long v = strtol(buf, &end, 10);
        if (end != buf && *end == '\0' && v >= 0 && v <= 10) return (int)v;

        printf("Ошибка ввода. Введите пункт меню: ");
    }
    return 0;
}

static void handle_create_player(GameState* gs) {
    if (gs->player) {
        printf("Персонаж уже существует. Удалить его? (1 - Да, 0 - Нет): ");
        if (getValidatedInput() != 1) return;
        sync_play_time(gs);
        free_player(gs->player);
        gs->player = NULL;
    }
    gs->player = create_player();
    gs->se
}

static void handle_start_adventure(GameState* gs) {
    if (gs->player->stamina <= 0) {
        printf("У вас 0 сил! Нужно поспать.\n");
        return;
    }
    if (gs->current_time >= 2 && gs->current_time < 8) {
        printf("Сейчас ночь (после 02:00). Нельзя идти в поход!\n");
        return;
    }
    sync_play_time(gs);
    start_adventure(gs->player, &gs->current_day, &gs->current_time, gs->item_names);
    sync_play_time(gs);
}

static void print_menu() {
    printf("\n=== ФЕРМА ===\n");
    printf("1. Создать/Пересоздать персонажа\n");
    printf("2. Карточка персонажа\n");
    printf("3. Управление временем\n");
    printf("4. Инвентарь\n");
    printf("5. Поиск предмета\n");
    printf("6. Инверсия карманов\n");
    printf("7. Положить предмет в слот\n");
    printf("8. Разобрать конфиг\n");
    printf("9. Сохранить дневник\n");
    printf("10. Отправиться в подземелье\n");
    printf("[S] Сохранить персонажа\n");
    printf("[L] Загрузить персонажа\n");
    printf("[P] Показать статистику\n");
    printf("0. Выход\n");
    printf("Выбор: ");
}

int main(int argc, char* argv[]) {
    srand((unsigned int)time(NULL));

    GameState gs;
    memset(&gs, 0, sizeof(gs));
    gs.current_day = 1;
    gs.current_time = 8;
    strcpy(gs.save_path, DEFAULT_SAVE_FILE);
    gs.session_tick = time(NULL);

    load_items(gs.item_names);

    if (argc > 1 && argv[1] != NULL) {
        strncpy(gs.save_path, argv[1], sizeof(gs.save_path) - 1);
        gs.save_path[sizeof(gs.save_path) - 1] = '\0';
        printf("Быстрая загрузка из '%s'...\n", gs.save_path);
        gs.player = load_player_from_file(gs.save_path, &gs.current_day, &gs.current_time);
        gs.session_tick = time(NULL);
    }

        switch (choice) {
            case 0:  printf("Выход...\n"); if (gs.player) free_player(gs.player); break;
            case 1:  handle_create_player(&gs); break;
            case 2:  print_player_card(gs.player, gs.current_day, gs.current_time, gs.item_names); break;
            case 3:  time_menu(&gs.current_day, &gs.current_time, &gs.player->hp, &gs.player->max_hp, &gs.player->stamina, &gs.player->max_stamina); break;
            case 4:  show_inventory(gs.player, gs.item_names); break;
            case 5:  find_item(gs.player, gs.item_names); break;
            case 6:  invert_inventory(gs.player, gs.item_names); break;
            case 7:  put_item_in_slot(gs.player); break;
            case 8:  parse_config(); break;
            case 9:  save_diary(gs.player->name, gs.current_day, gs.current_time, gs.player->inventory, INV_SIZE, gs.item_names, 1, 0, 0); break;
            case 10: handle_start_adventure(&gs); break;
            default: printf("Нет такого пункта.\n");
        }
    }
    return 0;
}


