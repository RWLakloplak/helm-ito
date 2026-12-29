/* the factory sounds, eight: each shows one thing Helm & Ito does, and is a place to leave from. Only what differs from the
 * parameters' own defaults, as parameter, value pairs */
#define X 255
static const struct { const char *name; uint8_t body; uint8_t set[112]; } FACTORY[] = {
    /* 1: a bow, and a body that sings vowels. After Sakura's "Bowed 6": its own knobs were turned until the measured
     * harmonics, swell and release came close to that sound's, on three notes over two octaves (README) */
    {"BOWED BLOSSOM", 3, {P_BLEND, 73, P_NRATE, 115, P_HICUT, 65, P_HRESO, 83, P_LOCUT, 0, P_POS, 31, P_TLEVEL, 127, P_DEC1, 110, P_DMP1, 13,
                        P_PHS1, 1, P_DEC2, 22, P_DMP2, 113, P_PKPOS, 57, P_PKLVL, 36, P_DETUNE, 61, P_MIX, 4, P_SAT, 50, P_TA, 127,
                        P_TD, 127, P_TS, 42, P_SA, 70, P_SD, 37, P_SR, 91, P_BSIZE, 54, P_BRES, 15, P_BMIX, 54, P_RF0, 2, P_RF1, 57,
                        P_RF2, 57, P_RF3, 91, P_RF4, 82, P_RF5, 119, P_RF6, 120, P_RF7, 116, P_RG0, 9, P_RG1, 74, P_RG2, 88, P_RG3, 110,
                        P_RG4, 120, P_RG5, 117, P_RG6, 37, P_RG7, 99, P_HAND, 72, P_MATTER, 68, P_LEVEL, 80, P_WIND, 10, P_LS1, 80,
                        P_LRATE, 40, P_LSHAPE, 4, P_LFADE, 0, P_CMIX, 44, P_CSPEED, 26, P_RMIX, 24, P_PRESS, 90, X}},
    /* 2: MATTER and HAND: one clean pluck, to start your own from */
    {"FIRST STRING", 2, {P_LEVEL, 113, P_WIND, 14, P_BLEND, 14, P_HICUT, 102, P_POS, 30, P_DEC1, 86, P_DEC2, 80, P_DMP1, 34, P_DMP2, 28, P_DETUNE, 66, P_MIX, 50,
                        P_BMIX, 50, P_SHARP, 20, P_SR, 88, P_RMIX, 30, X}},
    /* 3: FAN: hold a chord, the hands strum it */
    {"RASGUEADO", 1, {P_LEVEL, 112, P_WIND, 26, P_BLEND, 20, P_NRATE, 118, P_HICUT, 104, P_POS, 34, P_DEC1, 74, P_DEC2, 70, P_DMP1, 46, P_DMP2, 50, P_DETUNE, 66,
                      P_MIX, 40, P_BMIX, 78, P_AMODE, 1, P_ARATE, 0, P_FAN, 118, P_RING, 58, P_CELL, 0, P_RATCHET, 70, P_RMIX, 24, X}},
    /* 4: WEAVE: two hands, three against two, over a low drone */
    {"KORA RIVER", 5, {P_LEVEL, 62, P_WIND, 24, P_BLEND, 8, P_HICUT, 100, P_POS, 46, P_DEC1, 84, P_DEC2, 90, P_DMP1, 34, P_DMP2, 26, P_RATIO, 12, P_MIX, 34,
                       P_DETUNE, 66, P_BMIX, 56, P_AMODE, 1, P_ARATE, 3, P_AOCT, 1, P_FAN, 76, P_ANCHOR, 36, P_WEAVE, 57, P_RING, 80, P_CELL, 50, P_DRIFT, 40,
                       P_PULL, 60, P_DMIX, 24, P_DSYNC, 2, P_RMIX, 40, X}},
    /* 5: LEAN: plucked, until you press the key down further: then the bow takes over */
    {"LEAN INTO IT", 4, {P_LEVEL, 112, P_WIND, 24, P_BLEND, 36, P_NRATE, 96, P_HICUT, 98, P_POS, 26, P_DEC1, 78, P_DEC2, 76, P_DMP1, 34, P_DMP2, 36, P_DETUNE, 67,
                         P_PRESS, 127, P_MSRC0, SRC_PRESS, P_MAMT0, 96, P_MDST0, DST_HICUT, P_MSRC1, SRC_PRESS, P_MAMT1, 96, P_MDST1, DST_BLEND,
                         P_BMIX, 70, P_VIB, 26, P_LFADE, 100, P_SR, 84, P_TRANS, 24, P_RMIX, 38, X}},
    /* 6: FRAY: the glitches */
    {"TORN PETALS", 7, {P_LEVEL, 108, P_HAND, 12, P_MATTER, 80, P_WIND, 44, P_FRAY, 84, P_BLEND, 22, P_HICUT, 108, P_DEC1, 86, P_DEC2, 82, P_DMP1, 26,
                        P_DMP2, 22, P_RATIO, 8, P_DETUNE, 68, P_SPREAD, 104, P_SAT, 30, P_BMIX, 46, P_DRIFT, 70, P_RATCHET, 90, P_DMIX, 34, P_DSYNC, 4, P_DFB, 66,
                        P_RMIX, 44, X}},
    /* 7: UNDERTOW: one slow wave, on each string and each blossom by itself */
    {"BREATHING TREE", 4, {P_LEVEL, 92, P_HAND, 104, P_MATTER, 58, P_WIND, 30, P_BLEND, 60, P_HICUT, 90, P_DEC1, 90, P_DEC2, 94, P_DMP1, 34, P_DMP2, 26, P_RATIO, 8,
                           P_MIX, 58, P_SPREAD, 104, P_SA, 84, P_SR, 100, P_BMIX, 92, P_BRES, 108, P_LRATE, 24, P_LFADE, 0, P_LSPR, 96, P_LS1, 98, P_LS2, 24,
                           P_RL0, 90, P_RL1, 34, P_RL2, 108, P_RL3, 20, P_RL4, 112, P_RL5, 24, P_RL6, 104, P_RL7, 34, P_CMIX, 40, P_RMIX, 70, P_RDEC, 96, X}},
    /* 8: WIND: it plays by itself while you hold on */
    {"STORM HARP", 5, {P_LEVEL, 92, P_HAND, 8, P_MATTER, 88, P_WIND, 120, P_BLEND, 20, P_HICUT, 98, P_DEC1, 100, P_DEC2, 98, P_DMP1, 30, P_DMP2, 24,
                       P_RATIO, 8, P_MIX, 50, P_SPREAD, 104, P_SR, 110, P_BMIX, 36, P_DRIFT, 90, P_CMIX, 30, P_RMIX, 70, P_RDEC, 100, X}},
};
#undef X
#define NFACTORY (sizeof FACTORY / sizeof FACTORY[0])
