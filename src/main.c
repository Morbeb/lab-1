#include <stdio.h>
#include <ctype.h>
#include <string.h>
#include <stdlib.h>
#include <time.h>
#ifdef _WIN32
#include <windows.h>
#else
#include <unistd.h>
#endif
#include "utils.h"
#include "player.h"
#include "map.h"
#include "save.h"

#define BASE_FLOOR_REWARD 15
#define FLOOR_STAMINA_COST 5
#define ACTION_STAMINA_COST 2
#define RESOURCE_EXP 5
#define MONSTER_EXP 10
#define LAST_MENU_NUMBER 11

void print_menu(const Player *player) {
    printf("\n========================================\n");
    if (player != NULL) {
        printf("    ХОЗЯЙСТВО: %s [%s]\n", player->name, get_profession_name(player->profession));
    } else {
        printf("    ХОЗЯЙСТВО: Персонаж не создан\n");
    }
    printf("========================================\n");
    printf("[0] Выход\n");
    printf("[1] Создать / пересоздать персонажа\n");
    printf("[2] Карточка персонажа\n");
    printf("[3] Режим дня и управление временем\n");
    printf("[4] Посмотреть инвентарь\n");
    printf("[5] Положить предмет в слот\n");
    printf("[6] Выбросить предмет\n");
    printf("[7] Задание лаб 1 (Устранение дубликатов)\n");
    printf("[8] Поиск предмета по названию\n");
    printf("[9] Записать состояние в дневник (diary.txt)\n");
    printf("[10] Распаковать карту участка (output.txt)\n");
    printf("[11] Отправиться в приключение (Башня)\n");
    printf("[S] Сохранить персонажа\n");
    printf("[L] Загрузить персонажа\n");
    printf("[P] Показать статистику\n");
    printf("----------------------------------------\n");
    printf("Выберите пункт меню: ");
}

static int read_menu_choice(void) {
    char line[MAX_LINE_LEN];
    if (fgets(line, sizeof(line), stdin) == NULL) {
        return EOF;
    }
    if (strchr(line, '\n') == NULL && !feof(stdin)) {
        clear_input_buffer();
        return '?';
    }
    char *start = line + strspn(line, " \t");
    size_t length = strcspn(start, " \t\r\n");
    if (length == 0 || start[length + strspn(start + length, " \t\r\n")] != '\0') {
        return '?';
    }
    start[length] = '\0';
    if (length == 1 && isalpha((unsigned char)*start)) {
        return toupper((unsigned char)*start);
    }
    char *end;
    long choice = strtol(start, &end, 10);
    if (*end != '\0' || choice < 0 || choice > LAST_MENU_NUMBER) {
        return '?';
    }
    return (int)choice;
}

int check_player_exists(const Player *player) {
    if (player == NULL) {
        printf("\n----------------------------------------\n");
        printf("Ошибка: персонаж ещё не создан! Выберите пункт [1] в меню.\n");
        printf("----------------------------------------\n");
        return 0;
    }
    return 1;
}

void print_inventory(const int inventory[], int size, const char item_names[MAX_ITEMS][MAX_NAME_LEN]) {
    printf("\n----------------------------------------\n");
    for (int i = 0; i < size; i++) {
        if (inventory[i] == 0) {
            printf("Слот %d: [0]\n", i);
        } else {
            printf("Слот %d: [%d] (%s)\n", i, inventory[i], get_item_name(inventory[i], item_names));
        }
    }
    printf("----------------------------------------\n");
}

