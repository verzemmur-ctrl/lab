#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <time.h>
#include "utils.h"
#include "player.h"
#include "map.h"
#include "save.h"

#define MENU_EXIT 0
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
    while (1) {
        if (fgets(buf, sizeof(buf), stdin)) {
            buf[strcspn(buf, "\r\n")] = '\0';
            if (strlen(buf) == 0) continue;
            if ((strlen(buf) == 1) && (buf[0] == 's' || buf[0] == 'S')) return MENU_SAVE;
            if ((strlen(buf) == 1) && (buf[0] == 'l' || buf[0] == 'L')) return MENU_LOAD;
            if ((strlen(buf) == 1) && (buf[0] == 'p' || buf[0] == 'P')) return MENU_STATS;

            char* endptr = NULL;
            long val = strtol(buf, &endptr, 10);
            if (endptr && *endptr == '\0' && val >= 0 && val <= 10) {
                return (int)val;
            }
        }
        printf("Ошибка ввода. Введите пункт меню: ");
    }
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
    gs->session_tick = time(NULL);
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

    // Быстрая загрузка через аргументы командной строки: ./game save.txt
    if (argc > 1 && argv[1] != NULL) {
        strncpy(gs.save_path, argv[1], sizeof(gs.save_path) - 1);
        gs.save_path[sizeof(gs.save_path) - 1] = '\0';
        printf("Попытка быстрой загрузки из файла: %s\n", gs.save_path);
        gs.player = load_player_from_file(gs.save_path, &gs.current_day, &gs.current_time);
        gs.session_tick = time(NULL);
    }

    int choice = -1;

    while (choice != MENU_EXIT) {
        sync_play_time(&gs);

        if (gs.player) {
            printf("\nФермер: %s | День: %d, Время: %02d:00\n",
                   gs.player->name, gs.current_day, gs.current_time);
        } else {
            printf("\n[!] Персонаж не создан\n");
        }

        print_menu();
        choice = read_menu_choice();

        if (((choice >= 2 && choice <= 7) || choice == 9 || choice == 10 ||
             choice == MENU_SAVE || choice == MENU_LOAD || choice == MENU_STATS) && !gs.player) {
            printf("Сначала создайте персонажа!\n");
            continue;
        }

        switch (choice) {
            case MENU_EXIT:
                printf("Выход...\n");
                sync_play_time(&gs);
                if (gs.player) { free_player(gs.player); gs.player = NULL; }
                break;
            case 1:
                handle_create_player(&gs);
                break;
            case 2:
                print_player_card(gs.player, gs.current_day, gs.current_time, gs.item_names);
                break;
            case 3:
                time_menu(&gs.current_day, &gs.current_time,
                          &gs.player->hp, &gs.player->max_hp,
                          &gs.player->stamina, &gs.player->max_stamina);
                break;
            case 4:
                show_inventory(gs.player, gs.item_names);
                break;
            case 5:
                find_item(gs.player, gs.item_names);
                break;
            case 6:
                invert_inventory(gs.player, gs.item_names);
                break;
            case 7:
                put_item_in_slot(gs.player);
                break;
            case 8:
                parse_config();
                break;
            case 9:
                save_diary(gs.player->name, gs.current_day, gs.current_time,
                           gs.player->inventory, INV_SIZE, gs.item_names, 1, 0, 0);
                break;
            case 10:
                handle_start_adventure(&gs);
                break;
            case MENU_SAVE:
                sync_play_time(&gs);
                save_player_to_file(gs.player, gs.current_day, gs.current_time, gs.save_path);
                break;
            case MENU_LOAD: {
                char fname[STR_LEN];
                printf("Введите имя файла для загрузки (Enter = %s): ", gs.save_path);
                if (fgets(fname, sizeof(fname), stdin)) {
                    fname[strcspn(fname, "\r\n")] = '\0';
                }
                const char* target = (strlen(fname) > 0) ? fname : gs.save_path;

                int load_day = 1, load_hour = 8;
                Player* loaded = load_player_from_file(target, &load_day, &load_hour);
                if (loaded) {
                    if (gs.player) {
                        sync_play_time(&gs);
                        free_player(gs.player);
                    }
                    gs.player = loaded;
                    gs.current_day = load_day;
                    gs.current_time = load_hour;
                    gs.session_tick = time(NULL);
                    strncpy(gs.save_path, target, sizeof(gs.save_path) - 1);
                }
                break;
            }
            case MENU_STATS:
                sync_play_time(&gs);
                print_stats(&gs.player->stats);
                break;
            default:
                printf("Нет такого пункта.\n");
                break;
        }
    }

    return 0;
}
