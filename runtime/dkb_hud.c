// Bananza HUD elements shown, hidden or dynamic (#704): hud_counters, hud_objective and hud_hearts in dkb.ini.
//
// The game's pane builder (patch set hudpanes, recomp/patches-dkb100.txt and patches-dkb458752.txt) calls pane_built
// through patch page +0x2d0 with each new nn::ui2d pane in x0. Two of them lead to the elements:
//   HudMain's N_ReturnBalloon_00, whose siblings under N_All are the counters (N_Gold_00, N_Chip_00, ...) and the
//     objective line (N_Hint_00); each counter has a T_Num_00 text box and the objective a T_Hint_00 inside its parts;
//   HudStatus's L_Hp_00, the hearts' parts pane (GaugeHp_L), whose parent N_Hp_00 holds the hearts.
// Each present (dkb_hud_tick, nvn_api_obj.c nvnQueuePresentTexture) fades an element by its pane alpha (+0x59): the
// game's In/Out animations write that byte only while they run, and the pane's children take its alpha (the panes
// carry the influenced-alpha flag), so a write lasts until the game's own next In or Out. A value that differs from
// the one written last is the game's; it becomes the element's base and the fade multiplies it, so the game's Out
// (cutscenes, photo mode, hud_minimal) still wins. A hidden element gets alpha 0: 1 is not enough, since the HUD is
// drawn with its alpha lifted (#704: 1 of 255 showed the hidden counters and objective at about 15%). The game's Out
// ends at 0 too, so a 0 read back where we also wrote 0 counts as the game's when it was lowering the alpha in the last
// tenth of a second (OUT_NS): its Out steps down a little every frame, and then its base becomes 0. Dynamic shows
// an element for a few seconds after it changes, and when the HUD is built:
//   counters and objective: their text (UTF-16 at the text box's +0xd8) differs from the last present's;
//   hearts: the gauge's N_All moved (the Damage animation shakes it) or N_Shortage_00 is visible (low health).
// Pane fields (3.2.0 and 1.0.0): name at +0xb0 (24 bytes), parent at +0x18, child list head at +0x20 (first child's
// node at +0x28, each node at child+8, next at node+8), translate at +0x30, flags at +0x58 (bit 0 visible).
// A pane is re-checked before every write: readable, same vtable and name, same parent, and still in that parent's
// child list, so a freed pane (its vtable and name survive the free) is dropped, not written.
// ponytail: the writes come at present time, after the game's frame: while one of the game's In animations runs (10
// frames, after a cutscene or a menu) it sets the alpha before each draw, so a hidden or faded element shows at the
// game's alpha for that long. Hooking the layout's own calculate step would close that; the alpha byte is the cheap way.
#include <stdint.h>
#include <string.h>
#include "cfg.h"
#include "host.h"
#include "dispatch.h"

enum { MODE_SHOWN, MODE_DYNAMIC, MODE_HIDDEN };
enum { G_COUNTERS, G_OBJECTIVE, G_HEARTS, G_N };
static const char *const g_cfg[G_N] = {"DKB_HUD_COUNTERS", "DKB_HUD_OBJECTIVE", "DKB_HUD_HEARTS"};
static const uint64_t g_hold_ns[G_N] = {4000000000ull, 8000000000ull, 4000000000ull};
#define FADE_NS 250000000ull
#define OUT_NS 100000000ull   // the game lowered the alpha this recently: its Out is running

typedef struct {
    const char *name, *text_name;   // pane under HudMain's N_All (or the hearts' N_Hp_00), its text box
    int group;
    uint64_t pane, vt, parent, text, watch;   // watch: the hearts' gauge N_All
    uint16_t last_text[24];
    float last_xy[2];
    uint64_t changed_ns, out_ns;      // out_ns: the game last lowered the alpha (its Out)
    float fade;                       // 1 shown .. 0 hidden; below 0: start at the mode's target
    uint8_t base, wrote, touched;
} Elem;

