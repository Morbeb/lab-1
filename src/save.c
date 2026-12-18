#include "save.h"
#ifdef _WIN32
#include <windows.h>
#endif

#define SAVE_HEADER "FARM 1"
#define SAVE_END "END"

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

int save_profile(const Player *player, int day, int hour) {
    const char *temp = SAVE_FILE ".tmp";
    FILE *file = fopen(temp, "wbx");
    if (file == NULL) {
        return 0;
    }
    int written = write_profile(file, player, day, hour);
    if (fclose(file) != 0 || !written || !replace_file(temp, SAVE_FILE)) {
        remove(temp);
        return 0;
    }
    return 1;
}
