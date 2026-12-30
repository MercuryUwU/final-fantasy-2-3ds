// Where to go next. Included by panel.c.
//
// The story: the game keeps a bit for everything that has happened (1280 and on). STEP lists, in story order, the bit, the
// spot where that thing happens, and what to do there. The first step whose bit is not set is the one to show.
//
// The way: a breadth-first search over every tile of every map, from the goal back to everywhere, by the game's own rules
// (what can be walked on, bridges, doors, ways out, the hovercraft, the airships). The maps, doors and rules come from the
// ROM. From the party's tile the numbers then go down all the way to the goal; the last tile of that way on the present map
// (the goal, or the door to take) gets the red dot. The search runs in pieces, one for each time the page is drawn, and stops
// as soon as it reaches the party. When there is no way by the rules there is no dot, only the words.
#define WORLD(w) (384 + (w))
#define FLAG(n) (pram[0x1280 + ((n) >> 3)] >> ((n) & 7) & 1)
enum { AIRSHIP = 1000 };                                        // in place of the map: where the airship stands
static const struct { u8 flag; s16 map; u8 x, y; s16 shut; const char *what, *where, *say; } STEP[] = {
    { 0x04,  52,  3,  4, -1, "Sleep in your own room", "A tower of Baron Castle", "SLEEP HERE" },
    { 0x0D, 108, 27,  4, -1, "Go through the Misty Cave", "North-west of Baron" },
    { 0x0E,   1,  8, 16, -1, "Bring the Package to Mist", "East side of the Misty Cave" },
    { 0x0F,   2, 15, 26, -1, "Take the girl to Kaipo", "North-east of Mist" },
    { 0x02,  18,  4,  6, -1, "See Rosa in Kaipo", "The house on the east side", "TALK HERE" },
    { 0x13, 118, 16, 12, -1, "Beat Octomamm at the lake", "Watery Pass, north of Kaipo" },
    { 0x27,  65, 13, 11, -1, "Go up in Damcyan Castle", "North, behind the waterfalls" },
    { 0x12, 121, 14, 19, -1, "Get the SandRuby", "Antlion cave, by hovercraft" },
    { 0x11,  18,  7,  3, -1, "Heal Rosa in Kaipo", "By hovercraft, south", "TALK HERE" },
    { 0x15, 126, 15, 26, -1, "Go to Mt.Hobs", "East of the Antlion cave" },
    { 0x16, 127, 20, 20, -1, "Cross the top of Mt.Hobs", "Help the monk up there" },
    { 0x1B,  73,  8, 12, -1, "See the King of Fabul", "East of Mt.Hobs", "TALK HERE" },
    { 0x2C,  76, 17,  5, -1, "Rest at the inn in Fabul", "Inside the castle", "SLEEP HERE" },
    { 0x18, WORLD(0), 221, 56, -1, "Board the ship", "On the coast east of Fabul" },
    { 0x1C,  22, 14,  5, -1, "See the Elder of Mysidia", "In the big house up north", "TALK HERE" },
    { 0x1D, 132, 11, 28, -1, "Climb Mt.Ordeals", "East of Mysidia; use fire" },
    { 0x1E, 133, 18, 12, -1, "Climb on up Mt.Ordeals", "Someone you know is there", "TALK HERE" },
    { 0x1F, 135, 14, 10, -1, "Go to the top of Mt.Ordeals", "Save first, a boss waits" },
    { 0x20, 135,  9, 10, -1, "Cross the bridge at the top", "The boss is not done yet" },
    { 0x0B, 135,  6, 10, -1, "Enter the shrine", "At the top of Mt.Ordeals" },
    { 0x21,  22, 14,  5, -1, "Go back to the Elder", "In the big house in Mysidia", "TALK HERE" },
    { 0x05,  11, 14,  4, -1, "Go to the inn in Baron", "Serpent Road, from Mysidia" },
    { 0x09,  42,  6, 10, 36, "Sneak into Baron Castle", "Use the key; old waterway" },
    { 0x06,  44,  8,  3, 36, "Face the King of Baron", "In the King's room", "TALK HERE" },
    { 0x24,  88,  8,  4, -1, "Visit Edward in Toroia", "Castle in the north-west", "TALK HERE" },
    { 0x23, 148, 11,  8, -1, "Get the crystal", "Cave Magnes; no metal gear" },
    { 0x31,  86,  5, 16, -1, "Show the clerics the crystal", "Upstairs in Toroia Castle", "TALK HERE" },
    { 0x25,  88,  8,  4, -1, "Go back to Edward", "In the castle of Toroia", "TALK HERE" },
    { 0x26, AIRSHIP, 0, 0, -1, "Board your airship", "Kain will show the way" },
    { 0x2A, 157, 15, 17, -1, "Climb the Tower of Zot", "Three sisters wait on 5F" },
    { 0x2F, 158,  7,  9, -1, "Meet Golbez", "Higher up in the tower" },
    { 0x0C, 158,  5,  5, -1, "Save Rosa", "Talk to Kain", "TALK HERE" },
    { 0x2B, 159,  7, 10, -1, "Go up and fight Valvalis", "Top of the Tower of Zot" },
    { 0x30, 139,  9,  9, -1, "Use the Magma key in Agart", "Drop it in the well" },
    { 0x32, WORLD(0), 106, 213, -1, "Fly into the big hole", "It opened next to Agart" },
    { 0x07, 265, 10, 11, -1, "See the Dwarf King", "In the Castle of Dwarves", "TALK HERE" },
    { 0x33, 296, 16, 20, -1, "Beat Dr.Lugae", "Tower of Bab-il, to the west", "FIGHT HERE" },
    { 0x19, 301,  5, 10, -1, "Stop the Super Cannon", "Lower in the same tower" },
    { 0x0A, 289, 15, 21, -1, "Leave the tower", "By the entrance on 1F" },
    { 0x36,  36, 23, 19, -1, "See Cid's men in Baron", "They made an airship hook", "TALK HERE" },
    { 0x34, 202, 24,  8, -1, "Go through Cave Eblana", "Carry the hovercraft there" },
    { 0x53, 172, 14, 20, -1, "Go up the Tower of Bab-il", "Go down to B5F" },
    { 0x37, 172, 14, 16, -1, "Fight Rubicant", "Save first", "FIGHT HERE" },
    { 0x38, 287,  9, 21, -1, "Take the airship you find", "Down in the Tower of Bab-il" },
    { 0x3A, 265, 10, 11, -1, "Back to the Dwarf King", "He gives you the Luca key", "TALK HERE" },
    { 0x39, 274,  5,  5, -1, "Visit Cid in his bed", "In the Castle of Dwarves", "TALK HERE" },
    { 0x3C, 324,  4,  2, -1, "Go to the Sealed Cave", "Fly south-west" },
    { 0x40, 345,  9,  7, -1, "Get the Dark Crystal", "At the bottom of the cave" },
    { 0x41, 343, 15,  6, -1, "Leave the Sealed Cave", "Look out for the wall" },
    { 0x3B, 324,  4,  4, -1, "Leave the Sealed Cave", "By the way you came" },
    { 0x3D, 265, 10, 11, -1, "Tell the Dwarf King", "Cid will fit a drill", "TALK HERE" },
    { 0x43,   3, 16, 28, -1, "Fly to Mysidia", "Up by the hole at Agart" },
    { 0x47, 352, 16, 21, -1, "Go to the Moon", "Take the Big Whale" },
    { 0x48, 189,  9, 13, -1, "Stop the Giant of Bab-il", "Fly back in the Big Whale" },
    { 0x56, 370, 15, 15, -1, "Fight Zemus", "Moon, under the palace", "FIGHT HERE" },
};
#define NSTEP ((int)(sizeof STEP / sizeof STEP[0]))

