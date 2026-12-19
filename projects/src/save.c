#include "save.h"

static unsigned long long calculate_checksum(const Player* p, int day, int hour) {
    unsigned long long hash = 1469598103934665603ULL;
    const unsigned long long prime = 1099511628211ULL;

    for (size_t i = 0; p->name[i] != '\0'; i++) {
        hash ^= (unsigned char)p->name[i];
        hash *= prime;
    }

    long long ints[] = {
        p->hp, p->max_hp, p->stamina, p->max_stamina,
        p->gold, p->x, p->y, p->attack, p->defense,
        (int)p->active_buff.type, p->active_buff.duration,
        day, hour
    };
    for (size_t i = 0; i < sizeof(ints)/sizeof(ints[0]); i++) {
        hash ^= (unsigned long long)ints[i];
        hash *= prime;
    }

    for (int i = 0; i < INV_SIZE; i++) {
        hash ^= (unsigned long long)p->inventory[i];
        hash *= prime;
    }

    unsigned long long snums[] = {
        p->stats.total_steps,
        p->stats.trees_gathered,
        p->stats.rocks_gathered,
        p->stats.medkits_collected,
        p->stats.monsters_defeated,
        (unsigned long long)p->stats.max_depth,
        (unsigned long long)p->stats.max_dmg_dealt,
        (unsigned long long)p->stats.max_dmg_taken,
        (unsigned long long)(p->stats.min_floor_time * 100.0 + 0.5),
        (unsigned long long)(p->stats.total_play_time * 100.0 + 0.5)
    };
    for (size_t i = 0; i < sizeof(snums)/sizeof(snums[0]); i++) {
        hash ^= snums[i];
        hash *= prime;
    }

    return hash;
}

int save_player_to_file(const Player* p, int day, int hour, const char* filename) {
    if (!p || !filename) return 0;
    FILE* f = fopen(filename, "w");
    if (!f) {
        printf("Ошибка: не удалось открыть '%s' для записи!\n", filename);
        return 0;
    }

    fprintf(f, "NAME|%s\n", p->name);
    fprintf(f, "BASE|%d %d %d %d %d %d %d %d %d\n",
            p->hp, p->max_hp, p->stamina, p->max_stamina,
            p->gold, p->x, p->y, p->attack, p->defense);
    fprintf(f, "BUFF|%d %d\n", (int)p->active_buff.type, p->active_buff.duration);
    fprintf(f, "INV|");
    for (int i = 0; i < INV_SIZE; i++) {
        fprintf(f, "%d%s", p->inventory[i], (i < INV_SIZE - 1) ? " " : "\n");
    }
    fprintf(f, "TIME|%d %d\n", day, hour);
    fprintf(f, "STATS|%lu %lu %lu %lu %lu %d %d %d %.2f %.2f\n",
            p->stats.total_steps, p->stats.trees_gathered, p->stats.rocks_gathered,
            p->stats.medkits_collected, p->stats.monsters_defeated,
            p->stats.max_depth, p->stats.max_dmg_dealt, p->stats.max_dmg_taken,
            p->stats.min_floor_time, p->stats.total_play_time);

    unsigned long long csum = calculate_checksum(p, day, hour);
    fprintf(f, "CHECKSUM|%llu\n", csum);

    fclose(f);
    printf("Персонаж '%s' сохранён в '%s'.\n", p->name, filename);
    return 1;
}