void handle_put_item(int inventory[], int size, const char item_names[MAX_ITEMS][MAX_NAME_LEN]) {
    int slot;
    int item_id;

    printf("Введите индекс слота (от 0 до %d): ", size - 1);
    if (read_number(&slot) != 1) {
        printf("\n----------------------------------------\n");
        printf("Ошибка: введено не число!\n");
        printf("----------------------------------------\n");
        return;
    }

    if (slot < 0 || slot >= size) {
        printf("\n----------------------------------------\n");
        printf("Ошибка: индекс выходит за границы массива (0..%d)!\n", size - 1);
        printf("----------------------------------------\n");
        return;
    }

    printf("Введите ID предмета (от 0 до 9): ");
    if (read_number(&item_id) != 1) {
        printf("\n----------------------------------------\n");
        printf("Ошибка: введено не число!\n");
        printf("----------------------------------------\n");
        return;
    }

    if (item_id < 0 || item_id > 9) {
        printf("\n----------------------------------------\n");
        printf("Ошибка: ID предмета должен быть от 0 до 9!\n");
        printf("----------------------------------------\n");
        return;
    }

    inventory[slot] = item_id;
    printf("\n----------------------------------------\n");
    printf("В слот %d помещен предмет [%d] (%s).\n", slot, item_id, get_item_name(item_id, item_names));
    printf("----------------------------------------\n");
}

void handle_clear_slot(int inventory[], int size) {
    int slot;
    printf("Введите индекс слота для очистки (от 0 до %d): ", size - 1);
    if (read_number(&slot) != 1) {
        printf("\n----------------------------------------\n");
        printf("Ошибка: введено не число!\n");
        printf("----------------------------------------\n");
        return;
    }

    if (slot < 0 || slot >= size) {
        printf("\n----------------------------------------\n");
        printf("Ошибка: индекс выходит за границы массива (0..%d)!\n", size - 1);
        printf("----------------------------------------\n");
        return;
    }

    inventory[slot] = 0;
    printf("\n----------------------------------------\n");
    printf("Слот %d очищен.\n", slot);
    printf("----------------------------------------\n");
}

int eliminate_duplicates(int inventory[], int size) {
    int duplicates_removed = 0;
    for (int i = 0; i < size; i++) {
        if (inventory[i] != 0) {
            for (int j = i + 1; j < size; j++) {
                if (inventory[j] == inventory[i]) {
                    inventory[j] = 0;
                    duplicates_removed++;
                }
            }
        }
    }
    return duplicates_removed;
}

void handle_duplicates(int inventory[], int size, const char item_names[MAX_ITEMS][MAX_NAME_LEN]) {
    printf("\n----------------------------------------\n");
    printf("Инвентарь ДО устранения дубликатов:\n");
    for (int i = 0; i < size; i++) {
        if (inventory[i] == 0) {
            printf("Слот %d: [0]\n", i);
        } else {
            printf("Слот %d: [%d] (%s)\n", i, inventory[i], get_item_name(inventory[i], item_names));
        }
    }

    int removed = eliminate_duplicates(inventory, size);

    printf("\nИнвентарь ПОСЛЕ устранения дубликатов:\n");
    for (int i = 0; i < size; i++) {
        if (inventory[i] == 0) {
            printf("Слот %d: [0]\n", i);
        } else {
            printf("Слот %d: [%d] (%s)\n", i, inventory[i], get_item_name(inventory[i], item_names));
        }
    }

    if (removed > 0) {
        printf("\nДубликаты успешно устранены! Очищено слотов: %d\n", removed);
    } else {
        printf("\nДубликатов не обнаружено.\n");
    }
    printf("----------------------------------------\n");
}

