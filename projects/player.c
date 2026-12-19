#include "player.h"

void reset_stats(Stats* s) {
    if (!s) return;
    s->total_steps = 0;
    s->trees_gathered = 0;
    s->rocks_gathered = 0;
    s->medkits_collected = 0;
    s->monsters_defeated = 0;
    s->max_depth = 0;
    s->max_dmg_dealt = 0;
    s->max_dmg_taken = 0;
    s->min_floor_time = INF_FLOOR_TIME;
    s->total_play_time = 0.0;
}

void print_stats(const Stats* s) {
    if (!s) return;
    printf("\n=== Статистика ===\n");
    printf("Шагов в походах:           %lu\n", s->total_steps);
    printf("Добыто деревьев:           %lu\n", s->trees_gathered);
    printf("Добыто камней:             %lu\n", s->rocks_gathered);
    printf("Собрано аптечек:           %lu\n", s->medkits_collected);
    printf("Побеждено монстров:        %lu\n", s->monsters_defeated);
    printf("Максимальный этаж:         %d\n", s->max_depth);
    printf("Макс. нанесённый урон:     %d\n", s->max_dmg_dealt);
    printf("Макс. полученный урон:     %d\n", s->max_dmg_taken);
    if (s->min_floor_time >= INF_FLOOR_TIME / 2.0)
        printf("Рекорд скорости этажа:     нет данных\n");
    else
        printf("Рекорд скорости этажа:     %.2f сек.\n", s->min_floor_time);
    printf("Суммарное время в игре:    %.2f сек. (%.2f мин.)\n",
           s->total_play_time, s->total_play_time / 60.0);
}

Player* create_player() {
    Player* p = (Player*)malloc(sizeof(Player));
    if (!p) exit(1);
    printf("Введите имя фермера: "); scanf("%31[^\n]", p->name); clear_buf();
    p->max_hp = START_HP; p->hp = START_HP;
    p->max_stamina = START_STAMINA; p->stamina = START_STAMINA;
    p->gold = 0; p->x = 1; p->y = 1;
    p->attack = START_ATTACK; p->defense = START_DEFENSE;
    p->active_buff.type = EFFECT_NONE; p->active_buff.duration = 0;
    int start_inv[INV_SIZE] = {1, 1, 1, 3, 3, 2, 2, 7, 7, 0};
    for (int i = 0; i < INV_SIZE; i++) p->inventory[i] = start_inv[i];
    reset_stats(&p->stats);
    printf("Фермер %s готов к приключениям!\n", p->name);
    return p;
}

void free_player(Player* p) {
    if (p) {
        print_stats(&p->stats);
        printf("Память структуры по адресу %p освобождена\n", (void*)p);
        free(p);
    }
}

void print_player_card(Player* p, int day, int time, char item_names[MAX_ITEMS][NAME_LEN]) {
    if (!p) return;
    printf("\n--- Карточка ---\nИмя: %s\nHP: %d/%d | Силы: %d/%d\nАтака: %d | Защита: %d\nЗолото: %d\n",
           p->name, p->hp, p->max_hp, p->stamina, p->max_stamina, p->attack, p->defense, p->gold);
    printf("Дата: День %d, Время: %02d:00\n", day, time);
    show_inventory(p, item_names);
}

int add_item_to_inventory(Player* p, int item_id) {
    for (int i = 0; i < INV_SIZE; i++) {
        if (p->inventory[i] == 0) {
            p->inventory[i] = item_id;
            return 1;
        }
    }
    return 0;
}

void show_inventory(Player* p, char item_names[MAX_ITEMS][NAME_LEN]) {
    if (!p) return;
    printf("\n--- Рюкзак ---\n");
    for (int i = 0; i < INV_SIZE; i++) {
        printf("Слот %d: [%d] - %s\n", i, p->inventory[i], item_names[p->inventory[i]]);
    }
    if (p->active_buff.type != EFFECT_NONE) {
        printf("Эффект: %s (осталось: %d шагов)\n", get_effect_name(p->active_buff.type), p->active_buff.duration);
    }
}

void find_item(Player* p, char item_names[MAX_ITEMS][NAME_LEN]) {
    char search[NAME_LEN];
    printf("Введите название предмета: ");
    scanf("%31[^\n]", search); clear_buf();
    int found_id = -1;
    for (int i = 0; i < MAX_ITEMS; i++) {
        if (strcmp(item_names[i], search) == 0) { found_id = i; break; }
    }
    if (found_id == -1) { printf("Такого предмета нет в каталоге.\n"); return; }
    int found = 0;
    printf("Предмет '%s' найден в слотах: ", search);
    for (int i = 0; i < INV_SIZE; i++) {
        if (p->inventory[i] == found_id) { printf("%d ", i); found = 1; }
    }
    if (!found) printf("(пусто)");
    printf("\n");
}

void invert_inventory(Player* p, char item_names[MAX_ITEMS][NAME_LEN]) {
    printf("\nИнверсия карманов\n");
    printf("\nИнвентарь ДО:\n");
    show_inventory(p, item_names);

    for (int i = 0, j = INV_SIZE - 1; i < j; i++, j--) {
        int temp = p->inventory[i];
        p->inventory[i] = p->inventory[j];
        p->inventory[j] = temp;
    }

    printf("\nИнвентарь ПОСЛЕ:\n");
    show_inventory(p, item_names);
    printf("Инвентарь перевернут.\n");
}

void put_item_in_slot(Player* p) {
    printf("Введите индекс слота (0-%d): ", INV_SIZE - 1);
    int slot = getValidatedInput();
    if (slot < 0 || slot >= INV_SIZE) { printf("Ошибка.\n"); return; }
    printf("Введите айди предмета (0-%d): ", MAX_ITEMS - 1);
    int item_id = getValidatedInput();
    if (item_id < 0 || item_id >= MAX_ITEMS) { printf("Ошибка.\n"); return; }
    p->inventory[slot] = item_id;
    printf("Предмет помещен в слот %d.\n", slot);
}

const char* get_effect_name(StatusEffect effect) {
    switch (effect) {
        case EFFECT_STRAIN: return "Растяжение (x2 сил)";
        case EFFECT_POISON: return "Отравление (-2 HP)";
        case EFFECT_VIGOR: return "Бодрость (0 сил)";
        default: return "Нет";
    }
}
