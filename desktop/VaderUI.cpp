/* VADER desktop plugin: the window (DPF + NanoVG, OpenGL). The layout is the Force's pages (tools/vader_skin.py,
 * through desktop/gen/vader_gen.h) in a 1280 x 628 space under a tab row, scaled to the window; the orbit screen is
 * drawn here in full quality from the engine's live view (the same drawing as the companion page, web/index.html,
 * with real glow). 0.11.0: the look is the Force's too: each page's slab, slots and caps are one picture made by the same
 * code (tools/vader_look.py); the words, the lights and the handles are drawn over it here, sharp at any window size.
 * Everything the user changes goes to the host as a parameter edit. */
#include <climits>
#include "DistrhoUI.hpp"
#include "VaderPlugin.hpp"
#include "gen/vader_res.h"
extern "C" {
#include "version.h"
}
#include <algorithm>
#include <chrono>
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <string>
#include <ctype.h>
#include "nanovg/nanovg.h"

START_NAMESPACE_DISTRHO

static const float TAU_ = 6.28318530718f;
static inline float clampf(float x, float a, float b) { return x < a ? a : x > b ? b : x; }

struct Col { uint8_t r, g, b; };
static const Col ACCENT = {58, 160, 255}, INK = {255, 255, 255}, INK_DIM = {236, 238, 240}, CAPTION = {185, 190, 196},
                 CYAN = {125, 252, 255}, LIGHT = {42, 146, 255}, HOT = {128, 196, 255};
static const Col PATH_COLS[6] = {{255, 225, 74}, {255, 176, 32}, {255, 128, 26}, {255, 84, 40}, {255, 52, 90}, {255, 60, 170}};
static const Col ORB_COLS[6] = {{70, 120, 255}, {60, 175, 255}, {125, 252, 255}, {90, 255, 200}, {110, 255, 140}, {190, 255, 90}};
static const float EM = 1.26f;   /* the drawing library sizes a font from its top to its bottom; the pages use its true size */
static const int PRESET_COLS = 5, PRESET_ROWS = 12, PRESET_SHEET = PRESET_COLS * PRESET_ROWS;
static const int PICK_BAR = 34, PICK_RH = 36;   /* 0.10.3: the pick list's scrollbar width and row height */
static Color rgba_(int r, int g, int b, int a) { return Color(r, g, b, (float)a / 255.f); }   /* all four 0..255 */
static int colStep(float s) { return std::max(0, std::min(5, (int)floorf(s * 6))); }

class VaderUI : public UI {
public:
    VaderUI() : UI(VG_CANVAS_W, VG_CANVAS_H) {
        setGeometryConstraints(VG_CANVAS_W / 2, VG_CANVAS_H / 2, true);
        fP = static_cast<VaderPlugin *>(getPluginInstancePointer());
        if (fP) fP->uiShare();   /* 0.11.1: the screen page for phones and tablets */
        int n = 0;
        const unsigned char *d = vg_font(&n);
        fBold = createFontFromMemory("vader", d, (uint)n, false);
        memset(fv, 0, sizeof fv);
        for (int i = 0; i < VG_NEXP; i++) fv[i] = VG_PARS[i].def;
        memset(&fView, 0, sizeof fView);
        memset(&fShape, 0, sizeof fShape);
        fShapeVer = ~0u;
        fT0 = std::chrono::steady_clock::now();
    }

protected:
    void parameterChanged(uint32_t index, float value) override {
        if (index < (uint32_t)VG_NEXP) fv[index] = value;
    }
    void uiIdle() override {
        if (fP) { fP->uiPoll(); followPages(); }
        repaint();
    }
    void uiFileBrowserSelected(const char *filename) override { if (fP && filename) fP->uiPickedFile(filename); }
    void onNanoDisplay() override;
    bool onMouse(const MouseEvent &) override;
    bool onMotion(const MotionEvent &) override;
    bool onScroll(const ScrollEvent &) override;
    bool onKeyboard(const KeyboardEvent &ev) override {
        if (fAddrEdit) {   /* PLUG: typing the Force's address */
            if (!ev.press) return true;
            if (ev.key == kKeyEscape) { fAddrEdit = false; return true; }
            if (ev.key == kKeyEnter || ev.key == '\n') {
                fAddrEdit = false;
                if (fP && !fAddrBuf.empty()) fP->uiPlug(fAddrBuf);
                return true;
            }
            if (ev.key == kKeyBackspace || ev.key == kKeyDelete) { if (!fAddrBuf.empty()) fAddrBuf.pop_back(); return true; }
            const uint32_t k = ev.key;
            if (k < 128 && (isalnum((int)k) || k == '.' || k == ':' || k == '-') && fAddrBuf.size() < 60) fAddrBuf.push_back((char)k);
            return true;
        }
        if (ev.press && ev.key == 27 && fPop.open) { fPop.open = false; return true; }
        if (ev.press && !fPop.open && (ev.key == kKeyLeft || ev.key == kKeyRight)) {   /* 0.8: arrow keys turn the pages */
            openPage((fPage + (ev.key == kKeyRight ? 1 : VG_NPAGES - 1)) % VG_NPAGES);
            repaint();
            return true;
        }
        return false;
    }

private:
    /* ---- what a control writes: one host parameter, or (the main page's corner knobs) the selected corner's field */
    struct Bind {
        int n = 0, par[4] = {-1, -1, -1, -1};
    };
    struct Drag {
        bool on = false;
        const VgCtl *c = nullptr;
        Bind b;
        float v0 = 0, acc = 0;
        double x0 = 0, y0 = 0;
        int opt = -1;
    };
    struct Pop {
        bool open = false;
        const VgCtl *c = nullptr;
        Bind b;
        bool preset = false;
        int pick = -1;        /* 0.10.3: >= 0: the corner's sample pick list (rows from the engine, a scrollbar) */
        bool barDrag = false;
        int n = 0, cols = 2, ow = 150, oh = 40;
        int first = 0;        /* 0.11.0: the preset list turns in sheets of PRESET_SHEET */
        float lx = 0, ly = 0, pw = 0, ph = 0;
    };

    VaderPlugin *fP;
    FontId fBold;
    /* 0.11.0: the pages' pictures: the last few shown stay loaded */
    struct Pic { std::string name; NanoImage img; unsigned used = 0; };
    Pic fPics[4];
    NanoImage fHandle, fHandleSmall, fHandleFader;
    unsigned fPicClock = 0;
    void loadPic(NanoImage &into, const char *name) {
        int n = 0;
        const unsigned char *d = vg_pic(name, &n);
        if (d) into = createImageFromMemory(d, (uint)n, IMAGE_GENERATE_MIPMAPS);
    }
    const NanoImage &pagePic(int page);
    float fv[VG_NEXP];
    int fPage = 0;
    unsigned fFrame = 0;   // draws so far (the dotted cloud's slow turn)
    float fScale = 1, fOx = 0, fOy = 0;
    double fMx = -1, fMy = -1;
    Drag fDrag;
    Pop fPop;
    const VgCtl *fPressedBtn = nullptr;
    const VgCtl *fLastClick = nullptr;
    std::chrono::steady_clock::time_point fLastClickT, fT0;
    float fReadLine = 0;
    ovl_view_t fView;
    int fPgSeen = INT_MIN;
    int fForcePage = -1;         /* PLUG: the page the Force showed last */
    void followPages() {
        /* 0.8: MIDI CC 22 / 23 turn the pages; 0.11.1: whatever page is shown (it was looked at only while the orbit screen was) */
        const bool plugged = fP->mirror().plugged();
        ovl_view_t v;
        overlay_t *bus = fP->uiViewBus();
        if (!bus) return;
        overlay_read_view(bus, &v);
        if (bus != fPgBus) { fPgBus = bus; fPgSeen = v.pgctr; }
        if (v.pgctr != fPgSeen) {
            const int d = v.pgctr - fPgSeen;
            fPgSeen = v.pgctr;
            openPage(((fPage + d) % VG_NPAGES + VG_NPAGES) % VG_NPAGES);
        }
        /* 0.11.1, PLUG: the Force turned to another page: so does this window (the first pages are the same ones here) */
        const int p = plugged ? fP->mirror().page() : -1;
        /* 0.11.2: while the Force turns to the page opened here, the pages it passes don't turn this window back */
        if (fAsked >= 0 && (p == fAsked || getTime() > fAskedTill || !plugged)) fAsked = -1;
        if (p >= 0 && p != fForcePage && p < VG_NPAGES - 1 && fAsked < 0) turnTo(p);
        if (p >= 0 || !plugged) fForcePage = p;
    }
    int fAsked = -1;             /* PLUG: the page asked of the Force, till it shows it or the time is up */
    double fAskedTill = 0;
    static double getTime() { return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count(); }
    void openPage(int page) {    /* 0.11.2: a page opened here: on the Force too (the last one, SCREEN, is only here) */
        turnTo(page);
        if (!fP || !fP->mirror().plugged()) return;
        if (page >= VG_NPAGES - 1) { fAsked = -1; return; }
        fAsked = page;
        fAskedTill = getTime() + 4;
        fP->mirror().sendPage(page);
    }
    void turnTo(int page) { if (page != fPage) { fPage = page; fPop.open = false; if (fDrag.on) { endEdit(fDrag.b); fDrag.on = false; } } }
    overlay_t *fPgBus = nullptr;
    ovl_shape_t fShape;
    unsigned fShapeVer;
    overlay_t *fBusSeen = nullptr;
    float fx2[256], fy2[256], fz2[256];
    NanoImage fImg;
    bool fImgOk = false;
    /* PLUG */
    bool fAddrEdit = false;
    std::string fAddrBuf;
    void plugPressed(int button);
    void drawPlug();

