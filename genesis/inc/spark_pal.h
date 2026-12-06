#ifndef SPARK_PAL_H
#define SPARK_PAL_H

/* Palette 0 slots 0, 1, 2 and 15 stay transparent, the bars, and the font. */
#define SPARK_COLOR_BASE 3
static const u32 spark_rgb[] = { 0xFF3333, 0xFF6644, 0xFFAA99, 0xFFDDBB, 0xFF8866, 0xFFFF99, 0xFFFFCC, 0xFFFFFF, 0xFFDD66 };
#define SPARK_RGB_COUNT (sizeof spark_rgb / sizeof spark_rgb[0])

#endif