static Elem el[] = {
    {"N_Gold_00", "T_Num_00", G_COUNTERS},          {"N_Chip_00", "T_Num_00", G_COUNTERS},
    {"N_Item_00", "T_Num_00", G_COUNTERS},          {"N_ReturnBalloon_00", "T_Num_00", G_COUNTERS},
    {"N_BottleLife_00", "T_Num_00", G_COUNTERS},    {"N_BottleAdrenaline_00", "T_Num_00", G_COUNTERS},
    {"N_CannonBarrel_00", "T_Num_00", G_COUNTERS},  {"N_Hint_00", "T_Hint_00", G_OBJECTIVE},
    {"N_Hp_00", NULL, G_HEARTS},
};
enum { NE = sizeof el / sizeof el[0], HEARTS = NE - 1, NCAND = 4 };
// The last NCAND HudMain N_ReturnBalloon_00 and HudStatus L_Hp_00 panes built (another layout may use the name), and
// a count of them: a HudMain rebuilt at the same address is still a new one.
static _Atomic uint64_t hud_cand[NCAND], hp_cand[NCAND];
static _Atomic unsigned hud_gen, hp_gen;
static int hud_on;   // the patch set is in this build (Bananza)

static int ok(uint64_t p, uint64_t n) { return p && mem_guest_readable(p, n) == 1; }
static int name_is(uint64_t p, const char *n) { return !strncmp((const char *)(uintptr_t)(p + 0xb0), n, 24); }

static void pane_built(Cpu *c) {
    uint64_t p = c->x[0];
    if (!ok(p, 0xc8)) return;
    const char *n = (const char *)(uintptr_t)(p + 0xb0);
    if (n[0] == 'N' && name_is(p, "N_ReturnBalloon_00")) hud_cand[hud_gen++ % NCAND] = p;
    else if (n[0] == 'L' && name_is(p, "L_Hp_00")) hp_cand[hp_gen++ % NCAND] = p;
}

// The child of p named n, searching depth more levels below the children; *budget caps the nodes visited in all, so
// a list in freed memory (a node linked to itself) ends the search.
static uint64_t child_named(uint64_t p, const char *n, int depth, int *budget) {
    if (!ok(p, 0xc8)) return 0;
    uint64_t head = p + 0x20, node = LD64(p + 0x28);
    for (; node != head && --*budget > 0 && ok(node, 16); node = LD64(node + 8)) {
        uint64_t ch = node - 8;
        if (!ok(ch, 0xc8)) return 0;
        if (name_is(ch, n)) return ch;
        if (depth > 0) {
            uint64_t r = child_named(ch, n, depth - 1, budget);
            if (r) return r;
        }
    }
    return 0;
}

static uint64_t find(uint64_t p, const char *n, int depth) {
    int budget = 512;
    return child_named(p, n, depth, &budget);
}

static void bind(Elem *e, uint64_t p, uint64_t text, uint64_t watch) {
    memset(e->last_text, 0, sizeof e->last_text);
    e->pane = p, e->vt = p ? LD64(p) : 0, e->parent = p ? LD64(p + 0x18) : 0, e->text = text, e->watch = watch;
    e->touched = 0, e->fade = -1;          // no fade at a stage load
    e->changed_ns = kern_now_ns();         // dynamic: shown for a moment when the HUD appears
}

// Still the pane bound: readable, same vtable, name and parent, and listed among the parent's children.
static int alive(const Elem *e) {
    uint64_t p = e->pane;
    return ok(p, 0xc8) && LD64(p) == e->vt && name_is(p, e->name) && LD64(p + 0x18) == e->parent &&
           find(e->parent, e->name, 0) == p;
}

// Binds the newest candidates that are linked into their layouts; one that never links (another layout's pane of the
// same name, or one already freed) is skipped when a newer one comes, and costs one check a present until then.
static void resolve(void) {
    static unsigned hud_seen, hp_seen;
    unsigned g = hud_gen;
    for (unsigned k = 0; g != hud_seen && k < NCAND && k < g; k++) {
        uint64_t h = hud_cand[(g - 1 - k) % NCAND];
        if (!ok(h, 0xc8) || !name_is(h, "N_ReturnBalloon_00")) continue;
        uint64_t all = LD64(h + 0x18);
        if (!ok(all, 0xc8) || !name_is(all, "N_All") || !find(all, "N_Gold_00", 0) || !find(all, "N_Chip_00", 0)) continue;
        hud_seen = g;   // HudMain's, built and linked
        for (int i = 0; i < NE; i++) {
            if (el[i].group == G_HEARTS) continue;
            uint64_t p = find(all, el[i].name, 0);
            bind(&el[i], p, p ? find(p, el[i].text_name, 6) : 0, 0);
        }
        rt_log("hud: HudMain panes found (counters, objective)");
    }
    g = hp_gen;
    for (unsigned k = 0; g != hp_seen && k < NCAND && k < g; k++) {
        uint64_t s = hp_cand[(g - 1 - k) % NCAND];
        if (!ok(s, 0xc8) || !name_is(s, "L_Hp_00")) continue;
        uint64_t hp = LD64(s + 0x18);
        if (!ok(hp, 0xc8) || !name_is(hp, "N_Hp_00")) continue;
        uint64_t gauge_all = find(s, "N_All", 3);
        if (!gauge_all) continue;
        hp_seen = g;
        bind(&el[HEARTS], hp, find(s, "N_Shortage_00", 3), gauge_all);
        rt_log("hud: HudStatus hearts found");
    }
}