    /* ---- coordinates */
    void toCanvas(double px, double py, double &cx, double &cy) const {
        cx = (px - fOx) / fScale;
        cy = (py - fOy) / fScale;
    }

    /* ---- values */
    int corner() const { return fP ? fP->uiCorner() : (int)lroundf(fv[VGP_CORNER]); }
    Bind bindOf(const VgCtl &c) const {
        Bind b;
        if (c.front) {
            const int cn = corner(), fi = c.front - 1, f = VG_FRONT_FIELD[fi];
            if (cn > 3) {
                b.n = 4;
                for (int k = 0; k < 4; k++) b.par[k] = VG_CORNER_PAR[k][f];
            } else {
                b.n = 1;
                b.par[0] = VG_CORNER_PAR[cn][f];
            }
        } else if (c.par >= 0) {
            b.n = 1;
            b.par[0] = c.par;
        }
        return b;
    }
    float valueOf(const Bind &b) const { return b.n ? fv[b.par[0]] : 0; }
    float normOf(const Bind &b) const {
        if (!b.n) return 0;
        const VgPar &P = VG_PARS[b.par[0]];
        return P.mx > P.mn ? clampf((fv[b.par[0]] - P.mn) / (P.mx - P.mn), 0, 1) : 0;
    }
    float quant(const VgPar &P, float v) const {
        v = clampf(v, P.mn, P.mx);
        if (P.nopts || P.isint) v = roundf(v);
        return v;
    }
    void beginEdit(const Bind &b) {
        for (int k = 0; k < b.n; k++) editParameter(b.par[k], true);
    }
    void endEdit(const Bind &b) {
        for (int k = 0; k < b.n; k++) editParameter(b.par[k], false);
    }
    void setBound(const Bind &b, float v) {
        if (!b.n) return;
        const VgPar &P = VG_PARS[b.par[0]];
        v = quant(P, v);
        for (int k = 0; k < b.n; k++) {
            fv[b.par[k]] = v;
            setParameterValue(b.par[k], v);
        }
        fReadLine = P.mx > P.mn ? (v - P.mn) / (P.mx - P.mn) : 0;
        if (b.par[0] == VGP_CORNER || b.par[0] == VGP_TIMBRE || b.par[0] == VGP_PRESET) {
            if (fP) fP->uiPoll();
        }
    }
    void valueText(const Bind &b, char *out, int n) const {
        if (!b.n) { out[0] = 0; return; }
        const int par = b.par[0];
        for (int s = 0; s < VG_NTEXT; s++)
            if (VG_TEXT_PARS[s] == par && fP) { fP->uiText(s, out, n); if (out[0]) return; }
        const VgPar &P = VG_PARS[par];
        const float v = fv[par];
        if (P.nopts) {
            int i = (int)lroundf(v);
            i = i < 0 ? 0 : i >= P.nopts ? P.nopts - 1 : i;
            snprintf(out, (size_t)n, "%s", P.opts[i]);
        } else if (P.isint) {
            snprintf(out, (size_t)n, "%s%d", (P.mn < 0 && v > 0) ? "+" : "", (int)lroundf(v));
        } else {
            snprintf(out, (size_t)n, "%s%d", (P.mn < 0 && v > 0.004f) ? "+" : "", (int)lroundf(v * 100));
        }
    }
    bool visible(const VgCtl &c) const {
        return c.wpar < 0 || (int)lroundf(fv[c.wpar]) == c.wopt;
    }

    /* ---- geometry of the controls */
    struct R { float x, y, w, h; };
    static R plugRect() { return R{560, 46, 104, 44}; }
    R rectOf(const VgCtl &c) const {
        if (c.kind == VGK_HLINE) return {(float)c.x, (float)c.y, (float)c.w, (float)(c.big ? 52 : 50)};
        if (c.kind == VGK_FADER) return {(float)c.x, (float)c.y, (float)c.w, 186.f};
        if (c.kind == VGK_METER) return {(float)c.x, (float)c.y, (float)c.w, 30.f};
        return {(float)c.x, (float)c.y, (float)c.w, (float)c.h};
    }
    static bool inside(const R &r, double x, double y) { return x >= r.x && x < r.x + r.w && y >= r.y && y < r.y + r.h; }
    R radioSlot(const VgCtl &c, int slot) const {
        const int n = std::max(1, (int)c.nlab);
        if (c.vertical) return {(float)c.x, (float)(c.y + slot * (c.h + 6)), (float)c.w, (float)c.h};
        const float rw = (c.w - 6.f * (n - 1)) / n;
        return {(float)lrintf(c.x + slot * (rw + 6)), (float)c.y, (float)(int)rw, (float)c.h};   /* whole pixels, as the picture has them */
    }
    /* a line control's slot (tools/vader_skin.py line_geo) */
    struct Slot { float x0, x1, y; bool small; };
    static Slot slotOf(const VgCtl &c) {
        if (c.w < 100) return {c.x + 5.f, c.x + 30.f, c.y + 36.f, true};
        return {c.x + 4.f, c.x + c.w - (c.w > 150 ? 72.f : 62.f), c.y + (c.big ? 42.f : 38.f), false};
    }
    float lineLen(const VgCtl &c) const { const Slot q = slotOf(c); return q.x1 - q.x0; }
    static float faderY0(const VgCtl &c) { return c.y + 37.f; }
    static float faderY1(const VgCtl &c) { return c.y + 139.f; }

