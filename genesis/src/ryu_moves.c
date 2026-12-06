#include "ryu_moves.h"
#include "ryu.h"

static const u8 ryu_100_time[] = { 4, 4, 4, 4, 4, 4 };
static const u8 ryu_101_time[] = { 2, 3, 3 };
static const u8 ryu_102_time[] = { 2, 2, 3, 2, 2 };
static const u8 ryu_103_time[] = { 3, 2, 5, 7, 9 };
static const u8 ryu_104_time[] = { 2, 2, 6, 3, 2 };
static const u8 ryu_105_time[] = { 3, 3, 6, 3, 2 };
static const u8 ryu_106_time[] = { 2, 3, 6, 7, 6 };
static const u8 ryu_151_time[] = { 2, 3, 3 };
static const u8 ryu_152_time[] = { 2, 2, 2, 4, 3, 3, 3 };
static const u8 ryu_154_time[] = { 2, 2, 5, 2, 2 };
static const u8 ryu_155_time[] = { 2, 2, 5, 3, 3 };
static const u8 ryu_156_time[] = { 2, 3, 6, 3, 7, 2 };
static const u8 ryu_200_time[] = { 255 };
static const u8 ryu_201_time[] = { 3, 3, 2 };
static const u8 ryu_202_time[] = { 2, 2, 3, 3, 2 };
static const u8 ryu_203_time[] = { 2, 3, 6, 7, 10 };
static const u8 ryu_204_time[] = { 3, 3, 3 };
static const u8 ryu_205_time[] = { 2, 2, 5, 3, 3 };
static const u8 ryu_206_time[] = { 4, 5, 5, 6, 8 };
static const u8 ryu_300_time[] = { 6, 6, 4, 6, 255, 255 };
static const u8 ryu_301_time[] = { 2, 255 };
static const u8 ryu_302_time[] = { 2, 2, 16, 3, 3, 255 };
static const u8 ryu_303_time[] = { 2, 2, 7, 3, 3, 255 };
static const u8 ryu_304_time[] = { 2, 255 };
static const u8 ryu_305_time[] = { 4, 10, 5, 4, 255 };
static const u8 ryu_306_time[] = { 2, 3, 4, 3, 2, 2, 255 };
static const u8 ryu_310_time[] = { 15, 3, 3, 3, 3, 99 };
static const u8 ryu_320_time[] = { 13, 5, 3, 3, 3, 5, 99 };
static const u8 ryu_321_time[] = { 2, 255 };
static const u8 ryu_322_time[] = { 2, 2, 3, 6, 3, 3, 255 };
static const u8 ryu_323_time[] = { 2, 2, 7, 3, 3, 255 };
static const u8 ryu_324_time[] = { 2, 2, 255 };
static const u8 ryu_325_time[] = { 2, 2, 11, 2, 3, 2, 255 };
static const u8 ryu_326_time[] = { 2, 2, 5, 3, 2, 2, 255 };
static const u8 ryu_410_time[] = { 4, 4, 4, 4, 4, 4 };
static const u8 ryu_420_time[] = { 4, 4, 4, 4, 4, 4 };
static const u8 ryu_501_time[] = { 4, 8 };
static const u8 ryu_502_time[] = { 3, 4, 9 };
static const u8 ryu_503_time[] = { 7, 4, 9 };
static const u8 ryu_504_time[] = { 10 };
static const u8 ryu_505_time[] = { 4, 8 };
static const u8 ryu_506_time[] = { 5, 4, 8 };
static const u8 ryu_507_time[] = { 5, 7, 255 };
static const u8 ryu_511_time[] = { 8 };
static const u8 ryu_512_time[] = { 6, 8 };
static const u8 ryu_513_time[] = { 3, 4, 4, 9 };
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
static const u8 ryu_611_time[] = { 6, 4, 4, 4, 4, 4, 4, 255 };
static const u8 ryu_616_time[] = { 6, 255 };
static const u8 ryu_700_time[] = { 6, 6, 6, 6 };
static const u8 ryu_710_time[] = { 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6 };
static const u8 ryu_720_time[] = { 6, 6, 6, 6, 6, 6 };
static const u8 ryu_701_time[] = { 2, 2, 2, 2, 2, 2, 2, 2, 2, 2 };

