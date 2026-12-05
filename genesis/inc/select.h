#ifndef SELECT_H
#define SELECT_H

/* Copies the chosen display names and the roster slots. Each name buffer holds 16 bytes. */
void select_run(char *name_a, char *name_b, u16 *picked_a, u16 *picked_b);

#endif