    /* ---- drawing helpers */
    void colr(Col c, int a = 255) { fillColor(c.r, c.g, c.b, a); }
    void strk(Col c, int a, float w) { strokeColor(c.r, c.g, c.b, a); strokeWidth(w); }
    void text_(float x, float y, const char *s, float size, int align, Col c, int a = 255) {
        if (!s || !*s) return;
        fontFaceId(fBold);
        fontSize(size * EM);
        textLetterSpacing(.4f);
        textAlign(align);
        colr(c, a);
        text(x, y, s, nullptr);
    }
    float textW(const char *s, float size) {
        if (!s || !*s) return 0;
        fontFaceId(fBold);
        fontSize(size * EM);
        textLetterSpacing(.4f);
        Rectangle<float> b;
        textBounds(0, 0, s, nullptr, b);
        return b.getWidth();
    }
    /* a label that shrinks to fit */
    void fitText(float x, float y, float maxW, const char *s, float size, int align, Col c, int a = 255) {
        float sz = size;
        while (sz > 14 && textW(s, sz) > maxW) sz -= 1;
        text_(x, y, s, sz, align, c, a);
    }
    void glowLine(float x0, float y0, float x1, float y1, Col c, float w, float strength = 1.f) {
        NVGcontext *ctx = getContext();
        nvgGlobalCompositeBlendFunc(ctx, NVG_SRC_ALPHA, NVG_ONE);
        lineCap(NanoVG::ROUND);
        const float ws[3] = {w * 3.2f, w * 2.0f, w * 1.3f}, al[3] = {0.10f, 0.16f, 0.30f};
        for (int i = 0; i < 3; i++) {
            beginPath();
            moveTo(x0, y0);
            lineTo(x1, y1);
            strk(c, (int)(255 * al[i] * strength), ws[i]);
            stroke();
        }
        nvgGlobalCompositeOperation(ctx, NVG_SOURCE_OVER);
        beginPath();
        moveTo(x0, y0);
        lineTo(x1, y1);
        strk(c, (int)(255 * strength), w);
        stroke();
    }
    /* ---- the light under a slot, and the handles (the slot itself is in the page's picture) */
    void lightBar(float x, float y, float w, float h, bool vertical) {
        if (w <= 0 || h <= 0) return;
        NVGcontext *ctx = getContext();
        nvgGlobalCompositeBlendFunc(ctx, NVG_SRC_ALPHA, NVG_ONE);
        const float fe[2] = {9, 26};
        const int al[2] = {92, 40};
        for (int i = 0; i < 2; i++) {
            const float g = fe[i] * .8f;
            beginPath();
            rect(x - g, y - g, w + 2 * g, h + 2 * g);
            fillPaint(boxGradient(x, y, w, h, 2.5f, fe[i], rgba_(LIGHT.r, LIGHT.g, LIGHT.b, al[i]), rgba_(LIGHT.r, LIGHT.g, LIGHT.b, 0)));
            fill();
        }
        nvgGlobalCompositeOperation(ctx, NVG_SOURCE_OVER);
        beginPath();
        roundedRect(x, y, w, h, 2.5f);
        if (vertical) fillPaint(linearGradient(x, 0, x + w, 0, rgba_(40, 120, 215, 255), rgba_(HOT.r, HOT.g, HOT.b, 255)));
        else fillPaint(linearGradient(0, y - .5f, 0, y + h * .75f, rgba_(24, 84, 160, 255), rgba_(HOT.r, HOT.g, HOT.b, 255)));   /* the slot's upper lip shades it */
        fill();
    }
    void lightH(float x0, float x1, float y, float n) { if (n > 0.002f) lightBar(x0 - 2.8f, y - 2.4f, (x1 - x0) * n + 2.8f, 4.8f, false); }
    void sprite(const NanoImage &im, float cx, float cy, float w, float h, float ax, float ay) {
        if (!im.isValid()) return;
        beginPath();
        rect(cx - ax, cy - ay, w, h);
        fillPaint(imagePattern(cx - ax, cy - ay, w, h, 0, im, 1.f));
        fill();
    }
    void handleH(float x, float y, bool small) {
        if (small) sprite(fHandleSmall, x, y, 40, 40, 20, 20);
        else sprite(fHandle, x, y, 48, 48, 24, 24);
    }
    /* a button's light in the channel round its cap; the cap is in the picture */
    void ringLight(const R &r) {
        const float x = r.x + 1.5f, y = r.y + 1.5f, w = r.w - 3, h = r.h - 3;
        NVGcontext *ctx = getContext();
        nvgGlobalCompositeBlendFunc(ctx, NVG_SRC_ALPHA, NVG_ONE);
        const float ws[3] = {11, 7, 4.5f};
        const int al[3] = {16, 30, 46};
        for (int i = 0; i < 3; i++) {
            beginPath();
            roundedRect(x, y, w, h, h / 2);
            strk(LIGHT, al[i], ws[i]);
            stroke();
        }
        nvgGlobalCompositeOperation(ctx, NVG_SOURCE_OVER);
        beginPath();
        roundedRect(x, y, w, h, h / 2);
        strokePaint(linearGradient(0, y, 0, y + h, rgba_(84, 164, 246, 255), rgba_(28, 98, 184, 255)));
        strokeWidth(1.7f);
        stroke();
    }
    void capShade(const R &r, bool hover, bool down) {
        if (!hover && !down) return;
        beginPath();
        roundedRect(r.x + 3, r.y + 3, r.w - 6, r.h - 6, (r.h - 6) / 2);
        if (down) fillColor(0, 0, 0, 70); else fillColor(255, 255, 255, 12);
        fill();
    }
    /* a whole button, for the lists (their caps are not in a picture) */
    void drawCap(const R &r) {
        const float x = r.x + 3, y = r.y + 3, w = r.w - 6, h = r.h - 6;
        beginPath();
        roundedRect(x - 1.5f, y - 1.5f, w + 3, h + 3, (h + 3) / 2);
        strk(Col{6, 6, 7}, 255, 4.5f);
        stroke();
        beginPath();
        roundedRect(x, y, w, h, h / 2);
        fillPaint(linearGradient(0, y, 0, y + h, rgba_(40, 40, 42, 255), rgba_(24, 24, 25, 255)));
        fill();
        beginPath();
        roundedRect(x + .6f, y + .6f, w - 1.2f, h - 1.2f, h / 2);
        strokePaint(linearGradient(0, y, 0, y + h, rgba_(255, 255, 255, 40), rgba_(255, 255, 255, 0)));
        strokeWidth(1);
        stroke();
    }
    void drawButton(const R &r, const char *label, bool on, bool hover, float size = 20, bool cap = false) {
        if (cap) drawCap(r);
        capShade(r, hover, false);
        if (on) ringLight(r);
        if (!label || !*label) return;
        if (on) {   /* the word lit */
            fontBlur(5);
            fitText(r.x + r.w / 2, r.y + r.h / 2 + 1, r.w - 22, label, size, ALIGN_CENTER | ALIGN_MIDDLE, ACCENT);
            fontBlur(0);
        }
        fitText(r.x + r.w / 2, r.y + r.h / 2 + 1, r.w - 22, label, size, ALIGN_CENTER | ALIGN_MIDDLE, on ? INK : INK_DIM);
    }

    /* ---- the controls */
    void drawCtl(const VgCtl &c);
    void drawStripe();
    void drawTabs();
    void drawScreen(const R &r);
    void drawEnv(const R &r);
    void drawPopup();
    static R sheetBtn(const Pop &p, int j) { return {j ? p.lx + p.pw - 7 - 200 : p.lx + 7, p.ly + p.ph - 47, 200, 40}; }
    void turnSheet(int dir) {
        const int f = fPop.first + dir * PRESET_SHEET;
        if (f < 0 || f >= VG_NPRESET) return;
        fPop.first = f;
        fPop.n = std::min(PRESET_SHEET, VG_NPRESET - f);
    }
    R pickBar(const Pop &p) const { return {p.lx + p.pw - 7 - PICK_BAR, p.ly + 7, (float)PICK_BAR, (float)(VG_PICK_ROWS * PICK_RH - 2)}; }
    R pickBtn(const Pop &p, int j) const { const float aw = (float)((int)(p.pw - 14 - 12) / 3); return {p.lx + 7 + j * (aw + 6), p.ly + 7 + VG_PICK_ROWS * PICK_RH + 4, aw, 40}; }
    R pickAdd(const Pop &p) const { return {p.lx + 7, p.ly + p.ph - 47, p.pw - 14, 40}; }   /* 0.11.1: ADD FOLDER */
    void pickScrollTo(const Pop &p, float frac) { Bind b; b.n = 1; b.par[0] = VG_PICK_SCROLL[p.pick]; beginEdit(b); setBound(b, 100.f * std::min(1.f, std::max(0.f, frac))); endEdit(b); }
    void prepareScreenData();
    void project(float rot, float yaw, float tilt);
    void pathAt(float t, float &x, float &y) const {
        float u = (t - floorf(t)) * 256.f;
        int i = (int)u;
        const float f = u - (float)i;
        i &= 255;
        const int j = (i + 1) & 255;
        x = fx2[i] + (fx2[j] - fx2[i]) * f;
        y = fy2[i] + (fy2[j] - fy2[i]) * f;
    }
    const VgCtl *hit(double x, double y, bool *stripe = nullptr) const;
    void openPopup(const VgCtl &c, bool preset);
    void clickCtl(const VgCtl &c, double x, double y, bool press);
    void stepBound(const Bind &b, int dir, bool fine);
    bool isHover(const R &r) const { return inside(r, fMx, fMy); }
};

/* ============================================================================================================ screen */
void VaderUI::project(float rot, float yaw, float tilt) {
    const float cr = cosf(rot * TAU_), sr = sinf(rot * TAU_);
    float m = 0;
    if (fShape.is3d) {
        const float cy = cosf(yaw), sy = sinf(yaw), cp = cosf(tilt), sp = sinf(tilt);
        for (int i = 0; i < 256; i++) {
            const float x = fShape.px[i], y = fShape.py[i], z = fShape.pz[i];
            const float x1 = x * cy + z * sy, z1 = -x * sy + z * cy;
            const float y1 = y * cp - z1 * sp, zz = y * sp + z1 * cp;
            const float persp = 1.f / (1.f + 0.25f * zz), a = x1 * persp, b = y1 * persp;
            fx2[i] = a * cr - b * sr;
            fy2[i] = a * sr + b * cr;
            fz2[i] = zz;
        }
    } else {
        for (int i = 0; i < 256; i++) {
            fx2[i] = fShape.px[i] * cr - fShape.py[i] * sr;
            fy2[i] = fShape.px[i] * sr + fShape.py[i] * cr;
            fz2[i] = 0;
        }
    }
    for (int i = 0; i < 256; i++) m = std::max(m, std::max(fabsf(fx2[i]), fabsf(fy2[i])));
    if (m > 1.f)
        for (int i = 0; i < 256; i++) { fx2[i] /= m; fy2[i] /= m; }
}

void VaderUI::prepareScreenData() {
    overlay_t *bus = fP ? fP->uiViewBus() : nullptr;
    if (!bus) return;
    if (bus != fBusSeen) { fBusSeen = bus; fShapeVer = ~0u; }   /* PLUG switched between this engine's screen and the Force's: its shape, whatever its version number */
    overlay_read_view(bus, &fView);
    const unsigned ver = overlay_shape_version(bus);
    if (ver != fShapeVer && !(ver & 1)) {
        overlay_read_shape(bus, &fShape);
        fShapeVer = overlay_shape_version(bus);
        fImgOk = false;
        if (fShape.has_img) {   // 0.10.7: under any shape (a picture is the IMAGE, not the shape)
            static unsigned char rgba[64 * 64 * 4];
            for (int i = 0; i < 64 * 64; i++) {
                const float b = clampf(fShape.img[i], 0, 1);
                rgba[i * 4 + 0] = 90;
                rgba[i * 4 + 1] = 150;
                rgba[i * 4 + 2] = 255;
                rgba[i * 4 + 3] = (unsigned char)(b < 0.04f ? 0 : b * 0.35f * 255);
            }
            fImg = createImageFromRGBA(64, 64, rgba, (NanoVG::ImageFlags)0);
            fImgOk = fImg.isValid();
        }
    }
}

