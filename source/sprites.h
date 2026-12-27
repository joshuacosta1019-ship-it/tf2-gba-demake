#ifndef SPRITES_H
#define SPRITES_H

#define RGB15(r, g, b) ((unsigned short)(((r) & 31) | (((g) & 31) << 5) | (((b) & 31) << 10)))
#define SPR_TRANSPARENT 0xFFFF

#define PLAYER_W 9
#define PLAYER_H 12

#define WEAPON_W 10
#define WEAPON_H 5

#define PROJ_W 4
#define PROJ_H 3

#define P_T SPR_TRANSPARENT
#define P_R RGB15(24, 5, 6)
#define P_D RGB15(14, 3, 4)
#define P_B RGB15(4, 4, 5)
#define P_V RGB15(22, 18, 17)
#define P_S RGB15(28, 16, 10)

static const unsigned short PLAYER_SPR[PLAYER_W * PLAYER_H] = {
    P_T, P_R, P_R, P_R, P_R, P_R, P_R, P_T, P_T,
    P_R, P_R, P_R, P_R, P_R, P_R, P_R, P_R, P_T,
    P_R, P_B, P_V, P_V, P_V, P_V, P_B, P_R, P_T,
    P_R, P_B, P_B, P_B, P_B, P_B, P_B, P_R, P_T,
    P_T, P_R, P_R, P_R, P_R, P_R, P_R, P_T, P_T,
    P_R, P_R, P_D, P_R, P_R, P_R, P_D, P_R, P_R,
    P_R, P_R, P_D, P_R, P_R, P_R, P_D, P_R, P_R,
    P_B, P_B, P_B, P_B, P_B, P_B, P_B, P_B, P_B,
    P_R, P_S, P_R, P_R, P_R, P_R, P_R, P_S, P_R,
    P_T, P_S, P_S, P_T, P_T, P_S, P_S, P_T, P_T,
    P_T, P_B, P_B, P_T, P_T, P_B, P_B, P_T, P_T,
    P_T, P_B, P_B, P_T, P_T, P_B, P_B, P_T, P_T,
};

static const unsigned short WEAPON_SPR[WEAPON_W * WEAPON_H] = {
    P_T, P_T, P_T, P_T, P_T, P_T, P_T, P_T, P_T, P_T,
    P_D, P_D, P_B, P_B, P_B, P_B, P_B, P_B, P_T, P_T,
    P_D, P_D, P_S, P_S, P_S, P_S, P_S, P_B, P_B, P_B,
    P_T, P_T, P_B, P_B, P_T, P_T, P_T, P_T, P_T, P_T,
    P_T, P_T, P_T, P_T, P_T, P_T, P_T, P_T, P_T, P_T,
};

static const unsigned short PROJ_SPR[PROJ_W * PROJ_H] = {
    P_T, P_S, P_R, P_T,
    P_S, P_V, P_S, P_R,
    P_T, P_S, P_R, P_T,
};

#undef P_T
#undef P_R
#undef P_D
#undef P_B
#undef P_V
#undef P_S

#define SOLDIER_W 9
#define SOLDIER_H 12

#define ROCKET_W 11
#define ROCKET_H 6

#define ROCKET_PROJ_W 5
#define ROCKET_PROJ_H 3

#define S_T SPR_TRANSPARENT
#define S_H RGB15(10, 9, 7)
#define S_P RGB15(30, 19, 20)
#define S_R RGB15(24, 5, 6)
#define S_B RGB15(3, 3, 4)
#define S_D RGB15(18, 13, 7)
#define S_G RGB15(12, 12, 13)
#define S_W RGB15(30, 30, 29)

static const unsigned short SOLDIER_SPR[SOLDIER_W * SOLDIER_H] = {
    S_T, S_H, S_H, S_H, S_H, S_H, S_H, S_T, S_T,
    S_H, S_H, S_H, S_H, S_H, S_H, S_H, S_H, S_T,
    S_H, S_H, S_H, S_H, S_H, S_H, S_H, S_H, S_T,
    S_H, S_H, S_H, S_H, S_H, S_H, S_H, S_H, S_T,
    S_P, S_P, S_P, S_P, S_P, S_P, S_P, S_P, S_P,
    S_R, S_R, S_B, S_W, S_W, S_R, S_R, S_D, S_D,
    S_R, S_R, S_R, S_D, S_D, S_R, S_R, S_R, S_R,
    S_B, S_B, S_B, S_B, S_B, S_B, S_B, S_B, S_B,
    S_R, S_D, S_R, S_R, S_R, S_R, S_R, S_D, S_R,
    S_T, S_D, S_D, S_T, S_T, S_D, S_D, S_T, S_T,
    S_T, S_H, S_H, S_T, S_T, S_H, S_H, S_T, S_T,
    S_T, S_H, S_H, S_T, S_T, S_H, S_H, S_T, S_T,
};

static const unsigned short ROCKET_LAUNCHER_SPR[ROCKET_W * ROCKET_H] = {
    S_T, S_W, S_T, S_T, S_T, S_T, S_T, S_T, S_T, S_T, S_T,
    S_T, S_T, S_H, S_H, S_H, S_H, S_T, S_T, S_T, S_T, S_T,
    S_T, S_T, S_T, S_T, S_T, S_T, S_T, S_T, S_T, S_T, S_T,
    S_T, S_G, S_G, S_G, S_D, S_D, S_D, S_H, S_G, S_G, S_T,
    S_T, S_T, S_D, S_D, S_T, S_T, S_D, S_D, S_T, S_T, S_T,
    S_T, S_T, S_D, S_D, S_T, S_T, S_D, S_D, S_T, S_T, S_T,
};

static const unsigned short ROCKET_PROJ_SPR[ROCKET_PROJ_W * ROCKET_PROJ_H] = {
    S_T, S_W, S_R, S_G, S_G,
    S_W, S_R, S_R, S_G, S_W,
    S_T, S_W, S_R, S_G, S_G,
};

#undef S_T
#undef S_H
#undef S_P
#undef S_R
#undef S_B
#undef S_D
#undef S_G
#undef S_W

#endif
