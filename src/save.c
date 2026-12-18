#include "save.h"
#include <stdlib.h>
#include <errno.h>
#include <limits.h>
#ifdef _WIN32
#include <windows.h>
#endif

#define SAVE_HEADER "FARM 1"
#define SAVE_END "END"
#define HOURS_PER_DAY 24
#define MAX_SAVED_VALUE (INT_MAX / 2)

static int read_line(FILE *file, char *line, size_t capacity) {
    size_t length = 0;
    int ch;
    while ((ch = fgetc(file)) != EOF && ch != '\n') {
        if (ch == '\0' || length + 1 >= capacity) {
            return 0;
        }
        line[length++] = (char)ch;
    }
    if (length > 0 && line[length - 1] == '\r') {
        length--;
    }
    line[length] = '\0';
    return length > 0 && !ferror(file);
}

static int read_numbers(FILE *file, int *values, int count) {
    char line[MAX_LINE_LEN];
    if (!read_line(file, line, sizeof(line))) {
        return 0;
    }
    char *cursor = line;
    for (int i = 0; i < count; i++) {
        char *end;
        errno = 0;
        long value = strtol(cursor, &end, 10);
        if (end == cursor || errno == ERANGE || value < 0 || value > MAX_SAVED_VALUE) {
            return 0;
        }
        if (i < count - 1 && *end != ' ') {
            return 0;
        }
        values[i] = (int)value;
        cursor = end;
    }
    return *cursor == '\0';
}

static int read_profile(FILE *file, Player *saved, int *day, int *hour) {
    char line[MAX_LINE_LEN];
    if (!read_line(file, line, sizeof(line)) || strcmp(line, SAVE_HEADER) != 0 ||
        !read_line(file, line, sizeof(line)) || strlen(line) >= sizeof(saved->name) ||
        strchr(line, '\r') != NULL) {
        return 0;
    }
    strcpy(saved->name, line);

    int world[3], health[5], combat[4], counts[5], records[4];
    if (!read_numbers(file, world, 3) || !read_numbers(file, health, 5) ||
        !read_numbers(file, combat, 4) || !read_numbers(file, saved->inventory, INVENTORY_SIZE) ||
        !read_numbers(file, counts, 5) || !read_numbers(file, records, 4) ||
        !read_line(file, line, sizeof(line)) || strcmp(line, SAVE_END) != 0 ||
        fgetc(file) != EOF || ferror(file)) {
        return 0;
    }
    if (world[0] == 0 || world[1] >= HOURS_PER_DAY ||
        world[2] < PROF_FARMER || world[2] > PROF_SCOUT) {
        return 0;
    }
    for (int i = 0; i < INVENTORY_SIZE; i++) {
        if (saved->inventory[i] >= MAX_ITEMS) {
            return 0;
        }
    }
    saved->profession = (Profession)world[2];
    saved->hp = health[0];
    saved->max_hp = health[1];
    saved->stamina = health[2];
    saved->max_stamina = health[3];
    saved->gold = health[4];
    saved->attack = combat[0];
    saved->defense = combat[1];
    saved->level = combat[2];
    saved->exp = combat[3];
    if (saved->hp == 0 || saved->hp > saved->max_hp ||
        saved->stamina == 0 || saved->stamina > saved->max_stamina ||
        saved->attack == 0 || saved->level == 0 || saved->level >= INT_MAX / EXP_PER_LEVEL ||
        saved->exp >= get_level_exp(saved)) {
        return 0;
    }
    saved->stats = (Stats){
        .steps = counts[0], .resources = counts[1], .heals = counts[2],
        .monsters = counts[3], .max_floor = counts[4],
        .max_damage_dealt = records[0], .max_damage_taken = records[1],
        .best_floor_seconds = records[2], .total_seconds = records[3]
    };
    *day = world[0];
    *hour = world[1];
    return 1;
}

