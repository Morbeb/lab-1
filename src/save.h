#ifndef SAVE_H
#define SAVE_H

#include "player.h"

#define SAVE_FILE "save.txt"
#define BACKUP_FILE "save.bak"
#define AUTOSAVE_FILE "autosave.txt"

int save_profile(const Player *player, int day, int hour);
int load_profile(const char *filename, Player **player, int *day, int *hour);
void autosave_profile(const Player *player, int day, int hour);
int restore_profile(void);

#endif // SAVE_H
