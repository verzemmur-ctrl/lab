#include "entity.h"

static int is_position_free(Entity* entities, int count, int x, int y) {
    for (int i = 0; i < count; i++) {
        if (entities[i].is_alive && entities[i].x == x && entities[i].y == y) return 0;
    }
    return 1;
}

Entity* generate_entities(int w, int h, int depth, int* out_count) {
    int count = (w * h) / ENTITY_DENSITY_DIV; 
    Entity* ents = (Entity*)malloc(count * sizeof(Entity));
    *out_count = count;

    for (int i = 0; i < count; i++) {
        ents[i].is_alive = 1;
        ents[i].x = rand() % (w - 2) + 1;
        ents[i].y = rand() % (h - 2) + 1;
        
        while (!is_position_free(ents, i, ents[i].x, ents[i].y) || (ents[i].x == 1 && ents[i].y == 1)) {
            ents[i].x = rand() % (w - 2) + 1;
            ents[i].y = rand() % (h - 2) + 1;
        }

        int type_roll = rand() % 100;

        if (type_roll < PROB_TREE) {
            ents[i].type = ENT_TREE; ents[i].symbol = 'T';
            ents[i].hp = TREE_HP_BASE * depth; ents[i].max_hp = ents[i].hp;
            ents[i].attack = 0; ents[i].defense = 0; ents[i].drop_item_id = ITEM_ID_TREE;
        } else if (type_roll < PROB_ROCK) {
            ents[i].type = ENT_ROCK; ents[i].symbol = 'R';
            ents[i].hp = ROCK_HP_BASE * depth; ents[i].max_hp = ents[i].hp;
            ents[i].attack = 0; ents[i].defense = 0; ents[i].drop_item_id = ITEM_ID_ROCK;
        } else if (type_roll < PROB_HEAL) {
            ents[i].type = ENT_HEAL; ents[i].symbol = '+';
            ents[i].hp = 1; ents[i].attack = 0; ents[i].defense = 0;
        } else if (type_roll < PROB_MONSTER) {
            ents[i].type = ENT_MONSTER; ents[i].symbol = 'M';
            ents[i].hp = MONSTER_HP_BASE * depth; ents[i].max_hp = ents[i].hp;
            ents[i].attack = MONSTER_ATK_BASE * depth; ents[i].defense = MONSTER_DEF_BASE * depth;
            ents[i].drop_item_id = ITEM_ID_GOLD;
        } else {
            ents[i].type = ENT_CHEST; ents[i].symbol = 'C';
            ents[i].hp = 1; ents[i].attack = 0; ents[i].defense = 0;
        }
    }
    return ents;
}

void free_entities(Entity* entities) {
    if (entities) {
        printf("Память массива сущностей по адресу %p освобождена\n", (void*)entities);
        free(entities);
    }
}

static int calculate_damage(int atk, int def) {
    int dmg = atk - (def / 2);
    return (dmg < 1) ? 1 : dmg;
}

void interact_entity(Player* p, Entity* e, int depth, int* res_count, int* mon_count, char* event_msg) {
    if (!e->is_alive) return;

    if (e->type == ENT_TREE || e->type == ENT_ROCK) {
        int dmg = calculate_damage(p->attack, e->defense);
        e->hp -= dmg;
        if (dmg > p->stats.max_dmg_dealt) p->stats.max_dmg_dealt = dmg;
        if (e->hp <= 0) {
            e->is_alive = 0;
            (*res_count)++;
            if (e->type == ENT_TREE) p->stats.trees_gathered++;
            else p->stats.rocks_gathered++;
            if (add_item_to_inventory(p, e->drop_item_id)) {
                sprintf(event_msg, "Вы разрушили объект и получили предмет (ID: %d)!", e->drop_item_id);
            } else {
                sprintf(event_msg, "Рюкзак полон! Ресурс потерян.");
            }
        } else {
            sprintf(event_msg, "Вы ударили объект на %d урона. Осталось HP: %d", dmg, e->hp);
        }
    }
    else if (e->type == ENT_HEAL) {
        p->hp += HEAL_HP_AMOUNT; if (p->hp > p->max_hp) p->hp = p->max_hp;
        p->stamina += HEAL_STAMINA_AMOUNT; if (p->stamina > p->max_stamina) p->stamina = p->max_stamina;
        e->is_alive = 0;
        p->stats.medkits_collected++;
        sprintf(event_msg, "Вы подобрали целебный дар! HP и силы восстановлены.");
    }
    else if (e->type == ENT_MONSTER) {
        int p_dmg = calculate_damage(p->attack, e->defense);
        e->hp -= p_dmg;
        if (p_dmg > p->stats.max_dmg_dealt) p->stats.max_dmg_dealt = p_dmg;

        if (e->hp <= 0) {
            e->is_alive = 0;
            (*mon_count)++;
            p->stats.monsters_defeated++;
            p->gold += MONSTER_GOLD_MULT * depth;
            add_item_to_inventory(p, e->drop_item_id);
            sprintf(event_msg, "Монстр побежден! Вы получили золото и трофей.");
        } else {
            int m_dmg = calculate_damage(e->attack, p->defense);
            p->hp -= m_dmg;
            if (m_dmg > p->stats.max_dmg_taken) p->stats.max_dmg_taken = m_dmg;
            sprintf(event_msg, "Вы нанесли %d урона. Монстр ударил в ответ на %d!", p_dmg, m_dmg);
        }
    }
    else if (e->type == ENT_CHEST) {
        if (rand() % 100 < MIMIC_CHANCE) {
            e->type = ENT_MONSTER;
            e->symbol = 'M';
            int m_depth = depth + MIMIC_DEPTH_BONUS;
            e->max_hp = MONSTER_HP_BASE * m_depth; e->hp = e->max_hp;
            e->attack = MONSTER_ATK_BASE * m_depth; e->defense = MONSTER_DEF_BASE * m_depth;
            sprintf(event_msg, "СУНДУК ОКАЗАЛСЯ МИМИКОМ! Готовьтесь к бою!");
        } else {
            p->gold += CHEST_GOLD_MULT * depth;
            add_item_to_inventory(p, ITEM_ID_TREE);
            p->hp += CHEST_HP_AMOUNT; if (p->hp > p->max_hp) p->hp = p->max_hp;
            e->is_alive = 0;
            sprintf(event_msg, "В сундуке был клад! Золото, предмет и лечение.");
        }
    }
}

