#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include "utils.h"
#include "player.h"
#include "map.h"

typedef struct {
    Player* player;
    int current_day;
    int current_time;
    char item_names[MAX_ITEMS][NAME_LEN];
} GameState;

static void handle_create_player(GameState* gs) {
    if (gs->player) {
        printf("Персонаж уже существует. Удалить его? (1 - Да, 0 - Нет): ");
        if (getValidatedInput() != 1) return;
        free_player(gs->player);
    }
    gs->player = create_player();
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
    start_adventure(gs->player, &gs->current_day, &gs->current_time, gs->item_names);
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
    printf("0. Выход\n");
    printf("Выбор: ");
}

int main() {
    srand(time(NULL));
    GameState gs = {NULL, 1, 8, {0}};
    load_items(gs.item_names);
    int choice = -1;

    while (choice != 0) {
        if (gs.player) {
            printf("\nФермер: %s | День: %d, Время: %02d:00\n", gs.player->name, gs.current_day, gs.current_time);
        } else {
            printf("\n[!] Персонаж не создан\n");
        }
        
        print_menu();
        choice = getValidatedInput();

        if (((choice >= 2 && choice <= 7) || choice == 9 || choice == 10) && !gs.player) {
            printf("Сначала создайте персонажа!\n");
            continue;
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