void handle_search_item(const int inventory[], int size, const char item_names[MAX_ITEMS][MAX_NAME_LEN]) {
    char search_name[MAX_NAME_LEN];
    printf("Введите название предмета для поиска: ");
    if (fgets(search_name, MAX_NAME_LEN, stdin) == NULL) {
        return;
    }
    size_t len = strlen(search_name);
    if (len > 0 && search_name[len - 1] == '\n') {
        search_name[len - 1] = '\0';
    } else {
        clear_input_buffer();
    }

    if (strlen(search_name) == 0) {
        printf("\n----------------------------------------\n");
        printf("Ошибка: пустое название!\n");
        printf("----------------------------------------\n");
        return;
    }

    int item_id = find_item_by_name(item_names, MAX_ITEMS, search_name);
    if (item_id == -1) {
        printf("\n----------------------------------------\n");
        printf("Предмет \"%s\" не найден в каталоге!\n", search_name);
        printf("----------------------------------------\n");
        return;
    }

    printf("\n----------------------------------------\n");
    printf("Результаты поиска для \"%s\" (ID: %d):\n", search_name, item_id);
    int found_count = 0;
    for (int i = 0; i < size; i++) {
        if (inventory[i] == item_id) {
            printf("Слот %d: [%d] (%s)\n", i, inventory[i], get_item_name(inventory[i], item_names));
            found_count++;
        }
    }

    if (found_count == 0) {
        printf("Предмет отсутствует в инвентаре.\n");
    } else {
        printf("Всего найдено в инвентаре: %d шт.\n", found_count);
    }
    printf("----------------------------------------\n");
}

typedef struct Adventure {
    Map *map;
    Player *player;
    int *day;
    int *hour;
    int x;
    int y;
    int resources;
    int monsters;
    time_t floor_start;
    const char (*item_names)[MAX_NAME_LEN];
    char event[MAX_LINE_LEN];
} Adventure;

static int is_night(int hour) {
    return hour >= 2 && hour < 8;
}

static Map* create_adventure_floor(int floor) {
    int width = MIN_TOWER_SIZE + rand() % (MAX_TOWER_SIZE - MIN_TOWER_SIZE + 1);
    int height = MIN_TOWER_SIZE + rand() % (MAX_TOWER_SIZE - MIN_TOWER_SIZE + 1);
    Map *map = create_map(width, height, floor);

    if (map != NULL && !generate_tower_floor(map)) {
        free_map(&map);
    }
    return map;
}

static void record_adventure(const Adventure *adventure, const char *outcome) {
    if (!save_adventure_entry(adventure->player->name, *adventure->day, adventure->map->current_floor,
                              adventure->resources, adventure->monsters, outcome)) {
        printf("Ошибка: не удалось записать отчёт в diary.txt!\n");
    }
}

static void evacuate_player(Adventure *adventure) {
    Player *player = adventure->player;
    int fee = player->gold / 2;
    player->gold -= fee;
    record_adventure(adventure, "Экстренная эвакуация");
    sleep_to_morning(adventure->day, adventure->hour);
    player->hp = player->max_hp;
    player->stamina = player->max_stamina;
    printf("%s\nСпасатели забрали %d монет. Вы проснулись дома (день %d, 08:00).\n",
           adventure->event, fee, *adventure->day);
}

static int read_adventure_command(void) {
    printf("Управление: [W] вверх, [A] влево, [S] вниз, [D] вправо, [Q] домой\n");
    printf("Ваш ход: ");

    int command;
    do {
        command = getchar();
    } while (command == '\n' || command == '\r' || command == ' ' || command == '\t');

    if (command == EOF) {
        return EOF;
    }
    int extra;
    while ((extra = getchar()) != '\n' && extra != EOF) {
        if (!isspace(extra)) {
            command = '?';
        }
    }

    return tolower(command);
}

static void enter_floor(Adventure *adventure) {
    adventure->floor_start = time(NULL);
    Map *map = adventure->map;
    adventure->x = map->start_x;
    adventure->y = map->start_y;
    if (map->current_floor > adventure->player->stats.max_floor) {
        adventure->player->stats.max_floor = map->current_floor;
    }
}

