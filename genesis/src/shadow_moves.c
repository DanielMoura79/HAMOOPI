#include "shadow_moves.h"
#include "shadow.h"

static const u8 shadow_100_h[] = { 18, 18, 18, 18, 18, 18 };
static const u8 shadow_101_h[] = { 18, 18, 18 };
static const u8 shadow_102_h[] = { 18, 18, 18, 18, 18 };
static const u8 shadow_103_h[] = { 18, 18, 18, 18, 18 };
static const u8 shadow_104_h[] = { 18, 18, 18, 18, 18 };
static const u8 shadow_105_h[] = { 18, 18, 18, 18, 18 };
static const u8 shadow_106_h[] = { 18, 18, 18, 18, 18 };
static const u8 shadow_151_h[] = { 19, 19, 19 };
static const u8 shadow_152_h[] = { 18, 18, 18, 18, 18, 18, 18 };
static const u8 shadow_154_h[] = { 18, 18, 18, 18, 18 };
static const u8 shadow_155_h[] = { 20, 20, 20, 20, 20 };
static const u8 shadow_156_h[] = { 24, 24, 24, 24, 24, 24 };
static const u8 shadow_200_h[] = { 12 };
static const u8 shadow_201_h[] = { 12, 12, 12 };
static const u8 shadow_202_h[] = { 12, 12, 12, 12, 12 };
static const u8 shadow_203_h[] = { 25, 25, 25, 25, 25 };
static const u8 shadow_204_h[] = { 12, 12, 12 };
static const u8 shadow_205_h[] = { 12, 12, 12, 12, 12 };
static const u8 shadow_206_h[] = { 12, 12, 12, 12, 12 };
static const u8 shadow_300_h[] = { 22, 22, 22, 22, 22, 22 };
static const u8 shadow_301_h[] = { 14, 14 };
static const u8 shadow_302_h[] = { 21, 21, 21, 21, 21, 21 };
static const u8 shadow_303_h[] = { 21, 21, 21, 21, 21, 21 };
static const u8 shadow_304_h[] = { 18, 18 };
static const u8 shadow_305_h[] = { 21, 21, 21, 21, 21 };
static const u8 shadow_306_h[] = { 21, 21, 21, 21, 21, 21, 21 };
static const u8 shadow_310_h[] = { 21, 21, 21, 21, 21, 21 };
static const u8 shadow_320_h[] = { 22, 22, 22, 22, 22, 22, 22 };
static const u8 shadow_321_h[] = { 14, 14 };
static const u8 shadow_322_h[] = { 21, 21, 21, 21, 21, 21, 21 };
static const u8 shadow_323_h[] = { 21, 21, 21, 21, 21, 21 };
static const u8 shadow_324_h[] = { 15, 15, 15 };
static const u8 shadow_325_h[] = { 21, 21, 21, 21, 21, 21, 21 };
static const u8 shadow_326_h[] = { 21, 21, 21, 21, 21, 21, 21 };
static const u8 shadow_410_h[] = { 18, 18, 18, 18, 18, 18 };
static const u8 shadow_420_h[] = { 18, 18, 18, 18, 18, 18 };
static const u8 shadow_501_h[] = { 18, 18 };
static const u8 shadow_502_h[] = { 18, 18, 18 };
static const u8 shadow_503_h[] = { 18, 18, 18 };
static const u8 shadow_504_h[] = { 13 };
static const u8 shadow_505_h[] = { 13, 13 };
static const u8 shadow_506_h[] = { 14, 14, 14 };
static const u8 shadow_507_h[] = { 17, 17, 17 };
static const u8 shadow_511_h[] = { 17 };
static const u8 shadow_512_h[] = { 17, 17 };
static const u8 shadow_513_h[] = { 18, 18, 18, 18 };
static const u8 shadow_550_h[] = { 17, 17, 17 };
static const u8 shadow_551_h[] = { 9, 9 };
static const u8 shadow_552_h[] = { 23, 23, 23, 23, 23 };
static const u8 shadow_570_h[] = { 6 };
static const u8 shadow_601_h[] = { 16, 16 };
static const u8 shadow_602_h[] = { 16, 16 };
static const u8 shadow_603_h[] = { 17 };
static const u8 shadow_604_h[] = { 17 };
static const u8 shadow_605_h[] = { 17 };
static const u8 shadow_606_h[] = { 17 };
static const u8 shadow_607_h[] = { 19, 19, 19 };
static const u8 shadow_608_h[] = { 12, 12, 12 };
static const u8 shadow_611_h[] = { 19, 19, 19, 19, 19, 19, 19, 19 };
static const u8 shadow_616_h[] = { 19, 19 };
static const u8 shadow_700_h[] = { 18, 18, 18, 18 };
static const u8 shadow_710_h[] = { 26, 26, 26, 26, 26, 26, 26, 26, 26, 26, 26, 26, 26, 26, 26, 26, 26, 26, 26 };
static const u8 shadow_720_h[] = { 25, 25, 25, 25, 25, 25 };
static const u8 shadow_701_h[] = { 6, 6, 6, 6, 6, 6, 6, 6, 6, 6 };