void VaderUI::drawScreen(const R &r) {
    NVGcontext *ctx = getContext();
    // the glass: a dark panel with a soft vignette
    beginPath();
    roundedRect(r.x, r.y, r.w, r.h, 12);
    fillColor(0, 0, 0, 255);
    fill();
    save();
    intersectScissor(r.x, r.y, r.w, r.h);
    prepareScreenData();
    const float barsH = std::max(22.f, r.h * 0.07f);
    const float S = std::max(40.f, std::min(r.w - 2 * std::max(20.f, r.w * 0.045f), r.h - barsH - 22.f));
    const float CX = r.x + r.w / 2, CY = r.y + 10 + (r.h - barsH - 12 - 10) / 2;
    const float k = std::max(0.8f, S / 400.f);   // line weights follow the picture's size
    auto sx = [&](float x) { return CX + x * S * 0.5f; };
    auto sy = [&](float y) { return CY + y * S * 0.5f; };
    const float c0 = CX - S / 2, c1 = CX + S / 2, r0 = CY - S / 2, r1 = CY + S / 2;
    // the square's corners and the corner names
    {
        const float L = S * 0.06f;
        lineCap(NanoVG::ROUND);
        strk(ACCENT, 200, std::max(1.5f, 2 * k));
        const float cs[4][4] = {{c0, r0, 1, 1}, {c1, r0, -1, 1}, {c0, r1, 1, -1}, {c1, r1, -1, -1}};
        for (auto &q : cs) {
            beginPath();
            moveTo(q[0] + q[2] * L, q[1]);
            lineTo(q[0], q[1]);
            lineTo(q[0], q[1] + q[3] * L);
            stroke();
        }
        const float fs = std::max(13.f, S * 0.055f);
        text_(r.x + 8.f, r0 + fs * 0.4f, "A", fs, ALIGN_LEFT | ALIGN_MIDDLE, INK_DIM);   // on the side walls
        text_(r.x + r.w - 8.f, r0 + fs * 0.4f, "B", fs, ALIGN_RIGHT | ALIGN_MIDDLE, INK_DIM);
        text_(r.x + 8.f, r1 - fs * 0.4f, "C", fs, ALIGN_LEFT | ALIGN_MIDDLE, INK_DIM);
        text_(r.x + r.w - 8.f, r1 - fs * 0.4f, "D", fs, ALIGN_RIGHT | ALIGN_MIDDLE, INK_DIM);
    }
    const bool haveShape = fShapeVer != ~0u;
    if (haveShape) {
        const ovl_view_t &v = fView;
        project(v.rot, v.yaw, v.tilt);
        const float size = v.size, sr_ = v.sub_size * 0.6f;
        const float ot = v.ot, oo = v.oo;
        // a loaded picture, dim, under its shape
        if (fImgOk) {
            save();
            translate(CX, CY);
            rotate(v.rot * TAU_);
            const float side = S * size;
            Paint ip = imagePattern(-side / 2, -side / 2, side, side, 0, fImg, 1.f);
            beginPath();
            rect(-side / 2, -side / 2, side, side);
            fillPaint(ip);
            fill();
            restore();
        }
        // the orbit line: the orbiter's whole path over one orbit, faint
        if (v.motion && fabsf(v.hz) > 0.05f && sr_ > 0.004f) {
            const int ratio = (int)clampf(roundf(v.sub / v.hz), -12, 12);
            const float b0 = oo - ratio * ot;
            const int ln = std::min(640, 96 + std::abs(ratio) * 40);
            beginPath();
            for (int i = 0; i < ln; i++) {
                const float a = (float)i / (ln - 1), b = b0 + ratio * a;
                float px, py;
                pathAt(a, px, py);
                px *= size;
                py *= size;
                const float X = sx(clampf(px + sr_ * cosf(TAU_ * b), -1, 1)), Y = sy(clampf(py + sr_ * sinf(TAU_ * b), -1, 1));
                if (i) lineTo(X, Y); else moveTo(X, Y);
            }
            lineJoin(NanoVG::ROUND);
            strk(Col{90, 160, 245}, 80, std::max(1.f, 1.2f * k));
            stroke();
        }
        // the shape: a glowing line (a 3D shape shaded by depth)
        lineJoin(NanoVG::ROUND);
        lineCap(NanoVG::ROUND);
        nvgGlobalCompositeBlendFunc(ctx, NVG_SRC_ALPHA, NVG_ONE);
        if (v.style > 0.5f) {   // 0.8: a dotted cloud with a slow 3D turn
            fFrame++;
            const float ang = (float)(fFrame % 100000) * 0.012f, ca = cosf(ang), sa = sinf(ang);
            for (int i = 0; i < 256; i += 2) {
                const float zq = fShape.is3d ? fz2[i] : fy2[i] * 0.6f, xr = fx2[i] * ca + zq * sa, zr = -fx2[i] * sa + zq * ca;
                const float depth = clampf(0.5f - 0.3f * zr, 0.1f, 1.f);
                beginPath();
                circle(sx(xr * size), sy(fy2[i] * size), (1.1f + 1.6f * depth) * k * 1.4f);
                colr(Col{150, 215, 255}, (int)(255 * (0.35f + 0.65f * depth)));
                fill();
            }
        } else if (fShape.is3d) {
            for (int pass = 0; pass < 3; pass++) {
                for (int i = 0; i < 256; i++) {
                    const int j = (i + 1) & 255;
                    const float depth = clampf(0.5f - 0.25f * (fz2[i] + fz2[j]), 0, 1);
                    beginPath();
                    moveTo(sx(fx2[i] * size), sy(fy2[i] * size));
                    lineTo(sx(fx2[j] * size), sy(fy2[j] * size));
                    const float w = (1.4f + 1.6f * depth) * k;
                    const float ws[3] = {w * 4.f, w * 2.2f, w};
                    const int al[3] = {(int)(28 * (0.4f + depth)), (int)(60 * (0.4f + depth)), (int)(255 * (0.35f + 0.65f * depth))};
                    strk(Col{80, 165, 255}, std::min(255, al[pass]), ws[pass]);
                    stroke();
                }
            }
        } else {
            const float ws[4] = {14 * k, 8 * k, 4.2f * k, 2.0f * k};
            const int al[4] = {26, 50, 110, 255};
            const Col cl[4] = {ACCENT, ACCENT, Col{110, 190, 255}, Col{200, 232, 255}};
            for (int pass = 0; pass < 4; pass++) {
                if (pass == 3) nvgGlobalCompositeOperation(ctx, NVG_SOURCE_OVER);
                beginPath();
                for (int i = 0; i <= 256; i++) {
                    const int q = i & 255;
                    if (i) lineTo(sx(fx2[q] * size), sy(fy2[q] * size)); else moveTo(sx(fx2[q] * size), sy(fy2[q] * size));
                }
                strk(cl[pass], al[pass], ws[pass]);
                stroke();
            }
        }
        nvgGlobalCompositeOperation(ctx, NVG_SOURCE_OVER);
        // the orbiter and the path point
        float fx, fy;
        pathAt(ot, fx, fy);
        fx *= size;
        fy *= size;
        float ox = clampf(fx + sr_ * cosf(TAU_ * oo), -1, 1), oy = clampf(fy + sr_ * sinf(TAU_ * oo), -1, 1);
        if (v.use_pos) { fx = v.fx; fy = v.fy; ox = v.ox; oy = v.oy; }
        const Col oc = ORB_COLS[colStep(v.sub_size)], pc = PATH_COLS[colStep(v.size)];
        if (v.motion) {
            // the light trail: where the orbiter has just been, a fading glowing curve
            float tl = fabsf(v.sub) > 0.01f ? 0.6f / fabsf(v.sub) : 0.35f;
            tl = clampf(tl, 0.06f, 0.6f);
            const int N = 40;
            float lx = sx(ox), ly = sy(oy);
            nvgGlobalCompositeBlendFunc(ctx, NVG_SRC_ALPHA, NVG_ONE);
            lineCap(NanoVG::ROUND);
            for (int i = 1; i < N; i++) {
                const float tk = tl * i / (N - 1);
                float px, py;
                pathAt(ot - v.hz * tk, px, py);
                px *= size;
                py *= size;
                const float b = oo - v.sub * tk;
                const float X = sx(clampf(px + sr_ * cosf(TAU_ * b), -1, 1)), Y = sy(clampf(py + sr_ * sinf(TAU_ * b), -1, 1));
                const float f = 1.f - (float)i / N;
                for (int pass = 0; pass < 2; pass++) {
                    beginPath();
                    moveTo(lx, ly);
                    lineTo(X, Y);
                    strk(oc, (int)(255 * (pass ? (0.15f + 0.85f * f * f) : 0.40f * f * f)), (pass ? (1.2f + 5.5f * f * f) : (4 + 18 * f * f)) * k);
                    stroke();
                }
                lx = X;
                ly = Y;
            }
            nvgGlobalCompositeOperation(ctx, NVG_SOURCE_OVER);
            const bool behind = sinf(TAU_ * oo) < 0;
            auto ball = [&](float x, float y, float rad, Col col, float glow) {
                const float gx = sx(x), gy = sy(y);
                nvgGlobalCompositeBlendFunc(ctx, NVG_SRC_ALPHA, NVG_ONE);
                Paint halo = radialGradient(gx, gy, rad * 0.4f, rad + glow * k, Color(col.r, col.g, col.b, 120), Color(col.r, col.g, col.b, 0));
                beginPath();
                circle(gx, gy, rad + glow * k);
                fillPaint(halo);
                fill();
                nvgGlobalCompositeOperation(ctx, NVG_SOURCE_OVER);
                Paint rg = radialGradient(gx - rad * 0.3f, gy - rad * 0.3f, rad * 0.1f, rad * 1.05f, Color(255, 255, 255, 255),
                                          Color(col.r, col.g, col.b, 255));
                beginPath();
                circle(gx, gy, rad);
                fillPaint(rg);
                fill();
            };
            const float RO = S * 0.055f * (0.8f + 0.4f * v.env), RP = S * 0.038f;
            if (v.ps > 0.001f || v.pe < 0.999f)   // PATH START / END markers
                for (int q = 0; q < 2; q++) { float mx, my; pathAt(q ? v.pe : v.ps, mx, my); ball(mx * size, my * size, S * 0.014f, Col{255, 210, 74}, 10); }
            if (v.use_pos) for (int k = 0; k < v.nballs && k < 16; k++) ball(v.bx[k], v.by[k], RO * 0.7f, oc, 16);
            if (behind) { ball(ox, oy, RO, oc, 26); ball(fx, fy, RP, pc, 18); }
            else { ball(fx, fy, RP, pc, 18); ball(ox, oy, RO, oc, 26); }
        }
    } else {
        text_(CX, CY, "waiting for the engine", 16, ALIGN_CENTER | ALIGN_MIDDLE, INK_DIM);
    }
    // the corner bars: how much of each corner is heard
    {
        const float bh = std::max(3.f, 4 * k), by = r.y + r.h - barsH + (barsH - bh) / 2 - 2;
        const char *names[4] = {"A", "B", "C", "D"};
        for (int i = 0; i < 4; i++) {
            const float x0 = r.x + 14 + i * ((r.w - 28) / 4), w = (r.w - 28) / 4 - 14;
            beginPath();
            rect(x0 + 18, by, w - 18, bh);
            fillColor(38, 40, 44, 205);
            fill();
            const float wv = clampf(fView.w[i], 0, 1);
            if (wv > 0.002f) {
                glowLine(x0 + 18, by + bh / 2, x0 + 18 + (w - 18) * wv, by + bh / 2, CYAN, bh, 0.9f);
            }
            text_(x0, by + bh / 2, names[i], 14, ALIGN_LEFT | ALIGN_MIDDLE, INK_DIM);
        }
    }
    // scanlines
    {
        beginPath();
        for (float y = r.y + 1; y < r.y + r.h; y += 3) rect(r.x, y, r.w, 1);
        fillColor(0, 0, 0, 30);
        fill();
    }
    restore();
}

