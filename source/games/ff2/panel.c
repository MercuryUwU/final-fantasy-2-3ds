// Final Fantasy II: a map of where you are with the party beside it (the enemies during a battle), where to go next, and
// the items.
// Names, maps and tiles are read from the player's own ROM; nothing of them is in here.
#include "rpg.h"
#include <stdlib.h>

const char *const panel_tabs[] = { "Map", "Items", NULL };

enum { FIELD, BATTLE, MENU };
static volatile int scene, reading;
static u16 vcopy[0x8000], ccopy[256];           // video memory of the last map that was on screen
static volatile int vback, vmist;             // vmist: what lies in front of the map is see-through, like fog
                                                //                     // where the tile map of the background behind the map is, 0 = none
static volatile int vworld = -1, vmap, vserial; // world the copy shows (3 = inside), its map number, a count of copies

static u32 rd(const u8 *p, int n) { u32 v = 0; while (n--) v = v << 8 | p[n]; return v; }

void panel_tick(void) {
    static int wait;
    if (C.dp == 0x0600) scene = FIELD; else if (C.dp == 0) scene = BATTLE; else if (C.dp == 0x0100) scene = MENU; else return;
    if (scene != FIELD || P.forcedBlank || !P.brightness) { wait = 0; return; }
    if (P.brightness < 15) return;
    // The number of the map changes well before its picture: until the screen has been dark once, the video memory is still the old
    // map's. (A loaded save state brings everything at once.)
    static int num = -1, hold; int now = S.ram[0x1700] < 3 ? 0x400 + S.ram[0x1700] : S.ram[0x1702] | (S.ram[0x1701] ? 256 : 0);
    static int loads; if (loads != snes_loads) { loads = snes_loads; num = now; wait = hold = 0; }
    if (!wait) hold = 0; else if (now != num) hold = 200;
    num = now; if (hold) { hold--; if (hold) return; wait = 0; }
    if (++wait < 4 || (wait != 4 && wait % 64 != 24) || reading) return;     // as soon as a new map is on the screen, and now and then
    int w = S.ram[0x1700];
    if (w > 3 || (w < 3) != (P.mode == 7)) return;
    memcpy(vcopy, P.vram, sizeof vcopy); memcpy(ccopy, P.cgram, sizeof ccopy);
    int m = S.ram[0x1702] + (S.ram[0x1701] ? 256 : 0); if (vworld != w || vmap != m) panel_again = 1;
    vback = w == 3 && P.layer[1].mainScreenEnabled && P.bgLayer[1].tilemapWider && P.bgLayer[1].tilemapHigher ? P.bgLayer[1].tilemapAdr : 0;
    vmist = P.halfColor && P.mathEnabled[1]; vworld = w; vmap = m; vserial++;
}

// 06B1 is set while an event runs (talk and scenes). The routine at 8BE7 waits for A or B; only the text windows use it,
// between two pages. The questions (Yes / No, inns, shops) read the buttons in other places, so they are never answered.
int game_talk(void) {
    if (C.dp != 0x0600) return -1;
    if (!S.ram[0x06B1]) return 0;
    return C.pb == 0 && C.pc >= 0x8BE7 && C.pc <= 0x8BEF ? 2 : 1;
}

void game_where(char *out, int size) {
    if (C.dp == 0) snprintf(out, (size_t)size, "battle");
    else if (C.dp == 0x0100) snprintf(out, (size_t)size, "menu");
    else if (S.ram[0x1700] < 3) snprintf(out, (size_t)size, "world %d", S.ram[0x1700]);
    else snprintf(out, (size_t)size, "map %d", S.ram[0x1702] + (S.ram[0x1701] ? 256 : 0));
}

