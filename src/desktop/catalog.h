#ifndef HAMOOPI_DESKTOP_CATALOG_H
#define HAMOOPI_DESKTOP_CATALOG_H

#include "../core/combat/match_settings.h"

int desktop_catalog_load(void);
/* Slots are 1-based, matching the selection screens. */
const char *desktop_catalog_folder(int stage, int slot);
const char *desktop_catalog_name(int stage, const char *folder);
const MatchSettings *desktop_catalog_match_defaults(void);

#endif