static int ascend_tower(Adventure *adventure) {
    Player *player = adventure->player;
    int floor = adventure->map->current_floor;
    int reward = BASE_FLOOR_REWARD * floor;
    player->gold += reward;
    player->stamina -= FLOOR_STAMINA_COST;
    wait_hours(adventure->day, adventure->hour, 1);

    if (player->stamina <= 0 || is_night(*adventure->hour)) {
        snprintf(adventure->event, sizeof(adventure->event), "%s",
                 player->stamina <= 0 ? "ОБМОРОК! Не хватило сил на подъём." : "ОБМОРОК! Наступила глубокая ночь.");
        evacuate_player(adventure);
        return 0;
    }

    long long elapsed = (long long)difftime(time(NULL), adventure->floor_start);
    if (elapsed < 0) {
        elapsed = 0;
    }
    free_map(&adventure->map);
    adventure->map = create_adventure_floor(floor + 1);
    if (adventure->map == NULL) {
        printf("Ошибка выделения памяти для этажа %d!\n", floor + 1);
        return 0;
    }

    if (player->stats.max_floor < 2 || elapsed < player->stats.best_floor_seconds) {
        player->stats.best_floor_seconds = elapsed;
    }
    enter_floor(adventure);
    snprintf(adventure->event, sizeof(adventure->event),
             "Этаж пройден за %lld сек. Подъём на этаж %d: +%d золота, -%d выносливости, +1 час.",
             elapsed, floor + 1, reward, FLOOR_STAMINA_COST);
    return 1;
}

static int check_adventure_player(Adventure *adventure) {
    if (adventure->player->stamina > 0 && adventure->player->hp > 0) {
        return 1;
    }
    printf("%s\n", adventure->event);
    snprintf(adventure->event, sizeof(adventure->event), "%s",
             adventure->player->hp <= 0 ? "ОБМОРОК! Здоровье упало до нуля." : "ОБМОРОК! Выносливость упала до нуля.");
    evacuate_player(adventure);
    return 0;
}

static int interact_with_entity(Adventure *adventure, Entity *entity) {
    Player *player = adventure->player;
    player->stamina -= ACTION_STAMINA_COST;
    int exp = 0;
    if (entity->type == ENT_HEAL) {
        if (player->stamina <= 0) {
            snprintf(adventure->event, sizeof(adventure->event), "Не хватило сил подобрать аптечку.");
            return check_adventure_player(adventure);
        }
        adventure->x = entity->x;
        adventure->y = entity->y;
        collect_heal(adventure->map, entity, player, adventure->event);
        player->stats.steps++;
        player->stats.heals++;
    } else if (entity->type == ENT_MONSTER) {
        int defeated = fight_monster(adventure->map, entity, player, adventure->item_names, adventure->event);
        adventure->monsters += defeated;
        player->stats.monsters += defeated;
        exp = defeated * MONSTER_EXP;
    } else {
        int gathered = gather_resource(adventure->map, entity, player, adventure->item_names, adventure->event);
        adventure->resources += gathered;
        player->stats.resources += gathered;
        exp = gathered * RESOURCE_EXP;
    }

    int can_continue = check_adventure_player(adventure);
    if (exp > 0) {
        int level_up = add_player_exp(player, exp);
        char progress[MAX_LINE_LEN];
        if (level_up) {
            snprintf(progress, sizeof(progress), " +%d опыта. Уровень %d! Силы восстановлены.", exp, player->level);
        } else {
            snprintf(progress, sizeof(progress), " +%d опыта.", exp);
        }
        if (can_continue) {
            size_t length = strlen(adventure->event);
            snprintf(adventure->event + length, sizeof(adventure->event) - length, "%s", progress);
        } else {
            printf("%s\n", progress);
        }
    }
    return can_continue;
}