// ------------------------------------------------------------------ text
static void name(char *out, const u8 *s, int n) {
    int k = 0;
    for (int i = 0; i < n && s[i]; i++) {
        int c = s[i]; char a = ' ';
        if (c >= 0x42 && c < 0x5C) a = (char)('A' + c - 0x42);
        else if (c >= 0x5C && c < 0x76) a = (char)('a' + c - 0x5C);
        else if (c >= 0x80 && c < 0x8A) a = (char)('0' + c - 0x80);
        else if (c >= 0xC0 && c < 0xCA) a = "'.-_!?%/:,"[c - 0xC0];
        else if (c < 0x42) continue;                            // the small pictures in front of item names
        if (a == ' ' && !k) continue;
        out[k++] = a;
    }
    while (k && out[k - 1] == ' ') k--;
    out[k] = 0;
}
static int map_name(char *out, int map) {                       // 0-383; returns the number of the name
    int id = g_rom[0xA9C8F + 13 * map]; const u8 *s = &g_rom[0xA9620];
    for (int i = 0; i < id; i++) { while (*s) s++; s++; }
    name(out, s, 24);
    if (id > 120 || !strcmp(out, "D")) { out[0] = 0; return -1; }
    return id;
}
static const u8 *member(int i) {                                // one of the five places, NULL when empty
    const u8 *c = &pram[0x1000 + 64 * i];
    return c[0] & 0x1F && c[2] && c[2] < 100 ? c : NULL;
}
static void title(const char *place) { char s[16]; snprintf(s, sizeof s, "%lu GP", (unsigned long)rd(&pram[0x16A0], 3)); rpg_title(place, s); }
static int playing(void) { for (int i = 0; i < 5; i++) if (member(i)) return 1; return 0; }

// ------------------------------------------------------------------ party
static const u16 *face(int cls) {                               // 32 x 32, three colour planes, 8 colours for each class
    static u16 pic[17][1024]; static u8 have[17];
    if (cls > 16) cls = 0;
    if (!have[cls]) for (int t = 0; t < 16; t++) for (int y = 0; y < 8; y++) for (int x = 0; x < 8; x++) {
        const u8 *p = &g_rom[0xED3C0 + 384 * cls + 24 * t]; int b = 7 - x;
        int c = (p[2 * y] >> b & 1) | (p[2 * y + 1] >> b & 1) << 1 | (p[16 + y] >> b & 1) << 2;
        const u8 *q = &g_rom[0x686D0 + 16 * cls + 2 * c];
        pic[cls][(t / 4 * 8 + y) * 32 + t % 4 * 8 + x] = snes_rgb(q[0] | q[1] << 8);
    }
    have[cls] = 1;
    return pic[cls];
}
static void party(void) {
    static const char *const st[8] = { "Poison", "Blind", "Mute", "Pig", "Small", "Toad", "Stone", "Swoon" };
    static const u8 order[5] = { 1, 3, 0, 4, 2 };               // from top to bottom as the game's menu shows them
    RpgMember m[5]; char nm[5][8]; int n = 0;
    for (int k = 0; k < 5; k++) {
        int i = order[k]; const u8 *c = member(i); if (!c) continue;
        const u8 *b = scene == BATTLE ? &pram[0x2000 + 128 * i] : c;        // a battle keeps its own copy
        int bit = 7; while (bit >= 0 && !(b[3] >> bit & 1)) bit--;
        name(nm[n], &pram[0x1500 + 6 * g_rom[0x8456 + (c[0] & 0x1F)]], 6);
        m[n] = (RpgMember){ nm[n], c[2], (int)rd(b + 7, 2), (int)rd(b + 9, 2), (int)rd(b + 11, 2), (int)rd(b + 13, 2), bit < 0 ? NULL : st[bit],
            face(b[3] & 0x20 ? 16 : b[3] & 8 ? 14 : c[1] & 15), 32, 32 };
        n++;
    }
    rpg_party(m, n);
}

// ------------------------------------------------------------------ enemies
static void enemies(void) {
    RpgEnemy e[8]; char nm[8][12]; int n = 0;
    for (int i = 0; i < 8; i++) {
        int t = pram[0x29B5 + i]; const u8 *b = &pram[0x2280 + 128 * i];
        int hp = (int)rd(b + 7, 2), hpm = (int)rd(b + 9, 2);
        if (t > 2 || !hpm || !hp) continue;
        name(nm[n], &g_rom[0x71800 + 8 * pram[0x29AD + t]], 8);
        e[n] = (RpgEnemy){ nm[n], hp, hpm }; n++;
    }
    rpg_enemies(e, n);
}

// ------------------------------------------------------------------ maps
static const struct { u32 rows, ptr, tiles, trig; int size, ntrig; } W[3] = {
    { 0xB0480, 0xB0000, 0xA0000, 0xCFE66, 256, 58 }, { 0xB4480, 0xB0200, 0xA0200, 0xCFF88, 256, 17 }, { 0xB6180, 0xB0400, 0xA0400, 0xCFFDD, 64, 7 } };
