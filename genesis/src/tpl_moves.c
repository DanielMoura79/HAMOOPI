#include "tpl_moves.h"
#include "tpl.h"

static const u8 tpl_100_time[] = { 4, 4, 4, 4, 4, 4 };
static const u8 tpl_101_time[] = { 2, 4, 4 };
static const u8 tpl_102_time[] = { 1, 2, 4, 3, 3 };
static const u8 tpl_103_time[] = { 3, 2, 6, 10, 12 };
static const u8 tpl_104_time[] = { 3, 3, 8, 4, 1 };
static const u8 tpl_105_time[] = { 5, 6, 12, 7 };
static const u8 tpl_106_time[] = { 2, 4, 8, 10, 7 };
static const u8 tpl_151_time[] = { 2, 4, 6 };
static const u8 tpl_152_time[] = { 1, 2, 2, 6, 4, 3, 4 };
static const u8 tpl_154_time[] = { 2, 3, 6, 3, 1 };
static const u8 tpl_155_time[] = { 2, 2, 6, 4, 4 };
static const u8 tpl_156_time[] = { 3, 4, 8, 4, 11, 1 };
static const u8 tpl_200_time[] = { 9 };
static const u8 tpl_201_time[] = { 2, 4, 4 };
static const u8 tpl_202_time[] = { 1, 2, 4, 3, 3 };
static const u8 tpl_203_time[] = { 3, 3, 8, 10, 12 };
static const u8 tpl_204_time[] = { 2, 4, 4 };
static const u8 tpl_205_time[] = { 1, 2, 6, 4, 4 };
static const u8 tpl_206_time[] = { 3, 6, 6, 8, 11 };
static const u8 tpl_300_time[] = { 8, 8, 8, 8, 8, 5 };
static const u8 tpl_301_time[] = { 2, 99 };
static const u8 tpl_302_time[] = { 2, 2, 20, 4, 4, 4, 99 };
static const u8 tpl_303_time[] = { 2, 2, 8, 4, 4, 4, 99 };
static const u8 tpl_304_time[] = { 3, 99 };
static const u8 tpl_305_time[] = { 5, 13, 6, 6, 99 };
static const u8 tpl_306_time[] = { 2, 4, 6, 4, 3, 3, 99 };
static const u8 tpl_310_time[] = { 15, 3, 3, 3, 3, 99 };
static const u8 tpl_320_time[] = { 13, 5, 3, 3, 3, 5, 99 };
static const u8 tpl_321_time[] = { 2, 99 };
static const u8 tpl_322_time[] = { 2, 2, 20, 4, 4, 4, 99 };
static const u8 tpl_323_time[] = { 2, 2, 8, 4, 4, 4, 99 };
static const u8 tpl_324_time[] = { 2, 3, 99 };
static const u8 tpl_325_time[] = { 2, 3, 13, 3, 3, 3, 99 };
static const u8 tpl_326_time[] = { 2, 3, 7, 3, 3, 3, 99 };
static const u8 tpl_410_time[] = { 6, 4, 4, 4, 6, 3 };
static const u8 tpl_420_time[] = { 3, 6, 4, 4, 4, 6 };
static const u8 tpl_501_time[] = { 18, 8 };
static const u8 tpl_502_time[] = { 18, 4, 10 };
static const u8 tpl_503_time[] = { 22, 4, 9 };
static const u8 tpl_504_time[] = { 6 };
static const u8 tpl_505_time[] = { 6, 6 };
static const u8 tpl_506_time[] = { 6, 6, 6 };
static const u8 tpl_507_time[] = { 6, 6, 6, 6, 6, 99 };
static const u8 tpl_511_time[] = { 6 };
static const u8 tpl_512_time[] = { 6, 6 };
static const u8 tpl_513_time[] = { 6, 6, 6, 6 };
static const u8 tpl_550_time[] = { 6, 6, 99 };
static const u8 tpl_551_time[] = { 6, 6 };
static const u8 tpl_552_time[] = { 4, 5, 4, 5, 4 };
static const u8 tpl_570_time[] = { 15, 99 };
static const u8 tpl_601_time[] = { 2, 2 };
static const u8 tpl_602_time[] = { 2, 2 };
static const u8 tpl_603_time[] = { 3 };
static const u8 tpl_604_time[] = { 3 };
static const u8 tpl_605_time[] = { 3 };
static const u8 tpl_606_time[] = { 7 };
static const u8 tpl_607_time[] = { 2, 2, 2 };
static const u8 tpl_608_time[] = { 2, 2, 2 };
static const u8 tpl_611_time[] = { 6, 6, 6, 6, 6, 6, 6, 6 };
static const u8 tpl_616_time[] = { 1 };
static const u8 tpl_700_time[] = { 4, 4, 4, 4, 4, 4, 4 };
static const u8 tpl_710_time[] = { 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4 };
static const u8 tpl_720_time[] = { 4, 4, 4, 4, 4, 4 };

