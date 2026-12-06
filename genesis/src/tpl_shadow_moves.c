#include "tpl_shadow_moves.h"
#include "tpl_shadow.h"

static const u8 tpl_sh_100_h[] = { 18, 18, 18, 18, 18, 18 };
static const u8 tpl_sh_101_h[] = { 18, 18, 18 };
static const u8 tpl_sh_102_h[] = { 19, 19, 19, 19, 19 };
static const u8 tpl_sh_103_h[] = { 19, 19, 19, 19, 19 };
static const u8 tpl_sh_104_h[] = { 18, 18, 18, 18, 18 };
static const u8 tpl_sh_105_h[] = { 18, 18, 18, 18 };
static const u8 tpl_sh_106_h[] = { 18, 18, 18, 18, 18 };
static const u8 tpl_sh_151_h[] = { 19, 19, 19 };
static const u8 tpl_sh_152_h[] = { 18, 18, 18, 18, 18, 18, 18 };
static const u8 tpl_sh_154_h[] = { 19, 19, 19, 19, 19 };
static const u8 tpl_sh_155_h[] = { 20, 20, 20, 20, 20 };
static const u8 tpl_sh_156_h[] = { 24, 24, 24, 24, 24, 24 };
static const u8 tpl_sh_200_h[] = { 16 };
static const u8 tpl_sh_201_h[] = { 12, 12, 12 };
static const u8 tpl_sh_202_h[] = { 12, 12, 12, 12, 12 };
static const u8 tpl_sh_203_h[] = { 25, 25, 25, 25, 25 };
static const u8 tpl_sh_204_h[] = { 12, 12, 12 };
static const u8 tpl_sh_205_h[] = { 12, 12, 12, 12, 12 };
static const u8 tpl_sh_206_h[] = { 12, 12, 12, 12, 12 };
static const u8 tpl_sh_300_h[] = { 22, 22, 22, 22, 22, 22 };
static const u8 tpl_sh_301_h[] = { 14, 14 };
static const u8 tpl_sh_302_h[] = { 21, 21, 21, 21, 21, 21, 21 };
static const u8 tpl_sh_303_h[] = { 21, 21, 21, 21, 21, 21, 21 };
static const u8 tpl_sh_304_h[] = { 18, 18 };
static const u8 tpl_sh_305_h[] = { 21, 21, 21, 21, 21 };
static const u8 tpl_sh_306_h[] = { 23, 23, 23, 23, 23, 23, 23 };
static const u8 tpl_sh_310_h[] = { 21, 21, 21, 21, 21, 21 };
static const u8 tpl_sh_320_h[] = { 21, 21, 21, 21, 21, 21, 21 };
static const u8 tpl_sh_321_h[] = { 14, 14 };
static const u8 tpl_sh_322_h[] = { 21, 21, 21, 21, 21, 21, 21 };
static const u8 tpl_sh_323_h[] = { 21, 21, 21, 21, 21, 21, 21 };
static const u8 tpl_sh_324_h[] = { 15, 15, 15 };
static const u8 tpl_sh_325_h[] = { 21, 21, 21, 21, 21, 21, 21 };
static const u8 tpl_sh_326_h[] = { 21, 21, 21, 21, 21, 21, 21 };
static const u8 tpl_sh_410_h[] = { 18, 18, 18, 18, 18, 18 };
static const u8 tpl_sh_420_h[] = { 18, 18, 18, 18, 18, 18 };
static const u8 tpl_sh_501_h[] = { 18, 18 };
static const u8 tpl_sh_502_h[] = { 18, 18, 18 };
static const u8 tpl_sh_503_h[] = { 18, 18, 18 };
static const u8 tpl_sh_504_h[] = { 13 };
static const u8 tpl_sh_505_h[] = { 13, 13 };
static const u8 tpl_sh_506_h[] = { 14, 14, 14 };
static const u8 tpl_sh_507_h[] = { 22, 22, 22, 22, 22, 22 };
static const u8 tpl_sh_511_h[] = { 17 };
static const u8 tpl_sh_512_h[] = { 17, 17 };
static const u8 tpl_sh_513_h[] = { 18, 18, 18, 18 };
static const u8 tpl_sh_550_h[] = { 23, 23, 23 };
static const u8 tpl_sh_551_h[] = { 23, 23 };
static const u8 tpl_sh_552_h[] = { 23, 23, 23, 23, 23 };
static const u8 tpl_sh_570_h[] = { 16, 16 };
static const u8 tpl_sh_601_h[] = { 16, 16 };
static const u8 tpl_sh_602_h[] = { 16, 16 };
static const u8 tpl_sh_603_h[] = { 17 };
static const u8 tpl_sh_604_h[] = { 17 };
static const u8 tpl_sh_605_h[] = { 17 };
static const u8 tpl_sh_606_h[] = { 17 };
static const u8 tpl_sh_607_h[] = { 19, 19, 19 };
static const u8 tpl_sh_608_h[] = { 12, 12, 12 };
static const u8 tpl_sh_611_h[] = { 20, 20, 20, 20, 20, 20, 20, 20 };
static const u8 tpl_sh_616_h[] = { 19 };
static const u8 tpl_sh_700_h[] = { 18, 18, 18, 18, 18, 18, 18 };
static const u8 tpl_sh_710_h[] = { 22, 22, 22, 22, 22, 22, 22, 22, 22, 22, 22, 22, 22, 22, 22, 22, 22, 22, 22 };
static const u8 tpl_sh_720_h[] = { 26, 26, 26, 26, 26, 26 };

