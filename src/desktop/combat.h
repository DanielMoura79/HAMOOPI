#ifndef HAMOOPI_DESKTOP_COMBAT_H
#define HAMOOPI_DESKTOP_COMBAT_H

#include "../core/combat/combat_read.h"
#include "../core/combat/match_settings.h"

void desktop_combat_start(const MatchSettings *settings);
FightU8 desktop_combat_step(void);
void desktop_combat_adjust_gauges(int player, int delta);
void desktop_combat_read_frame_data(int player, FightFrameData *out);
int desktop_combat_read_box(int player, FightBoxKind kind, int index, ChBox *out);
int desktop_combat_result(void);
RoundOutcome desktop_round_outcome(void);
void desktop_combat_leave(void);

#endif