const RyuMove tpl_moves[] = {
    { 100, 6, 25, 93, 64, 0, 0, 0, tpl_100_time, &tpl_100 },
    { 101, 3, 25, 91, 96, 0, 0, 0, tpl_101_time, &tpl_101 },
    { 102, 5, 24, 95, 112, 0, 0, 0, tpl_102_time, &tpl_102 },
    { 103, 5, 24, 95, 112, 0, 0, 0, tpl_103_time, &tpl_103 },
    { 104, 5, 40, 94, 120, 0, 0, 0, tpl_104_time, &tpl_104 },
    { 105, 4, 40, 94, 120, 0, 0, 0, tpl_105_time, &tpl_105 },
    { 106, 5, 50, 94, 120, 0, 0, 0, tpl_106_time, &tpl_106 },
    { 151, 3, 22, 98, 72, 0, 0, 0, tpl_151_time, &tpl_151 },
    { 152, 7, 23, 94, 88, 0, 0, 0, tpl_152_time, &tpl_152 },
    { 154, 5, 22, 96, 96, 0, 0, 0, tpl_154_time, &tpl_154 },
    { 155, 5, 36, 102, 96, 0, 0, 0, tpl_155_time, &tpl_155 },
    { 156, 6, 22, 122, 112, 0, 0, 0, tpl_156_time, &tpl_156 },
    { 200, 1, 26, 83, 64, 0, 0, 0, tpl_200_time, &tpl_200 },
    { 201, 3, 27, 61, 96, 0, 0, 0, tpl_201_time, &tpl_201 },
    { 202, 5, 28, 62, 96, 0, 0, 0, tpl_202_time, &tpl_202 },
    { 203, 5, 27, 126, 80, 0, 0, 0, tpl_203_time, &tpl_203 },
    { 204, 3, 28, 64, 120, 0, 0, 0, tpl_204_time, &tpl_204 },
    { 205, 5, 35, 64, 152, 0, 0, 0, tpl_205_time, &tpl_205 },
    { 206, 5, 41, 60, 128, 0, 0, 0, tpl_206_time, &tpl_206 },
    { 300, 6, 33, 110, 72, 0, -120, 6, tpl_300_time, &tpl_300 },
    { 301, 2, 32, 90, 88, 0, 0, 0, tpl_301_time, &tpl_301 },
    { 302, 7, 34, 109, 88, 0, 0, 0, tpl_302_time, &tpl_302 },
    { 303, 7, 33, 108, 88, 0, 0, 0, tpl_303_time, &tpl_303 },
    { 304, 2, 30, 94, 80, 0, 0, 0, tpl_304_time, &tpl_304 },
    { 305, 5, 30, 110, 80, 0, 0, 0, tpl_305_time, &tpl_305 },
    { 306, 7, 32, 110, 104, 0, 0, 0, tpl_306_time, &tpl_306 },
    { 310, 6, 64, 106, 144, -3, -120, 6, tpl_310_time, &tpl_310 },
    { 320, 7, 70, 109, 144, 3, -120, 6, tpl_320_time, &tpl_320 },
    { 321, 2, 27, 97, 88, 0, 0, 0, tpl_321_time, &tpl_321 },
    { 322, 7, 30, 109, 88, 0, 0, 0, tpl_322_time, &tpl_322 },
    { 323, 7, 32, 109, 88, 0, 0, 0, tpl_323_time, &tpl_323 },
    { 324, 3, 34, 98, 80, 0, 0, 0, tpl_324_time, &tpl_324 },
    { 325, 7, 35, 109, 120, 0, 0, 0, tpl_325_time, &tpl_325 },
    { 326, 7, 36, 109, 120, 0, 0, 0, tpl_326_time, &tpl_326 },
    { 410, 6, 32, 91, 64, -2, 0, 0, tpl_410_time, &tpl_410 },
    { 420, 6, 31, 92, 72, 2, 0, 0, tpl_420_time, &tpl_420 },
    { 501, 2, 39, 90, 80, 0, 0, 0, tpl_501_time, &tpl_501 },
    { 502, 3, 39, 90, 80, 0, 0, 0, tpl_502_time, &tpl_502 },
    { 503, 3, 41, 92, 88, 0, 0, 0, tpl_503_time, &tpl_503 },
    { 504, 1, 35, 65, 72, 0, 0, 0, tpl_504_time, &tpl_504 },
    { 505, 2, 35, 65, 72, 0, 0, 0, tpl_505_time, &tpl_505 },
    { 506, 3, 35, 70, 80, 0, 0, 0, tpl_506_time, &tpl_506 },
    { 507, 6, 65, 101, 144, 0, 0, 0, tpl_507_time, &tpl_507 },
    { 511, 1, 37, 84, 72, 0, 0, 0, tpl_511_time, &tpl_511 },
    { 512, 2, 37, 84, 72, 0, 0, 0, tpl_512_time, &tpl_512 },
    { 513, 4, 46, 90, 80, 0, 0, 0, tpl_513_time, &tpl_513 },
    { 550, 3, 60, 116, 128, 0, 0, 0, tpl_550_time, &tpl_550 },
    { 551, 2, 64, 113, 128, 0, 0, 0, tpl_551_time, &tpl_551 },
    { 552, 5, 62, 115, 128, 0, 0, 0, tpl_552_time, &tpl_552 },
    { 570, 2, 63, 97, 144, 0, 0, 0, tpl_570_time, &tpl_570 },
    { 601, 2, 28, 83, 64, 0, 0, 0, tpl_601_time, &tpl_601 },
    { 602, 2, 28, 83, 64, 0, 0, 0, tpl_602_time, &tpl_602 },
    { 603, 1, 25, 85, 56, 0, 0, 0, tpl_603_time, &tpl_603 },
    { 604, 1, 25, 85, 56, 0, 0, 0, tpl_604_time, &tpl_604 },
    { 605, 1, 25, 85, 56, 0, 0, 0, tpl_605_time, &tpl_605 },
    { 606, 1, 25, 85, 56, 0, 0, 0, tpl_606_time, &tpl_606 },
    { 607, 3, 28, 97, 56, 0, 0, 0, tpl_607_time, &tpl_607 },
    { 608, 3, 27, 61, 56, 0, 0, 0, tpl_608_time, &tpl_608 },
    { 611, 8, 30, 98, 64, 0, 0, 0, tpl_611_time, &tpl_611 },
    { 616, 1, 30, 96, 64, 0, 0, 0, tpl_616_time, &tpl_616 },
    { 700, 7, 34, 89, 144, 0, 0, 0, tpl_700_time, &tpl_700 },
    { 710, 19, 70, 108, 144, 0, 0, 0, tpl_710_time, &tpl_710 },
    { 720, 6, 40, 129, 80, 0, 0, 0, tpl_720_time, &tpl_720 },
};
const u16 tpl_move_count = sizeof tpl_moves / sizeof tpl_moves[0];