void VaderUI::drawEnv(const R &r) {
    const float a = fv[VGP_ATTACK], d = fv[VGP_DECAY], sus = fv[VGP_SUSTAIN], rel = fv[VGP_RELEASE];
    const float A = 0.04f + a * a * 1.2f, D = 0.04f + d * d * 1.2f, H = 0.5f, Rl = 0.04f + rel * rel * 1.2f;
    const float tot = A + D + H + Rl;
    auto env = [&](float u) {
        if (u < A) return u / A;
        u -= A;
        if (u < D) return 1 - (1 - sus) * u / D;
        u -= D;
        if (u < H) return sus;
        u -= H;
        return u < Rl ? sus * (1 - u / Rl) : 0.f;
    };
    save();
    intersectScissor(r.x, r.y, r.w, r.h);
    for (int under = 1; under >= 0; under--) {
        beginPath();
        for (int i = 0; i <= 160; i++) {
            const float u = tot * i / 160.f;
            const float X = r.x + 12 + (r.w - 24) * i / 160.f, Y = r.y + r.h - 9 - env(u) * (r.h - 18);
            if (i) lineTo(X, Y); else moveTo(X, Y);
        }
        if (!under) break;
        lineTo(r.x + r.w - 12, r.y + r.h - 7);
        lineTo(r.x + 12, r.y + r.h - 7);
        closePath();
        fillPaint(linearGradient(0, r.y + 6, 0, r.y + r.h - 7, rgba_(ACCENT.r, ACCENT.g, ACCENT.b, 80), rgba_(ACCENT.r, ACCENT.g, ACCENT.b, 0)));
        fill();
    }
    NVGcontext *ctx = getContext();
    lineJoin(NanoVG::ROUND);
    lineCap(NanoVG::ROUND);
    nvgGlobalCompositeBlendFunc(ctx, NVG_SRC_ALPHA, NVG_ONE);
    const float ws[3] = {9, 5, 2};
    const int al[3] = {26, 60, 255};
    for (int pass = 0; pass < 3; pass++) {
        if (pass == 2) nvgGlobalCompositeOperation(ctx, NVG_SOURCE_OVER);
        strk(pass == 2 ? Col{169, 214, 255} : ACCENT, al[pass], ws[pass]);
        stroke();
    }
    nvgGlobalCompositeOperation(ctx, NVG_SOURCE_OVER);
    restore();
}

/* ============================================================================================================ controls */
void VaderUI::drawCtl(const VgCtl &c) {
    if (!visible(c)) return;
    const R r = rectOf(c);
    char val[96];
    switch (c.kind) {
    case VGK_TITLE: {
        const bool full = strlen(c.label) >= 40;   /* the longest title fills its place */
        fontBlur(4);
        text_(c.x, c.y + 9, c.label, 19, ALIGN_LEFT | ALIGN_MIDDLE, ACCENT, 130);
        fontBlur(0);
        if (full) fitText(c.x, c.y + 9, c.w, c.label, 19, ALIGN_LEFT | ALIGN_MIDDLE, ACCENT);
        else text_(c.x, c.y + 9, c.label, 19, ALIGN_LEFT | ALIGN_MIDDLE, ACCENT);
        const float tw = textW(c.label, 19) + 12;
        if (c.w > tw + 6)
            for (int i = 0; i < 2; i++) {   /* a groove */
                beginPath();
                rect(c.x + tw, c.y + 7.5f + i, c.w - tw, 1);
                if (i) fillColor(255, 255, 255, 26); else fillColor(0, 0, 0, 255);
                fill();
            }
        break;
    }
    case VGK_TEXT:
        text_(c.x, c.y, c.label, (float)c.size, (c.big ? ALIGN_CENTER : ALIGN_LEFT) | ALIGN_MIDDLE, INK_DIM);
        break;
    case VGK_LIVETEXT: {   // 0.8: the name of a mode knob follows the mode and the layer
        char nm[48] = "";
        if (c.aux >= 200) break;   // the CPU readout is the Force's; a computer's host has its own meter
        if (c.aux >= 100) {   // a corner's character control: named by the corner's voice
            const int idx = c.aux - 101, corner_ = idx / 4, k = idx % 4;
            const int eng = (int)lroundf(fv[VGP_A_ENG + 0 + corner_ * 5]);
            if (eng > 0 && eng <= VG_NZYN) snprintf(nm, sizeof nm, "%s", VG_ENG_KNOBS[eng - 1][k]);
        } else {
            const int mode = (int)lroundf(fv[VGP_SIM_MODE]), layer = (int)lroundf(fv[VGP_SIM_LAYER]);
            if (mode > 0 && mode < VG_NMODES) {
                if (layer == 0) snprintf(nm, sizeof nm, "%s", VG_MODE_KNOBS[mode][c.aux - 1]);
                else snprintf(nm, sizeof nm, "L%d K%d", layer + 1, c.aux);
            }
        }
        fitText(c.x, c.y + 14, c.w - 8, nm, 22.f, ALIGN_LEFT | ALIGN_MIDDLE, INK);
        break;
    }
    case VGK_ENVWIN:
        drawEnv(r);
        break;
    case VGK_SCREEN:
        drawScreen(r);
        break;
    case VGK_HLINE: {
        const Bind b = bindOf(c);
        if (!b.n) break;
        const Slot q = slotOf(c);
        const float n = normOf(b);
        char lab[96];
        if (c.front || (c.par >= VGP_ATTACK && c.par <= VGP_RELEASE))   /* 0.10.4: the envelope lines are the selected corner's too */
            snprintf(lab, sizeof lab, "%s  [%s]", c.label, VG_CORNER_NAME[corner()]);
        else snprintf(lab, sizeof lab, "%s", c.label);
        valueText(b, val, sizeof val);
        if (q.small) {
            text_(c.x + 2, c.y + 11, lab, 19, ALIGN_LEFT | ALIGN_MIDDLE, INK_DIM);
            text_(c.x + 62, c.y + 35, val, 22, ALIGN_RIGHT | ALIGN_MIDDLE, INK);
        } else {
            fitText(c.x, c.y + (c.big ? 14.f : 12.f), c.w, lab, c.big ? 22.f : 20.f, ALIGN_LEFT | ALIGN_MIDDLE, INK_DIM);
            fitText(c.x + c.w, c.y + 37, 66, val, c.big ? 26.f : 24.f, ALIGN_RIGHT | ALIGN_MIDDLE, INK);
        }
        lightH(q.x0, q.x1, q.y, n);
        handleH(q.x0 + (q.x1 - q.x0) * n, q.y, q.small);
        break;
    }
    case VGK_FADER: {
        const Bind b = bindOf(c);
        if (!b.n) break;
        const float y0 = faderY0(c), y1 = faderY1(c), cx = c.x + c.w / 2.f, n = normOf(b);
        fitText(cx, c.y + 12, c.w - 4, c.label, c.big ? 21.f : 17.f, ALIGN_CENTER | ALIGN_MIDDLE, INK_DIM);
        if (n > 0.002f) lightBar(cx - 2.4f, y1 - (y1 - y0) * n, 4.8f, (y1 - y0) * n + 2.4f, true);
        sprite(fHandleFader, cx, y1 - (y1 - y0) * n, 60, 48, 30, 24);
        valueText(b, val, sizeof val);
        text_(cx, c.y + 165, val, c.big ? 26.f : 24.f, ALIGN_CENTER | ALIGN_MIDDLE, INK);
        break;
    }
    case VGK_TOGGLE:
    case VGK_BUTTON: {
        const Bind b = bindOf(c);
        if (!b.n) break;
        const bool on = c.kind == VGK_TOGGLE ? fv[b.par[0]] >= 0.5f : fPressedBtn == &c;
        drawButton(r, c.label, on, isHover(r));
        break;
    }
    case VGK_RADIO: {
        const Bind b = bindOf(c);
        if (!b.n) break;
        const int cur = (int)lroundf(fv[b.par[0]]);
        for (int slot = 0; slot < c.nlab; slot++) {
            const int o = c.order[slot];
            const R sr = radioSlot(c, slot);
            drawButton(sr, c.labels[o], o == cur, isHover(sr), c.par == VGP_ARP_MODE ? 17.f : 20.f);
        }
        break;
    }
    case VGK_PICKLIST:
    case VGK_POPUP: {
        const Bind b = bindOf(c);
        if (!b.n) break;
        float tx = r.x + 19;
        if (c.label[0]) {
            text_(tx, r.y + r.h / 2 + 1, c.label, 19, ALIGN_LEFT | ALIGN_MIDDLE, CAPTION);
            tx += textW(c.label, 19) + 14;
        }
        valueText(b, val, sizeof val);
        fitText(tx, r.y + r.h / 2 + 1, r.x + r.w - 38 - tx, val, 22, ALIGN_LEFT | ALIGN_MIDDLE, isHover(r) ? INK : INK_DIM);
        break;
    }
    case VGK_URL: {   /* 0.11.1: where a phone or tablet opens this screen: this computer, or the Force while plugged */
        const std::string u = fP ? fP->uiWebAddress() : std::string();
        text_(r.x + 19, r.y + r.h / 2 + 1, "AT", 19, ALIGN_LEFT | ALIGN_MIDDLE, CAPTION);
        const float tx = r.x + 19 + textW("AT", 19) + 14;
        fitText(tx, r.y + r.h / 2 + 1, r.x + r.w - 16 - tx, u.empty() ? "STARTING" : u.c_str(), 22, ALIGN_LEFT | ALIGN_MIDDLE, INK);
        break;
    }
    case VGK_FIELD: {   /* the arrows are in the picture */
        const Bind b = bindOf(c);
        if (!b.n) break;
        float tx = r.x + 19;
        if (c.label[0]) {
            text_(tx, r.y + r.h / 2 + 1, c.label, 19, ALIGN_LEFT | ALIGN_MIDDLE, CAPTION);
            tx += textW(c.label, 19) + 14;
        }
        valueText(b, val, sizeof val);
        fitText(tx, r.y + r.h / 2 + 1, r.x + r.w - 40 - tx, val, 22, ALIGN_LEFT | ALIGN_MIDDLE, INK);
        break;
    }
    case VGK_METER: {
        const float v = clampf(fView.im[std::max(0, std::min(3, c.aux - 1))], 0, 1);
        text_(c.x, c.y + 13, c.label, 20, ALIGN_LEFT | ALIGN_MIDDLE, INK_DIM);
        lightH(c.x + 62.f, c.x + c.w - 6.f, c.y + 15.f, v);
        break;
    }
    default:
        break;
    }
}

