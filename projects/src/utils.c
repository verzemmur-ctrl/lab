#include "utils.h"

int getValidatedInput() {
    int value;
    while (scanf("%d", &value) != 1) {
        while (getchar() != '\n');
        printf("Ошибка ввода. Введите число: ");
    }
    while (getchar() != '\n');
    return value;
}

void clear_buf() {
    int c;
    while ((c = getchar()) != '\n' && c != EOF);
}

void clear_screen() {
#ifdef _WIN32
    system("cls");
#else
    system("clear");
#endif
}

void load_items(char item_names[MAX_ITEMS][NAME_LEN]) {
    FILE *f = fopen("items.txt", "r");
    if (f == NULL) {
        printf("Внимание: items.txt не найден. Используем запасные названия.\n");
        strcpy(item_names[0], "Пусто"); strcpy(item_names[1], "Дерево");
        strcpy(item_names[2], "Камень"); strcpy(item_names[3], "Семена");
        strcpy(item_names[4], "Железо"); strcpy(item_names[5], "Золото");
        for (int i = 6; i < MAX_ITEMS; i++) strcpy(item_names[i], "Ресурс");
        return;
    }
    int id; char name[NAME_LEN];
    while (fscanf(f, "%d %31[^\n]", &id, name) == 2) {
        name[strcspn(name, "\r\n")] = '\0';
        if (id >= 0 && id < MAX_ITEMS) strcpy(item_names[id], name);
    }
    fclose(f);
}

void save_diary(const char* farmer_name, int day, int hour, int inv[], int inv_size, char item_names[MAX_ITEMS][NAME_LEN], int depth, int resources, int monsters) {
    FILE *f = fopen("diary.txt", "a");
    if (!f) { printf("Ошибка открытия diary.txt!\n"); return; }
    
    fprintf(f, "\n=== Отчет о походе ===\n");
    fprintf(f, "Фермер: %s | День: %d, Время: %02d:00\n", farmer_name, day, hour);
    fprintf(f, "Поход завершен на этаже: %d\n", depth);
    fprintf(f, "Собрано ресурсов: %d | Побеждено монстров: %d\n", resources, monsters);
    fprintf(f, "Инвентарь:\n");
    for (int i = 0; i < inv_size; i++) {
        fprintf(f, "  Слот %d: [%d] - %s\n", i, inv[i], item_names[inv[i]]);
    }
    fclose(f);
    printf("Отчет о походе сохранен в diary.txt\n");
}

void parse_config() {
    FILE *fin = fopen("input.txt", "r");
    if (fin == NULL) { printf("Ошибка: файл input.txt не найден!\n"); return; }
    FILE *fout = fopen("output.txt", "w");
    if (fout == NULL) { printf("Ошибка: не удалось создать output.txt\n"); fclose(fin); return; }
    
    char line[STR_LEN];
    int ok_count = 0, skip_count = 0;
    
    printf("\n--- Разбор конфига ---\n");
    while (fgets(line, STR_LEN, fin) != NULL) {
        int len = strlen(line);
        if (len > 0 && line[len-1] == '\n') { line[len-1] = '\0'; len--; }
        
        if (len == 0 || line[0] == '#') { skip_count++; continue; }
        
        int eq_pos = -1;
        for (int i = 0; i < len; i++) {
            if (line[i] == '=') { eq_pos = i; break; }
        }
        
        if (eq_pos == -1 || eq_pos == 0 || eq_pos == len - 1) { skip_count++; continue; }
        
        line[eq_pos] = '\0'; 
        printf("Параметр: [%s] | Значение: [%s]\n", line, &line[eq_pos + 1]);
        fprintf(fout, "Параметр: [%s] | Значение: [%s]\n", line, &line[eq_pos + 1]);
        ok_count++;
    }
    printf("\nСчитано настроек: %d\nПропущено строк: %d\n", ok_count, skip_count);
    fprintf(fout, "\nСчитано настроек: %d\nПропущено строк: %d\n", ok_count, skip_count);
    
    fclose(fin); fclose(fout);
    printf("Результат сохранен в output.txt\n");
}

void time_menu(int* current_day, int* current_time, int* hp, int* max_hp, int* stamina, int* max_stamina) {
    int choice;
    printf("\n--- Время: День %d, %02d:00 ---\n", *current_day, *current_time);
    printf("1. Подождать (пропустить часы)\n2. Лечь спать (до утра)\n3. Назад\nВыбор: ");
    choice = getValidatedInput();

    if (choice == 1) {
        printf("Сколько часов ждать (1-8)? ");
        int hrs = getValidatedInput();
        if (hrs < 1 || hrs > 8) { printf("Неверно.\n"); return; }
        
        int temp_h = *current_time;
        int temp_d = *current_day;
        int crossed_night = 0;
        
        for (int i = 0; i < hrs; i++) {
            temp_h++;
            if (temp_h >= HOURS_PER_DAY) { temp_h = 0; temp_d++; }
            if (temp_h == 2) crossed_night = 1; // запрет бегать после двух
        }
        
        if (crossed_night) {
             printf("Нельзя бодрствовать после 02:00 ночи! Фермер должен спать.\n");
             return;
        }
        *current_time = temp_h;
        *current_day = temp_d;
        printf("Вы прождали %d часов.\n", hrs);
    } 
    else if (choice == 2) {
        (*current_day)++;
        *current_time = 8;
        *hp = *max_hp;
        *stamina = *max_stamina;
        printf("Вы выспались. HP и выносливость восстановлены.\n");
    }
}
