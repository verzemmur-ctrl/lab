#include "map.h"
#include <time.h>

Map* create_map(int w, int h, int floor_num) {
    Map* m = (Map*)malloc(sizeof(Map));
    m->w = w; m->h = h;
    m->floor_num = floor_num;
    m->grid = (char**)malloc(h * sizeof(char*));
    for (int i = 0; i < h; i++) {
        m->grid[i] = (char*)malloc(w * sizeof(char));
        for (int j = 0; j < w; j++) {
            m->grid[i][j] = (i == 0 || i == h - 1 || j == 0 || j == w - 1) ? WALL : FLOOR;
        }
    }
    m->exit_y = 1; m->exit_x = 1;
    m->grid[m->exit_y][m->exit_x] = DOWN;

    int uy, ux;
    do { uy = rand() % (h - 2) + 1; ux = rand() % (w - 2) + 1; } while (uy == 1 && ux == 1);
    m->grid[uy][ux] = UP;

    int traps = MAX_TRAPS;
    while (traps > 0) {
        int ty = rand() % (h - 2) + 1, tx = rand() % (w - 2) + 1;
        if (m->grid[ty][tx] == FLOOR) { m->grid[ty][tx] = TRAP; traps--; }
    }
    return m;
}

void free_map(Map* m) {
    if (m) {
        for (int i = 0; i < m->h; i++) free(m->grid[i]);
        free(m->grid);
        printf("Память структуры по адресу %p освобождена\n", (void*)m);
        free(m);
    }
}

static void teleport(Map* m, Player* p) {
    int empty_cells = 0;
    for (int i = 1; i < m->h - 1; i++)
        for (int j = 1; j < m->w - 1; j++)
            if (m->grid[i][j] == FLOOR) empty_cells++;

    if (empty_cells == 0) return;
    int target = rand() % empty_cells, count = 0;
    for (int i = 1; i < m->h - 1; i++) {
        for (int j = 1; j < m->w - 1; j++) {
            if (m->grid[i][j] == FLOOR) {
                if (count == target) { p->y = i; p->x = j; return; }
                count++;
            }
        }
    }
}

static void render_game(Map* m, Player* p, Entity* ents, int ent_count, const char* event_msg) {
    clear_screen();
    printf("HP: %d/%d | Силы: %d/%d | ATK: %d | ЗАЩ: %d | Золото: %d | Этаж: %d\n",
           p->hp, p->max_hp, p->stamina, p->max_stamina, p->attack, p->defense, p->gold, m->floor_num);
    if (p->active_buff.type != EFFECT_NONE) {
        printf("[Эффект: %s, шагов: %d]\n", get_effect_name(p->active_buff.type), p->active_buff.duration);
    }
    printf("========================================\n");

    for (int i = 0; i < m->h; i++) {
        for (int j = 0; j < m->w; j++) {
            int drawn = 0;
            for (int k = 0; k < ent_count; k++) {
                if (ents[k].is_alive && ents[k].x == j && ents[k].y == i) {
                    printf("%c ", ents[k].symbol);
                    drawn = 1;
                    break;
                }
            }
            if (!drawn) {
                if (i == p->y && j == p->x) printf("%c ", PLAYER);
                else printf("%c ", m->grid[i][j]);
            }
        }
        printf("\n");
    }
    printf("========================================\n");
    printf("Последнее событие: %s\n", event_msg);
    printf("(W/A/S/D - ходить/атаковать, Q - выход на 'D')\n");
}