void VaderUI::drawStripe() {
    // the mark and the name, then the line the Force shows across the top: the control last touched, with its value
    const float y0 = VG_TAB_H;
    text_(20, y0 + 52, "L'CRONX", 12, ALIGN_LEFT | ALIGN_MIDDLE, CAPTION);   /* the name itself is in the picture */
    char line[96];
    if (fP) fP->uiReadout(line, sizeof line); else line[0] = 0;
    float readLine = fReadLine;
    /* PLUG: while the Force is plugged in, the top line is the Force's own; while plugging, what is going on */
    if (fP) {
        MirrorClient &m = fP->mirror();
        const MirrorClient::State st = m.state();
        /* short, so the line keeps its size (the full words are in docs/DESKTOP.md) */
        if (fAddrEdit) snprintf(line, sizeof line, "ADDRESS: %s_", fAddrBuf.c_str());
        else if (st == MirrorClient::Plugged) { m.readout(line, sizeof line, &readLine); if (!line[0]) snprintf(line, sizeof line, "PLUGGED: %s", m.address().c_str()); }
        else if (st == MirrorClient::Finding) snprintf(line, sizeof line, "FINDING THE FORCE...");
        else if (st == MirrorClient::Connecting) snprintf(line, sizeof line, "PLUGGING IN...");
        else if (st == MirrorClient::NotFound) snprintf(line, sizeof line, "NO FORCE FOUND");
        else if (st == MirrorClient::Unreachable) snprintf(line, sizeof line, "CAN'T REACH %s", m.address().c_str());
        else if (st == MirrorClient::Rejected) snprintf(line, sizeof line, "FORCE HAS VADER %s", m.forceVersion().c_str());
    }
    fitText(197, y0 + 21, 352, line[0] ? line : "VADER", 23, ALIGN_LEFT | ALIGN_MIDDLE, INK);
    lightH(200, 548, y0 + 46, clampf(readLine, 0, 1));
    drawPlug();
    for (int i = 0; i < VG_STRIPE_N; i++) drawCtl(VG_STRIPE[i]);
}

/* PLUG: the button that links this window to the VADER on the Force (desktop/mirror.hpp) */
void VaderUI::drawPlug() {
    const R r = plugRect();
    MirrorClient::State st = fP ? fP->mirror().state() : MirrorClient::Off;
    const bool on = st == MirrorClient::Plugged;
    const bool busy = st == MirrorClient::Finding || st == MirrorClient::Connecting || st == MirrorClient::Unreachable;
    drawButton(r, "", on, isHover(r));
    const char *label = on ? "PLUGGED" : busy ? "PLUG..." : "PLUG";
    Col c = on ? INK : busy ? CYAN : (isHover(r) ? INK : INK_DIM);
    if (busy) {   /* a slow pulse while it looks for the Force */
        const double t = std::chrono::duration<double>(std::chrono::steady_clock::now() - fT0).count();
        c = Col{(uint8_t)(120 + 100 * (0.5 + 0.5 * sin(t * 4))), 220, 255};
    }
    fitText(r.x + r.w / 2, r.y + r.h / 2 + 1, r.w - 16, label, 20, ALIGN_CENTER | ALIGN_MIDDLE, c);
}

void VaderUI::plugPressed(int button) {
    if (!fP) return;
    MirrorClient &m = fP->mirror();
    if (button == 2) {   /* right-click: type the address */
        if (m.state() != MirrorClient::Off) fP->uiUnplug();
        fAddrEdit = true;
        fAddrBuf = fP->uiRememberedAddress();
        return;
    }
    if (m.state() == MirrorClient::Off || m.state() == MirrorClient::NotFound || m.state() == MirrorClient::Rejected) {
        fAddrEdit = false;
        fP->uiPlug(m.state() == MirrorClient::Off ? fP->uiRememberedAddress() : std::string());   /* the last address, else find it */
    } else fP->uiUnplug();
}

void VaderUI::drawTabs() {
    const float tw = (float)VG_CANVAS_W / VG_NPAGES;
    for (int i = 0; i < VG_NPAGES; i++) {
        const R r = {i * tw, 0, tw, (float)VG_TAB_H};
        const bool on = i == fPage, hv = isHover(r);
        text_(r.x + r.w / 2, r.y + r.h / 2 - 1, VG_PAGE_NAME[i], 20, ALIGN_CENTER | ALIGN_MIDDLE, on ? INK : (hv ? INK_DIM : Col{140, 146, 154}));
        if (on) lightBar(r.x + 14, r.y + r.h - 6, r.w - 28, 3.4f, false);
        else if (i) {
            beginPath();
            moveTo(r.x, r.y + 10);
            lineTo(r.x, r.y + r.h - 10);
            strokeColor(255, 255, 255, 22);
            strokeWidth(1);
            stroke();
        }
    }
}