static u8 (*wts[3])[256];                                        // tile numbers of the worlds
static u8 wcol[128][16][3];                                     // the tiles of the world, 4 x 4 pixels each
static int zoom;

static int world_tiles(int w) {
    if (wts[w]) return 1;
    u8 (*o)[256] = calloc(256, 256); int n = W[w].size;
    if (!o) return 0;
    for (int y = 0; y < n; y++) {
        const u8 *p = &g_rom[W[w].rows + rd(&g_rom[W[w].ptr + 2 * y], 2)];
        for (int x = 0; x < n;) {
            int c = *p++;
            if (c == 0xFF) { while (x < n) o[y][x++] = 0; break; }
            if (c & 0x80) { for (int k = *p++ + 1; k-- && x < n;) o[y][x++] = c & 0x7F; }
            else {
                o[y][x++] = (u8)c;
                if (w == 0 && !(c & 0x8F) && c < 0x40) for (int k = 0; k < 3 && x < n; k++) o[y][x++] = (u8)(0x70 + (c >> 4) * 3 + k);
            }
        }
    }
    wts[w] = o;
    return 1;
}
static void world_colours(int w) {                              // every tile made 4 x 4 pixels, each the average of what it covers
    static int done = -1; if (done == vserial || vworld != w) return;
    for (int t = 0; t < 128; t++) for (int i = 0; i < 16; i++) {
        int x = i & 3, y = i >> 2, ch = g_rom[W[w].tiles + 128 * ((y >> 1) << 1 | x >> 1) + t], r = 0, g = 0, b = 0;
        for (int k = 0; k < 16; k++) { int c = ccopy[vcopy[ch * 64 + ((y & 1) * 4 + (k >> 2)) * 8 + (x & 1) * 4 + (k & 3)] >> 8]; r += c & 31; g += c >> 5 & 31; b += c >> 10 & 31; }
        wcol[t][i][0] = (u8)(r / 2); wcol[t][i][1] = (u8)(g / 2); wcol[t][i][2] = (u8)(b / 2);
    }
    done = vserial;
}
// the piece of a world map that v shows; kept until something changes. Smaller scales take the average of the points they cover
static void world_picture(int w, RpgView v, int h, int whole) {
    static u16 pic[RPG_MW * RPG_MH]; static RpgView pv; static int ps = -1, pw; int n = W[w].size;
    if (ps != vserial || pw != w || memcmp(&pv, &v, sizeof v)) {
        ps = vserial; pw = w; pv = v; u8 (*wtile)[256] = wts[w];
        int two = v.num >= 4 * v.den ? 0 : v.num >= 2 * v.den ? 1 : 2, k = 1 << two;     // k x k points for one pixel
        static s16 cx[RPG_MW * 4], cy[RPG_MH * 4];              // worked out once: the console has no fast division
        for (int i = 0; i < RPG_MW * k; i++) cx[i] = (s16)(i * 4 * v.den / (v.num * k));
        for (int i = 0; i < h * k; i++) cy[i] = (s16)(i * 4 * v.den / (v.num * k));
        for (int y = 0; y < h; y++) for (int x = 0; x < RPG_MW; x++) {
            int r = 0, g = 0, b = 0, tx = v.x0 + (cx[x << two] >> 2);
            if (whole && (tx < 0 || tx >= (w == 1 ? 128 : n))) { pic[y * RPG_MW + x] = rgb(12, 16, 40); continue; }
            for (int j = 0; j < k; j++) {
                int fy = cy[(y << two) + j]; const u8 *row = wtile[(v.y0 + (fy >> 2)) & (n - 1)];
                for (int i = 0; i < k; i++) { int fx = cx[(x << two) + i]; const u8 *c = wcol[row[(v.x0 + (fx >> 2)) & (n - 1)] & 127][(fy & 3) << 2 | (fx & 3)]; r += c[0]; g += c[1]; b += c[2]; }
            }
            pic[y * RPG_MW + x] = rgb(r >> 2 * two, g >> 2 * two, b >> 2 * two);
        }
    }
    for (int x = 0; x < RPG_MW; x++) { u16 *o = &bfb[x * 240 + 239 - RPG_MY]; for (int y = 0; y < h; y++) o[-y] = pic[y * RPG_MW + x]; }
}
#include "guide.h"
static u16 last_map[RPG_MW * RPG_MH]; static int have_last;       // the map as it was drawn last, for the moment when the next one is not there yet
static void keep_map(void) { for (int x = 0; x < RPG_MW; x++) for (int y = 0; y < RPG_MH; y++) last_map[x * RPG_MH + y] = bfb[x * 240 + 239 - RPG_MY - y]; have_last = 1; }
static void old_map(void) { for (int x = 0; have_last && x < RPG_MW; x++) for (int y = 0; y < RPG_MH; y++) bfb[x * 240 + 239 - RPG_MY - y] = last_map[x * RPG_MH + y]; }
static void world_map(int w) {
    char s[32]; int px = pram[0x1706], py = pram[0x1707], n = W[w].size, h = RPG_MH;
    rpg_area(h);
    if (world_tiles(w)) world_colours(w);
    if (!wts[w] || vworld != w) { old_map(); return; }
    int gx = goal.x, gy = goal.y;
    if (goal.on) { gx = px + ((gx - px + n / 2) & (n - 1)) - n / 2; gy = py + ((gy - py + n / 2) & (n - 1)) - n / 2; } else gx = px, gy = py;
    RpgView v = { 0, 0, 4, 1 };
    if (zoom) { int used = w == 1 ? 128 : n; v.num = h; v.den = used; v.x0 = -(RPG_MW * used / h - used) / 2; }
    else {                                                      // as near as it goes with the party and the goal both in sight
        static const u8 z[5][2] = { { 4, 1 }, { 3, 1 }, { 2, 1 }, { 3, 2 }, { 1, 1 } }; int k = 0;
        while (k < 4 && ((abs(gx - px) + 6) * z[k][0] / z[k][1] > RPG_MW - 10 || (abs(gy - py) + 8) * z[k][0] / z[k][1] > h - 10)) k++;
        v.num = z[k][0]; v.den = z[k][1];
        v.x0 = (px + gx) / 2 - RPG_MW * v.den / v.num / 2; v.y0 = (py + gy) / 2 - h * v.den / v.num / 2;
        if (n == 256) {
            int sh = h * v.den / v.num, sw = RPG_MW * v.den / v.num;
            if (py >= 0 && v.y0 < 0) v.y0 = 0;
            if (v.y0 > n - sh) v.y0 = n - sh;
            if (gx >= 0 && v.x0 < 0) v.x0 = 0;
            if (gx < n && v.x0 > n - sw) v.x0 = n - sw;
        }
    }
    world_picture(w, v, h, zoom);
    int half = v.num / v.den / 2, best = 10000; char near[32] = "";
    #define VX(X) rpg_vx(v, v.x0 + (((X) - v.x0) & (n - 1)))
    #define VY(Y) rpg_vy(v, v.y0 + (((Y) - v.y0) & (n - 1)))
    for (int i = 0; i < W[w].ntrig; i++) {
        const u8 *t = &g_rom[W[w].trig + 5 * i]; int m = t[2] + (w ? 256 : 0), id;
        if (t[2] == 0xFF) continue;
        id = map_name(s, m);
        int dx = abs(t[0] - px), dy = abs(t[1] - py), d = dx * dx + dy * dy;
        if (id >= 22 && d < best) { best = d; strcpy(near, s); }
    }
    keep_map(); int yx = VX(px) + half, yy = VY(py) + half;
    rpg_you(yx, yy);
    if (goal.on) rpg_goal(rpg_vx(v, gx) + half, rpg_vy(v, gy) + half, goal.say);
    title(best < 20 ? near : w == 0 ? "Overworld" : w == 1 ? "Underworld" : "Moon");
}
// One tile of the present map, 16 x 16, with the background showing through its holes, made t x t
static void tile_pixel(int e, int x, int y, int *c) {
    int fx = e & 0x4000 ? x : 7 - x, fy = e & 0x8000 ? 7 - y : y; const u16 *t = &vcopy[((e & 0x3FF) * 16 + fy) & 0x7FFF];
    int v = (t[0] >> fx & 1) | (t[0] >> (fx + 8) & 1) << 1 | (t[8] >> fx & 1) << 2 | (t[8] >> (fx + 8) & 1) << 3;
    if (v) *c = ccopy[(e >> 10 & 7) << 4 | v];
}
static void tile_picture(u16 *o, int t, int id, const u16 *back) {
    int rgb3[256][3], at[36]; for (int i = 0; i < t * 3; i++) at[i] = i * 32 / (t * 6);
    for (int i = 0; i < 256; i++) {
        int x = i & 15, y = i >> 4, q = (y >> 3) << 1 | x >> 3, c = ccopy[0];
        int e = (int)rd(&pram[0x14800 + 0x100 * q + 2 * id], 2), front = back && back[q] & 0x2000 && !(e & 0x2000);
        if (back && !front) tile_pixel(back[q], x & 7, y & 7, &c);
        tile_pixel(e, x & 7, y & 7, &c);
        if (front && !vmist) tile_pixel(back[q], x & 7, y & 7, &c);      // fog in front is left away: the map is easier to read
        rgb3[i][0] = c & 31; rgb3[i][1] = c >> 5 & 31; rgb3[i][2] = c >> 10 & 31;
    }
    for (int y = 0; y < t; y++) for (int x = 0; x < t; x++) {
        int r = 0, g = 0, b = 0;
        for (int k = 0; k < 9; k++) { const int *p = rgb3[at[y * 3 + k / 3] * 16 + at[x * 3 + k % 3]]; r += p[0]; g += p[1]; b += p[2]; }
        o[y * t + x] = rgb(r * 255 / 279, g * 255 / 279, b * 255 / 279);
    }
}
// What belongs to the place the party is in: everything joined to its tile without the empty filling in between. Other rooms that
// share the same map are left out. in[]: 1 for such a tile; b: x0, y0, x1, y1 around them
static u8 in[1024];
static int empty_tile(int id) {                                 // one dark colour all over
    int first = -1;
    for (int i = 0; i < 256; i++) {
        int x = i & 15, y = i >> 4, c = ccopy[0]; int k = vcopy[(vback + (y >> 3) * 32 + (x >> 3)) & 0x7FFF]; if (vback && !(vmist && k & 0x2000)) tile_pixel(k, x & 7, y & 7, &c);
        tile_pixel((int)rd(&pram[0x14800 + 0x100 * ((y >> 3) << 1 | x >> 3) + 2 * id], 2), x & 7, y & 7, &c);
        if (first < 0) first = c; if (c != first || (c & 31) > 3 || (c >> 5 & 31) > 3 || (c >> 10 & 31) > 3) return 0;
    }
    return 1;
}
static void room(int map, const u8 *L, int px, int py, int *b) {
    static u16 q[1024]; static u8 none[128]; static int none_of = -1; int n = 0;
    if (none_of != vserial) { none_of = vserial; for (int i = 0; i < 128; i++) { int e = g_rom[0xA9C88 + 13 * map] & 0x7F; none[i] = (u8)(i == e || (empty_tile(e) && empty_tile(i))); } }
    int dark = py < 32 && px < 32 && none[L[py * 256 + px] & 0x7F];       // in a secret passage: show what is around it as well
    memset(in, 0, sizeof in); b[0] = b[1] = 0; b[2] = b[3] = 31;
    if (px > 31 || py > 31 || !guide_ready()) { memset(in, 1, sizeof in); return; }
    b[0] = b[2] = px; b[1] = b[3] = py;
    if (dark && !empty_tile(L[py * 256 + px] & 0x7F)) {         // out on the open ground around the houses: all of it
        memset(in, 1, sizeof in);
        for (int y = 0; y < 32; y++) for (int x = 0; x < 32; x++) if (!none[L[y * 256 + x] & 0x7F]) { if (x < b[0]) b[0] = x; if (x > b[2]) b[2] = x; if (y < b[1]) b[1] = y; if (y > b[3]) b[3] = y; }
        return;
    }
    q[n++] = (u16)(py * 32 + px); in[q[0]] = 1;
    for (int i = 0; i < n; i++) for (int k = 0; k < 9; k++) {
        int x = q[i] % 32 + k % 3 - 1, y = q[i] / 32 + k / 3 - 1; if ((unsigned)x > 31 || (unsigned)y > 31 || in[y * 32 + x] || (none[L[y * 256 + x] & 0x7F] && !(dark && rule(map, x, y) & 7))) continue;
        in[y * 32 + x] = 1; q[n++] = (u16)(y * 32 + x);
        if (x < b[0]) b[0] = x; if (x > b[2]) b[2] = x; if (y < b[1]) b[1] = y; if (y > b[3]) b[3] = y;
    }
}
static void inside_map(void) {
    enum { BIG = 12 };                                          // a tile is 6 to 12 pixels wide, as large as the room allows
    static u16 pic[36 * 6 * 36 * 6 + 60 * 60], tp[128][BIG * BIG]; static u32 pic_key; static u16 behind[128][4]; static u8 have[128];
    char big[40], sub[32]; int map = pram[0x1702] + (pram[0x1701] ? 256 : 0), px = pram[0x1706], py = pram[0x1707];
    const u8 *L = &pram[0x15C71];                               // 32 x 32 tiles, 256 bytes a row
    rpg_area(RPG_MH);
    if (vworld == 3 && vmap == map) {
        int b[4]; room(map, L, px, py, b);
        int bw = b[2] - b[0] + 1, bh = b[3] - b[1] + 1, t = 2 * RPG_MW / (2 * bw + 1) < 2 * RPG_MH / (2 * bh + 1) ? 2 * RPG_MW / (2 * bw + 1) : 2 * RPG_MH / (2 * bh + 1);
        t = t < 6 ? 6 : t > BIG ? BIG : t;
        int fw = RPG_MW / t + 2, fh = RPG_MH / t + 2;           // smaller than the space: filled up all around with the empty tile
        int fitx = bw * t <= RPG_MW, fity = bh * t <= RPG_MH, mx2 = b[0] + b[2] + 1, my2 = b[1] + b[3] + 1;
        if (bw * t < RPG_MW) { b[0] -= (fw - bw + 1) / 2; bw = fw + 1; }
        if (bh * t < RPG_MH) { b[1] -= (fh - bh + 1) / 2; bh = fh + 1; }
        u32 key = (u32)map * 31 + (u32)vserial; key = key * 33 + (u32)t; for (int i = 0; i < 4; i++) key = key * 33 + (u32)b[i];
        for (int y = 0; y < 32; y++) for (int x = 0; x < 32; x++) key = key * 33 + L[y * 256 + x];
        if (key != pic_key) {
            pic_key = key; memset(have, 0, sizeof have);
            for (int ty = 0; ty < bh; ty++) for (int tx = 0; tx < bw; tx++) {
                int mx = b[0] + tx, my = b[1] + ty, out = (unsigned)mx > 31 || (unsigned)my > 31 || !in[my * 32 + mx], id = out ? g_rom[0xA9C88 + 13 * map] & 0x7F : L[my * 256 + mx] & 0x7F; u16 back[4] = { 0 };
                if (vback) for (int i = 0; i < 4; i++) { int cx = mx * 2 + (i & 1), cy = my * 2 + (i >> 1); back[i] = vcopy[(vback + (cy >> 5 & 1) * 0x800 + (cx >> 5 & 1) * 0x400 + (cy & 31) * 32 + (cx & 31)) & 0x7FFF]; }
                if (!have[id] || memcmp(behind[id], back, sizeof back)) { tile_picture(tp[id], t, id, vback ? back : NULL); memcpy(behind[id], back, sizeof back); have[id] = 1; }
                for (int y = 0; y < t; y++) memcpy(&pic[(ty * t + y) * bw * t + tx * t], &tp[id][y * t], (size_t)t * 2);
            }
        }
        // the middle of the view: the room itself if it all fits, else the party with the goal
        #define AT(X, B) (((X) - (B)) * t + t / 2)
        int x = AT(px, b[0]), y = AT(py, b[1]), gx = goal.on ? AT(goal.x, b[0]) : x, gy = goal.on ? AT(goal.y, b[1]) : y;
        int vx = (mx2 - 2 * b[0]) * t / 2, vy = (my2 - 2 * b[1]) * t / 2;
        RpgView v = rpg_map_goal(pic, bw * t, bh * t, bw * t, fitx ? vx : x, fity ? vy : y, fitx ? vx : gx, fity ? vy : gy, RPG_MH);
        keep_map();
        if (px < 32 && py < 32) rpg_you(x - v.x0, RPG_MY + y - v.y0);
        if (goal.on) rpg_goal(gx - v.x0, RPG_MY + gy - v.y0, goal.say);
    } else old_map();
    int id = map_name(sub, map); big[0] = 0;
    // a floor or a shop: the name of the place it belongs to is the last one with a real name
    // (or, right after loading, the one whose entrance the game will put the party back at)
    static char place[32]; static int place_world = -1;
    int back = pram[0x172E] - 0xFB;
    if (!place[0] && pram[0x172C] && back >= 0 && back < 3) for (int i = 0; i < W[back].ntrig; i++) {
        const u8 *t = &g_rom[W[back].trig + 5 * i];
        if (t[2] != 0xFF && t[0] == pram[0x172F] && t[1] == pram[0x1730]) { map_name(place, t[2] + (back ? 256 : 0)); place_world = pram[0x1701]; break; }
    }
    if ((id >= 32 || (id >= 22 && id < 27)) && !strstr(sub, "Room") && !strstr(sub, "Shop")) { strcpy(place, sub); place_world = pram[0x1701]; sub[0] = 0; }
    if (place_world == pram[0x1701]) strcpy(big, place);
    if (!big[0]) { strcpy(big, sub); sub[0] = 0; }
    if (sub[0] && text_w(&font_14, big) + text_w(&font_14, sub) < 200) { strcat(big, ", "); strncat(big, sub, sizeof big - strlen(big) - 1); }
    title(big);
}

