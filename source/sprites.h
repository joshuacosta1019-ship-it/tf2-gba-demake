#ifndef SPRITES_H
#define SPRITES_H

#define RGB15(r, g, b) ((unsigned short)(((r) & 31) | (((g) & 31) << 5) | (((b) & 31) << 10)))
#define SPR_TRANSPARENT 0xFFFF

// --- PYRO (6x10) ---
#define PLAYER_W 6
#define PLAYER_H 10

#define P_T SPR_TRANSPARENT
#define P_B RGB15(3, 3, 4)      // Negro / traje
#define P_D RGB15(6, 6, 7)      // Gris oscuro
#define P_R RGB15(24, 3, 4)     // Rojo TF2
#define P_O RGB15(26, 17, 4)    // Amarillo / dorado

static const unsigned short PLAYER_SPR[PLAYER_W * PLAYER_H] = {
    P_T, P_B, P_B, P_B, P_B, P_T,
    P_B, P_B, P_B, P_B, P_B, P_B,
    P_D, P_B, P_B, P_D, P_B, P_B,
    P_B, P_D, P_B, P_D, P_B, P_B,
    P_B, P_R, P_R, P_B, P_D, P_R,
    P_B, P_R, P_D, P_D, P_R, P_O,
    P_B, P_D, P_B, P_B, P_B, P_B,
    P_R, P_R, P_R, P_R, P_B, P_R,
    P_B, P_B, P_T, P_T, P_B, P_B,
    P_B, P_B, P_T, P_T, P_B, P_B,
};

// --- LANZALLAMAS DE PYRO (13x4) ---
#define WEAPON_W 13
#define WEAPON_H 4

#define W_T SPR_TRANSPARENT
#define W_B RGB15(4, 4, 4)      // Negro / cañón
#define W_M RGB15(14, 4, 4)     // Marrón rojizo
#define W_W RGB15(30, 30, 27)   // Blanco / brillo

static const unsigned short WEAPON_SPR[WEAPON_W * WEAPON_H] = {
    W_T, W_T, W_B, W_B, W_T, W_T, W_T, W_T, W_T, W_T, W_T, W_T, W_T,
    W_B, W_B, W_B, W_B, W_B, W_B, W_B, W_B, W_B, W_B, W_M, W_M, W_B,
    W_T, W_B, W_B, W_T, W_B, W_T, W_W, W_W, W_W, W_T, W_M, W_T, W_B,
    W_T, W_T, W_T, W_T, W_T, W_T, W_T, W_T, W_T, W_T, W_B, W_B, W_T,
};

// --- PROYECTIL / FLAMA DE PYRO (8x4) ---
#define PROJ_W 8
#define PROJ_H 4

#define F_T SPR_TRANSPARENT
#define F_Y RGB15(31, 30, 4)    // Amarillo
#define F_O RGB15(28, 16, 3)    // Naranja
#define F_B RGB15(20, 12, 5)    // Café claro

static const unsigned short PROJ_SPR[PROJ_W * PROJ_H] = {
    F_Y, F_T, F_T, F_T, F_T, F_T, F_T, F_T,
    F_O, F_O, F_B, F_T, F_T, F_T, F_T, F_T,
    F_T, F_Y, F_O, F_B, F_B, F_Y, F_T, F_T,
    F_T, F_T, F_T, F_O, F_O, F_O, F_O, F_O,
};
// --- SOLDIER (7x13) ---
#define SOLDIER_W 7
#define SOLDIER_H 13

#ifndef S_T
#define S_T SPR_TRANSPARENT
#endif
#ifndef S_H
#define S_H RGB15(10, 9, 7)
#endif
#ifndef S_P
#define S_P RGB15(30, 19, 20)
#endif
#ifndef S_K
#define S_K RGB15(19, 11, 10)
#endif
#ifndef S_R
#define S_R RGB15(24, 5, 6)
#endif
#ifndef S_B
#define S_B RGB15(3, 3, 4)
#endif
#ifndef S_D
#define S_D RGB15(18, 13, 7)
#endif

#define SOLDIER_W 7
#define SOLDIER_H 13

static const unsigned short SOLDIER_SPR[SOLDIER_W * SOLDIER_H] = {
    S_T, S_H, S_H, S_H, S_H, S_H, S_T,
    S_H, S_H, S_H, S_H, S_H, S_H, S_H,
    S_H, S_P, S_K, S_P, S_K, S_P, S_H,
    S_R, S_R, S_B, S_P, S_R, S_R, S_D,
    S_R, S_R, S_R, S_D, S_R, S_R, S_R,
    S_B, S_B, S_B, S_B, S_B, S_B, S_B,
    S_R, S_R, S_R, S_R, S_R, S_R, S_R,
    S_R, S_R, S_R, S_R, S_R, S_R, S_R,
    S_H, S_H, S_H, S_T, S_H, S_H, S_H,
    S_H, S_H, S_H, S_T, S_H, S_H, S_H,
    S_H, S_H, S_H, S_T, S_H, S_H, S_H,
    S_H, S_H, S_H, S_T, S_H, S_H, S_H,
    S_H, S_H, S_H, S_T, S_H, S_H, S_H,
};



// --- LANZACOHETES DE SOLDIER (7x5) ---
#define ROCKET_W 7
#define ROCKET_H 5

#define L_T SPR_TRANSPARENT
#define L_G RGB15(10, 13, 8)    // Verde oliva
#define L_C RGB15(11, 11, 11)   // Gris oscuro
#define L_B RGB15(3, 3, 4)      // Negro
#define L_D RGB15(21, 15, 6)    // Marrón dorado

static const unsigned short ROCKET_LAUNCHER_SPR[ROCKET_W * ROCKET_H] = {
    L_T, L_G, L_G, L_G, L_T, L_T, L_T,
    L_T, L_T, L_T, L_T, L_T, L_T, L_C,
    L_C, L_C, L_C, L_D, L_B, L_C, L_C,
    L_T, L_C, L_T, L_D, L_T, L_T, L_C,
    L_T, L_D, L_T, L_D, L_T, L_T, L_T,
};

// --- COHETE DE SOLDIER (6x3) estilo lanzacohetes ---
#define ROCKET_PROJ_W 6
#define ROCKET_PROJ_H 3

#define R_T SPR_TRANSPARENT
#define R_G RGB15(10, 13, 8)    // Cuerpo verde oliva
#define R_C RGB15(14, 14, 15)   // Punta gris metálico
#define R_Y RGB15(31, 26, 4)    // Fuego amarillo
#define R_O RGB15(28, 12, 2)    // Fuego naranja

static const unsigned short ROCKET_PROJ_SPR[ROCKET_PROJ_W * ROCKET_PROJ_H] = {
    R_T, R_T, R_G, R_G, R_C, R_T,
    R_Y, R_O, R_G, R_G, R_C, R_C,
    R_T, R_T, R_G, R_G, R_C, R_T,
};

#undef S_T
#undef S_H
#undef S_P
#undef S_K
#undef S_R
#undef S_B
#undef S_D

#undef L_T
#undef L_G
#undef L_C
#undef L_B
#undef L_D

#undef R_T
#undef R_G
#undef R_C
#undef R_Y
#undef R_O
#endif