const RyuMove ryu_moves[] = {
    { 100, 6, 30, 93, 64, 0, 0, 0, ryu_100_time, &ryu_100 },
    { 101, 3, 28, 91, 96, 0, 0, 0, ryu_101_time, &ryu_101 },
    { 102, 5, 28, 94, 120, 0, 0, 0, ryu_102_time, &ryu_102 },
    { 103, 5, 28, 94, 120, 0, 0, 0, ryu_103_time, &ryu_103 },
    { 104, 5, 64, 98, 120, 0, 0, 0, ryu_104_time, &ryu_104 },
    { 105, 5, 64, 98, 120, 0, 0, 0, ryu_105_time, &ryu_105 },
    { 106, 5, 40, 94, 128, 0, 0, 0, ryu_106_time, &ryu_106 },
    { 151, 3, 23, 99, 72, 0, 0, 0, ryu_151_time, &ryu_151 },
    { 152, 7, 28, 94, 88, 0, 0, 0, ryu_152_time, &ryu_152 },
    { 154, 5, 28, 94, 112, 0, 0, 0, ryu_154_time, &ryu_154 },
    { 155, 5, 26, 102, 96, 0, 0, 0, ryu_155_time, &ryu_155 },
    { 156, 6, 25, 122, 128, 0, 0, 0, ryu_156_time, &ryu_156 },
    { 200, 1, 30, 61, 64, 0, 0, 0, ryu_200_time, &ryu_200 },
    { 201, 3, 30, 61, 96, 0, 0, 0, ryu_201_time, &ryu_201 },
    { 202, 5, 31, 62, 96, 0, 0, 0, ryu_202_time, &ryu_202 },
    { 203, 5, 31, 126, 80, 0, 0, 0, ryu_203_time, &ryu_203 },
    { 204, 3, 32, 64, 120, 0, 0, 0, ryu_204_time, &ryu_204 },
    { 205, 5, 53, 64, 152, 0, 0, 0, ryu_205_time, &ryu_205 },
    { 206, 5, 40, 61, 128, 0, 0, 0, ryu_206_time, &ryu_206 },
    { 300, 6, 31, 110, 64, 0, -120, 6, ryu_300_time, &ryu_300 },
    { 301, 2, 27, 94, 88, 0, 0, 0, ryu_301_time, &ryu_301 },
    { 302, 6, 34, 109, 96, 0, 0, 0, ryu_302_time, &ryu_302 },
    { 303, 6, 34, 109, 96, 0, 0, 0, ryu_303_time, &ryu_303 },
    { 304, 2, 34, 99, 80, 0, 0, 0, ryu_304_time, &ryu_304 },
    { 305, 5, 34, 110, 80, 0, 0, 0, ryu_305_time, &ryu_305 },
    { 306, 7, 32, 110, 112, 0, 0, 0, ryu_306_time, &ryu_306 },
    { 310, 6, 60, 107, 128, -3, -120, 6, ryu_310_time, &ryu_310 },
    { 320, 7, 60, 110, 128, 3, -120, 6, ryu_320_time, &ryu_320 },
    { 321, 2, 27, 94, 88, 0, 0, 0, ryu_321_time, &ryu_321 },
    { 322, 7, 35, 110, 96, 0, 0, 0, ryu_322_time, &ryu_322 },
    { 323, 6, 34, 109, 96, 0, 0, 0, ryu_323_time, &ryu_323 },
    { 324, 3, 40, 92, 80, 0, 0, 0, ryu_324_time, &ryu_324 },
    { 325, 7, 33, 110, 112, 0, 0, 0, ryu_325_time, &ryu_325 },
    { 326, 7, 33, 110, 112, 0, 0, 0, ryu_326_time, &ryu_326 },
    { 410, 6, 32, 92, 64, -2, 0, 0, ryu_410_time, &ryu_410 },
    { 420, 6, 35, 92, 72, 2, 0, 0, ryu_420_time, &ryu_420 },
    { 501, 2, 39, 90, 72, 0, 0, 0, ryu_501_time, &ryu_501 },
    { 502, 3, 44, 90, 80, 0, 0, 0, ryu_502_time, &ryu_502 },
    { 503, 3, 47, 93, 88, 0, 0, 0, ryu_503_time, &ryu_503 },
    { 504, 1, 35, 66, 72, 0, 0, 0, ryu_504_time, &ryu_504 },
    { 505, 2, 42, 66, 72, 0, 0, 0, ryu_505_time, &ryu_505 },
    { 506, 3, 44, 70, 80, 0, 0, 0, ryu_506_time, &ryu_506 },
    { 507, 3, 58, 108, 128, 0, 0, 0, ryu_507_time, &ryu_507 },
    { 511, 1, 29, 85, 64, 0, 0, 0, ryu_511_time, &ryu_511 },
    { 512, 2, 30, 85, 72, 0, 0, 0, ryu_512_time, &ryu_512 },
    { 513, 4, 41, 90, 88, 0, 0, 0, ryu_513_time, &ryu_513 },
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
    { 611, 8, 25, 97, 56, 0, 0, 0, ryu_611_time, &ryu_611 },
    { 616, 2, 29, 97, 64, 0, 0, 0, ryu_616_time, &ryu_616 },
    { 700, 4, 23, 90, 112, 0, 0, 0, ryu_700_time, &ryu_700 },
    { 710, 19, 74, 122, 176, 0, 0, 0, ryu_710_time, &ryu_710 },
    { 720, 6, 33, 128, 88, 0, 0, 0, ryu_720_time, &ryu_720 },
    { 701, 10, 31, 15, 64, 0, 0, 0, ryu_701_time, &ryu_701 },
};
const u16 ryu_move_count = sizeof ryu_moves / sizeof ryu_moves[0];