static struct { int on, x, y, exit, leave, route, board; char label[28], say[16], what[40], where[48]; } goal;   // x, y: tile on the present map

// ------------------------------------------------------------------ maps
typedef struct { s16 from, to; u8 fx, fy, tx, ty, back; s16 next; } Warp;      // step on from:fx,fy and stand on to:tx,ty; back: only leads back
enum { NWARP = 2400, NODES = (384 * 1024 + 2 * 65536 + 4096) * 4, RING = 1 << 17 };
static Warp warp[NWARP]; static int nwarp; static s16 land[387];
static u8 (*lay)[1024]; static u16 *dist; static u32 *ring;
static u8 shared[387];                                          // rooms that several places lead to
static int back_from, back_map, back_x, back_y;                            // where the way out of such a room leads now, or back_map -1
static int air[3], hover, bird, low, unsure, shut_map;                      // what the party can use at the moment
static const signed char DX[4] = { 0, 1, 0, -1 }, DY[4] = { -1, 0, 1, 0 };
static u16 r16(u32 a) { return (u16)(g_rom[a] | g_rom[a + 1] << 8); }

static int is_world(int m) { return m >= 384; }
static u32 node(int m, int x, int y) { return ((u32)(m <= 384 ? m * 1024 : 384 * 1024 + (m - 384) * 65536) + (u32)(m < 384 ? y * 32 + x : m == 386 ? y * 64 + x : y * 256 + x)) * 4; }
static void unnode(u32 n, int *m, int *x, int *y) {
    n >>= 2;
    if (n < 384 * 1024) { *m = (int)(n >> 10); *y = n >> 5 & 31; *x = n & 31; return; }
    n -= 384 * 1024; *m = 384 + (int)(n >> 16); n &= 65535;
    if (*m == 386) { *y = (int)(n >> 6); *x = n & 63; } else { *y = (int)(n >> 8); *x = n & 255; }
}
static int rule(int m, int x, int y) {                          // the two bytes of rules for a tile
    if (is_world(m)) return r16(0xA0A80 + 256 * (u32)(m - 384) + 2 * (u32)(wts[m - 384][y][x] & 127));
    return r16(0xA0E00 + 256 * (u32)g_rom[0xA9C86 + 13 * m] + 2 * (u32)(lay[m][y * 32 + x] & 127));
}
static void add_warp(int from, int fx, int fy, int to, int tx, int ty) {
    if (nwarp >= NWARP || to < 0 || to >= 387 || (!is_world(from) && (fx > 31 || fy > 31)) || (!is_world(to) && (tx > 31 || ty > 31))) return;
    warp[nwarp++] = (Warp){ (s16)from, (s16)to, (u8)fx, (u8)fy, (u8)tx, (u8)ty, 0, -1 };
}
static int happens(u32 a, u32 end) {                            // which event a tile starts now: conditions, FF, number, ...
    int last = -1; for (u32 i = a; i < end; i++) if (g_rom[i] == 0xFF) last = (int)i;
    for (u32 i = a; (int)i <= last;) {
        int ok = 1;
        while (g_rom[i] != 0xFF) { if (g_rom[i] == 0xFE) { ok &= FLAG(g_rom[i + 1]); i += 2; } else { ok &= !FLAG(g_rom[i]); i++; } }
        if (ok) return g_rom[i + 1];
        i += 2;
    }
    return 0;
}
// An event that does nothing but bring the party to another place, or walk it there, is a door too
static void event_door(int m, int x, int y, int call) {
    int e = happens(0x97460 + r16(0x97260 + 2 * (u32)call), 0x97460 + r16(0x97262 + 2 * (u32)call)), to = -1, tx = x, ty = y, words = 0;
    for (u32 a = 0x90200 + r16(0x90000 + 2 * (u32)e); e && g_rom[a] != 0xFF;) {
        int c = g_rom[a];
        if (c == 0xFE) {
            int w = g_rom[a + 1]; to = w >= 0xFB ? WORLD(w - 0xFB) : w + (g_rom[a + 4] & 0x80 ? 256 : 0);
            tx = is_world(to) ? g_rom[a + 2] : g_rom[a + 2] & 63; ty = g_rom[a + 3]; a += 5;
        } else if (c == 0xEB) {
            for (int k = 0; k < g_rom[a + 2]; k++) { int o = g_rom[a + 3 + k] - 0xC0; if ((unsigned)o < 4) { tx += DX[o] * g_rom[a + 1]; ty += DY[o] * g_rom[a + 1]; } }
            a += 3 + g_rom[a + 2];
        } else {
            if (c == 0xF2 || c == 0xEC) return;                 // part of the story
            if ((c >= 0xEE && c <= 0xF1) || c == 0xF6) words++;
            if (c >= 0xC0 && c < 0xC4) { tx += DX[c - 0xC0]; ty += DY[c - 0xC0]; }
            a += c < 0xDB ? 1 : c == 0xE2 ? 3 : 2;
        }
    }
    if (to < 0 && !is_world(m) && (abs(tx - x) > 1 || abs(ty - y) > 1) && (unsigned)tx < 32 && (unsigned)ty < 32) to = m;
    if (to >= 0 && words < 3) add_warp(m, x, y, to, tx, ty);
}
static int guide_ready(void) {                                  // maps and doors, once
    static int state; if (state) return state > 0;
    state = -1;
    for (int w = 0; w < 3; w++) if (!world_tiles(w)) return 0;
    lay = malloc(384 * 1024); dist = malloc(NODES * sizeof *dist); ring = malloc(RING * sizeof *ring);
    if (!lay || !dist || !ring) return 0;
    for (int m = 0; m < 384; m++) {
        const u8 *p = &g_rom[0xB8000 + r16(0xB8000 + 2 * (u32)(g_rom[0xA9C85 + 13 * m] + (m & 256))) + (m & 256 ? 0x8000 : 0)];
        for (int n = 0; n < 1024;) { int c = *p++, k = c & 0x80 ? *p++ + 1 : 1; while (k-- && n < 1024) lay[m][n++] = c & 0x7F; }
    }
    // secret doors that a switch opens (event call 1 stands right behind them): count the wall below as open
    for (int m = 0; m < 384; m++) for (u32 a = 0xA8300 + r16(0xA8000 + 2 * (u32)m), b = m < 383 ? 0xA8300 + r16(0xA8002 + 2 * (u32)m) : a; a + 5 <= b && b - a < 400; a += 5) {
        int x = g_rom[a], y = g_rom[a + 1]; if (g_rom[a + 2] != 0xFF || g_rom[a + 3] != 1 || y > 27 || x > 31) continue;
        for (int k = 1; k < 4 && !(rule(m, x, y + k) & 3); k++) lay[m][(y + k) * 32 + x] = lay[m][y * 32 + x];
    }
    // and the gates that a switch beside them (somebody whose event is 0B) opens
    for (int m = 0; m < 384; m++) for (const u8 *p = &g_rom[0x98300 + r16(0x98000 + 2 * (u32)(g_rom[0xA9C87 + 13 * m] + (m & 256)))]; p[0]; p += 4) {
        u32 a = 0x99C00 + r16(0x99800 + 2 * (u32)(p[0] + (m & 256))), b = 0x99C00 + r16(0x99802 + 2 * (u32)(p[0] + (m & 256))); int sw = 0, y = p[2] & 31;
        for (; a + 1 < b; a++) if (g_rom[a] == 0xFF && g_rom[a + 1] == 0x0B) sw = 1;
        for (int x = (p[1] & 31) + 1, e = x + 2; sw && x < e && x < 32 && y > 1 && y < 31; x++)
            if (!(rule(m, x, y) & 7) && !(rule(m, x, y - 1) & 7) && rule(m, x, y - 2) & 3 && rule(m, x, y + 1) & 3) lay[m][y * 32 + x] = lay[m][(y - 1) * 32 + x] = lay[m][(y + 1) * 32 + x];
    }
    return state = 1;
}
static u32 rt, rh;
static void reach(u32 n, int d) { if (dist[n] == 0xFFFF) { dist[n] = (u16)d; ring[rh++ & (RING - 1)] = n; } }
static int way_out(int m, int r) { return !is_world(m) && (r & 0x9000) == 0x1000; }     // back to where the party came in
static int stay;                                                // the Big Whale is not to fly: look for a way on foot from where it stands
static void doors(void) {
    nwarp = 0;
    for (int m = 0; m < 384; m++) {
        u32 a = 0xA8300 + r16(0xA8000 + 2 * (u32)m), b = m < 383 ? 0xA8300 + r16(0xA8002 + 2 * (u32)m) : a;
        for (; a + 5 <= b && b - a < 400; a += 5) {
            const u8 *t = &g_rom[a];
            if (t[2] == 0xFF) event_door(m, t[0], t[1], t[3]);
            else if (t[2] >= 0xFB && t[2] < 0xFE) add_warp(m, t[0], t[1], WORLD(t[2] - 0xFB), t[3], t[4]);
            else if (t[2] < 0xFB) add_warp(m, t[0], t[1], t[2] + (m & 256), t[3] & 63, t[4]);
        }
    }
    for (int w = 0; w < 3; w++) for (int i = 0; i < W[w].ntrig; i++) {
        const u8 *t = &g_rom[W[w].trig + 5 * i]; int to = t[2] + (w ? 256 : 0);
        if (t[2] == 0xFF) event_door(WORLD(w), t[0], t[1], t[3]);
        else if (to != shut_map) add_warp(WORLD(w), t[0], t[1], to, t[3] & 63, t[4]);
    }
    // by air: the hole between the two worlds, and the Big Whale with its crystal
    for (int i = 0; i < 9; i++) {
        int x = i % 3, y = i / 3;
        if (air[0] && (FLAG(0x30) || FLAG(0x3D))) add_warp(WORLD(0), 105 + x, 211 + y, WORLD(1), 113, 18);
        if (air[1] && FLAG(0x3D)) add_warp(WORLD(1), 112 + x, 15 + y, WORLD(0), 106, 215);
    }
    if (pram[0x1724] && pram[0x1727] < 3) {
        int w = pram[0x1727];
        add_warp(WORLD(w), pram[0x1725], pram[0x1726], 303, 3, 13);
        for (int in = 300; in <= 303; in += 3) {              // two maps for its inside: 300 in events, 303 when the party goes aboard
            if (!stay) add_warp(in, 7, 6, WORLD(w), pram[0x1725], pram[0x1726]);      // the controls: fly
            if (FLAG(0x47) && !FLAG(0x48)) add_warp(in, 7, 10, 181, 9, 10);       // the Giant appears as soon as they set off
            else if (w == 0) add_warp(in, 7, 10, WORLD(2), 19, 39); else add_warp(in, 7, 10, WORLD(0), 34, 227);
        }
    }
    for (int i = 0; i < 387; i++) { land[i] = -1; shared[i] = 0; }
    for (int i = 0; i < nwarp; i++) { warp[i].next = land[warp[i].to]; land[warp[i].to] = (s16)i; }
    for (int i = 0; i < nwarp; i++) for (int k = land[warp[i].from]; k >= 0; k = warp[k].next) if (warp[k].from == warp[i].to) warp[i].back = 1;
    for (int m = 0; m < 384; m++) {                             // the way out goes back to the door the party came in by: does more than one lead in?
        int first = -1;
        for (int i = land[m]; i >= 0; i = warp[i].next) if (!warp[i].back) {
            if (first >= 0 && (warp[i].from != warp[first].from || abs(warp[i].fx - warp[first].fx) + abs(warp[i].fy - warp[first].fy) > 4)) shared[m] = 1;
            first = i;
        }
    }
}
static void exits(int t, int d) {                               // every way out of map t is d steps from the goal
    int border = !(g_rom[0xA9C88 + 13 * t] & 0x80);
    for (int y = 0; y < 32; y++) for (int x = 0; x < 32; x++) {
        int r = rule(t, x, y), out = way_out(t, r);
        if (!out && !(border && r & 7 && (x == 0 || y == 0 || x == 31 || y == 31))) continue;
        u32 f = node(t, x, y); for (u32 k = out; k < 4; k++) reach(f + k, d);
    }
}
static u8 *is_land;                                             // one bit a tile: some door leads here
#define LAND(n) (is_land[(n) >> 5] >> ((n) >> 2 & 7) & 1)
static u8 *is_door;                                             // one bit a tile: stepping on it takes the party away
#define DOOR(n) (is_door[(n) >> 5] >> ((n) >> 2 & 7) & 1)