void VaderUI::drawPopup() {
    if (!fPop.open) return;
    const Pop &p = fPop;
    // dim everything behind
    beginPath();
    rect(0, 0, VG_CANVAS_W, VG_CANVAS_H);
    fillColor(0, 0, 0, 120);
    fill();
    beginPath();   /* its shadow */
    rect(p.lx - 30, p.ly - 30, p.pw + 60, p.ph + 60);
    fillPaint(boxGradient(p.lx, p.ly + 6, p.pw, p.ph, 16, 26, rgba_(0, 0, 0, 190), rgba_(0, 0, 0, 0)));
    fill();
    beginPath();
    roundedRect(p.lx, p.ly, p.pw, p.ph, 17);
    fillPaint(linearGradient(0, p.ly, 0, p.ly + p.ph, rgba_(32, 32, 34, 255), rgba_(20, 20, 21, 255)));
    fill();
    strk(ACCENT, 190, 1.3f);
    stroke();
    if (p.pick >= 0) {   /* 0.10.3: the rows, the scrollbar, UP / DOWN / CLOSE */
        for (int i = 0; i < VG_PICK_ROWS; i++) {
            const R r = {p.lx + 7, p.ly + 7 + i * (float)PICK_RH, (float)p.ow, (float)p.oh};
            char nm[96];
            if (fP) fP->uiRow(p.pick, i, nm, sizeof nm); else nm[0] = 0;
            const bool on = nm[0] == '>';
            drawButton(r, "", on, isHover(r), 20, true);
            fitText(r.x + 16, r.y + r.h / 2 + 1, r.w - 24, nm, 19, ALIGN_LEFT | ALIGN_MIDDLE, on ? INK : INK_DIM);
        }
        const R bar = pickBar(p);
        beginPath(); roundedRect(bar.x + bar.w / 2 - 3, bar.y + 2, 6, bar.h - 4, 3); fillColor(4, 4, 5, 255); fill();
        const float frac = fv[VG_PICK_SCROLL[p.pick]] / 100.f, th = std::max(40.f, bar.h / 4);
        const float ty = bar.y + 2 + (bar.h - 4 - th) * frac;
        beginPath(); roundedRect(bar.x + bar.w / 2 - 10, ty, 20, th, 10);
        fillPaint(linearGradient(bar.x, 0, bar.x + bar.w, 0, rgba_(74, 74, 78, 255), rgba_(36, 36, 38, 255))); fill();
        const R b1 = pickBtn(p, 0), b2 = pickBtn(p, 1), b3 = pickBtn(p, 2);
        drawButton(b1, "UP", false, isHover(b1), 20, true); drawButton(b2, "DOWN", false, isHover(b2), 20, true); drawButton(b3, "CLOSE", false, isHover(b3), 20, true);
        const R b4 = pickAdd(p);
        const bool far = fP && fP->mirror().plugged();   /* PLUG: these are the Force's folders */
        drawButton(b4, far ? "FILES ON THE FORCE" : "ADD FOLDER: OPEN A FILE IN IT", false, !far && isHover(b4), 20, true);
        return;
    }
    const int cur = p.b.n ? (int)lroundf(fv[p.b.par[0]]) : -1;
    for (int o = 0; o < p.n; o++) {
        const R r = {p.lx + 7 + (o % p.cols) * (p.ow + 6.f), p.ly + 7 + (o / p.cols) * (p.oh + 6.f), (float)p.ow, (float)p.oh};
        char nm[96];
        if (p.preset) {
            if (!(fP && fP->uiPresetName(p.first + o, nm, sizeof nm))) snprintf(nm, sizeof nm, "%d", p.first + o + 1);
        } else {
            snprintf(nm, sizeof nm, "%s", VG_PARS[p.b.par[0]].opts[o]);
        }
        drawButton(r, nm, p.first + o == cur, isHover(r), 20, true);
    }
    if (p.preset) {   /* 0.11.0: 133 presets: sheets, turned by the buttons or the mouse wheel */
        const R a = sheetBtn(p, 0), b = sheetBtn(p, 1);
        drawButton(a, "BACK", false, isHover(a) && p.first > 0, 20, true);
        drawButton(b, "NEXT", false, isHover(b) && p.first + PRESET_SHEET < VG_NPRESET, 20, true);
        char t[48];
        snprintf(t, sizeof t, "%d to %d of %d", p.first + 1, p.first + p.n, VG_NPRESET);
        text_(p.lx + p.pw / 2, a.y + a.h / 2 + 1, t, 20, ALIGN_CENTER | ALIGN_MIDDLE, CAPTION);
    }
}

const NanoImage &VaderUI::pagePic(int page) {
    std::string n = std::string("page_") + VG_PAGE_NAME[page];
    for (char &ch : n) ch = (char)tolower((unsigned char)ch);
    Pic *old = &fPics[0];
    for (Pic &q : fPics) {
        if (q.name == n) { q.used = ++fPicClock; return q.img; }
        if (q.used < old->used) old = &q;
    }
    old->name = n;
    loadPic(old->img, n.c_str());
    old->used = ++fPicClock;
    return old->img;
}

void VaderUI::onNanoDisplay() {
    const float W = (float)getWidth(), H = (float)getHeight();
    fScale = std::min(W / VG_CANVAS_W, H / VG_CANVAS_H);
    fOx = (W - VG_CANVAS_W * fScale) / 2;
    fOy = (H - VG_CANVAS_H * fScale) / 2;
    // the ground, over the whole window
    beginPath();
    rect(0, 0, W, H);
    fillColor(0, 0, 0, 255);   /* 0.10.3: pure black, as the Force (no gradient, no blue tint) */
    fill();
    save();
    translate(fOx, fOy);
    scale(fScale, fScale);
    intersectScissor(0, 0, VG_CANVAS_W, VG_CANVAS_H);
    if (fP) {
        // the values: from the plugin (the engine changes some by itself: a preset, a corner)
        for (int i = 0; i < VG_NEXP; i++) fv[i] = fP->uiValue(i);
    }
    if (!fHandle.isValid()) {
        loadPic(fHandle, "handle");
        loadPic(fHandleSmall, "handle_small");
        loadPic(fHandleFader, "handle_fader");
    }
    {   /* the page's picture */
        const NanoImage &im = pagePic(fPage);
        if (im.isValid()) {
            const float ph = VG_CANVAS_H - VG_TAB_H;
            beginPath();
            rect(0, VG_TAB_H, VG_CANVAS_W, ph);
            fillPaint(imagePattern(0, VG_TAB_H, VG_CANVAS_W, ph, 0, im, 1.f));
            fill();
        }
    }
    drawTabs();
    drawStripe();
    const VgCtl *page = VG_PAGE[fPage];
    // the screen first (behind), then the rest
    for (int i = 0; i < VG_PAGE_N[fPage]; i++) if (page[i].kind == VGK_SCREEN) drawCtl(page[i]);
    for (int i = 0; i < VG_PAGE_N[fPage]; i++) if (page[i].kind != VGK_SCREEN) drawCtl(page[i]);
    drawPopup();
    restore();
}

/* ============================================================================================================ input */
const VgCtl *VaderUI::hit(double x, double y, bool *stripe) const {
    for (int i = VG_STRIPE_N - 1; i >= 0; i--) {
        const VgCtl &c = VG_STRIPE[i];
        if ((c.par < 0 && c.front == 0) || c.kind == VGK_URL) continue;
        if (visible(c) && inside(rectOf(c), x, y)) { if (stripe) *stripe = true; return &c; }
    }
    const VgCtl *page = VG_PAGE[fPage];
    for (int i = VG_PAGE_N[fPage] - 1; i >= 0; i--) {
        const VgCtl &c = page[i];
        if (c.kind == VGK_TITLE || c.kind == VGK_TEXT || c.kind == VGK_ENVWIN || c.kind == VGK_SCREEN || c.kind == VGK_METER || c.kind == VGK_LIVETEXT || c.kind == VGK_URL) continue;
        if (!visible(c)) continue;
        if (c.kind == VGK_RADIO) {
            for (int s = 0; s < c.nlab; s++) if (inside(radioSlot(c, s), x, y)) return &c;
            continue;
        }
        if (inside(rectOf(c), x, y)) { if (stripe) *stripe = false; return &c; }
    }
    return nullptr;
}

void VaderUI::openPopup(const VgCtl &c, bool preset) {
    Pop p;
    p.open = true;
    p.c = &c;
    p.b = bindOf(c);
    p.preset = preset;
    if (c.kind == VGK_PICKLIST) {   /* 0.10.3: the dropdown of files */
        p.pick = c.aux;
        p.n = VG_PICK_ROWS; p.cols = 1; p.ow = c.ow - 14 - PICK_BAR - 6; p.oh = PICK_RH - 2;
        p.pw = (float)c.ow;
        p.ph = VG_PICK_ROWS * PICK_RH + 14 + 46 + 46;
        p.lx = std::min(std::max(4.f, (float)c.lx), VG_CANVAS_W - p.pw - 4);
        p.ly = std::min(std::max((float)VG_TAB_H + 64, (float)c.ly), VG_CANVAS_H - p.ph - 4);
        fPop = p;
        return;
    }
    if (preset) {   /* 0.11.0: the sheet the preset is on */
        const int cur = p.b.n ? (int)lroundf(fv[p.b.par[0]]) : 0;
        p.first = cur / PRESET_SHEET * PRESET_SHEET;
        p.n = std::min(PRESET_SHEET, VG_NPRESET - p.first);
        p.cols = PRESET_COLS; p.ow = 244; p.oh = 34;
    }
    else { p.n = VG_PARS[p.b.par[0]].nopts; p.cols = std::max(1, (int)c.cols); p.ow = c.ow; p.oh = c.oh; }
    const int rows = (p.n + p.cols - 1) / p.cols;
    p.pw = p.cols * (p.ow + 6.f) + 14;
    p.ph = (preset ? PRESET_ROWS : rows) * (p.oh + 6.f) + 14 + (preset ? 46 : 0);
    float lx = preset ? (float)c.x : (float)c.lx, ly = preset ? (float)c.y + c.h + 4 : (float)c.ly;
    p.lx = std::min(std::max(4.f, lx), VG_CANVAS_W - p.pw - 4);
    p.ly = std::min(std::max((float)VG_TAB_H + 64, ly), VG_CANVAS_H - p.ph - 4);
    fPop = p;
}

