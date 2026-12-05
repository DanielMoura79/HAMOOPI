#include "ryu_moves.h"
#include "ryu.h"

static const u8 ryu_100_time[] = { 4, 4, 4, 4, 4, 4 };
static const u8 ryu_101_time[] = { 2, 3, 3 };
static const u8 ryu_200_time[] = { 255 };
static const u8 ryu_201_time[] = { 3, 3, 2 };
static const u8 ryu_300_time[] = { 6, 6, 4, 6, 255, 255 };
static const u8 ryu_310_time[] = { 15, 3, 3, 3, 3, 99 };
static const u8 ryu_320_time[] = { 13, 5, 3, 3, 3, 5, 99 };
static const u8 ryu_410_time[] = { 4, 4, 4, 4, 4, 4 };
static const u8 ryu_420_time[] = { 4, 4, 4, 4, 4, 4 };
static const u8 ryu_501_time[] = { 4, 8 };
static const u8 ryu_504_time[] = { 10 };
static const u8 ryu_507_time[] = { 5, 7, 255 };
static const u8 ryu_550_time[] = { 5, 7, 255 };
static const u8 ryu_551_time[] = { 4, 4 };
static const u8 ryu_552_time[] = { 5, 4, 5, 5, 4 };
static const u8 ryu_570_time[] = { 6 };
static const u8 ryu_601_time[] = { 2, 2 };
static const u8 ryu_602_time[] = { 2, 2 };
static const u8 ryu_603_time[] = { 4 };
static const u8 ryu_604_time[] = { 4 };
static const u8 ryu_605_time[] = { 4 };
static const u8 ryu_606_time[] = { 6 };
static const u8 ryu_607_time[] = { 2, 2, 2 };
static const u8 ryu_608_time[] = { 2, 2, 2 };

const RyuMove ryu_moves[] = {
    { 100, 6, 30, 93, 64, 0, 0, 0, ryu_100_time, &ryu_100 },
    { 101, 3, 28, 91, 96, 0, 0, 0, ryu_101_time, &ryu_101 },
    { 200, 1, 30, 61, 64, 0, 0, 0, ryu_200_time, &ryu_200 },
    { 201, 3, 30, 61, 96, 0, 0, 0, ryu_201_time, &ryu_201 },
    { 300, 6, 31, 110, 64, 0, -120, 6, ryu_300_time, &ryu_300 },
    { 310, 6, 60, 107, 128, -3, -120, 6, ryu_310_time, &ryu_310 },
    { 320, 7, 60, 110, 128, 3, -120, 6, ryu_320_time, &ryu_320 },
    { 410, 6, 32, 92, 64, -2, 0, 0, ryu_410_time, &ryu_410 },
    { 420, 6, 35, 92, 72, 2, 0, 0, ryu_420_time, &ryu_420 },
    { 501, 2, 39, 90, 72, 0, 0, 0, ryu_501_time, &ryu_501 },
    { 504, 1, 35, 66, 72, 0, 0, 0, ryu_504_time, &ryu_504 },
    { 507, 3, 58, 108, 128, 0, 0, 0, ryu_507_time, &ryu_507 },
    { 550, 3, 58, 108, 128, 0, 0, 0, ryu_550_time, &ryu_550 },
    { 551, 2, 56, 48, 128, 0, 0, 0, ryu_551_time, &ryu_551 },
    { 552, 5, 47, 116, 96, 0, 0, 0, ryu_552_time, &ryu_552 },
    { 570, 1, 62, 31, 128, 0, 0, 0, ryu_570_time, &ryu_570 },
    { 601, 2, 32, 84, 64, 0, 0, 0, ryu_601_time, &ryu_601 },
    { 602, 2, 32, 84, 64, 0, 0, 0, ryu_602_time, &ryu_602 },
    { 603, 1, 28, 85, 56, 0, 0, 0, ryu_603_time, &ryu_603 },
    { 604, 1, 28, 85, 56, 0, 0, 0, ryu_604_time, &ryu_604 },
    { 605, 1, 28, 85, 56, 0, 0, 0, ryu_605_time, &ryu_605 },
    { 606, 1, 28, 85, 56, 0, 0, 0, ryu_606_time, &ryu_606 },
    { 607, 3, 29, 98, 64, 0, 0, 0, ryu_607_time, &ryu_607 },
    { 608, 3, 28, 61, 56, 0, 0, 0, ryu_608_time, &ryu_608 },
};
const u16 ryu_move_count = sizeof ryu_moves / sizeof ryu_moves[0];