static const ShadowMove tpl_shadow_moves[] = {
    { 100, 6, 25, 64, tpl_sh_100_h, &tpl_sh_100 },
    { 101, 3, 25, 96, tpl_sh_101_h, &tpl_sh_101 },
    { 102, 5, 24, 112, tpl_sh_102_h, &tpl_sh_102 },
    { 103, 5, 24, 112, tpl_sh_103_h, &tpl_sh_103 },
    { 104, 5, 40, 120, tpl_sh_104_h, &tpl_sh_104 },
    { 105, 4, 40, 120, tpl_sh_105_h, &tpl_sh_105 },
    { 106, 5, 50, 120, tpl_sh_106_h, &tpl_sh_106 },
    { 151, 3, 22, 72, tpl_sh_151_h, &tpl_sh_151 },
    { 152, 7, 23, 88, tpl_sh_152_h, &tpl_sh_152 },
    { 154, 5, 22, 96, tpl_sh_154_h, &tpl_sh_154 },
    { 155, 5, 36, 96, tpl_sh_155_h, &tpl_sh_155 },
    { 156, 6, 22, 112, tpl_sh_156_h, &tpl_sh_156 },
    { 200, 1, 26, 64, tpl_sh_200_h, &tpl_sh_200 },
    { 201, 3, 27, 96, tpl_sh_201_h, &tpl_sh_201 },
    { 202, 5, 28, 96, tpl_sh_202_h, &tpl_sh_202 },
    { 203, 5, 27, 80, tpl_sh_203_h, &tpl_sh_203 },
    { 204, 3, 28, 120, tpl_sh_204_h, &tpl_sh_204 },
    { 205, 5, 35, 152, tpl_sh_205_h, &tpl_sh_205 },
    { 206, 5, 41, 128, tpl_sh_206_h, &tpl_sh_206 },
    { 300, 6, 33, 72, tpl_sh_300_h, &tpl_sh_300 },
    { 301, 2, 32, 88, tpl_sh_301_h, &tpl_sh_301 },
    { 302, 7, 34, 88, tpl_sh_302_h, &tpl_sh_302 },
    { 303, 7, 33, 88, tpl_sh_303_h, &tpl_sh_303 },
    { 304, 2, 30, 80, tpl_sh_304_h, &tpl_sh_304 },
    { 305, 5, 30, 80, tpl_sh_305_h, &tpl_sh_305 },
    { 306, 7, 32, 104, tpl_sh_306_h, &tpl_sh_306 },
    { 310, 6, 64, 144, tpl_sh_310_h, &tpl_sh_310 },
    { 320, 7, 70, 144, tpl_sh_320_h, &tpl_sh_320 },
    { 321, 2, 27, 88, tpl_sh_321_h, &tpl_sh_321 },
    { 322, 7, 30, 88, tpl_sh_322_h, &tpl_sh_322 },
    { 323, 7, 32, 88, tpl_sh_323_h, &tpl_sh_323 },
    { 324, 3, 34, 80, tpl_sh_324_h, &tpl_sh_324 },
    { 325, 7, 35, 120, tpl_sh_325_h, &tpl_sh_325 },
    { 326, 7, 36, 120, tpl_sh_326_h, &tpl_sh_326 },
    { 410, 6, 32, 64, tpl_sh_410_h, &tpl_sh_410 },
    { 420, 6, 31, 72, tpl_sh_420_h, &tpl_sh_420 },
    { 501, 2, 39, 80, tpl_sh_501_h, &tpl_sh_501 },
    { 502, 3, 39, 80, tpl_sh_502_h, &tpl_sh_502 },
    { 503, 3, 41, 88, tpl_sh_503_h, &tpl_sh_503 },
    { 504, 1, 35, 72, tpl_sh_504_h, &tpl_sh_504 },
    { 505, 2, 35, 72, tpl_sh_505_h, &tpl_sh_505 },
    { 506, 3, 35, 80, tpl_sh_506_h, &tpl_sh_506 },
    { 507, 6, 65, 144, tpl_sh_507_h, &tpl_sh_507 },
    { 511, 1, 37, 72, tpl_sh_511_h, &tpl_sh_511 },
    { 512, 2, 37, 72, tpl_sh_512_h, &tpl_sh_512 },
    { 513, 4, 46, 80, tpl_sh_513_h, &tpl_sh_513 },
    { 550, 3, 60, 128, tpl_sh_550_h, &tpl_sh_550 },
    { 551, 2, 64, 128, tpl_sh_551_h, &tpl_sh_551 },
    { 552, 5, 62, 128, tpl_sh_552_h, &tpl_sh_552 },
    { 570, 2, 63, 144, tpl_sh_570_h, &tpl_sh_570 },
    { 601, 2, 28, 64, tpl_sh_601_h, &tpl_sh_601 },
    { 602, 2, 28, 64, tpl_sh_602_h, &tpl_sh_602 },
    { 603, 1, 25, 56, tpl_sh_603_h, &tpl_sh_603 },
    { 604, 1, 25, 56, tpl_sh_604_h, &tpl_sh_604 },
    { 605, 1, 25, 56, tpl_sh_605_h, &tpl_sh_605 },
    { 606, 1, 25, 56, tpl_sh_606_h, &tpl_sh_606 },
    { 607, 3, 28, 56, tpl_sh_607_h, &tpl_sh_607 },
    { 608, 3, 27, 56, tpl_sh_608_h, &tpl_sh_608 },
    { 611, 8, 30, 64, tpl_sh_611_h, &tpl_sh_611 },
    { 616, 1, 30, 64, tpl_sh_616_h, &tpl_sh_616 },
    { 700, 7, 34, 144, tpl_sh_700_h, &tpl_sh_700 },
    { 710, 19, 70, 144, tpl_sh_710_h, &tpl_sh_710 },
    { 720, 6, 40, 80, tpl_sh_720_h, &tpl_sh_720 },
};

const ShadowMove *tpl_shadow_move(u16 state) {
    u16 i;
    u16 count = sizeof tpl_shadow_moves / sizeof tpl_shadow_moves[0];
    for (i = 0; i < count; i++) {
        if (tpl_shadow_moves[i].state == state) {
            return &tpl_shadow_moves[i];
        }
    }
    return 0;
}