static int changed(Elem *e) {
    if (e->group == G_HEARTS) {
        int moved = 0;
        if (ok(e->watch, 0x40)) {
            float xy[2];
            memcpy(xy, (const void *)(uintptr_t)(e->watch + 0x30), sizeof xy);
            moved = e->touched && (xy[0] != e->last_xy[0] || xy[1] != e->last_xy[1]);
            memcpy(e->last_xy, xy, sizeof xy);
        }
        int low = ok(e->text, 0x60) && (LD8(e->text + 0x58) & 1);   // N_Shortage_00 visible
        return moved || low;
    }
    if (!ok(e->text, 0xe0)) return 0;
    uint64_t s = LD64(e->text + 0xd8);
    if (!ok(s, sizeof e->last_text)) return 0;
    uint16_t now[24];
    memcpy(now, (const void *)(uintptr_t)s, sizeof now);
    for (int k = 0; k < 24; k++)
        if (!now[k]) { memset(now + k, 0, (size_t)(24 - k) * 2); break; }
    int d = memcmp(now, e->last_text, sizeof now) != 0;
    memcpy(e->last_text, now, sizeof now);
    return d;
}

void dkb_hud_tick(void) {
    if (!hud_on) return;
    static int mode[G_N] = {-1, -1, -1}, any;
    static unsigned seen_ver;
    static uint64_t last_ns;
    unsigned ver = cfg_version();
    if (mode[0] < 0 || ver != seen_ver) {
        seen_ver = ver, any = 0;
        for (int g = 0; g < G_N; g++) {
            const char *v = cfg_value(g_cfg[g]);
            mode[g] = !v ? MODE_SHOWN : !strcmp(v, "dynamic") ? MODE_DYNAMIC : !strcmp(v, "hidden") ? MODE_HIDDEN : MODE_SHOWN;
            any |= mode[g] != MODE_SHOWN;
        }
    }
    int touched = 0;
    for (int i = 0; i < NE; i++) touched |= el[i].touched;
    resolve();   // also with every element shown: a later switch finds the panes bound
    if (!any && !touched) return;   // the game's HUD as it is: nothing to read or write
    uint64_t now = kern_now_ns(), dt = last_ns ? now - last_ns : 0;
    last_ns = now;
    float step = (float)dt / (float)FADE_NS;
    for (int i = 0; i < NE; i++) {
        Elem *e = &el[i];
        int m = mode[e->group];
        if (!e->pane) continue;
        if (!alive(e)) { e->pane = 0; continue; }
        if (changed(e)) e->changed_ns = now;
        if (m == MODE_SHOWN && !e->touched) continue;   // never written: the game's alpha as it is
        float want = m == MODE_HIDDEN ? 0 : m == MODE_SHOWN ? 1 : now - e->changed_ns < g_hold_ns[e->group] ? 1 : 0;
        if (e->fade < 0) e->fade = want;
        e->fade = want > e->fade ? (e->fade + step > want ? want : e->fade + step)
                                 : (e->fade - step < want ? want : e->fade - step);
        uint8_t a = LD8(e->pane + 0x59);
        if (!e->touched || a != e->wrote) {   // the game wrote it since: its In/Out is the base
            if (e->touched && a < e->base) e->out_ns = now;
            e->base = a;
        } else if (!a && e->base && now - e->out_ns < OUT_NS) {
            e->base = 0;   // the game's Out reached 0 where we also wrote 0
        }
        uint8_t out = (uint8_t)(e->base * e->fade + 0.5f);
        if (out != a) ST8(e->pane + 0x59, out);
        e->wrote = out, e->touched = 1;
        if (m == MODE_SHOWN && e->fade >= 1) e->touched = 0;   // back to the game's alpha, stop writing
    }
}

void dkb_hud_init(void) {
    if (rt_patch_set("hudpanes") < 0) return;   // another game, or generated code predating the patch
    hud_on = 1;
    rt_register_host((uint64_t)(uintptr_t)rt_patch_page() + 0x2d0, pane_built);
}