static const ShadowMove shadow_moves[] = {
    { 100, 6, 30, 64, shadow_100_h, &shadow_100 },
    { 101, 3, 28, 96, shadow_101_h, &shadow_101 },
    { 102, 5, 28, 120, shadow_102_h, &shadow_102 },
    { 103, 5, 28, 120, shadow_103_h, &shadow_103 },
    { 104, 5, 64, 120, shadow_104_h, &shadow_104 },
    { 105, 5, 64, 120, shadow_105_h, &shadow_105 },
    { 106, 5, 40, 128, shadow_106_h, &shadow_106 },
    { 151, 3, 23, 72, shadow_151_h, &shadow_151 },
    { 152, 7, 28, 88, shadow_152_h, &shadow_152 },
    { 154, 5, 28, 112, shadow_154_h, &shadow_154 },
    { 155, 5, 26, 96, shadow_155_h, &shadow_155 },
    { 156, 6, 25, 128, shadow_156_h, &shadow_156 },
    { 200, 1, 30, 64, shadow_200_h, &shadow_200 },
    { 201, 3, 30, 96, shadow_201_h, &shadow_201 },
    { 202, 5, 31, 96, shadow_202_h, &shadow_202 },
    { 203, 5, 31, 80, shadow_203_h, &shadow_203 },
    { 204, 3, 32, 120, shadow_204_h, &shadow_204 },
    { 205, 5, 53, 152, shadow_205_h, &shadow_205 },
    { 206, 5, 40, 128, shadow_206_h, &shadow_206 },
    { 300, 6, 31, 64, shadow_300_h, &shadow_300 },
    { 301, 2, 27, 88, shadow_301_h, &shadow_301 },
    { 302, 6, 34, 96, shadow_302_h, &shadow_302 },
    { 303, 6, 34, 96, shadow_303_h, &shadow_303 },
    { 304, 2, 34, 80, shadow_304_h, &shadow_304 },
    { 305, 5, 34, 80, shadow_305_h, &shadow_305 },
    { 306, 7, 32, 112, shadow_306_h, &shadow_306 },
    { 310, 6, 60, 128, shadow_310_h, &shadow_310 },
    { 320, 7, 60, 128, shadow_320_h, &shadow_320 },
    { 321, 2, 27, 88, shadow_321_h, &shadow_321 },
    { 322, 7, 35, 96, shadow_322_h, &shadow_322 },
    { 323, 6, 34, 96, shadow_323_h, &shadow_323 },
    { 324, 3, 40, 80, shadow_324_h, &shadow_324 },
    { 325, 7, 33, 112, shadow_325_h, &shadow_325 },
    { 326, 7, 33, 112, shadow_326_h, &shadow_326 },
    { 410, 6, 32, 64, shadow_410_h, &shadow_410 },
    { 420, 6, 35, 72, shadow_420_h, &shadow_420 },
    { 501, 2, 39, 72, shadow_501_h, &shadow_501 },
    { 502, 3, 44, 80, shadow_502_h, &shadow_502 },
    { 503, 3, 47, 88, shadow_503_h, &shadow_503 },
    { 504, 1, 35, 72, shadow_504_h, &shadow_504 },
    { 505, 2, 42, 72, shadow_505_h, &shadow_505 },
    { 506, 3, 44, 80, shadow_506_h, &shadow_506 },
    { 507, 3, 58, 128, shadow_507_h, &shadow_507 },
    { 511, 1, 29, 64, shadow_511_h, &shadow_511 },
    { 512, 2, 30, 72, shadow_512_h, &shadow_512 },
    { 513, 4, 41, 88, shadow_513_h, &shadow_513 },
    { 550, 3, 58, 128, shadow_550_h, &shadow_550 },
    { 551, 2, 56, 128, shadow_551_h, &shadow_551 },
    { 552, 5, 47, 96, shadow_552_h, &shadow_552 },
    { 570, 1, 62, 128, shadow_570_h, &shadow_570 },
    { 601, 2, 32, 64, shadow_601_h, &shadow_601 },
    { 602, 2, 32, 64, shadow_602_h, &shadow_602 },
    { 603, 1, 28, 56, shadow_603_h, &shadow_603 },
    { 604, 1, 28, 56, shadow_604_h, &shadow_604 },
    { 605, 1, 28, 56, shadow_605_h, &shadow_605 },
    { 606, 1, 28, 56, shadow_606_h, &shadow_606 },
    { 607, 3, 29, 64, shadow_607_h, &shadow_607 },
    { 608, 3, 28, 56, shadow_608_h, &shadow_608 },
    { 611, 8, 25, 56, shadow_611_h, &shadow_611 },
    { 616, 2, 29, 64, shadow_616_h, &shadow_616 },
    { 700, 4, 23, 112, shadow_700_h, &shadow_700 },
    { 710, 19, 74, 176, shadow_710_h, &shadow_710 },
    { 720, 6, 33, 88, shadow_720_h, &shadow_720 },
    { 701, 10, 31, 64, shadow_701_h, &shadow_701 },
};

const ShadowMove *shadow_move(u16 state) {
    u16 i;
    u16 count = sizeof shadow_moves / sizeof shadow_moves[0];
    for (i = 0; i < count; i++) {
        if (shadow_moves[i].state == state) {
            return &shadow_moves[i];
        }
    }
    return 0;
}
