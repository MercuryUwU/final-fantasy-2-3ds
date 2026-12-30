// Checks the guide of Final Fantasy II without playing: for every step of the story, with the flags of all steps before it
// set, is there a way by the game's rules from the place where the step before happened? Prints the doors on the way.
//   gcc -O2 -Iruntime -Ibuild test/ff2_guide.c runtime/{panel,rpg,font}.c -o /tmp/guide && /tmp/guide ff2.sfc
#include "../games/ff2/panel.c"
#include <time.h>
Snes S; Ppu P; Cpu C; u8 *g_rom; u32 g_rom_size;
static const char *mn(int m) { static char b[4][40]; static int i; char s[32]; i = (i + 1) & 3; if (is_world(m)) snprintf(b[i], 40, "World%d", m - 384); else { map_name(s, m); snprintf(b[i], 40, "%d %s", m, s); } return b[i]; }
static void put(int m, int x, int y) { if (is_world(m)) { pram[0x1700] = (u8)(m - 384); pram[0x1701] = (u8)(m - 384); pram[0x1704] = 3; } else { pram[0x1700] = 3; pram[0x1701] = m > 255; pram[0x1702] = (u8)m; } pram[0x1706] = (u8)x; pram[0x1707] = (u8)y; }
static void flag(int f, int v) { pram[0x1280 + (f >> 3)] &= (u8)~(1 << (f & 7)); pram[0x1280 + (f >> 3)] |= (u8)(v << (f & 7)); }
static void vehicle(int a, int w, int x, int y) { pram[a] = 1; pram[a + 1] = (u8)x; pram[a + 2] = (u8)y; pram[a + 3] = (u8)w; }
int main(int c, char **v) {
    FILE *f = fopen(v[1], "rb"); u8 *r = malloc(0x100000); if (fread(r, 1, 0x100000, f) != 0x100000) return 1;
    g_rom = r; int bad = 0;
    // where the party is when a step begins, if that is not where the step before ended: flag, map, x, y
    static const s16 start[][4] = { { 0x04, 42, 13, 10 }, { 0x0D, 384, 102, 158 }, { 0x0F, 384, 103, 119 }, { 0x02, 16, 20, 14 }, { 0x13, 18, 4, 6 }, { 0x12, 384, 117, 57 }, { 0x15, 18, 5, 4 }, { 0x2C, 72, 4, 1 }, { 0x18, 79, 5, 4 }, { 0x1C, 384, 145, 200 },
        { 0x1E, 132, 9, 26 }, { 0x21, 135, 6, 10 }, { 0x24, 384, 102, 155 }, { 0x26, 88, 8, 5 }, { 0x2A, 152, 15, 24 }, { 0x30, 384, 102, 155 }, { 0x32, 139, 9, 11 }, { 0x41, 345, 9, 9 }, { 0x07, 385, 102, 83 }, { 0x33, 265, 10, 12 }, { 0x31, 148, 11, 12 }, { 0x25, 86, 5, 16 }, { 0x0A, 293, 16, 9 }, { 0x36, 384, 106, 212 }, { 0x34, 384, 102, 155 },
        { 0x3A, 385, 48, 16 }, { 0x3C, 274, 5, 5 }, { 0x43, 274, 5, 5 }, { 0x47, 384, 153, 199 }, { 0x48, 352, 16, 20 }, { 0x56, 386, 19, 39 } };
    for (int k = 0; k < NSTEP; k++) {
        int fl = STEP[k].flag, m, x, y;
        if (k) { flag(STEP[k - 1].flag, 1); m = STEP[k - 1].map; x = STEP[k - 1].x; y = STEP[k - 1].y; } else m = x = y = 0;
        for (int i = 0; i < (int)(sizeof start / sizeof start[0]); i++) if (start[i][0] == fl) { m = start[i][1]; x = start[i][2]; y = start[i][3]; }
        if (fl == 0x12) vehicle(0x1718, 0, 117, 58);
        if (fl == 0x24) vehicle(0x171C, 0, 102, 155);
        pram[0x1712] = fl == 0x23 || fl == 0x31; if (fl == 0x32) flag(0x32, 0);
        if (fl == 0x07) vehicle(0x171C, 1, 100, 80);
        if (fl == 0x0A) { flag(0x32, 0); flag(0x32, 1); }
        if (fl == 0x36) { flag(0x32, 0); flag(0x30, 0); vehicle(0x171C, 0, 106, 215); }
        if (fl == 0x3A) vehicle(0x1720, 1, 48, 16);
        if (fl == 0x47) vehicle(0x1724, 0, 150, 199);
        if (fl == 0x48) vehicle(0x1724, 2, 19, 39);
        if (fl == 0x56) vehicle(0x1724, 2, 19, 39);
        if (is_world(m) && fl == 0x33) vehicle(0x171C, 1, 100, 80);
        put(m, x, y); if (fl == 0x36) pram[0x1704] = 4; struct timespec a, b; clock_gettime(CLOCK_MONOTONIC, &a); do { panel_again = 0; guide(); } while (panel_again); clock_gettime(CLOCK_MONOTONIC, &b);
        printf("%02X %-28s | %-32s from %s %d,%d  %.0f ms, %u tiles seen, distance %d%s\n", fl, STEP[k].what, STEP[k].where, mn(m), x, y, (double)(b.tv_sec - a.tv_sec) * 1e3 + (double)(b.tv_nsec - a.tv_nsec) / 1e6, rh, dist[node(m, x, y) + (u32)stand(m, x, y)], unsure ? "  UNSURE" : "");
        if (text_w(&font_11, STEP[k].what) > 175 || text_w(&font_11, STEP[k].where) > 175) printf("   TOO WIDE %d %d\n", text_w(&font_11, STEP[k].what), text_w(&font_11, STEP[k].where));
        bad += unsure;
        for (int n = 0; n < 60; n++) {
            put(m, x, y); if (is_world(m) && fl == 0x36 && !n) pram[0x1704] = 4; do { panel_again = 0; guide(); } while (panel_again);
            if (!goal.on) { printf("   NO WAY\n"); bad++; break; }
            if (!goal.exit) { printf("   > goal %d,%d after %d steps\n", goal.x, goal.y, nway); break; }
            int gx = goal.x, gy = goal.y, d = 65535, to = -1, tx = 0, ty = 0; u32 g = node(m, gx, gy);
            if (DOOR(g)) { for (int i = 0; i < nwarp; i++) if (warp[i].from == m && warp[i].fx == gx && warp[i].fy == gy) { int q = dist[node(warp[i].to, warp[i].tx, warp[i].ty)]; if (q < d) d = q, to = warp[i].to, tx = warp[i].tx, ty = warp[i].ty; } }
            else for (int i = land[m]; i >= 0; i = warp[i].next) { int q = dist[node(warp[i].from, warp[i].fx, warp[i].fy)]; if (q < d) d = q, to = warp[i].from, tx = warp[i].fx, ty = warp[i].fy; }
            printf("   %s %d,%d (%s)%s -> %s %d,%d\n", mn(m), gx, gy, goal.where, goal.label, to < 0 ? "?" : mn(to), tx, ty);
            if (to < 0) { bad++; break; }
            m = to; x = tx; y = ty;
        }
    }
    printf("%d problems, %d doors\n", bad, nwarp);
    (void)c; return bad != 0;
}