// ------------------------------------------------------------------ the search
static int step_ok(int m, int from, int L, int to) {            // from, to: rules of the two tiles; L: height of the party
    if (is_world(m)) return (from & to & 0x41) || (hover && m == 384 && from & to & 0x10);
    if (from & 4) return (to & 3 & L) || to & 4;
    return (to & ((from & 3) | 4)) != 0;
}
// On a world the party also flies (state 2). The Falcon keeps off the lava until Cid has changed it, the black chocobo off the mountains.
static int fly_ok(int m, int r) { int w = m - 384; return stay && w == 2 ? 0 : air[w] ? r & 0x80 : low && w == 1 ? r & 0x20 : bird && w == 0 ? r & 0x04 : 0; }
static int land_ok(int m, int r) { return fly_ok(m, r) && (bird && !air[0] && m == 384 ? r & 0x08 : r & 0x1000); }
static int ship_door(const Warp *w) { return is_world(w->to); }     // flown through: the hole between the worlds
static int ship_lands(const Warp *w) { return is_world(w->from) || w->from == 300 || w->from == 303; }
static int near_xy(int m, int *x, int *y, int k) {
    *x += DX[k]; *y += DY[k];
    if (is_world(m)) { int n = W[m - 384].size - 1; *x &= n; *y &= n; return 1; }
    return (unsigned)*x < 32 && (unsigned)*y < 32;
}
// State 0 of a tile: the party has just been put there (a door does not take it away again). 1-3: it walked there, at that height.
static void search_from(int m, int x, int y) {
    if (!is_door) is_door = malloc(NODES / 32);
    if (!is_land) is_land = malloc(NODES / 32);
    rt = rh = 0; if (!is_door || !is_land) return;
    memset(dist, 0xFF, NODES * sizeof *dist); memset(is_door, 0, NODES / 32); memset(is_land, 0, NODES / 32); rt = rh = 0;
    for (int i = 0; i < nwarp; i++) {
        u32 n = node(warp[i].from, warp[i].fx, warp[i].fy); is_door[n >> 5] |= (u8)(1 << (n >> 2 & 7));
        n = node(warp[i].to, warp[i].tx, warp[i].ty); is_land[n >> 5] |= (u8)(1 << (n >> 2 & 7));
    }
    u32 g = node(m, x, y); for (int s = 0; s < 4; s++) reach(g + (u32)s, 0);
}
static int stand(int m, int x, int y);
static int found(int m, int x, int y) {                         // has the search come to the party yet?
    int L = pram[0x06D2] & 3;
    return dist[node(m, x, y) + (u32)(!is_world(m) && rt != rh && rule(m, x, y) & 4 && L && L < 3 ? L : stand(m, x, y))] != 0xFFFF;
}
// Goes on for some tiles, or until it reaches the party; the rest is only done when the party goes where nothing is known yet
static void search_on(int count, int pm, int px0, int py0) {
    int m, x, y;
    while (rt != rh && count-- > 0) {
        if (!(count & 63) && found(pm, px0, py0)) return;
        u32 n = ring[rt++ & (RING - 1)]; int d = dist[n] + 1, s = n & 3;
        unnode(n, &m, &x, &y);
        int here = rule(m, x, y);
        if ((s == 0 || (s == 2 && is_world(m))) && LAND(n)) for (int i = land[m]; i >= 0; i = warp[i].next) if (warp[i].tx == x && warp[i].ty == y) {   // doors that lead here
            if (s == 2 && !ship_lands(&warp[i])) continue;
            u32 f = node(warp[i].from, warp[i].fx, warp[i].fy);
            if (is_world(warp[i].from)) reach(f + (ship_door(&warp[i]) ? 2 : 1), d); else for (u32 k = 1; k < 4; k++) reach(f + k, d);
        }
        if (s == 0 && DOOR(n)) {                                // and the ways out of the map that this tile leads into
            for (int i = 0; i < nwarp; i++) if (warp[i].from == m && warp[i].fx == x && warp[i].fy == y && !is_world(warp[i].to) && !warp[i].back && !shared[warp[i].to]) exits(warp[i].to, d);
            if (back_map >= 0 && m == back_map && x == back_x && y == back_y) exits(back_from, d);
        }
        if (is_world(m)) {
            if (d > 1 && land_ok(m, here)) { if (s == 2) { reach(n - 2, d); reach(n - 1, d); } else if (s == 1) reach(n + 1, d); }      // board, land
            if ((s == 2 || d == 1) && fly_ok(m, here)) for (int k = 0; k < 4; k++) { int px = x, py = y; near_xy(m, &px, &py, k); if (fly_ok(m, rule(m, px, py))) reach(node(m, px, py) + 2, d); }
            if (s >= 2 && !(d == 1 && s == 2)) continue;
        }
        if (s == 0 && d > 1) continue;                          // nobody walks into state 0
        for (int k = 0; k < 4; k++) {
            int px = x, py = y; if (!near_xy(m, &px, &py, k)) continue;
            u32 p = node(m, px, py); int r = rule(m, px, py);
            for (int L = 0; L < 4; L++) {
                if (L && (DOOR(p) || way_out(m, r) || (L > 1 && is_world(m)))) break;      // gone before it could walk on
                int h = is_world(m) ? 1 : r & 4 ? (L ? L : 3) : r & 3;
                if (L && !is_world(m) && L != h) continue;
                if (!((d == 1 || DOOR(n)) && !is_world(m) && !(here & 7)) && !step_ok(m, r, h, here)) continue;   // the goal may be a well, a crystal ...
                int after = is_world(m) ? 1 : here & 4 ? h : here & 7 ? here & 3 : s;
                if (d > 1 && after != s) continue;
                reach(p + (u32)L, d);
            }
        }
    }
}
static int stand(int m, int x, int y) {                         // state of the party on its tile, by the nearest way to the goal
    u32 n = node(m, x, y); int r = rule(m, x, y), best = 0;
    if (is_world(m) && pram[0x1704] && pram[0x1704] != 1 && pram[0x1704] != 3) return 2;
    if (is_world(m) || !(r & 4)) { int s = is_world(m) ? 1 : r & 3; return dist[n] <= dist[n + (u32)s] ? 0 : s; }
    int L = pram[0x06D2] & 3;                                   // on or below a bridge: the game knows the height
    if (L && L < 3 && dist[n + (u32)L] != 0xFFFF) return L;
    for (int s = 0; s < 4; s++) if (dist[n + (u32)s] < dist[n + (u32)best]) best = s;
    return best;
}