// ------------------------------------------------------------------ items
static int item_page;
static int item_list(u8 (*out)[2]) {
    int n = 0;
    for (int i = 0; i < 48; i++) { const u8 *p = &pram[0x1440 + 2 * i]; if (p[0] && p[1] && p[0] < 0xFE) { out[n][0] = p[0]; out[n++][1] = p[1]; } }
    return n;
}
// the game shows the kind of thing as a small picture before the name; here it is a word after it
static const char *kind(int c) {
    static const char *const a[] = { "Claw", "Rod", "Staff", "Sword", "Sword", "Sword", "Spear", "Knife", "Katana", "Star", "Boomerang",
        "Axe", "Wrench", "Harp", "Bow", "Arrow", "", "Whip", "Shield", "Helmet", "Armor", "Glove", "", "", "Summon" };
    static const char *const b[] = { "Tent", "Potion", "Robe", "Ring", "Crystal", "Key", "Tail" };
    return c >= 0x29 && c <= 0x41 ? a[c - 0x29] : c >= 0x79 && c <= 0x7F ? b[c - 0x79] : "";
}
static void items(void) {
    u8 it[48][2]; char nm[48][12], tm[24]; const char *names[48], *kinds[48]; int count[48], n = item_list(it);
    for (int i = 0; i < n; i++) {
        const u8 *p = &g_rom[0x78000 + 9 * it[i][0]];
        name(nm[i], p, 9); names[i] = nm[i]; count[i] = it[i][1];
        kinds[i] = kind(p[0]); if (strstr(nm[i], kinds[i])) kinds[i] = "";
    }
    u32 t = rd(&pram[0x16A4], 3); snprintf(tm, sizeof tm, "Items   (time %lu:%02lu)", (unsigned long)(t / 3600), (unsigned long)(t / 60 % 60));
    title(tm);
    item_page %= rpg_list(names, kinds, count, n, item_page, "No items");
}

void panel_draw(int tab) {
    reading = 1; __sync_synchronize();
    if (!playing()) text_c(&font_14, 160, 100, "Start or load a game first.", RPG_GREY);
    else if (tab == 1) items();
    else {
        party();
        if (scene == BATTLE) { title("Battle"); enemies(); }
        else {
            guide();
            if (pram[0x1700] < 3) world_map(pram[0x1700]); else inside_map();
            rpg_next(goal.what, goal.where);
        }
    }
    __sync_synchronize(); reading = 0;
}
int panel_tap(int tab, int x, int y) {
    (void)y;
    if (tab == 0 && x < RPG_MW) zoom ^= 1;
    if (tab == 1) item_page++;
    return 1;
}