Player* load_player_from_file(const char* filename, int* out_day, int* out_hour) {
    if (!filename) return NULL;
    FILE* f = fopen(filename, "r");
    if (!f) {
        printf("Ошибка: файл сохранения '%s' не найден!\n", filename);
        return NULL;
    }

    Player* p = (Player*)calloc(1, sizeof(Player));
    if (!p) { fclose(f); return NULL; }

    char line[SAVE_LINE_LEN];
    int day = 1, hour = 8;
    unsigned long long saved_checksum = 0;
    int has_name = 0, has_base = 0, has_buff = 0, has_inv = 0;
    int has_time = 0, has_stats = 0, has_csum = 0;

    while (fgets(line, sizeof(line), f)) {
        line[strcspn(line, "\r\n")] = '\0';
        char* sep = strchr(line, '|');
        if (!sep) continue;
        *sep = '\0';
        char* val = sep + 1;

        if (strcmp(line, "NAME") == 0) {
            strncpy(p->name, val, NAME_LEN - 1);
            p->name[NAME_LEN - 1] = '\0';
            if (strlen(p->name) == 0) { free(p); fclose(f); return NULL; }
            has_name = 1;
        }
        else if (strcmp(line, "BASE") == 0) {
            if (sscanf(val, "%d %d %d %d %d %d %d %d %d",
                       &p->hp, &p->max_hp, &p->stamina, &p->max_stamina,
                       &p->gold, &p->x, &p->y, &p->attack, &p->defense) != 9) {
                free(p); fclose(f); return NULL;
            }
            has_base = 1;
        }
        else if (strcmp(line, "BUFF") == 0) {
            int type = 0;
            if (sscanf(val, "%d %d", &type, &p->active_buff.duration) != 2) {
                free(p); fclose(f); return NULL;
            }
            if (type < EFFECT_NONE || type > EFFECT_VIGOR) { free(p); fclose(f); return NULL; }
            p->active_buff.type = (StatusEffect)type;
            has_buff = 1;
        }
        else if (strcmp(line, "INV") == 0) {
            int cnt = 0;
            char* tok = strtok(val, " ");
            while (tok && cnt < INV_SIZE) {
                int id = atoi(tok);
                if (id < 0 || id >= MAX_ITEMS) { free(p); fclose(f); return NULL; }
                p->inventory[cnt++] = id;
                tok = strtok(NULL, " ");
            }
            if (cnt != INV_SIZE) { free(p); fclose(f); return NULL; }
            has_inv = 1;
        }
        else if (strcmp(line, "TIME") == 0) {
            if (sscanf(val, "%d %d", &day, &hour) != 2) { free(p); fclose(f); return NULL; }
            if (day < 1 || hour < 0 || hour >= HOURS_PER_DAY) { free(p); fclose(f); return NULL; }
            has_time = 1;
        }
        else if (strcmp(line, "STATS") == 0) {
            if (sscanf(val, "%lu %lu %lu %lu %lu %d %d %d %lf %lf",
                       &p->stats.total_steps,
                       &p->stats.trees_gathered,
                       &p->stats.rocks_gathered,
                       &p->stats.medkits_collected,
                       &p->stats.monsters_defeated,
                       &p->stats.max_depth,
                       &p->stats.max_dmg_dealt,
                       &p->stats.max_dmg_taken,
                       &p->stats.min_floor_time,
                       &p->stats.total_play_time) != 10) {
                free(p); fclose(f); return NULL;
            }
            has_stats = 1;
        }
        else if (strcmp(line, "CHECKSUM") == 0) {
            if (sscanf(val, "%llu", &saved_checksum) != 1) { free(p); fclose(f); return NULL; }
            has_csum = 1;
        }
    }
    fclose(f);

    if (!has_name || !has_base || !has_buff || !has_inv || !has_time || !has_stats || !has_csum) {
        printf("Ошибка: файл сохранения '%s' повреждён!\n", filename);
        free(p);
        return NULL;
    }

    unsigned long long actual = calculate_checksum(p, day, hour);
    if (actual != saved_checksum) {
        printf("Внимание! Файл сохранения был изменён читером!\n");
        free(p);
        return NULL;
    }

    if (out_day) *out_day = day;
    if (out_hour) *out_hour = hour;

    printf("Персонаж '%s' успешно загружен из '%s'.\n", p->name, filename);
    return p;
}