void VaderUI::stepBound(const Bind &b, int dir, bool fine) {
    if (!b.n) return;
    const VgPar &P = VG_PARS[b.par[0]];
    float step = (P.nopts || P.isint) ? 1.f : (P.mx - P.mn) * (fine ? 0.002f : 0.01f);
    if (P.nopts) {   // a list wraps round
        int v = (int)lroundf(fv[b.par[0]]) + dir;
        if (v < 0) v = P.nopts - 1;
        if (v >= P.nopts) v = 0;
        beginEdit(b); setBound(b, (float)v); endEdit(b);
        return;
    }
    beginEdit(b);
    setBound(b, fv[b.par[0]] + dir * step);
    endEdit(b);
}

void VaderUI::clickCtl(const VgCtl &c, double x, double y, bool) {
    const Bind b = bindOf(c);
    if (!b.n && c.kind != VGK_BUTTON) return;
    const VgPar *P = b.n ? &VG_PARS[b.par[0]] : nullptr;
    switch (c.kind) {
    case VGK_TOGGLE:
        beginEdit(b);
        setBound(b, fv[b.par[0]] >= 0.5f ? 0.f : 1.f);
        endEdit(b);
        break;
    case VGK_BUTTON:
        fPressedBtn = &c;
        if (fP && c.par >= 0) fP->uiFire(c.par);
        break;
    case VGK_RADIO:
        for (int s = 0; s < c.nlab; s++)
            if (inside(radioSlot(c, s), x, y)) {
                beginEdit(b);
                setBound(b, (float)c.order[s]);
                endEdit(b);
            }
        break;
    case VGK_POPUP:
    case VGK_PICKLIST:
        openPopup(c, false);
        break;
    case VGK_FIELD: {
        const R r = rectOf(c);
        if (b.par[0] == VGP_PRESET && x < r.x + r.w - 56) { openPopup(c, true); break; }
        if (x >= r.x + r.w - 50) { stepBound(b, x < r.x + r.w - 27 ? -1 : +1, false); break; }
        fDrag = Drag{true, &c, b, fv[b.par[0]], 0, x, y, -1};
        beginEdit(b);
        break;
    }
    case VGK_HLINE:
    case VGK_FADER:
        if (P) {
            // a quick second click resets to the default
            const auto now = std::chrono::steady_clock::now();
            if (fLastClick == &c && now - fLastClickT < std::chrono::milliseconds(350)) {
                beginEdit(b);
                setBound(b, P->def);
                endEdit(b);
                fLastClick = nullptr;
                break;
            }
            fLastClick = &c;
            fLastClickT = now;
            fDrag = Drag{true, &c, b, fv[b.par[0]], 0, x, y, -1};
            beginEdit(b);
        }
        break;
    default:
        break;
    }
}

bool VaderUI::onMouse(const MouseEvent &ev) {
    double x, y;
    toCanvas(ev.pos.getX(), ev.pos.getY(), x, y);
    fMx = x;
    fMy = y;
    if (ev.press && (ev.button == 1 || ev.button == 2) && inside(plugRect(), x, y) && !fPop.open) { plugPressed(ev.button); return true; }   /* DPF: 2 is the right button */
    if (fAddrEdit && ev.press) fAddrEdit = false;
    if (ev.button != 1) return false;
    if (!ev.press) {
        fPop.barDrag = false;
        if (fDrag.on) { endEdit(fDrag.b); fDrag.on = false; }
        fPressedBtn = nullptr;
        return true;
    }
    if (fPop.open && fPop.pick >= 0) {   /* 0.10.3: the pick list stays open until CLOSE or a click outside */
        const Pop p = fPop;
        const R bar = pickBar(p);
        if (inside(bar, x, y)) { fPop.barDrag = true; pickScrollTo(p, (float)((y - bar.y - 20) / std::max(1.f, bar.h - 40))); return true; }
        if (inside(pickBtn(p, 0), x, y)) { if (fP) fP->uiFire(VG_PICK_UP[p.pick]); return true; }
        if (inside(pickBtn(p, 1), x, y)) { if (fP) fP->uiFire(VG_PICK_DN[p.pick]); return true; }
        if (inside(pickBtn(p, 2), x, y)) { fPop.open = false; return true; }
        if (inside(pickAdd(p), x, y)) {
            if (fP && !fP->mirror().plugged()) {
                FileBrowserOptions o;
                o.title = "VADER: open a file; its folder joins the list";
                openFileBrowser(o);
            }
            return true;
        }
        for (int i = 0; i < VG_PICK_ROWS; i++) {
            const R r = {p.lx + 7, p.ly + 7 + i * (float)PICK_RH, (float)p.ow, (float)p.oh};
            if (inside(r, x, y)) { if (fP) fP->uiFire(VG_PICK_PICK[p.pick][i]); if (p.pick < 4) fPop.open = false; return true; }   /* the FILE list stays open: a folder opens in it */
        }
        if (!inside({p.lx, p.ly, p.pw, p.ph}, x, y)) fPop.open = false;
        return true;
    }
    if (fPop.open && fPop.preset) {
        for (int j = 0; j < 2; j++) if (inside(sheetBtn(fPop, j), x, y)) { turnSheet(j ? 1 : -1); return true; }
    }
    if (fPop.open) {
        const Pop p = fPop;
        fPop.open = false;
        for (int o = 0; o < p.n; o++) {
            const R r = {p.lx + 7 + (o % p.cols) * (p.ow + 6.f), p.ly + 7 + (o / p.cols) * (p.oh + 6.f), (float)p.ow, (float)p.oh};
            if (inside(r, x, y)) {
                if (p.preset && p.first + o == (int)lroundf(fv[p.b.par[0]]) && fP) { fP->uiFire(VGP_PRESET_AGAIN); break; }   /* 0.11.1: the same one again: as it was saved */
                beginEdit(p.b);
                setBound(p.b, (float)(p.first + o));
                endEdit(p.b);
                break;
            }
        }
        return true;
    }
    if (y < VG_TAB_H) {
        const int i = (int)(x / ((float)VG_CANVAS_W / VG_NPAGES));
        if (i >= 0 && i < VG_NPAGES) openPage(i);
        return true;
    }
    if (const VgCtl *c = hit(x, y)) { clickCtl(*c, x, y, true); return true; }
    return false;
}

bool VaderUI::onMotion(const MotionEvent &ev) {
    if (fPop.open && fPop.pick >= 0 && fPop.barDrag) {
        double x, y;
        toCanvas(ev.pos.getX(), ev.pos.getY(), x, y);
        const R bar = pickBar(fPop);
        pickScrollTo(fPop, (float)((y - bar.y - 20) / std::max(1.f, bar.h - 40)));
        fMx = x; fMy = y;
        return true;
    }
    double x, y;
    toCanvas(ev.pos.getX(), ev.pos.getY(), x, y);
    fMx = x;
    fMy = y;
    if (!fDrag.on) return false;
    const VgCtl &c = *fDrag.c;
    const VgPar &P = VG_PARS[fDrag.b.par[0]];
    const bool fine = (ev.mod & kModifierShift) != 0;
    const double dx = x - fDrag.x0, dy = y - fDrag.y0;
    if (c.kind == VGK_FIELD) {   // a list or number: one step for every 14 px up or down
        fDrag.acc += (float)(fDrag.y0 - y);
        fDrag.y0 = y;
        while (fDrag.acc >= 14.f) { fDrag.acc -= 14.f; stepBound(fDrag.b, +1, false); }
        while (fDrag.acc <= -14.f) { fDrag.acc += 14.f; stepBound(fDrag.b, -1, false); }
        return true;
    }
    const double len = c.kind == VGK_FADER ? 102.0 : (double)lineLen(c);
    const double range = (double)(P.mx - P.mn);
    double move = c.kind == VGK_FADER ? -dy : dx;
    if (c.kind == VGK_HLINE && fabs(dy) > fabs(dx)) move = -dy;   // up and down works on a line too
    double v;
    if (P.isint || P.nopts) {
        const double pxPerStep = std::min(40.0, std::max(8.0, len / std::max(1.0, range)));
        v = fDrag.v0 + move / pxPerStep * (fine ? 0.2 : 1.0);
    } else {
        v = fDrag.v0 + move * range / len * (fine ? 0.1 : 1.0);
    }
    setBound(fDrag.b, (float)v);
    return true;
}

bool VaderUI::onScroll(const ScrollEvent &ev) {
    double x, y;
    toCanvas(ev.pos.getX(), ev.pos.getY(), x, y);
    if (fPop.open && fPop.pick >= 0) { if (fP) fP->uiFire(ev.delta.getY() > 0 ? VG_PICK_UP[fPop.pick] : VG_PICK_DN[fPop.pick]); return true; }
    if (fPop.open && fPop.preset) { turnSheet(ev.delta.getY() > 0 ? -1 : 1); return true; }
    if (fPop.open) return true;
    if (const VgCtl *c = hit(x, y)) {
        const Bind b = bindOf(*c);
        if (b.n && c->kind != VGK_BUTTON) {
            stepBound(b, ev.delta.getY() > 0 ? 1 : -1, (ev.mod & kModifierShift) != 0);
            return true;
        }
    }
    return false;
}

UI *createUI() {
    return new VaderUI();
}

END_NAMESPACE_DISTRHO