static int update_adventure(Adventure *adventure, int command) {
    Map *map = adventure->map;
    Player *player = adventure->player;
    int x = adventure->x;
    int y = adventure->y;

    switch (command) {
        case EOF:
            return 0;
        case 'q':
            if (x == map->start_x && y == map->start_y) {
                printf("Вы возвращаетесь на ферму! Этаж: %d. Золото: %d.\n", map->current_floor, player->gold);
                record_adventure(adventure, "Возвращение на ферму");
                return 0;
            }
            snprintf(adventure->event, sizeof(adventure->event), "Выход возможен только с лестницы вниз (D).");
            return 1;
        case 'w':
            y--;
            break;
        case 's':
            y++;
            break;
        case 'a':
            x--;
            break;
        case 'd':
            x++;
            break;
        default:
            snprintf(adventure->event, sizeof(adventure->event), "Неизвестная команда! Используйте W, A, S, D или Q.");
            return 1;
    }

    if (!is_valid_coord(map, x, y) || map->grid[y][x] == '#') {
        snprintf(adventure->event, sizeof(adventure->event), "Там каменная стена! Прохода нет.");
        return 1;
    }

    char cell = map->grid[y][x];
    Entity *entity = find_entity(map, x, y);
    if (entity != NULL) {
        return interact_with_entity(adventure, entity);
    }

    int stamina_cost = player->profession == PROF_SCOUT && rand() % 2 == 0 ? 0 : 1;
    player->stamina -= stamina_cost;
    snprintf(adventure->event, sizeof(adventure->event), "Вы сделали шаг.");
    if (!check_adventure_player(adventure)) {
        return 0;
    }

    adventure->x = x;
    adventure->y = y;
    player->stats.steps++;
    if (cell == 'U') {
        return ascend_tower(adventure);
    }
    if (cell == '^') {
        trigger_rune_trap(map, &adventure->x, &adventure->y);
        snprintf(adventure->event, sizeof(adventure->event), "Руна перенесла вас в другое место этажа!");
    } else if (cell == 'D') {
        snprintf(adventure->event, sizeof(adventure->event), "Вы на лестнице вниз. Нажмите Q, чтобы выйти.");
    } else {
        snprintf(adventure->event, sizeof(adventure->event), "%s",
                 stamina_cost == 0 ? "Пассивный бонус Разведчика: шаг не отнял сил." : "Вы сделали шаг.");
    }
    return 1;
}

static void clear_adventure_screen(void) {
#ifdef _WIN32
    HANDLE output = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD mode;
    if (GetConsoleMode(output, &mode) &&
        SetConsoleMode(output, mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING)) {
        printf("\033[2J\033[H");
        fflush(stdout);
        SetConsoleMode(output, mode);
    }
#else
    if (isatty(STDOUT_FILENO)) {
        printf("\033[2J\033[H");
    }
#endif
}

static void render_adventure(const Adventure *adventure) {
    const Player *player = adventure->player;
    clear_adventure_screen();
    print_map(adventure->map, adventure->x, adventure->y);
    printf("\n HP: %d/%d | Выносливость: %d/%d | Золото: %d | Этаж: %d | Время: %02d:00\n",
           player->hp, player->max_hp, player->stamina, player->max_stamina,
           player->gold, adventure->map->current_floor, *adventure->hour);
    printf("Уровень: %d | Опыт: %d/%d\n", player->level, player->exp, get_level_exp(player));
    printf("Последнее событие: %s\n", adventure->event);
}

void handle_adventure(Player *player, int *current_day, int *current_hour,
                      const char item_names[MAX_ITEMS][MAX_NAME_LEN]) {
    if (!check_player_exists(player)) {
        return;
    }
    if (player->stamina <= 0) {
        printf("У вас нет сил для похода! Отдохните и выспитесь.\n");
        return;
    }
    if (is_night(*current_hour)) {
        printf("На часах глубокая ночь (%02d:00)! Ночью походы запрещены.\n", *current_hour);
        return;
    }

    Map *map = create_adventure_floor(1);
    if (map == NULL) {
        printf("Ошибка выделения памяти для этажа башни!\n");
        return;
    }

    Adventure adventure = {
        .map = map, .player = player, .day = current_day, .hour = current_hour,
        .item_names = item_names
    };
    enter_floor(&adventure);
    snprintf(adventure.event, sizeof(adventure.event), "%s (%s) входит в башню.",
             player->name, get_profession_name(player->profession));

    render_adventure(&adventure);
    int command;
    while ((command = read_adventure_command()) != EOF && update_adventure(&adventure, command)) {
        render_adventure(&adventure);
    }
    int returned_home = command != EOF && adventure.map != NULL;
    free_map(&adventure.map);
    if (returned_home) {
        autosave_profile(player, *current_day, *current_hour);
    }
}

