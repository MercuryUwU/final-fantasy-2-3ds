// Plays Final Fantasy II by its own guide: walks where the red dots lead, talks and fights with A (the party
// has 9999 HP, is strong, and runs away from random enemies). Proves that the way is really walkable and that reaching the pin makes the story go on.
//   compile this in the place of games/ff2/panel.c, then: <pc build> ff2.sfc FRAMES -load STATE -bot
#include "../games/ff2/panel.c"
static void w16(int a, int v) { S.ram[a] = (u8)v; S.ram[a + 1] = (u8)(v >> 8); }
static int r16le(int a) { return S.ram[a] | S.ram[a + 1] << 8; }
// a save state at the start of every step, bot_FLAG.st, to go on from there
static void keep(int flag) { char n[24]; snprintf(n, sizeof n, "bot_%02X.st", flag); size_t m = snes_state_size(); u8 *b = malloc(m); snes_state_save(b); FILE *o = fopen(n, "wb"); if (o) { fwrite(b, 1, m, o); fclose(o); } free(b); }
u16 panel_bot(void) {
    static int f, still, lx, ly, lm = -1, lk = -1, since, side; f++; since++;
    for (int i = 0; i < 5; i++) { int a = 0x1000 + 64 * i; if (C.dp && S.ram[a] & 31 && r16le(a + 9)) { w16(a + 9, 9999); w16(a + 7, 9999); S.ram[a + 2] = 60; memset(&S.ram[a + 0x0F], 99, 10); if (f % 60 == 0) S.ram[a + 3] = 0; } }
    static int fight; if (C.dp) fight = 0; else if (++fight > 40000) { printf("  STUCK in a battle at map %d\n", S.ram[0x1702]); C.stopped = 1; }
    if (C.dp == 0 && fight % 1000 == 999 && lk >= 0 && lk < NSTEP && STEP[lk].flag == 0x48) for (int i = 0; i < 8; i++) { int a = 0x2280 + 128 * i; if (r16le(a + 7) > 1000) w16(a + 7, 1); }      // the heart of the Giant is won by the right order, not by force
    if (C.dp == 0) return fight < 1500 ? PAD_L | PAD_R | (f % 12 < 5 ? PAD_B : 0) : f % 12 < 5 ? PAD_A : 0;     // run away, or fight if that does not work
    if (C.dp == 0x0100) return f % 40 > 4 ? 0 : f / 200 % 4 == 0 ? PAD_LEFT : f / 200 % 4 == 1 ? PAD_A : f / 200 % 4 == 2 ? PAD_B : PAD_START;     // take everything found, or leave the menu
    if (S.ram[0x06B1]) return f % 8 < 4 ? PAD_A : 0;
    memcpy(pram, S.ram, 0x3000);
    int m = pram[0x1700] < 3 ? WORLD(pram[0x1700]) : pram[0x1702] + (pram[0x1701] ? 256 : 0), x = pram[0x1706], y = pram[0x1707], k = 0;
    while (k < NSTEP && (FLAG(STEP[k].flag) || ((STEP[k].flag == 0x30 || STEP[k].flag == 0x32) && FLAG(0x0A)))) k++;
    if (k != lk) { printf("frame %d: %s\n", f, k < NSTEP ? STEP[k].what : "the end"); lk = k; since = 0; fflush(stdout); if (k < NSTEP) keep(STEP[k].flag); }
    if (m != lm) { char s[32]; if (is_world(m)) sprintf(s, "World %d", m - 384); else map_name(s, m); printf("  frame %d: %d %s (%d,%d)\n", f, m, s, x, y); lm = m; since = 0; fflush(stdout); }
    if (since == 20000) { printf("  STUCK at map %d (%d,%d) goal %d %d,%d exit %d ways %d%s\n", m, x, y, goal.on, goal.x, goal.y, goal.exit, nway, unsure ? " unsure" : ""); fflush(stdout); C.stopped = 1; }
    if (x == lx && y == ly) still++; else { still = 0; lx = x; ly = y; }
    if (since < 60) return 0;
    do { panel_again = 0; guide(); } while (panel_again); if (!goal.on) return f % 60 < 5 ? PAD_A : 0;
    if ((goal.board || STEP[k].map == AIRSHIP || !strncmp(goal.where, "Press A", 7)) && is_world(m) && !nway) return f % 40 < 5 ? PAD_A : 0;                                              // get on the ship
    if (S.ram[0x1704] > 3 && !strncmp(goal.where, "Land", 4) && nway < 2) return f % 90 < 8 ? PAD_LEFT : f % 90 > 40 && f % 90 < 46 && nway ? PAD_A : 0;
    if (is_world(m) && S.ram[0x1704] > 3 && ((!goal.exit && !nway) || (goal.leave && nway < 2 && f % 300 < 150))) return f % 150 < 5 ? PAD_A : 0;
    static int landing; if (!S.ram[0x1704] || nway > 90) landing = 0;
    if (is_world(m) && S.ram[0x1704] > 1 && S.ram[0x1704] != 3 && nway < (low || m == 385 ? 8 : landing ? 90 : 40) && goal.on && goal.exit && foot_ready()) {      // off it on the nearest grass that has a way to the goal
        landing = 1; foot_search(m, goal.x, goal.y); int best = 9999, bx = x, by = y, size = W[m - 384].size;
        for (int q = 0; q < size * size; q++) { int tx = q % size, ty = q / size; if (fd[ty << 8 | tx] < best && (S.ram[0x1704] == 2 ? rule(m, tx, ty) & 8 : rule(m, tx, ty) & 0x1000 && (m == 386 || (rule(m, tx, ty) & 0x5B) == 0x13)) && !DOOR(node(m, tx, ty))) { best = fd[ty << 8 | tx]; bx = tx; by = ty; } }
        if (S.ram[0x1704] == 2) { if (rule(m, x, y) & 8 && fd[y << 8 | x] != 0xFFFF) return f % 60 < 5 ? PAD_A : 0; }      // the black chocobo lands in woods only
        else if (best < 9999) { if (getenv("DBG")) printf("best %d at %d,%d from %d,%d\n", best, bx, by, x, y); int dx = (bx - x) & (size - 1), dy = (by - y) & (size - 1);
            if (!dx && !dy) return f % 60 < 5 ? PAD_A : 0;
            return dx ? dx > size / 2 ? PAD_LEFT : PAD_RIGHT : dy > size / 2 ? PAD_UP : PAD_DOWN; }
    }
    if (m == 36 && !strncmp(goal.where, "Gate", 4) && since % 1500 < 700) {                                      // the switch beside the gate of Baron Castle
        int ty = y > 27 ? 29 : 18; if (y != ty) return y < ty ? PAD_DOWN : PAD_UP;
        if (x != 14) return x < 14 ? PAD_RIGHT : PAD_LEFT;
        return f % 60 < 20 ? PAD_UP : f % 60 > 30 && f % 60 < 36 ? PAD_A : 0;
    }
    static const u16 D[4] = { PAD_UP, PAD_RIGHT, PAD_DOWN, PAD_LEFT }; int d = side;
    if (m == 33 && !goal.exit) d = abs(goal.x - x) > abs(goal.y - y) ? goal.x > x ? 1 : 3 : goal.y > y ? 2 : 0;
    else if (nway) { for (int i = 0; i < 4; i++) if (((x + DX[i]) & 255) == way[0][0] && ((y + DY[i]) & 255) == way[0][1]) d = i; }
    else if (goal.exit) d = x == 0 ? 3 : x == 31 ? 1 : y == 0 ? 0 : 2;      // off the edge
    side = d;
    static int stray, sd; static u32 rnd = 1;                                                            // somebody stands in the way: walk about a little
    if (still > 200 && !stray) { stray = 40 + (int)(rnd >> 16 & 63); sd = d; }
    if (stray) { if (--stray % 16 == 0) { rnd = rnd * 1103515245u + 12345; sd = (int)(rnd >> 20 & 3); } if (!stray) still = 0; return D[sd]; }
    if (still > 40 && still % 40 < 6 || (m == 33 && f % 20 < 5 && abs(goal.x - x) + abs(goal.y - y) == 1)) return PAD_A;
    return D[d];
}
