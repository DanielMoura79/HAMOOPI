#ifndef SELECT_H
#define SELECT_H

#include "../../src/core/combat/match_settings.h"

/* Returns false after closing options so the caller can reopen fighter selection. */
bool select_run(char *name_a, char *name_b, u16 *picked_a, u16 *picked_b, u16 *stage, MatchSettings *settings);

#endif
