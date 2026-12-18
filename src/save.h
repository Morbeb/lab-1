#ifndef SAVE_H
#define SAVE_H

#include "player.h"

#define SAVE_FILE "save.txt"

int save_profile(const Player *player, int day, int hour);
int load_profile(const char *filename, Player **player, int *day, int *hour);

#endif // SAVE_H