int main(int argc, char *argv[]) {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif
    srand((unsigned int)time(NULL));
    Player *player = NULL;
    char item_names[MAX_ITEMS][MAX_NAME_LEN];
    int current_day = 1;
    int current_hour = 8;
    int is_running = 1;
    int choice;

    if (!load_items(item_names)) {
        printf("Предупреждение: файл items.txt не найден! Загружены базовые названия.\n");
    }

    if (argc == 2 && strcmp(argv[1], "--restore") == 0) {
        if (restore_profile()) {
            printf("Сохранение восстановлено из %s.\n", BACKUP_FILE);
            load_profile(SAVE_FILE, &player, &current_day, &current_hour);
        } else {
            printf("Ошибка восстановления. Проверьте файл %s и права на запись.\n", BACKUP_FILE);
        }
    } else if (argc == 2) {
        load_profile(argv[1], &player, &current_day, &current_hour);
    } else if (argc > 2) {
        printf("Использование: %s [файл сохранения | --restore]\n", argv[0]);
    }

    while (is_running) {
        print_menu(player);

        choice = read_menu_choice();
        if (choice == EOF) {
            free_player(&player);
            break;
        }

        switch (choice) {
            case 'S':
                if (check_player_exists(player)) {
                    if (save_profile(player, current_day, current_hour)) {
                        printf("Персонаж сохранён в %s.\n", SAVE_FILE);
                    } else {
                        printf("Ошибка записи в %s!\n", SAVE_FILE);
                    }
                }
                break;
            case 'L':
                load_profile(SAVE_FILE, &player, &current_day, &current_hour);
                break;
            case 'P':
                if (check_player_exists(player)) {
                    print_stats(player);
                }
                break;
            case 0:
                printf("\n----------------------------------------\n");
                printf("Завершение работы программы.\n");
                if (player != NULL) {
                    free_player(&player);
                }
                printf("----------------------------------------\n");
                is_running = 0;
                break;

            case 1:
                player = handle_create_or_recreate_player(player);
                break;

            case 2:
                print_player_card(player, current_day, current_hour, item_names);
                break;

            case 3: {
                int slept = handle_time_menu(&current_day, &current_hour);
                if (slept && player != NULL) {
                    player->hp = player->max_hp;
                    player->stamina = player->max_stamina;
                    autosave_profile(player, current_day, current_hour);
                    printf("\nВы отлично выспались! Здоровье (%d HP) и выносливость (%d) полностью восстановлены.\n", player->hp, player->stamina);
                }
                break;
            }

            case 4:
                if (check_player_exists(player)) {
                    print_inventory(player->inventory, INVENTORY_SIZE, item_names);
                }
                break;

            case 5:
                if (check_player_exists(player)) {
                    handle_put_item(player->inventory, INVENTORY_SIZE, item_names);
                }
                break;

            case 6:
                if (check_player_exists(player)) {
                    handle_clear_slot(player->inventory, INVENTORY_SIZE);
                }
                break;

            case 7:
                if (check_player_exists(player)) {
                    handle_duplicates(player->inventory, INVENTORY_SIZE, item_names);
                }
                break;

            case 8:
                if (check_player_exists(player)) {
                    handle_search_item(player->inventory, INVENTORY_SIZE, item_names);
                }
                break;

            case 9:
                if (check_player_exists(player)) {
                    handle_save_diary(player->name, current_day, current_hour, player->inventory, INVENTORY_SIZE, item_names);
                }
                break;

            case 10:
                handle_unpack_map();
                break;

            case 11:
                handle_adventure(player, &current_day, &current_hour, item_names);
                break;

            default:
                printf("\n----------------------------------------\n");
                printf("Неверный пункт меню!\n");
                printf("----------------------------------------\n");
                break;
        }
    }

    return 0;
}