// ------------------------------------------------------------------ from the party to the goal
static u8 way[1024][2]; static int nway, fly_n;                        // tiles of the way on the present map
static void follow(int m, int x, int y) {                       // fills way[] and goal.x, y, exit, leave
    int s = stand(m, x, y), d = dist[node(m, x, y) + (u32)s]; nway = 0; fly_n = -1;
    goal.on = 0; goal.exit = goal.leave = 0; goal.label[0] = 0;
    if (d == 0xFFFF) return;
    int to = -1;
    while (d > 0) {
        int r = rule(m, x, y), h = is_world(m) ? 1 : r & 4 ? (s ? s : 3) : r & 3, found = 0;
        u32 n = node(m, x, y);
        if (is_world(m)) {                                      // in the air, or down to the ground, or on board
            int over = -1; if (s == 2 && DOOR(n)) for (int i = 0; i < nwarp; i++) if (warp[i].from == m && warp[i].fx == x && warp[i].fy == y && ship_door(&warp[i]) && dist[node(warp[i].to, warp[i].tx, warp[i].ty) + 2] < d) over = warp[i].to;
            if (over >= 0) { to = over; break; }
            if (land_ok(m, r) && dist[n + (s == 2 ? 1 : 2)] < d) { s = s == 2 ? 1 : 2; d = dist[n + (u32)s]; if (s == 1) fly_n = nway; continue; }
            if (s == 2) {
                for (int k = 0; k < 4 && !found; k++) {
                    int qx = x, qy = y; near_xy(m, &qx, &qy, (k + goal.route) & 3); u32 b = node(m, qx, qy) + 2;
                    if (dist[b] < d && (d == 1 || fly_ok(m, rule(m, qx, qy)))) { x = qx; y = qy; d = dist[b]; goal.route = (k + goal.route) & 3; found = 1; }
                }
                if (!found) break;
                if (nway < 1024) { way[nway][0] = (u8)x; way[nway++][1] = (u8)y; }
                continue;
            }
        }
        if (s && DOOR(n)) {
            for (int i = 0; i < nwarp && !found; i++) if (warp[i].from == m && warp[i].fx == x && warp[i].fy == y && dist[node(warp[i].to, warp[i].tx, warp[i].ty)] < d) { to = warp[i].to; found = 1; }
            break;
        }
        for (int k = 0; k < 4 && !found; k++) {
            int qx = x, qy = y; if (!near_xy(m, &qx, &qy, (k + goal.route) & 3)) continue;
            int q = rule(m, qx, qy); if (!step_ok(m, r, h, q) && !(!(q & 7) && (d == 1 || DOOR(node(m, qx, qy))))) continue;
            int a = is_world(m) ? 1 : q & 4 ? h : q & 3; if (!a) a = 1;
            u32 b = node(m, qx, qy) + (u32)a;
            if (dist[b] < d) { x = qx; y = qy; s = a; d = dist[b]; goal.route = (k + goal.route) & 3; found = 1; }
        }
        if (!found) {                                           // off the edge of the map or a way out: where to?
            int near = 65535; to = -2;
            for (int i = land[m]; i >= 0; i = warp[i].next) { int q = dist[node(warp[i].from, warp[i].fx, warp[i].fy)]; if (!warp[i].back && q < near) { near = q; if (!is_world(warp[i].from)) to = warp[i].from; else to = -2; } }
            if (shared[m] && back_from == m) to = is_world(back_map) ? -2 : back_map;
            break;
        }
        if (nway < 1024) { way[nway][0] = (u8)x; way[nway++][1] = (u8)y; }
    }
    // of a wide way out keep showing the same tile while the party walks towards it
    static int sm = -1, st, sx, sy; if (to != -1 && sm == m && st == to && abs(sx - x) + abs(sy - y) <= 3 && nway > 3) { x = sx; y = sy; } sm = to != -1 ? m : -1; st = to; sx = x; sy = y;
    goal.on = 1; goal.x = x; goal.y = y; goal.exit = to != -1; goal.leave = to == -2 || is_world(to);
    if (is_world(m) && to >= 0 && !is_world(to)) { if (map_name(goal.label, to) < 0) goal.label[0] = 0; if (to == 303) strcpy(goal.label, "Big Whale"); }
}
// ------------------------------------------------------------------ on foot on a world map
// follow() counts on the hovercraft and the airships. While the party walks, this finds the way by land, or shows the ship to board.
static u16 *fd, *fring; static int fd_key = -1;
static int foot_ready(void) { if (!fd) fd = malloc(65536 * sizeof *fd); if (!fring) fring = malloc(65536 * sizeof *fring); return fd && fring; }
static void foot_search(int m, int tx, int ty) {
    int key = m << 16 | ty << 8 | tx; if (key == fd_key) return;
    fd_key = key; memset(fd, 0xFF, 65536 * sizeof *fd); u32 rt = 0, rh = 0;
    fd[ty << 8 | tx] = 0; fring[rh++] = (u16)(ty << 8 | tx);
    while (rt != rh) {
        u32 n = fring[rt++]; int x = n & 255, y = (int)(n >> 8), r = rule(m, x, y);
        for (int k = 0; k < 4; k++) {
            int px = x, py = y; near_xy(m, &px, &py, k); u32 p = (u32)(py << 8 | px);
            if (fd[p] != 0xFFFF || !(rule(m, px, py) & r & 0x41)) continue;
            fd[p] = (u16)(fd[n] + 1); if (!DOOR(node(m, px, py))) fring[rh++] = (u16)p;     // through no other door
        }
    }
}
static void foot_way(int m, int x, int y) {
    nway = 0;
    for (int d = fd[y << 8 | x]; d > 0 && d != 0xFFFF; d--) for (int k = 0; k < 4; k++) {
        int qx = x, qy = y; near_xy(m, &qx, &qy, k); if (fd[qy << 8 | qx] != d - 1 || !(rule(m, x, y) & rule(m, qx, qy) & 0x41) || (d > 1 && DOOR(node(m, qx, qy)))) continue;
        x = qx; y = qy; if (nway < 1024) { way[nway][0] = (u8)x; way[nway++][1] = (u8)y; }
        break;
    }
}
static void on_foot(int m, int x, int y, int enterprise, int falcon) {
    static const u16 at[5] = { 0x171D, 0x1721, 0x1725, 0x1713, 0x1719 }; static const char *const name[5] = { "airship", "airship", "Big Whale", "chocobo", "hovercraft" };
    int w = m - 384, size = W[w].size, ship = -1, near = 99999, foot = 0xFFFF;
    if (!foot_ready()) return;
    for (int i = 0; i < 5; i++) {                               // the nearest ship, best one that can be walked to
        if (!(i == 0 ? enterprise : i == 1 ? falcon : i < 4 ? pram[at[i] - 1] : pram[at[i] - 1] && !air[w]) || (i == 3 ? 0 : pram[at[i] + 2]) != w) continue;
        int dx = abs(pram[at[i]] - x), dy = abs(pram[at[i] + 1] - y); if (dx > size / 2) dx = size - dx; if (dy > size / 2) dy = size - dy;
        foot_search(m, pram[at[i]], pram[at[i] + 1]); int walk = fd[y << 8 | x], d = walk != 0xFFFF ? walk : 1000 + dx + dy;
        if (d < near) { near = d; ship = i; foot = walk; }
    }
    foot_search(m, goal.x, goal.y); int d = fd[y << 8 | x];     // walk, or go back to the ship? only an airship is worth it if the goal can be walked to
    if (d != 0xFFFF && (d <= 40 || ship < 0 || ship == 4 || ship == 2 || foot == 0xFFFF || d < 2 * foot)) { foot_way(m, x, y); return; }
    if (ship < 0) return;
    goal.x = pram[at[ship]]; goal.y = pram[at[ship] + 1]; goal.exit = goal.leave = 0; goal.label[0] = 0; goal.board = 1; strcpy(goal.say, "BOARD HERE");
    foot_search(m, goal.x, goal.y); foot_way(m, x, y);
    if (!near) snprintf(goal.where, sizeof goal.where, "Press A to board the %s", name[ship]);
    else { int dx = (goal.x - x) & (size - 1), dy = (goal.y - y) & (size - 1); if (dx > size / 2) dx -= size; if (dy > size / 2) dy -= size; snprintf(goal.where, sizeof goal.where, "Board the %s: %s", name[ship], rpg_compass(dx, dy)); }
}
enum { GUIDE_PIECE = 60000 };                                    // tiles looked at in one go
static void guide(void) {
    static int was = -1; int k = 0, m = pram[0x1700] < 3 ? WORLD(pram[0x1700]) : pram[0x1702] + (pram[0x1701] ? 256 : 0);
    int x = pram[0x1706], y = pram[0x1707];
    goal.on = goal.board = 0; goal.what[0] = goal.where[0] = 0;
    while (k < NSTEP && (FLAG(STEP[k].flag) || ((STEP[k].flag == 0x30 || STEP[k].flag == 0x32) && FLAG(0x0A)))) k++;    // these two are cleared again
    if (k == NSTEP || !guide_ready()) return;
    if (!is_world(m) && (x > 31 || y > 31)) return;
    snprintf(goal.what, sizeof goal.what, "%s", STEP[k].what); snprintf(goal.where, sizeof goal.where, "%s", STEP[k].where); strcpy(goal.say, STEP[k].say ? STEP[k].say : "GO HERE");
    int gm = STEP[k].map, gx = STEP[k].x, gy = STEP[k].y;
    if (gm == AIRSHIP) { gm = WORLD(pram[0x171F] < 3 ? pram[0x171F] : 0); gx = pram[0x171D]; gy = pram[0x171E]; }
    if (STEP[k].flag == 0x23 && !pram[0x1712] && pram[0x1704] != 2 && (m < 140 || m > 148)) {     // only the black chocobo can land at the cave
        gm = 33; gx = 17; gy = 19; strcpy(goal.what, "Find the black chocobo"); strcpy(goal.where, "Forest north of Toroia"); strcpy(goal.say, "GET ON HERE");
    }
    if (STEP[k].flag == 0x47 && pram[0x1724] && (m == 386 || pram[0x1727] == 2)) { strcpy(goal.what, "Go into the crystal palace"); strcpy(goal.where, "On the Moon"); }
    if (m == 370) strcpy(goal.where, "Cecil must use the Crystal");
    int carry = 0;                                              // the hovercraft hangs under the airship to Cave Eblana (06D0: on the hook)
    if (STEP[k].flag == 0x34 && m == 384 && pram[0x1718]) {
        int hx = pram[0x1719], hy = pram[0x171A];
        if (pram[0x06D0]) { gm = 384; gx = 34; gy = 231; carry = 1; strcpy(goal.what, "Drop it near Cave Eblana"); strcpy(goal.where, "Press A at the red dot"); strcpy(goal.say, "DROP HERE"); }
        else if (abs(hx - 24) > 30 || abs(hy - 231) > 30) { gm = 384; gx = hx; gy = hy; carry = 1; strcpy(goal.what, "Fetch the hovercraft"); strcpy(goal.where, "Fly over it and press A"); }
        else if (pram[0x1704] > 3) { gm = 384; gx = hx; gy = hy; carry = 1; strcpy(goal.where, "Land beside the hovercraft"); }
        else carry = 2;
    }
    bird = pram[0x1704] == 2 || pram[0x1712]; int enterprise = pram[0x171C] && !FLAG(0x32), falcon = pram[0x1720] != 0;
    int ride = pram[0x1704], here = pram[0x1700], ew = ride == 4 ? here : pram[0x171F], fw = ride == 5 ? here : pram[0x1723], bw = ride == 6 ? here : pram[0x1727];    // the worlds of the ships: noted when they land
    hover = pram[0x1718] != 0;
    air[0] = (enterprise && ew == 0) || (falcon && fw == 0) || (pram[0x1724] && bw == 0);
    if (pram[0x1704] == 2 || (bird && (STEP[k].flag == 0x23 || STEP[k].flag == 0x31))) air[0] = 0;
    air[1] = falcon && fw == 1 && FLAG(0x39); air[2] = pram[0x1724]; if (bw == 2) air[0] = air[0] || pram[0x1724];
    low = falcon && fw == 1 && !air[1];
    if (falcon && FLAG(0x3D)) air[0] = air[1] = 1;
    if (carry == 2) air[0] = enterprise = falcon = 0;
    int key = k | air[0] << 8 | air[1] << 9 | air[2] << 10 | hover << 11 | bird << 15 | low << 7 | (pram[0x1724] ? bw + 1 : 0) << 12 | (gx ^ gy) << 16;
   
    int whale = m == 300 || m == 303 ? 1 + (pram[0x1725] ^ pram[0x1726] << 4) : 0; static int was_whale;
    int top = pram[0x172C] - 3, bm = -1, bx = 0, by = 0, anew = 0;        // the places to go back to are a stack, 3 bytes each
    if (key != was || whale != was_whale) {
        was_whale = whale; was = key; shut_map = STEP[k].shut; back_map = -1;
        stay = whale; doors(); anew = 1;
    }
    if (!is_world(m) && shared[m] && top >= 0 && top < 96) {
        const u8 *b = &pram[0x172E + top]; bm = b[0] >= 0xFB ? WORLD(b[0] - 0xFB) : b[0] + (m & 256); bx = is_world(bm) ? b[1] : b[1] & 63; by = b[2];
    }
    if (!is_world(m) && shared[m] && (bm != back_map || bx != back_x || by != back_y || back_from != m)) { back_map = bm; back_x = bx; back_y = by; back_from = m; anew = 1; }
    if (anew) search_from(gm, gx, gy);
    static int map_now = -1; unsure = 0;
    if (!found(m, x, y) && rt != rh) {
        if (map_now != m) { map_now = m; panel_again = 1; return; }      // the map itself comes first
        search_on(GUIDE_PIECE, m, x, y);
    }
    map_now = m;
    if (dist[node(m, x, y) + (u32)stand(m, x, y)] == 0xFFFF) {
        if (rt != rh) { panel_again = 1; return; }                       // go on next time
        if (stay) { stay = 0; doors(); search_from(gm, gx, gy); panel_again = 1; return; }
        unsure = 1; nway = 0; if (gm != m) return;                       // no way by the rules: only show what is on this map for certain
        goal.on = 1; goal.x = gx; goal.y = gy; goal.exit = goal.leave = 0; goal.label[0] = 0; return;
    }
    follow(m, x, y);
    if (gm == 33 && m == 33) {                                  // the birds run about: the nearest black one
        int near = 99; nway = 0;
        for (int i = 0; i < 12; i++) { const u8 *b = &pram[0x900 + 15 * i]; int d = abs(b[4] - x) + abs(b[6] - y); if (b[7] == 0xCD && d < near) { near = d; goal.x = b[4]; goal.y = b[6]; } }
    }
    if (is_world(m) && goal.on && !pram[0x1704]) on_foot(m, x, y, enterprise, falcon);
    if (is_world(m) && goal.on && goal.exit && !nway && goal.x == x && goal.y == y && !strcmp(goal.label, "Big Whale")) strcpy(goal.where, "Press A to go aboard");
    if (goal.on && goal.exit) strcpy(goal.say, goal.leave && !is_world(m) ? "LEAVE HERE" : "GO HERE");
    if (is_world(m) || !goal.on || !goal.exit) return;
    const char *c = rpg_compass(goal.x - x, goal.y - y);
    if ((m == 300 || m == 303) && (goal.y == 10 || goal.y == 6) && goal.x == 7) snprintf(goal.where, sizeof goal.where, goal.y == 6 ? "Fly: use the controls in front" : "Use the crystal in the middle"), strcpy(goal.say, "PRESS A HERE");
    else if (goal.leave) snprintf(goal.where, sizeof goal.where, "First leave here%s%s", c[0] ? ": " : "", c);
    else snprintf(goal.where, sizeof goal.where, "To the red dot%s%s", c[0] ? ": " : "", c);
    if (m == 36 && goal.exit && ((y > 27 && goal.y < 27) || (y > 17 && y < 23 && x < 20 && goal.y == 15))) snprintf(goal.where, sizeof goal.where, "Gate shut? Switch to its left");
}