int load_profile(const char *filename, Player **player, int *day, int *hour) {
    FILE *file = fopen(filename, "rb");
    if (file == NULL) {
        printf("Не удалось открыть сохранение %s.\n", filename);
        return 0;
    }
    Player saved = {0};
    int saved_day, saved_hour;
    int valid = read_profile(file, &saved, &saved_day, &saved_hour);
    if (fclose(file) != 0 || !valid) {
        printf("Файл сохранения %s повреждён.\n", filename);
        return 0;
    }
    Player *loaded = malloc(sizeof(Player));
    if (loaded == NULL) {
        printf("Ошибка выделения памяти для персонажа!\n");
        return 0;
    }
    *loaded = saved;
    free_player(player);
    loaded->session_start = time(NULL);
    *player = loaded;
    *day = saved_day;
    *hour = saved_hour;
    printf("Персонаж %s загружен из %s.\n", loaded->name, filename);
    return 1;
}

static int write_profile(FILE *file, const Player *player, int day, int hour) {
    const Stats *stats = &player->stats;
    fprintf(file, "%s\n%s\n", SAVE_HEADER, player->name);
    fprintf(file, "%d %d %d\n", day, hour, player->profession);
    fprintf(file, "%d %d %d %d %d\n", player->hp, player->max_hp,
            player->stamina, player->max_stamina, player->gold);
    fprintf(file, "%d %d %d %d\n", player->attack, player->defense, player->level, player->exp);

    for (int i = 0; i < INVENTORY_SIZE; i++) {
        fprintf(file, "%d%c", player->inventory[i], i == INVENTORY_SIZE - 1 ? '\n' : ' ');
    }
    fprintf(file, "%d %d %d %d %d\n", stats->steps, stats->resources,
            stats->heals, stats->monsters, stats->max_floor);
    fprintf(file, "%d %d %lld %lld\n", stats->max_damage_dealt, stats->max_damage_taken,
            stats->best_floor_seconds, get_play_time(player));
    fprintf(file, "%s\n", SAVE_END);
    return !ferror(file);
}

static int replace_file(const char *temp, const char *target) {
#ifdef _WIN32
    return MoveFileExA(temp, target, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) != 0;
#else
    return rename(temp, target) == 0;
#endif
}

static int copy_profile(const char *source, const char *target, const char *temp, int restoring) {
    FILE *input = fopen(source, "rb");
    if (input == NULL) {
        return !restoring && errno == ENOENT;
    }
    if (restoring) {
        Player saved = {0};
        int day, hour;
        if (!read_profile(input, &saved, &day, &hour) || fseek(input, 0, SEEK_SET) != 0) {
            fclose(input);
            return 0;
        }
    }

    FILE *output = fopen(temp, "wbx");
    if (output == NULL) {
        fclose(input);
        return 0;
    }
    char buffer[MAX_LINE_LEN];
    size_t bytes;
    while ((bytes = fread(buffer, 1, sizeof(buffer), input)) > 0) {
        if (fwrite(buffer, 1, bytes, output) != bytes) {
            break;
        }
    }
    int copied = bytes == 0 && !ferror(input);
    fclose(input);
    if (fclose(output) != 0 || !copied || !replace_file(temp, target)) {
        remove(temp);
        return 0;
    }
    return 1;
}

int restore_profile(void) {
    return copy_profile(BACKUP_FILE, SAVE_FILE, SAVE_FILE ".tmp", 1);
}

static int save_to_file(const Player *player, int day, int hour, int automatic) {
    const char *target = automatic ? AUTOSAVE_FILE : SAVE_FILE;
    const char *temp = automatic ? AUTOSAVE_FILE ".tmp" : SAVE_FILE ".tmp";
    FILE *file = fopen(temp, "wbx");
    if (file == NULL) {
        return 0;
    }
    int written = write_profile(file, player, day, hour);
    if (fclose(file) != 0 || !written) {
        remove(temp);
        return 0;
    }
    if (!automatic && !copy_profile(SAVE_FILE, BACKUP_FILE, BACKUP_FILE ".tmp", 0)) {
        printf("Не удалось создать резервную копию %s.\n", BACKUP_FILE);
        remove(temp);
        return 0;
    }
    if (!replace_file(temp, target)) {
        remove(temp);
        return 0;
    }
    return 1;
}

int save_profile(const Player *player, int day, int hour) {
    return save_to_file(player, day, hour, 0);
}

void autosave_profile(const Player *player, int day, int hour) {
    if (save_to_file(player, day, hour, 1)) {
        printf("Автосохранение: %s\n", AUTOSAVE_FILE);
    } else {
        printf("Ошибка автосохранения в %s!\n", AUTOSAVE_FILE);
    }
}