void start_adventure(Player* p, int* current_day, int* current_time, char item_names[MAX_ITEMS][NAME_LEN]) {
    int depth = 1;
    int total_res = 0, total_mon = 0;
    char event_msg[EVENT_MSG_LEN] = "Вы вошли в подземелье...";

    if (depth > p->stats.max_depth) p->stats.max_depth = depth;

    int h = rand() % (MAP_SIZE_MAX - MAP_SIZE_MIN + 1) + MAP_SIZE_MIN;
    int w = rand() % (MAP_SIZE_MAX - MAP_SIZE_MIN + 1) + MAP_SIZE_MIN;

    Map* m = create_map(w, h, depth);
    int ent_count = 0;
    Entity* ents = generate_entities(w, h, depth, &ent_count);

    p->x = m->exit_x; p->y = m->exit_y;
    int running = 1;
    time_t floor_start = time(NULL);

    while (running) {
        render_game(m, p, ents, ent_count, event_msg);

        printf("Ход: ");
        char move;
        scanf(" %c", &move); clear_buf();
        move = tolower((unsigned char)move);

        if (move == 'q') {
            if (p->x == m->exit_x && p->y == m->exit_y) {
                printf("Штатный выход! Вы сохранили золото.\n");
                running = 0; break;
            } else {
                strcpy(event_msg, "Выход (Q) работает только на 'D'!");
                continue;
            }
        }

        int nx = p->x, ny = p->y;
        if (move == 'w') ny--;
        else if (move == 's') ny++;
        else if (move == 'a') nx--;
        else if (move == 'd') nx++;
        else continue;

        if (m->grid[ny][nx] == WALL) {
            strcpy(event_msg, "Туда нельзя, там стена.");
            continue;
        }

        int found_ent = -1;
        for (int i = 0; i < ent_count; i++) {
            if (ents[i].is_alive && ents[i].x == nx && ents[i].y == ny) {
                found_ent = i;
                break;
            }
        }

        if (found_ent != -1) {
            p->stats.total_steps++;
            p->stamina -= STAMINA_COST_ACTION;
            if (p->stamina < 0) p->stamina = 0;
            interact_entity(p, &ents[found_ent], depth, &total_res, &total_mon, event_msg);

            if (ents[found_ent].type == ENT_HEAL && ents[found_ent].is_alive) {
                p->x = nx; p->y = ny;
            }
        } else {
            p->x = nx; p->y = ny;
            p->stats.total_steps++;

            int stamina_cost = STAMINA_COST_STEP;
            if (p->active_buff.type == EFFECT_STRAIN) stamina_cost = STAMINA_COST_STRAIN;
            else if (p->active_buff.type == EFFECT_VIGOR) stamina_cost = STAMINA_COST_VIGOR;

            p->stamina -= stamina_cost;
            if (p->stamina < 0) p->stamina = 0;

            if (p->active_buff.type == EFFECT_POISON) {
                p->hp -= POISON_DAMAGE;
                strcpy(event_msg, "Яд отнимает HP!");
            } else {
                strcpy(event_msg, "Вы сделали шаг.");
            }

            if (p->active_buff.duration > 0) {
                p->active_buff.duration--;
                if (p->active_buff.duration == 0) {
                    sprintf(event_msg, "Эффект '%s' прошел.", get_effect_name(p->active_buff.type));
                    p->active_buff.type = EFFECT_NONE;
                }
            }

            if ((rand() % 100 < DEBUFF_CHANCE) && p->active_buff.type == EFFECT_NONE) {
                int source = rand() % 2;
                if (source == 0) {
                    p->active_buff.type = EFFECT_STRAIN;
                    strcpy(event_msg, "Вы наступили на колючку! Получено Растяжение.");
                } else {
                    if (rand() % 2 == 0) {
                        p->active_buff.type = EFFECT_POISON;
                        strcpy(event_msg, "Вы съели странную ягоду! Отравление.");
                    } else {
                        p->active_buff.type = EFFECT_VIGOR;
                        strcpy(event_msg, "Вы съели странную ягоду! Бодрость.");
                    }
                }
                p->active_buff.duration = DEBUFF_DURATION;
            }

            if (m->grid[ny][nx] == TRAP) {
                m->grid[ny][nx] = FLOOR;
                teleport(m, p);
                strcpy(event_msg, "Ловушка! Вас телепортировало в случайное место.");
            }
            else if (m->grid[ny][nx] == UP) {
                time_t now = time(NULL);
                double elapsed = difftime(now, floor_start);
                if (elapsed < p->stats.min_floor_time) p->stats.min_floor_time = elapsed;

                printf("Переход на следующий этаж! Нажмите Enter...\n"); getchar();
                depth++;
                if (depth > p->stats.max_depth) p->stats.max_depth = depth;
                *current_time += TIME_PER_FLOOR;
                if (*current_time >= HOURS_PER_DAY) { *current_time -= HOURS_PER_DAY; (*current_day)++; }

                free_entities(ents);
                free_map(m);
                m = create_map(w, h, depth);
                ents = generate_entities(w, h, depth, &ent_count);
                p->x = m->exit_x; p->y = m->exit_y;
                sprintf(event_msg, "Вы спустились на этаж %d.", depth);
                floor_start = time(NULL);
            }
        }

        if (p->hp <= 0 || p->stamina <= 0) {
            printf("\nВы потеряли сознание! Спасатели забрали половину золота.\n");
            p->gold /= FAINT_PENALTY_DIV;
            p->hp = p->max_hp / FAINT_PENALTY_DIV;
            p->stamina = p->max_stamina / FAINT_PENALTY_DIV;
            (*current_day)++;
            *current_time = 8;
            printf("Вы проснулись дома. День: %d, Время: 08:00\nНажмите Enter...", *current_day);
            clear_buf(); getchar();
            running = 0;
        }
    }

    save_diary(p->name, *current_day, *current_time, p->inventory, INV_SIZE, item_names, depth, total_res, total_mon);
    free_entities(ents);
    free_map(m);
}
