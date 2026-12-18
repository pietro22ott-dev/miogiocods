/*
 * Terra e Cielo - Porting per Nintendo DS (libnds / devkitARM)
 * Gioco originale: Pietro Tempesta, Mirko Domina e Federico Sorrenti
 *
 * Schermo superiore: mondo 3D hardware (Bar di Acitrezza + 12 luoghi)
 * Schermo inferiore: menu, dialoghi, stato capitoli, quiz e touch
 */

#include <nds.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <time.h>

#define PI      3.14159265f
#define TWO_PI  6.28318530f
#define RAD2DEG 57.2957795f

/* -------------------- Utilità matematiche e 3D -------------------- */

static inline float clampf(float v, float a, float b) {
    if (v < a) return a;
    if (v > b) return b;
    return v;
}

static inline float frand(unsigned int *sd) {
    *sd = (*sd * 16807u) % 2147483647u;
    return (float)(*sd) / 2147483647.0f;
}

static inline void rotX(float deg) {
    glRotateXi((int)(deg * (32768.0f / 360.0f)));
}

static inline void rotY(float deg) {
    glRotateYi((int)(deg * (32768.0f / 360.0f)));
}

static inline void rotZ(float deg) {
    glRotateZi((int)(deg * (32768.0f / 360.0f)));
}

static inline void set_col(int r, int g, int b) {
    if (r < 0) r = 0; else if (r > 255) r = 255;
    if (g < 0) g = 0; else if (g > 255) g = 255;
    if (b < 0) b = 0; else if (b > 255) b = 255;
    glColor(RGB15(r >> 3, g >> 3, b >> 3));
}

static inline void set_col_hex(unsigned int c, float mul) {
    int r = (int)(((c >> 16) & 0xFF) * mul);
    int g = (int)(((c >> 8) & 0xFF) * mul);
    int b = (int)((c & 0xFF) * mul);
    set_col(r, g, b);
}

static inline void set_clear_hex(unsigned int c) {
    int r = ((c >> 16) & 0xFF) >> 3;
    int g = ((c >> 8) & 0xFF) >> 3;
    int b = (c & 0xFF) >> 3;
    glClearColor(r, g, b, 31);
}

static inline void poly_opaque(void) {
    glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(0));
}

static inline void poly_trans(int alpha, int id) {
    if (alpha < 1) alpha = 1;
    if (alpha > 30) alpha = 30;
    id = 1 + (id & 31);
    glPolyFmt(POLY_ALPHA(alpha) | POLY_CULL_NONE | POLY_ID(id));
}

/* Tutti i vertici usano coordinate locali in [-1, 1] per evitare overflow v16 */

static void draw_box(float x, float y, float z, float w, float h, float d, unsigned int col) {
    glPushMatrix();
    glTranslatef(x, y, z);
    glScalef(w, h, d);
    glBegin(GL_QUADS);
    /* Fronte +Z */
    set_col_hex(col, 0.90f);
    glVertex3v16(floattov16(-0.5f), floattov16(-0.5f), floattov16( 0.5f));
    glVertex3v16(floattov16( 0.5f), floattov16(-0.5f), floattov16( 0.5f));
    glVertex3v16(floattov16( 0.5f), floattov16( 0.5f), floattov16( 0.5f));
    glVertex3v16(floattov16(-0.5f), floattov16( 0.5f), floattov16( 0.5f));
    /* Retro -Z */
    set_col_hex(col, 0.80f);
    glVertex3v16(floattov16( 0.5f), floattov16(-0.5f), floattov16(-0.5f));
    glVertex3v16(floattov16(-0.5f), floattov16(-0.5f), floattov16(-0.5f));
    glVertex3v16(floattov16(-0.5f), floattov16( 0.5f), floattov16(-0.5f));
    glVertex3v16(floattov16( 0.5f), floattov16( 0.5f), floattov16(-0.5f));
    /* Sinistra -X */
    set_col_hex(col, 0.72f);
    glVertex3v16(floattov16(-0.5f), floattov16(-0.5f), floattov16(-0.5f));
    glVertex3v16(floattov16(-0.5f), floattov16(-0.5f), floattov16( 0.5f));
    glVertex3v16(floattov16(-0.5f), floattov16( 0.5f), floattov16( 0.5f));
    glVertex3v16(floattov16(-0.5f), floattov16( 0.5f), floattov16(-0.5f));
    /* Destra +X */
    set_col_hex(col, 0.78f);
    glVertex3v16(floattov16( 0.5f), floattov16(-0.5f), floattov16( 0.5f));
    glVertex3v16(floattov16( 0.5f), floattov16(-0.5f), floattov16(-0.5f));
    glVertex3v16(floattov16( 0.5f), floattov16( 0.5f), floattov16(-0.5f));
    glVertex3v16(floattov16( 0.5f), floattov16( 0.5f), floattov16( 0.5f));
    /* Sopra +Y */
    set_col_hex(col, 1.00f);
    glVertex3v16(floattov16(-0.5f), floattov16( 0.5f), floattov16( 0.5f));
    glVertex3v16(floattov16( 0.5f), floattov16( 0.5f), floattov16( 0.5f));
    glVertex3v16(floattov16( 0.5f), floattov16( 0.5f), floattov16(-0.5f));
    glVertex3v16(floattov16(-0.5f), floattov16( 0.5f), floattov16(-0.5f));
    /* Sotto -Y */
    set_col_hex(col, 0.58f);
    glVertex3v16(floattov16(-0.5f), floattov16(-0.5f), floattov16(-0.5f));
    glVertex3v16(floattov16( 0.5f), floattov16(-0.5f), floattov16(-0.5f));
    glVertex3v16(floattov16( 0.5f), floattov16(-0.5f), floattov16( 0.5f));
    glVertex3v16(floattov16(-0.5f), floattov16(-0.5f), floattov16( 0.5f));
    glEnd();
    glPopMatrix(1);
}

static void draw_quad_xz(float x, float y, float z, float w, float d, unsigned int col) {
    glPushMatrix();
    glTranslatef(x, y, z);
    glScalef(w, 1.0f, d);
    glBegin(GL_QUADS);
    set_col_hex(col, 1.0f);
    glVertex3v16(floattov16(-0.5f), floattov16(0.0f), floattov16( 0.5f));
    glVertex3v16(floattov16( 0.5f), floattov16(0.0f), floattov16( 0.5f));
    glVertex3v16(floattov16( 0.5f), floattov16(0.0f), floattov16(-0.5f));
    glVertex3v16(floattov16(-0.5f), floattov16(0.0f), floattov16(-0.5f));
    glEnd();
    glPopMatrix(1);
}

static void draw_quad_xy(float x, float y, float z, float w, float h, float ry_deg, unsigned int col) {
    glPushMatrix();
    glTranslatef(x, y, z);
    if (ry_deg != 0.0f) rotY(ry_deg);
    glScalef(w, h, 1.0f);
    glBegin(GL_QUADS);
    set_col_hex(col, 1.0f);
    glVertex3v16(floattov16(-0.5f), floattov16(-0.5f), floattov16(0.0f));
    glVertex3v16(floattov16( 0.5f), floattov16(-0.5f), floattov16(0.0f));
    glVertex3v16(floattov16( 0.5f), floattov16( 0.5f), floattov16(0.0f));
    glVertex3v16(floattov16(-0.5f), floattov16( 0.5f), floattov16(0.0f));
    glEnd();
    glPopMatrix(1);
}

static void draw_frustum(float x, float y, float z, float rt, float rb, float h, int segs, unsigned int col, int top_cap) {
    float rmax = (rt > rb) ? rt : rb;
    if (rmax < 0.001f) rmax = 0.001f;
    float srt = rt / rmax;
    float srb = rb / rmax;

    glPushMatrix();
    glTranslatef(x, y, z);
    glScalef(rmax, h, rmax);

    glBegin(GL_QUADS);
    for (int i = 0; i < segs; i++) {
        float a0 = (float)i * TWO_PI / segs;
        float a1 = (float)(i + 1) * TWO_PI / segs;
        float c0 = cosf(a0), s0 = sinf(a0);
        float c1 = cosf(a1), s1 = sinf(a1);
        float sh = 0.72f + 0.28f * cosf((a0 + a1) * 0.5f - 0.7f);
        set_col_hex(col, sh);
        glVertex3v16(floattov16(c0 * srb), floattov16(-0.5f), floattov16(s0 * srb));
        glVertex3v16(floattov16(c1 * srb), floattov16(-0.5f), floattov16(s1 * srb));
        glVertex3v16(floattov16(c1 * srt), floattov16( 0.5f), floattov16(s1 * srt));
        glVertex3v16(floattov16(c0 * srt), floattov16( 0.5f), floattov16(s0 * srt));
    }
    glEnd();

    if (top_cap && srt > 0.001f) {
        glBegin(GL_TRIANGLES);
        set_col_hex(col, 1.0f);
        for (int i = 0; i < segs; i++) {
            float a0 = (float)i * TWO_PI / segs;
            float a1 = (float)(i + 1) * TWO_PI / segs;
            glVertex3v16(floattov16(0.0f), floattov16(0.5f), floattov16(0.0f));
            glVertex3v16(floattov16(cosf(a0) * srt), floattov16(0.5f), floattov16(sinf(a0) * srt));
            glVertex3v16(floattov16(cosf(a1) * srt), floattov16(0.5f), floattov16(sinf(a1) * srt));
        }
        glEnd();
    }
    glPopMatrix(1);
}

static void draw_cyl(float x, float y, float z, float r, float h, int segs, unsigned int col, int top_cap) {
    draw_frustum(x, y, z, r, r, h, segs, col, top_cap);
}

static void draw_cone(float x, float y, float z, float r, float h, int segs, unsigned int col) {
    glPushMatrix();
    glTranslatef(x, y, z);
    glScalef(r, h, r);
    glBegin(GL_TRIANGLES);
    for (int i = 0; i < segs; i++) {
        float a0 = (float)i * TWO_PI / segs;
        float a1 = (float)(i + 1) * TWO_PI / segs;
        float sh = 0.72f + 0.28f * cosf((a0 + a1) * 0.5f - 0.7f);
        set_col_hex(col, sh);
        glVertex3v16(floattov16(0.0f), floattov16(0.5f), floattov16(0.0f));
        glVertex3v16(floattov16(cosf(a0)), floattov16(-0.5f), floattov16(sinf(a0)));
        glVertex3v16(floattov16(cosf(a1)), floattov16(-0.5f), floattov16(sinf(a1)));
    }
    glEnd();
    glPopMatrix(1);
}

static void draw_octa(float x, float y, float z, float sx, float sy, float sz, unsigned int col, int shade) {
    glPushMatrix();
    glTranslatef(x, y, z);
    glScalef(sx, sy, sz);
    glBegin(GL_TRIANGLES);
    const float dirs[4][4] = {
        { 1, 0,  0, 1}, { 0, 1, -1, 0},
        {-1, 0,  0,-1}, { 0,-1,  1, 0}
    };
    for (int i = 0; i < 4; i++) {
        float x0 = dirs[i][0], z0 = dirs[i][1];
        float x1 = dirs[i][2], z1 = dirs[i][3];
        set_col_hex(col, shade ? (0.86f + 0.04f * i) : 1.0f);
        glVertex3v16(floattov16(0.0f), floattov16(1.0f), floattov16(0.0f));
        glVertex3v16(floattov16(x0), floattov16(0.0f), floattov16(z0));
        glVertex3v16(floattov16(x1), floattov16(0.0f), floattov16(z1));

        set_col_hex(col, shade ? (0.62f + 0.04f * i) : 1.0f);
        glVertex3v16(floattov16(0.0f), floattov16(-1.0f), floattov16(0.0f));
        glVertex3v16(floattov16(x1), floattov16(0.0f), floattov16(z1));
        glVertex3v16(floattov16(x0), floattov16(0.0f), floattov16(z0));
    }
    glEnd();
    glPopMatrix(1);
}

static void draw_sphere(float x, float y, float z, float sx, float sy, float sz, int lat, int lon, unsigned int col, int shade) {
    glPushMatrix();
    glTranslatef(x, y, z);
    glScalef(sx, sy, sz);
    glBegin(GL_QUADS);
    for (int i = 0; i < lat; i++) {
        float p0 = -PI * 0.5f + (float)i * PI / lat;
        float p1 = -PI * 0.5f + (float)(i + 1) * PI / lat;
        float cp0 = cosf(p0), sp0 = sinf(p0);
        float cp1 = cosf(p1), sp1 = sinf(p1);
        for (int j = 0; j < lon; j++) {
            float a0 = (float)j * TWO_PI / lon;
            float a1 = (float)(j + 1) * TWO_PI / lon;
            float sh = shade ? (0.72f + 0.28f * sp1) : 1.0f;
            set_col_hex(col, sh);
            glVertex3v16(floattov16(cp0 * cosf(a0)), floattov16(sp0), floattov16(cp0 * sinf(a0)));
            glVertex3v16(floattov16(cp0 * cosf(a1)), floattov16(sp0), floattov16(cp0 * sinf(a1)));
            glVertex3v16(floattov16(cp1 * cosf(a1)), floattov16(sp1), floattov16(cp1 * sinf(a1)));
            glVertex3v16(floattov16(cp1 * cosf(a0)), floattov16(sp1), floattov16(cp1 * sinf(a0)));
        }
    }
    glEnd();
    glPopMatrix(1);
}

static void draw_torus_xy(float x, float y, float z, float R, float r, int su, int sv, unsigned int col) {
    float maxr = R + r;
    float rR = R / maxr;
    float rr = r / maxr;
    glPushMatrix();
    glTranslatef(x, y, z);
    glScalef(maxr, maxr, maxr);
    glBegin(GL_QUADS);
    for (int i = 0; i < su; i++) {
        float u0 = (float)i * TWO_PI / su;
        float u1 = (float)(i + 1) * TWO_PI / su;
        float cu0 = cosf(u0), su0 = sinf(u0);
        float cu1 = cosf(u1), su1 = sinf(u1);
        for (int j = 0; j < sv; j++) {
            float v0 = (float)j * TWO_PI / sv;
            float v1 = (float)(j + 1) * TWO_PI / sv;
            float cv0 = cosf(v0), sv0 = sinf(v0);
            float cv1 = cosf(v1), sv1 = sinf(v1);
            set_col_hex(col, 0.72f + 0.28f * sv0);
            glVertex3v16(floattov16((rR + rr * cv0) * cu0), floattov16((rR + rr * cv0) * su0), floattov16(rr * sv0));
            glVertex3v16(floattov16((rR + rr * cv0) * cu1), floattov16((rR + rr * cv0) * su1), floattov16(rr * sv0));
            glVertex3v16(floattov16((rR + rr * cv1) * cu1), floattov16((rR + rr * cv1) * su1), floattov16(rr * sv1));
            glVertex3v16(floattov16((rR + rr * cv1) * cu0), floattov16((rR + rr * cv1) * su0), floattov16(rr * sv1));
        }
    }
    glEnd();
    glPopMatrix(1);
}

static void draw_pt_tri(float x, float y, float z, float s, unsigned int col) {
    glPushMatrix();
    glTranslatef(x, y, z);
    glScalef(s, s, s);
    glBegin(GL_TRIANGLES);
    set_col_hex(col, 1.0f);
    glVertex3v16(floattov16( 0.0f), floattov16( 0.6f), floattov16(0.0f));
    glVertex3v16(floattov16(-0.5f), floattov16(-0.4f), floattov16(0.0f));
    glVertex3v16(floattov16( 0.5f), floattov16(-0.4f), floattov16(0.0f));
    glEnd();
    glPopMatrix(1);
}

/* Cifre 3D 7-segmenti per numerare i 12 pilastri */
static const unsigned char SEG_DIGITS[10] = {
    0x3F, 0x06, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 0x07, 0x7F, 0x6F
};

static void draw_digit(int d, float x, float y, float z, float s, unsigned int col) {
    unsigned char m = SEG_DIGITS[d % 10];
    glPushMatrix();
    glTranslatef(x, y, z);
    glScalef(s, s, 1.0f);
    glBegin(GL_QUADS);
    set_col_hex(col, 1.0f);
    if (m & 0x01) { /* top */
        glVertex3v16(floattov16(-0.4f), floattov16( 0.72f), 0);
        glVertex3v16(floattov16( 0.4f), floattov16( 0.72f), 0);
        glVertex3v16(floattov16( 0.4f), floattov16( 0.88f), 0);
        glVertex3v16(floattov16(-0.4f), floattov16( 0.88f), 0);
    }
    if (m & 0x02) { /* top-right */
        glVertex3v16(floattov16( 0.25f), floattov16( 0.05f), 0);
        glVertex3v16(floattov16( 0.42f), floattov16( 0.05f), 0);
        glVertex3v16(floattov16( 0.42f), floattov16( 0.85f), 0);
        glVertex3v16(floattov16( 0.25f), floattov16( 0.85f), 0);
    }
    if (m & 0x04) { /* bot-right */
        glVertex3v16(floattov16( 0.25f), floattov16(-0.85f), 0);
        glVertex3v16(floattov16( 0.42f), floattov16(-0.85f), 0);
        glVertex3v16(floattov16( 0.42f), floattov16(-0.05f), 0);
        glVertex3v16(floattov16( 0.25f), floattov16(-0.05f), 0);
    }
    if (m & 0x08) { /* bot */
        glVertex3v16(floattov16(-0.4f), floattov16(-0.88f), 0);
        glVertex3v16(floattov16( 0.4f), floattov16(-0.88f), 0);
        glVertex3v16(floattov16( 0.4f), floattov16(-0.72f), 0);
        glVertex3v16(floattov16(-0.4f), floattov16(-0.72f), 0);
    }
    if (m & 0x10) { /* bot-left */
        glVertex3v16(floattov16(-0.42f), floattov16(-0.85f), 0);
        glVertex3v16(floattov16(-0.25f), floattov16(-0.85f), 0);
        glVertex3v16(floattov16(-0.25f), floattov16(-0.05f), 0);
        glVertex3v16(floattov16(-0.42f), floattov16(-0.05f), 0);
    }
    if (m & 0x20) { /* top-left */
        glVertex3v16(floattov16(-0.42f), floattov16( 0.05f), 0);
        glVertex3v16(floattov16(-0.25f), floattov16( 0.05f), 0);
        glVertex3v16(floattov16(-0.25f), floattov16( 0.85f), 0);
        glVertex3v16(floattov16(-0.42f), floattov16( 0.85f), 0);
    }
    if (m & 0x40) { /* mid */
        glVertex3v16(floattov16(-0.4f), floattov16(-0.08f), 0);
        glVertex3v16(floattov16( 0.4f), floattov16(-0.08f), 0);
        glVertex3v16(floattov16( 0.4f), floattov16( 0.08f), 0);
        glVertex3v16(floattov16(-0.4f), floattov16( 0.08f), 0);
    }
    glEnd();
    glPopMatrix(1);
}

static void draw_number(int n, float x, float y, float z, unsigned int col) {
    if (n < 10) {
        draw_digit(n, x, y, z, 0.28f, col);
    } else {
        draw_digit(n / 10, x - 0.16f, y, z, 0.26f, col);
        draw_digit(n % 10, x + 0.16f, y, z, 0.26f, col);
    }
}

/* -------------------- Dati del gioco (12 capitoli + quiz) -------------------- */

static const char *CHAPTER_TITLES[12] = {
    "Vulcani e Clima",
    "Scienza e Religione",
    "Le Stelle",
    "L'Atmosfera Terrestre",
    "Dolci Acque",
    "L'Universo che E' in Noi",
    "Il Nulla",
    "Correnti dello Spazio",
    "Profondita' Oceaniche",
    "SETI",
    "Definizione di Vita",
    "La Coscienza"
};

static const char *QUIZ_Q[12] = {
    "Quale eruzione e' ritenuta una delle cause principali dell'\"anno senza estate\" (1816)?",
    "In quale anno furono scoperti i manoscritti di Qumran?",
    "Cosa accade a una stella molto massiccia quando il nucleo di ferro-56 supera il limite di Chandrasekhar?",
    "In quale strato, tra i 20 e i 50 km, si trova lo strato dell'ozono?",
    "Quale percentuale dell'acqua dolce e' facilmente accessibile per l'uso umano?",
    "Quale galassia fotografo' Giovanni con la camera CCD e a che distanza?",
    "Cosa si osserva nell'esperimento di Casimir con due lastre metalliche vicine nel vuoto?",
    "Perche' gli elementi piu' pesanti del ferro non si formano con la fusione ordinaria nelle stelle?",
    "Come ottengono energia i microbi vicino ai camini idrotermali?",
    "Su quali stelle si concentra il progetto SETI?",
    "Secondo il libro, cos'e' un sistema vivente?",
    "In che senso il \"noi\" e' un ribaltamento rispetto all'\"io\"?"
};

static const char *QUIZ_OPTS[12][4] = {
    {"Krakatoa", "Tambora", "Etna", "Monte Agung"},
    {"1947", "1783", "1654", "1863"},
    {"Diventa una nana bianca", "Si spegne in una nana nera", "Il nucleo collassa ed esplode in una supernova", "Diventa una gigante rossa stabile"},
    {"Troposfera", "Mesosfera", "Termosfera", "Stratosfera"},
    {"Meno dell'1%", "Circa il 10%", "Circa il 25%", "Piu' del 50%"},
    {"Galassia Sigaro (M82), 11 milioni di anni luce", "Nebulosa Laguna (M8), 4.077 anni luce", "Via Lattea, 26.000 anni luce", "M87, 55 milioni di anni luce"},
    {"Si respingono", "Compare una particella stabile", "Si riscaldano fino a fondere", "Una forza attrattiva tra le lastre"},
    {"Il ferro e' l'ultimo elemento", "Richiederebbe piu' energia di quanta ne produca", "Manca idrogeno", "Le temperature sono troppo basse"},
    {"Fotosintesi", "Chemiosintesi", "Mangiando vermi giganti", "Fermentando ossigeno atmosferico"},
    {"Massicce di tipo O e B", "Simili al Sole, nane gialle G2V", "Stelle di neutroni e pulsar", "Nane bianche"},
    {"Un sistema che nasce, cresce e si riproduce", "Un insieme di molecole al carbonio", "Un processo che chiude un ciclo energetico e informazionale su se stesso", "Un sistema che consuma energia finche' c'e' combustibile"},
    {"L'io condivide, il noi sopravvive", "Il noi porta ad accettare le cose, condividere e fluire con il mondo", "Il noi rende egoisti", "Il noi coincide con il corpo e i suoi bisogni"}
};

static const int QUIZ_ANS[12] = {1, 0, 2, 3, 0, 0, 3, 1, 1, 1, 2, 1};

static const char *QUIZ_EXPL[12] = {
    "Il vulcano indonesiano erutto' nel 1815: le sue polveri alterarono il clima globale con piogge incessanti, carestie e temperature estive inferiori di circa 3 gradi.",
    "I rotoli contengono quasi tutti i libri della Bibbia ebraica (tranne Ester) e risalgono dal 250 a.C. circa al 68 d.C.",
    "La fusione del ferro richiede energia invece di produrla: nulla contrasta piu' il collasso gravitazionale (supernova di tipo II).",
    "Nella stratosfera la temperatura sale lentamente. Meteore nella mesosfera, aurore nella termosfera.",
    "L'acqua dolce e' una risorsa limitata, quasi un lusso, da non sprecare.",
    "M82 e' nell'Orsa Maggiore e contiene circa 30 miliardi di stelle. La Laguna e' una fabbrica di stelle nella nostra galassia.",
    "Lo spazio tra le piastre e' piu' \"vuoto\" di quello esterno: la pressione delle particelle virtuali esterne le spinge insieme.",
    "Si formano in condizioni ancora piu' estreme: supernove o collisioni di stelle di neutroni.",
    "Sul fondo non arriva la luce: i batteri usano gas e calore dei camini. Poi vermi e lamellibranchi si nutrono di loro.",
    "Le stelle O e B vivono troppo poco; attorno a stelle piccole i pianeti orbiterebbero cosi' vicini da avere la rotazione bloccata.",
    "Nascita e crescita si vedono anche nei cristalli. La fiamma, invece, brucia finche' c'e' combustibile e non chiude il ciclo.",
    "L'io ci spinge a sopravvivere e a plasmare il mondo; il noi, sentirsi parte di qualcosa di piu' grande, ci porta a fluire con esso."
};

typedef struct {
    const char *speaker;
    int ansi_col;
    const char *text;
} DlgLine;

static const DlgLine INTRO_DLG[4] = {
    {"Salvo",    31, "Benvenuto ad Acitrezza! Stiamo scrivendo \"Terra e Cielo\", ma ci manca l'ultimo passo: mettere alla prova chi lo legge."},
    {"Sergio",   36, "Dodici capitoli, dodici domande. In fondo alla sala, davanti alle vetrate sui faraglioni, trovi dodici pilastri dorati: ognuno porta nel luogo di un capitolo."},
    {"Giovanni", 32, "Vai a vedere il vulcano, le stelle, il nulla... e poi rispondi. Dalle finestre sul retro si vede l'Etna, se vuoi salutarla."},
    {"Simona",   35, "Rispondi giusto a tutte e dodici e il libro e' finito. Buon viaggio!"}
};

static const DlgLine WIN_DLG[2] = {
    {"Sergio", 36, "Dodici su dodici! Il libro e' finito. Che dire... meglio del nulla."},
    {"Salvo",  31, "Fine. Grazie di aver letto Terra e Cielo!"}
};

/* -------------------- Dati precalcolati delle scene -------------------- */

#define NUM_STARS  60
#define NUM_GALAXY 140
#define NUM_ASH    36
#define NUM_PLUME  32
#define NUM_STREAM 42
#define ETNA_NS    4
#define ETNA_NA    14

static float g_stars[NUM_STARS][3];
static float g_galaxy[NUM_GALAXY][3];
static float g_ash[NUM_ASH][3];
static float g_plume[NUM_PLUME][3];
static float g_stream[NUM_STREAM][3];
static float g_etna_pos[ETNA_NS + 1][ETNA_NA + 1][3];
static unsigned int g_etna_col[ETNA_NS + 1][ETNA_NA + 1];

static void init_scene_data(void) {
    unsigned int sd = 42u;
    for (int i = 0; i < NUM_STARS; i++) {
        float a = frand(&sd) * TWO_PI;
        float b = acosf(frand(&sd) * 2.0f - 1.0f);
        g_stars[i][0] = 58.0f * sinf(b) * cosf(a);
        g_stars[i][1] = fabsf(58.0f * cosf(b)) + 4.0f;
        g_stars[i][2] = 58.0f * sinf(b) * sinf(a);
    }
    for (int i = 0; i < NUM_GALAXY; i++) {
        float arm = (frand(&sd) < 0.5f) ? 0.0f : PI;
        float r = powf(frand(&sd), 0.65f) * 11.0f;
        float a = r * 0.6f + arm + frand(&sd) * 0.45f;
        g_galaxy[i][0] = cosf(a) * r;
        g_galaxy[i][1] = (frand(&sd) - 0.5f) * 0.7f * (1.0f - r / 12.0f);
        g_galaxy[i][2] = sinf(a) * r;
    }
    for (int i = 0; i < NUM_ASH; i++) {
        g_ash[i][0] = (frand(&sd) - 0.5f) * 5.0f;
        g_ash[i][1] = 14.0f + frand(&sd) * 24.0f;
        g_ash[i][2] = -14.0f + (frand(&sd) - 0.5f) * 5.0f;
    }
    for (int i = 0; i < NUM_PLUME; i++) {
        g_plume[i][0] = (frand(&sd) - 0.5f) * 1.4f;
        g_plume[i][1] = 6.0f + frand(&sd) * 8.0f;
        g_plume[i][2] = -9.0f + (frand(&sd) - 0.5f) * 1.4f;
    }
    for (int i = 0; i < NUM_STREAM; i++) {
        g_stream[i][0] = (frand(&sd) - 0.5f) * 50.0f;
        g_stream[i][1] = 1.0f + frand(&sd) * 11.0f;
        g_stream[i][2] = -24.0f + frand(&sd) * 12.0f;
    }

    /* Geometria normalizzata dell'Etna (tutte le coordinate in [-1, 1]) */
    for (int j = 0; j <= ETNA_NS; j++) {
        float s = (float)j / (float)ETNA_NS;
        float r0 = 0.06f + 0.92f * s;
        float y0 = powf(1.0f - s, 1.65f);
        for (int i = 0; i <= ETNA_NA; i++) {
            float a = (float)i * TWO_PI / (float)ETNA_NA;
            float wob = 1.0f + 0.08f * sinf(a * 5.0f + s * 4.0f);
            float r = clampf(r0 * wob, 0.04f, 0.99f);
            g_etna_pos[j][i][0] = cosf(a) * r;
            g_etna_pos[j][i][1] = y0 + 0.03f * cosf(a * 7.0f) * s;
            g_etna_pos[j][i][2] = sinf(a) * r;

            int cr = 46, cg = 42, cb = 40;
            if (s > 0.65f) {
                cr = 92; cg = 108; cb = 52;
            } else if (s < 0.36f) {
                cr = 238; cg = 244; cb = 252;
            }
            /* Colata di lava sul versante verso il bar (-Z -> a ~ 4.71 rad) */
            float d = fabsf(a - 4.71f);
            if (d < 0.25f && s > 0.02f && s < 0.58f) {
                cr = 255; cg = 98; cb = 22;
            }
            if (s < 0.06f) {
                cr = 180; cg = 65; cb = 28;
            }
            g_etna_col[j][i] = ((unsigned int)cr << 16) | ((unsigned int)cg << 8) | (unsigned int)cb;
        }
    }
}

/* -------------------- Stato di gioco -------------------- */

typedef enum {
    MODE_TITLE = 0,
    MODE_INTRO = 1,
    MODE_PLAY  = 2,
    MODE_WIN   = 3
} GameMode;

static GameMode g_mode = MODE_TITLE;
static int g_done[12];
static int g_done_count = 0;
static int g_cur = -1;
static int g_near = -1;
static int g_prev_near = -1;

static float g_px = 0.0f, g_pz = 6.5f;
static float g_yaw = 0.0f, g_pit = 0.04f;
static float g_t = 0.0f;
static int g_frame = 0;
static int g_hour = 12, g_min = 0;

static float g_bminx = -9.0f, g_bmaxx = 9.0f, g_bminz = -4.8f, g_bmaxz = 10.6f;

/* Stato UI */
static int g_ui_dirty = 1;
static int g_title_sel = 0;
static int g_show_howto = 0;
static int g_dlg_idx = 0;
static int g_q_sel = 0;
static int g_q_solved = 0;
static int g_q_wrong = 0;

typedef struct {
    int y0;
    int y1;
    int id;
} TouchBtn;

static TouchBtn g_btns[8];
static int g_btn_count = 0;
static int g_dragging = 0;
static int g_last_tx = 0, g_last_ty = 0;

/* -------------------- Rendering elementi 3D -------------------- */

static void draw_stars(float time_s) {
    for (int i = 0; i < NUM_STARS; i++) {
        float sx = g_stars[i][0], sy = g_stars[i][1], sz = g_stars[i][2];
        float ry = atan2f(-sx, -sz) * RAD2DEG;
        float tw = ((i + (int)(time_s * 3.0f)) % 11 == 0) ? 0.65f : 0.42f;
        glPushMatrix();
        glTranslatef(sx, sy, sz);
        rotY(ry);
        glScalef(tw, tw, tw);
        glBegin(GL_TRIANGLES);
        set_col(255, 255, 255);
        glVertex3v16(floattov16( 0.0f), floattov16( 0.6f), 0);
        glVertex3v16(floattov16(-0.5f), floattov16(-0.4f), 0);
        glVertex3v16(floattov16( 0.5f), floattov16(-0.4f), 0);
        glEnd();
        glPopMatrix(1);
    }
}

static void draw_etna(void) {
    glPushMatrix();
    glTranslatef(0.0f, -0.3f, 115.0f);
    glScalef(72.0f, 44.0f, 72.0f);
    glBegin(GL_QUADS);
    for (int j = 0; j < ETNA_NS; j++) {
        for (int i = 0; i < ETNA_NA; i++) {
            float sh = 0.85f + 0.15f * sinf((float)i * 0.8f);
            set_col_hex(g_etna_col[j][i], sh);
            glVertex3v16(floattov16(g_etna_pos[j][i][0]),
                         floattov16(g_etna_pos[j][i][1]),
                         floattov16(g_etna_pos[j][i][2]));
            set_col_hex(g_etna_col[j][i + 1], sh);
            glVertex3v16(floattov16(g_etna_pos[j][i + 1][0]),
                         floattov16(g_etna_pos[j][i + 1][1]),
                         floattov16(g_etna_pos[j][i + 1][2]));
            set_col_hex(g_etna_col[j + 1][i + 1], sh);
            glVertex3v16(floattov16(g_etna_pos[j + 1][i + 1][0]),
                         floattov16(g_etna_pos[j + 1][i + 1][1]),
                         floattov16(g_etna_pos[j + 1][i + 1][2]));
            set_col_hex(g_etna_col[j + 1][i], sh);
            glVertex3v16(floattov16(g_etna_pos[j + 1][i][0]),
                         floattov16(g_etna_pos[j + 1][i][1]),
                         floattov16(g_etna_pos[j + 1][i][2]));
        }
    }
    glEnd();
    glPopMatrix(1);

    /* Crateri laterali */
    draw_cone(-24.0f, 18.0f, 80.0f, 4.0f, 4.5f, 6, 0x4b2b22);
    draw_cone( 18.0f, 16.0f, 78.0f, 3.5f, 4.0f, 6, 0x4b2b22);
    draw_cone( -8.0f, 22.0f, 74.0f, 3.0f, 3.5f, 6, 0x4b2b22);
}

static void draw_person(float x, float z, unsigned int shirt, unsigned int under,
                        unsigned int hair, unsigned int skin, unsigned int tie,
                        int has_beard, int has_epa, int style, float t_off) {
    float ry = atan2f(-x, 4.0f - z) * RAD2DEG;
    float bob = sinf(g_t * 1.6f + t_off) * 0.015f;

    glPushMatrix();
    glTranslatef(x, bob, z);
    rotY(ry);

    /* Sedia */
    draw_box(0.0f, 0.50f,  0.05f, 0.50f, 0.08f, 0.45f, 0x5b3a1e);
    draw_box(0.0f, 0.82f, -0.20f, 0.50f, 0.55f, 0.06f, 0x4a2f18);

    /* Gambe sedute e scarpe */
    draw_box(-0.13f, 0.60f, 0.28f, 0.16f, 0.14f, 0.42f, 0x1b1b1f);
    draw_box( 0.13f, 0.60f, 0.28f, 0.16f, 0.14f, 0.42f, 0x1b1b1f);
    draw_box(-0.14f, 0.34f, 0.46f, 0.14f, 0.48f, 0.14f, 0x1b1b1f);
    draw_box( 0.14f, 0.34f, 0.46f, 0.14f, 0.48f, 0.14f, 0x1b1b1f);
    draw_box(-0.14f, 0.06f, 0.54f, 0.14f, 0.08f, 0.24f, 0x120d0a);
    draw_box( 0.14f, 0.06f, 0.54f, 0.14f, 0.08f, 0.24f, 0x120d0a);

    /* Busto, spalle, colletto / cravatta / spalline */
    draw_box(0.0f, 0.99f, 0.0f, 0.50f, 0.66f, 0.32f, shirt);
    draw_box(0.0f, 1.32f, 0.0f, 0.60f, 0.16f, 0.30f, shirt);
    draw_box(0.0f, 1.32f, 0.17f, 0.20f, 0.12f, 0.04f, under);
    if (tie) {
        draw_box(0.0f, 1.12f, 0.18f, 0.06f, 0.36f, 0.03f, tie);
    }
    if (has_epa) {
        draw_box(-0.27f, 1.41f, 0.0f, 0.14f, 0.03f, 0.08f, 0x111111);
        draw_box( 0.27f, 1.41f, 0.0f, 0.14f, 0.03f, 0.08f, 0x111111);
        draw_box(-0.27f, 1.43f, 0.0f, 0.12f, 0.02f, 0.03f, 0xd8b34a);
        draw_box( 0.27f, 1.43f, 0.0f, 0.12f, 0.02f, 0.03f, 0xd8b34a);
    }

    /* Braccia appoggiate sul tavolo */
    draw_box(-0.31f, 1.14f, 0.14f, 0.13f, 0.38f, 0.14f, shirt);
    draw_box( 0.31f, 1.14f, 0.14f, 0.13f, 0.38f, 0.14f, shirt);
    draw_box(-0.22f, 0.96f, 0.38f, 0.12f, 0.11f, 0.38f, shirt);
    draw_box( 0.22f, 0.96f, 0.38f, 0.12f, 0.11f, 0.38f, shirt);
    draw_box(-0.20f, 0.96f, 0.58f, 0.11f, 0.08f, 0.12f, skin);
    draw_box( 0.20f, 0.96f, 0.58f, 0.11f, 0.08f, 0.12f, skin);

    /* Testa animata */
    draw_box(0.0f, 1.42f, 0.0f, 0.14f, 0.14f, 0.14f, skin);
    glPushMatrix();
    glTranslatef(0.0f, 1.62f, 0.01f);
    rotY(sinf(g_t * 0.7f + t_off) * 14.0f);
    rotX(sinf(g_t * 1.1f + t_off) * 3.0f);

    draw_box(0.0f, 0.0f, 0.0f, 0.34f, 0.40f, 0.34f, skin);
    /* Occhi */
    draw_box(-0.08f, 0.05f, 0.175f, 0.05f, 0.03f, 0.01f, 0x221a14);
    draw_box( 0.08f, 0.05f, 0.175f, 0.05f, 0.03f, 0.01f, 0x221a14);
    /* Bocca / barba */
    if (has_beard) {
        draw_box(0.0f, -0.10f, 0.15f, 0.30f, 0.16f, 0.08f, has_beard);
    } else {
        draw_box(0.0f, -0.09f, 0.175f, 0.12f, 0.03f, 0.01f, 0xb8524a);
    }
    /* Capelli */
    draw_box(0.0f, 0.18f, -0.02f, 0.37f, 0.12f, 0.37f, hair);
    if (style == 1 || style == 2) { /* lunghi / caschetto */
        float hlen = (style == 1) ? 0.38f : 0.32f;
        draw_box(0.0f, -0.04f, -0.17f, 0.36f, hlen, 0.08f, hair);
        draw_box(-0.18f, -0.03f, 0.0f, 0.06f, hlen, 0.24f, hair);
        draw_box( 0.18f, -0.03f, 0.0f, 0.06f, hlen, 0.24f, hair);
    } else {
        draw_box(0.0f, 0.04f, -0.17f, 0.36f, 0.24f, 0.06f, hair);
    }
    glPopMatrix(1);

    glPopMatrix(1);
}

static void draw_boat(float x, float z, unsigned int col, float ry_deg, float t_off) {
    glPushMatrix();
    glTranslatef(x, -0.8f + sinf(g_t * 1.2f + t_off) * 0.08f, z);
    rotY(ry_deg);
    rotZ(sinf(g_t * 0.9f + t_off) * 3.0f);
    draw_box(0.0f, 0.0f, 0.0f, 1.5f, 0.5f, 4.0f, col);
    draw_box(0.0f, 0.26f, 0.0f, 1.54f, 0.10f, 4.1f, 0xffffff);
    draw_box(0.0f, 0.55f, -0.5f, 0.9f, 0.6f, 1.1f, 0xf2efe6);
    draw_box(0.0f, 1.4f, 0.6f, 0.10f, 2.2f, 0.10f, 0x555555);
    glPopMatrix(1);
}

static void draw_house(float x, float z, float w, float h, float d, unsigned int col) {
    draw_box(x, h * 0.5f - 0.3f, z, w, h, d, col);
    draw_cone(x, h + 0.7f, z, (w > d ? w : d) * 0.72f, 2.1f, 4, 0xa9482a);
}

static void draw_tree(float x, float z, int palm) {
    if (palm) {
        draw_box(x, 2.2f, z, 0.28f, 5.0f, 0.28f, 0x6b4a2a);
        draw_octa(x, 4.8f, z, 1.8f, 0.9f, 1.8f, 0x2f7a38, 1);
    } else {
        draw_box(x, 0.2f, z, 0.20f, 1.0f, 0.20f, 0x4a3320);
        draw_cone(x, 3.6f, z, 0.95f, 6.4f, 5, 0x24512a);
    }
}

static void draw_cafe_table(float x, float z) {
    draw_cyl(x, 0.76f, z, 0.60f, 0.06f, 8, 0x7a4a22, 1);
    draw_box(x, 0.37f, z, 0.10f, 0.74f, 0.10f, 0x222222);
    draw_box(x, 0.03f, z, 0.52f, 0.05f, 0.52f, 0x222222);
    draw_box(x + 0.15f, 0.86f, z, 0.09f, 0.14f, 0.09f, 0xffffff);
    draw_octa(x + 0.15f, 0.96f, z, 0.06f, 0.06f, 0.06f, 0xc0392b, 1);
}

static void draw_chair(float x, float z, float tx, float tz) {
    glPushMatrix();
    glTranslatef(x, 0.0f, z);
    rotY(atan2f(tx - x, tz - z) * RAD2DEG);
    draw_box(0.0f, 0.46f, 0.0f, 0.46f, 0.06f, 0.46f, 0x8a5a2b);
    draw_box(0.0f, 0.74f, -0.22f, 0.46f, 0.48f, 0.05f, 0x8a5a2b);
    draw_box(-0.18f, 0.23f, -0.18f, 0.05f, 0.46f, 0.05f, 0x6a4120);
    draw_box( 0.18f, 0.23f, -0.18f, 0.05f, 0.46f, 0.05f, 0x6a4120);
    draw_box(-0.18f, 0.23f,  0.18f, 0.05f, 0.46f, 0.05f, 0x6a4120);
    draw_box( 0.18f, 0.23f,  0.18f, 0.05f, 0.46f, 0.05f, 0x6a4120);
    glPopMatrix(1);
}

static void draw_bar(void) {
    set_clear_hex(0x9acbe8);
    poly_opaque();

    /* Esterno: mare, terra, strada, terrazza */
    draw_quad_xz(0.0f, -1.0f, -95.0f, 220.0f, 180.0f, 0x17708c);
    draw_quad_xz(0.0f, -0.3f,  95.0f, 220.0f, 175.0f, 0x76843f);
    draw_quad_xz(0.0f, -0.27f, 22.5f, 180.0f,   5.0f, 0x3b3b3f);
    draw_quad_xz(0.0f, -0.26f, 19.4f, 180.0f,   1.6f, 0xb0a898);
    draw_box(0.0f, -0.25f, -8.0f, 70.0f, 0.5f, 4.0f, 0xb4ab99);

    /* Sole */
    draw_octa(-55.0f, 34.0f, -135.0f, 7.0f, 7.0f, 7.0f, 0xfff2b0, 0);

    /* 3 Faraglioni di Acitrezza */
    draw_frustum(-12.0f, 10.0f, -52.0f, 3.2f, 6.8f, 22.0f, 6, 0x3a3733, 1);
    draw_frustum(  2.0f,  6.5f, -62.0f, 2.5f, 5.2f, 15.0f, 6, 0x423e39, 1);
    draw_frustum( 14.0f,  3.5f, -50.0f, 2.0f, 4.2f,  9.0f, 6, 0x383430, 1);

    /* Barche */
    draw_boat(-20.0f, -22.0f, 0x2a6fb0, 34.0f, 0.0f);
    draw_boat( 18.0f, -28.0f, 0xc0392b, -17.0f, 2.0f);
    draw_boat(-34.0f, -36.0f, 0xe8e8e8, 69.0f, 4.0f);

    /* Etna sullo sfondo dietro il bar */
    draw_etna();

    /* Case e alberi fuori */
    draw_house(-34.0f, 34.0f, 6.0f, 4.5f, 5.5f, 0xf1e4c8);
    draw_house(-18.0f, 36.0f, 7.0f, 5.0f, 5.5f, 0xe8c98a);
    draw_house( -4.0f, 34.0f, 6.0f, 4.0f, 5.0f, 0xd9a35a);
    draw_house( 14.0f, 35.0f, 7.5f, 5.2f, 6.0f, 0xf4efe4);
    draw_house( 30.0f, 34.0f, 6.5f, 4.6f, 5.5f, 0xe6b48a);

    draw_tree(-26.0f, 26.0f, 1);
    draw_tree(-11.0f, 27.0f, 0);
    draw_tree(  6.0f, 26.0f, 1);
    draw_tree( 22.0f, 27.0f, 0);
    draw_tree( 36.0f, 26.0f, 1);
    draw_tree(-38.0f, 28.0f, 0);

    /* Pavimento a scacchiera del bar e tappeto */
    for (int ix = 0; ix < 4; ix++) {
        for (int iz = 0; iz < 4; iz++) {
            float fx = -7.5f + ix * 5.0f;
            float fz = -3.4f + iz * 5.1f;
            unsigned int fc = ((ix + iz) & 1) ? 0xd8c49a : 0xefe3c6;
            draw_quad_xz(fx, 0.0f, fz, 5.0f, 5.1f, fc);
        }
    }
    draw_quad_xz(0.0f, 0.02f, 4.0f, 6.0f, 4.6f, 0x8c2f2a);
    draw_quad_xz(0.0f, 0.03f, 4.0f, 4.6f, 3.2f, 0x1f4e79);
    draw_quad_xz(0.0f, 0.04f, 4.0f, 3.8f, 2.4f, 0x8c2f2a);

    /* Soffitto, tetto e travi */
    draw_quad_xz(0.0f, 5.75f, 4.25f, 20.4f, 20.8f, 0xf3e8d0);
    draw_box(0.0f, 5.56f, -4.0f, 19.8f, 0.28f, 0.34f, 0x6a4120);
    draw_box(0.0f, 5.56f,  0.0f, 19.8f, 0.28f, 0.34f, 0x6a4120);
    draw_box(0.0f, 5.56f,  4.0f, 19.8f, 0.28f, 0.34f, 0x6a4120);
    draw_box(0.0f, 5.56f,  8.0f, 19.8f, 0.28f, 0.34f, 0x6a4120);
    draw_box(0.0f, 5.56f, 12.0f, 19.8f, 0.28f, 0.34f, 0x6a4120);

    /* Pareti: zoccolatura + fascia superiore + montanti tra le vetrate */
    /* Parete frontale (z = -6, vista faraglioni) */
    draw_box(0.0f, 0.45f, -6.0f, 20.4f, 0.9f, 0.4f, 0x1d6f8c);
    draw_box(0.0f, 5.15f, -6.0f, 20.4f, 1.7f, 0.4f, 0xe2b073);
    draw_box(-9.4f, 2.6f, -6.0f, 1.6f, 3.4f, 0.4f, 0xe2b073);
    draw_box(-5.4f, 2.6f, -6.0f, 0.8f, 3.4f, 0.4f, 0xe2b073);
    draw_box(-1.8f, 2.6f, -6.0f, 0.8f, 3.4f, 0.4f, 0xe2b073);
    draw_box( 1.8f, 2.6f, -6.0f, 0.8f, 3.4f, 0.4f, 0xe2b073);
    draw_box( 5.4f, 2.6f, -6.0f, 0.8f, 3.4f, 0.4f, 0xe2b073);
    draw_box( 9.4f, 2.6f, -6.0f, 1.6f, 3.4f, 0.4f, 0xe2b073);

    /* Parete posteriore (z = 14.5, vista Etna) */
    draw_box(0.0f, 0.45f, 14.5f, 20.4f, 0.9f, 0.4f, 0xe0a526);
    draw_box(0.0f, 5.15f, 14.5f, 20.4f, 1.7f, 0.4f, 0xe2b073);
    draw_box(-4.4f, 2.6f, 14.5f, 11.6f, 3.4f, 0.4f, 0xe2b073);
    draw_box( 4.6f, 2.6f, 14.5f,  1.4f, 3.4f, 0.4f, 0xe2b073);
    draw_box( 9.1f, 2.6f, 14.5f,  2.2f, 3.4f, 0.4f, 0xe2b073);

    /* Parete destra (x = 10) e sinistra (x = -10) */
    draw_box( 10.0f, 0.45f, 4.25f, 0.4f, 0.9f, 20.4f, 0x1d6f8c);
    draw_box( 10.0f, 5.15f, 4.25f, 0.4f, 1.7f, 20.4f, 0xe2b073);
    draw_box( 10.0f, 2.6f, -4.5f,  0.4f, 3.4f,  2.6f, 0xe2b073);
    draw_box( 10.0f, 2.6f,  0.5f,  0.4f, 3.4f,  2.6f, 0xe2b073);
    draw_box( 10.0f, 2.6f,  5.5f,  0.4f, 3.4f,  2.6f, 0xe2b073);
    draw_box( 10.0f, 2.6f, 11.8f,  0.4f, 3.4f,  5.0f, 0xe2b073);

    draw_box(-10.0f, 0.45f, 4.25f, 0.4f, 0.9f, 20.4f, 0xe0a526);
    draw_box(-10.0f, 5.15f, 4.25f, 0.4f, 1.7f, 20.4f, 0xe2b073);
    draw_box(-10.0f, 2.6f, -4.5f,  0.4f, 3.4f,  2.6f, 0xe2b073);
    draw_box(-10.0f, 2.6f,  0.25f, 0.4f, 3.4f,  2.1f, 0xe2b073);
    draw_box(-10.0f, 2.6f,  9.2f,  0.4f, 3.4f, 10.4f, 0xe2b073);

    /* Porta verde, lavagna menu e quadri */
    draw_box(-9.72f, 1.25f, 6.2f, 0.14f, 2.5f, 1.5f, 0x2f5a3a);
    draw_box(-9.66f, 1.10f, 5.65f, 0.12f, 0.10f, 0.10f, 0xb08d3a);
    draw_box(-9.73f, 2.1f, 9.4f, 0.08f, 1.3f, 1.9f, 0x22302b);
    draw_box(-9.73f, 2.7f, 0.25f, 0.08f, 1.0f, 1.5f, 0xf6b26b);
    draw_box( 9.73f, 2.7f, 0.5f, 0.08f, 1.0f, 1.5f, 0x5aa6dc);
    draw_box( 9.73f, 2.7f, 5.5f, 0.08f, 1.0f, 1.4f, 0xf6e9c9);
    draw_box( 9.73f, 2.7f, 11.75f, 0.08f, 1.0f, 1.4f, 0x1e6a8a);

    /* Bandiera siciliana (giallo + rosso) */
    draw_quad_xy(8.85f, 3.4f, 14.27f, 1.3f, 0.85f, 0.0f, 0xf5c518);
    glPushMatrix();
    glTranslatef(8.85f, 3.4f, 14.25f);
    glBegin(GL_TRIANGLES);
    set_col_hex(0xc0392b, 1.0f);
    glVertex3v16(floattov16(-0.65f), floattov16(-0.425f), 0);
    glVertex3v16(floattov16( 0.65f), floattov16( 0.425f), 0);
    glVertex3v16(floattov16( 0.65f), floattov16(-0.425f), 0);
    glEnd();
    glPopMatrix(1);

    /* Orologio sincronizzato col DS */
    glPushMatrix();
    glTranslatef(4.6f, 3.1f, 14.25f);
    draw_cyl(0.0f, 0.0f, 0.0f, 0.44f, 0.06f, 8, 0x3a2616, 0);
    rotX(90.0f);
    draw_cyl(0.0f, 0.0f, 0.0f, 0.38f, 0.07f, 8, 0xf6f1e4, 1);
    glPopMatrix(1);
    {
        float ma = -((float)g_min / 60.0f) * 360.0f;
        float ha = -(((float)(g_hour % 12) + (float)g_min / 60.0f) / 12.0f) * 360.0f;
        glPushMatrix();
        glTranslatef(4.6f, 3.1f, 14.18f);
        rotZ(-ma);
        draw_box(0.0f, 0.14f, 0.0f, 0.03f, 0.30f, 0.02f, 0x111111);
        glPopMatrix(1);
        glPushMatrix();
        glTranslatef(4.6f, 3.1f, 14.17f);
        rotZ(-ha);
        draw_box(0.0f, 0.10f, 0.0f, 0.04f, 0.22f, 0.02f, 0x111111);
        glPopMatrix(1);
    }

    /* Bancone con marmo, retrobanco, bottiglie, insegna */
    draw_box(-4.5f, 0.55f, 12.5f, 9.0f, 1.1f, 1.0f, 0x5a3519);
    draw_box(-4.5f, 1.135f, 12.4f, 9.3f, 0.07f, 1.25f, 0xece8e0);
    draw_box(-4.5f, 0.22f, 11.8f, 9.0f, 0.06f, 0.06f, 0xb08d3a);
    draw_box(-4.5f, 0.45f, 14.0f, 9.0f, 0.9f, 0.5f, 0x5a3519);
    draw_box(-4.5f, 0.92f, 14.0f, 9.3f, 0.05f, 0.6f, 0xece8e0);
    draw_quad_xy(-4.5f, 2.4f, 14.26f, 9.0f, 2.0f, 0.0f, 0xbfd4dc);
    draw_box(-4.5f, 1.55f, 14.1f, 8.8f, 0.05f, 0.28f, 0x5a3519);
    draw_box(-4.5f, 2.15f, 14.1f, 8.8f, 0.05f, 0.28f, 0x5a3519);
    draw_box(-4.5f, 2.75f, 14.1f, 8.8f, 0.05f, 0.28f, 0x5a3519);
    draw_box(-4.5f, 4.90f, 14.26f, 5.8f, 1.4f, 0.12f, 0x243d2f);
    draw_box(-4.5f, 4.90f, 14.20f, 5.3f, 1.0f, 0.04f, 0xffc83d);

    /* Bottiglie sugli scaffali */
    {
        const unsigned int bcols[6] = {0x2e8b57, 0xc0392b, 0xffc83d, 0x8a5a2b, 0x2a6fb0, 0xe8e0c8};
        for (int i = 0; i < 6; i++) {
            float bx = -7.8f + i * 1.3f;
            draw_box(bx, 1.72f, 14.08f, 0.16f, 0.32f, 0.16f, bcols[i]);
            draw_box(bx + 0.3f, 2.32f, 14.08f, 0.16f, 0.34f, 0.16f, bcols[(i + 2) % 6]);
        }
    }

    /* Macchina del caffe', granitori, cassa, vetrina cannoli */
    draw_box(-3.0f, 1.40f, 12.6f, 0.90f, 0.42f, 0.55f, 0xcfd6dc);
    draw_box(-3.0f, 1.65f, 12.6f, 0.94f, 0.08f, 0.60f, 0x222222);
    draw_box(-6.0f, 1.50f, 12.8f, 0.34f, 0.54f, 0.34f, 0xf4a6b8);
    draw_box(-5.5f, 1.50f, 12.8f, 0.34f, 0.54f, 0.34f, 0xf5d04a);
    draw_box(-5.0f, 1.50f, 12.8f, 0.34f, 0.54f, 0.34f, 0x9be08a);
    draw_box(-7.4f, 1.30f, 12.6f, 0.38f, 0.25f, 0.30f, 0x1a1a1a);
    draw_box(-7.4f, 1.50f, 12.5f, 0.30f, 0.20f, 0.04f, 0x6fd0ff);
    draw_box(-1.2f, 1.21f, 12.4f, 1.40f, 0.08f, 0.60f, 0x5a3519);
    draw_box(-1.5f, 1.40f, 12.35f, 0.24f, 0.10f, 0.10f, 0xd9a05b);
    draw_box(-1.1f, 1.40f, 12.35f, 0.24f, 0.10f, 0.10f, 0xd9a05b);

    /* 5 Sgabelli */
    for (int i = 0; i < 5; i++) {
        float sx = -8.0f + i * 1.8f;
        draw_box(sx, 0.74f, 11.2f, 0.42f, 0.08f, 0.42f, 0x8c2f2a);
        draw_box(sx, 0.38f, 11.2f, 0.08f, 0.70f, 0.08f, 0xcfd6dc);
        draw_box(sx, 0.03f, 11.2f, 0.36f, 0.04f, 0.36f, 0xcfd6dc);
    }

    /* Tavolo centrale con libro e quattro autori */
    draw_cyl(0.0f, 0.80f, 4.0f, 1.40f, 0.10f, 10, 0x7a4a22, 1);
    draw_box(0.0f, 0.40f, 4.0f, 0.32f, 0.80f, 0.32f, 0x222222);
    draw_box( 0.20f, 0.88f, 4.0f, 0.50f, 0.05f, 0.70f, 0x1f4e79);
    draw_box(-0.70f, 0.87f, 3.6f, 0.50f, 0.03f, 0.40f, 0x888888);
    draw_box( 0.70f, 0.88f, 4.5f, 0.30f, 0.05f, 0.20f, 0x111111);

    draw_person( 1.5f, 5.5f, 0xcdb99a, 0xe3d5bd, 0xc9a24e, 0xd49f7a, 0,        0,        0, 2, 0.0f); /* Simona */
    draw_person(-1.5f, 5.5f, 0x8f9298, 0x8f9298, 0x5a3d26, 0xdfae8a, 0,        0x4a3220, 0, 1, 1.5f); /* Sergio */
    draw_person(-1.6f, 2.5f, 0x2c3340, 0xa9c4e0, 0x3a3128, 0xd9a077, 0x1f2a44, 0,        0, 0, 3.1f); /* Salvo */
    draw_person( 1.6f, 2.5f, 0xf4f4f2, 0xf4f4f2, 0x2a1d16, 0xe3b08a, 0x111111, 0x241912, 1, 0, 4.7f); /* Giovanni */

    /* Altri 4 tavolini e sedie */
    {
        const float tbs[4][2] = {{-6.5f, 4.5f}, {6.5f, 4.0f}, {6.5f, 8.5f}, {-6.8f, 8.0f}};
        for (int i = 0; i < 4; i++) {
            float tx = tbs[i][0], tz = tbs[i][1];
            draw_cafe_table(tx, tz);
            draw_chair(tx - 0.95f, tz, tx, tz);
            draw_chair(tx + 0.95f, tz, tx, tz);
        }
    }

    /* Lampade pendenti */
    {
        const float lps[4][2] = {{0.0f, 4.0f}, {-6.5f, 4.5f}, {6.5f, 4.0f}, {-4.5f, 10.5f}};
        for (int i = 0; i < 4; i++) {
            draw_box(lps[i][0], 5.0f, lps[i][1], 0.04f, 1.5f, 0.04f, 0x222222);
            draw_frustum(lps[i][0], 4.15f, lps[i][1], 0.12f, 0.34f, 0.28f, 6, 0x2f6f5a, 0);
            draw_octa(lps[i][0], 4.0f, lps[i][1], 0.11f, 0.11f, 0.11f, 0xfff0c0, 0);
        }
    }

    /* Piante */
    {
        const float pls[3][2] = {{9.2f, 13.0f}, {-9.2f, 0.9f}, {9.2f, -2.0f}};
        for (int i = 0; i < 3; i++) {
            draw_frustum(pls[i][0], 0.25f, pls[i][1], 0.28f, 0.20f, 0.50f, 6, 0xa0522d, 1);
            draw_octa(pls[i][0], 1.0f, pls[i][1], 0.50f, 0.65f, 0.50f, 0x2f7a38, 1);
        }
    }

    /* I 12 pilastri dei capitoli */
    for (int i = 0; i < 12; i++) {
        float px = -9.0f + i * 1.64f;
        float pulse = 1.0f + sinf(g_t * 3.0f + i) * 0.08f;
        unsigned int c = g_done[i] ? 0x3ddc84 : 0xffc83d;
        draw_cyl(px, 1.1f, -3.5f, 0.28f * pulse, 2.2f, 5, c, 1);
        draw_octa(px, 2.55f, -3.5f, 0.40f, 0.40f, 0.40f, c, 0);
        draw_number(i + 1, px, 3.35f, -3.5f, g_done[i] ? 0x9bffcb : 0xffffff);
    }

    /* Elementi traslucidi (vetri, fumo Etna, scintille) */
    poly_trans(12, 1);
    draw_quad_xy(-4.5f, 1.47f, 12.1f, 1.40f, 0.45f, 0.0f, 0xdff6ff);
    draw_octa(0.0f, 44.5f, 115.0f, 10.0f, 10.0f, 10.0f, 0xff6a2b, 0);

    for (int i = 0; i < 6; i++) {
        float k = fmodf(g_t * 0.08f + (float)i / 6.0f, 1.0f);
        float px = k * k * 24.0f + sinf((float)i) * 2.0f;
        float py = 45.0f + k * 28.0f;
        float pz = 115.0f + cosf((float)i) * 2.0f;
        float sc = 6.0f + k * 18.0f;
        poly_trans((int)(16.0f * (1.0f - k) + 2.0f), 2 + i);
        draw_quad_xy(px, py, pz, sc, sc * 0.7f, 0.0f, 0xa8a098);
    }

    poly_trans(26, 9);
    for (int i = 0; i < 8; i++) {
        float k = fmodf(g_t * 0.6f + i * 0.125f, 1.0f);
        float a = i * 0.78f;
        float sx = cosf(a) * k * 8.0f;
        float sy = 44.5f + sinf(k * PI) * 8.0f;
        float sz = 115.0f + sinf(a) * k * 8.0f;
        draw_pt_tri(sx, sy, sz, 1.6f, 0xff7a2a);
    }
    poly_opaque();
}

static void draw_location(int idx) {
    switch (idx) {
    case 0: { /* Vulcani e Clima (Tambora, 1815) */
        set_clear_hex(0x4a3a3a);
        poly_opaque();
        draw_quad_xz(0, 0, 0, 90, 90, 0x3b302a);
        draw_frustum(0, 7.0f, -14.0f, 3.0f, 16.0f, 14.0f, 10, 0x4b3f36, 0);
        float lv_mul = 0.85f + sinf(g_t * 5.0f) * 0.15f;
        draw_cyl(0, 14.0f, -14.0f, 3.1f, 0.6f, 10,
                 ((unsigned int)(255 * lv_mul) << 16) | ((unsigned int)(90 * lv_mul) << 8) | 26, 1);
        for (int a = 0; a < 5; a++) {
            float ang = a * 1.256f;
            glPushMatrix();
            glTranslatef(sinf(ang) * 3.6f, 7.0f, -14.0f + cosf(ang) * 3.6f);
            rotY(ang * RAD2DEG);
            rotX(44.0f);
            draw_box(0, 0, 0, 0.8f, 0.2f, 12.0f, 0xff5a1a);
            glPopMatrix(1);
        }
        for (int i = 0; i < NUM_ASH; i++) {
            float y = 14.0f + fmodf(g_ash[i][1] - 14.0f + g_t * 4.5f, 24.0f);
            draw_pt_tri(g_ash[i][0], y, g_ash[i][2], 0.45f, 0x777777);
        }
        break;
    }
    case 1: { /* Scienza e Religione (Qumran, 1947) */
        set_clear_hex(0xe8b66a);
        poly_opaque();
        draw_quad_xz(0, 0, 0, 90, 90, 0xd9b26b);
        draw_box(0, 5.0f, -16.0f, 26.0f, 10.0f, 5.0f, 0xc99a55);
        draw_box(0, 2.0f, -13.3f, 4.0f, 4.0f, 0.5f, 0x0c0804);
        draw_frustum(-3.0f, 0.6f, -11.0f, 0.5f, 0.35f, 1.2f, 7, 0xa0522d, 1);
        draw_frustum(-1.8f, 0.7f, -11.0f, 0.5f, 0.35f, 1.4f, 7, 0xa0522d, 1);
        draw_frustum( 3.2f, 0.8f, -11.0f, 0.5f, 0.35f, 1.6f, 7, 0xa0522d, 1);
        glPushMatrix();
        glTranslatef(0.0f, 1.8f + sinf(g_t * 2.0f) * 0.25f, -9.0f);
        rotY(g_t * 50.0f);
        rotZ(90.0f);
        draw_cyl(0, 0, 0, 0.20f, 1.5f, 8, 0xf3e2b5, 1);
        glPopMatrix(1);
        break;
    }
    case 2: { /* Le Stelle (nucleo ferro-56 e supernova) */
        set_clear_hex(0x02020a);
        poly_opaque();
        draw_quad_xz(0, 0, 0, 80, 80, 0x101018);
        draw_stars(g_t);
        glPushMatrix();
        glTranslatef(0.0f, 7.0f, -16.0f);
        rotY(g_t * 16.0f);
        draw_sphere(0, 0, 0, 1.0f, 1.0f, 1.0f, 4, 7, 0x9aa0a8, 1);
        draw_sphere(0, 0, 0, 1.7f, 1.7f, 1.7f, 4, 7, 0xffb347, 0);
        {
            float rs = 1.0f + fmodf(g_t, 3.0f) * 0.3f;
            draw_torus_xy(0, 0, 0, 5.6f * rs, 0.14f, 14, 4, 0xffffff);
        }
        poly_trans(11, 1);
        draw_sphere(0, 0, 0, 2.5f, 2.5f, 2.5f, 4, 7, 0xff6a2b, 0);
        poly_trans(9, 2);
        draw_sphere(0, 0, 0, 3.3f, 3.3f, 3.3f, 4, 7, 0xd04a2f, 0);
        poly_trans(8, 3);
        draw_sphere(0, 0, 0, 4.1f, 4.1f, 4.1f, 4, 7, 0xa050ff, 0);
        poly_opaque();
        glPopMatrix(1);
        break;
    }
    case 3: { /* L'Atmosfera Terrestre */
        set_clear_hex(0x6fb7ee);
        poly_opaque();
        draw_quad_xz(0, 0, 0, 90, 90, 0x3f8f4a);
        {
            const unsigned int cols[5] = {0x8fd0ff, 0x5ee08a, 0xffd27a, 0xc08cff, 0xffffff};
            for (int i = 0; i < 5; i++) {
                float y = 2.6f + i * 2.8f + sinf(g_t * 1.4f + i) * 0.12f;
                poly_trans(14, 1 + i);
                draw_cyl(0.0f, y, -12.0f, 8.8f, 0.25f, 12, cols[i], 1);
            }
            poly_opaque();
        }
        break;
    }
    case 4: { /* Dolci Acque */
        set_clear_hex(0xbfe3f2);
        poly_opaque();
        draw_quad_xz(0, 0, 0, 90, 90, 0xeaf6ff);
        draw_quad_xz(0, 0.08f, -4.0f, 14.0f, 10.0f, 0x1c7fa3);
        for (int i = 0; i < 5; i++) {
            draw_cone(-20.0f + i * 10.0f, 6.0f, -32.0f, 7.0f, 12.0f, 6, 0xc9d4dc);
        }
        poly_trans(24, 1);
        glPushMatrix();
        glTranslatef(-6.0f, 2.2f, -14.0f); rotY(10.0f); rotZ(6.0f);
        draw_box(0, 0, 0, 5.0f, 4.2f, 8.0f, 0xcfeaf7);
        glPopMatrix(1);
        glPushMatrix();
        glTranslatef(0.0f, 3.0f, -17.0f); rotY(18.0f);
        draw_box(0, 0, 0, 5.2f, 5.8f, 8.5f, 0x9bd0ea);
        glPopMatrix(1);
        glPushMatrix();
        glTranslatef(6.0f, 2.2f, -14.0f); rotY(-15.0f); rotZ(-5.0f);
        draw_box(0, 0, 0, 5.0f, 4.2f, 8.0f, 0xcfeaf7);
        glPopMatrix(1);
        poly_opaque();
        break;
    }
    case 5: { /* L'Universo che E' in Noi (Galassia M82) */
        set_clear_hex(0x03030c);
        poly_opaque();
        draw_quad_xz(0, 0, 0, 70, 70, 0x0b0b14);
        draw_stars(g_t);
        glPushMatrix();
        glTranslatef(0.0f, 7.0f, -18.0f);
        rotX(52.0f);
        rotY(g_t * 10.0f);
        for (int i = 0; i < NUM_GALAXY; i++) {
            draw_pt_tri(g_galaxy[i][0], g_galaxy[i][1], g_galaxy[i][2], 0.34f,
                        (i % 5 == 0) ? 0xffe9a0 : 0xbfd4ff);
        }
        glPopMatrix(1);
        draw_octa(0.0f, 7.0f, -18.0f, 1.3f, 1.3f, 1.3f, 0xffe9a0, 0);
        /* Telescopio sul treppiede */
        glPushMatrix();
        glTranslatef(2.4f, 2.3f, -3.0f);
        rotX(40.0f);
        draw_cyl(0, 0, 0, 0.38f, 2.4f, 8, 0xe8e8e8, 1);
        glPopMatrix(1);
        draw_box(2.0f, 1.0f, -3.0f, 0.12f, 2.0f, 0.12f, 0x555555);
        draw_box(2.8f, 1.0f, -3.0f, 0.12f, 2.0f, 0.12f, 0x555555);
        draw_box(2.4f, 1.0f, -2.5f, 0.12f, 2.0f, 0.12f, 0x555555);
        break;
    }
    case 6: { /* Il Nulla (Effetto Casimir) */
        set_clear_hex(0x10141c);
        poly_opaque();
        draw_quad_xz(0, 0, 0, 80, 80, 0x2a2d33);
        draw_box(-0.38f, 2.0f, -8.0f, 0.22f, 2.2f, 3.0f, 0xc2cbd4);
        draw_box( 0.38f, 2.0f, -8.0f, 0.22f, 2.2f, 3.0f, 0xc2cbd4);
        glPushMatrix();
        glTranslatef(-2.1f + sinf(g_t * 3.0f) * 0.12f, 2.0f, -8.0f);
        rotZ(-90.0f);
        draw_cone(0, 0, 0, 0.26f, 0.8f, 6, 0xff6a2b);
        glPopMatrix(1);
        glPushMatrix();
        glTranslatef(2.1f - sinf(g_t * 3.0f) * 0.12f, 2.0f, -8.0f);
        rotZ(90.0f);
        draw_cone(0, 0, 0, 0.26f, 0.8f, 6, 0xff6a2b);
        glPopMatrix(1);
        for (int i = 0; i < 24; i++) {
            float a = g_t * 2.0f + i * 1.1f;
            float px = sinf(a * 1.3f + i) * 2.7f;
            float py = 0.8f + fabsf(cosf(a + i * 0.7f)) * 2.4f;
            float pz = -8.0f + sinf(a * 0.9f + i * 2.0f) * 1.5f;
            draw_pt_tri(px, py, pz, 0.25f, 0x9fe0ff);
        }
        poly_trans(8, 1);
        draw_box(0.0f, 2.0f, -8.0f, 6.0f, 3.6f, 4.0f, 0x9fe0ff);
        poly_opaque();
        break;
    }
    case 7: { /* Correnti dello Spazio */
        set_clear_hex(0x0a0a18);
        poly_opaque();
        draw_quad_xz(0, 0, 0, 70, 70, 0x0d0d18);
        draw_stars(g_t);
        glPushMatrix();
        glTranslatef(0.0f, 5.0f, -12.0f);
        rotY(g_t * 18.0f);
        draw_sphere(0, 0, 0, 0.9f, 0.9f, 0.9f, 4, 6, 0x9aa0a8, 1);
        {
            const unsigned int cols[5] = {0xe8a040, 0xff6a2b, 0xd04a2f, 0xa050ff, 0x6fb7ff};
            for (int i = 0; i < 5; i++) {
                float r = 1.6f + i * 0.75f;
                poly_trans(9, 1 + i);
                draw_sphere(0, 0, 0, r, r, r, 4, 6, cols[i], 0);
            }
            poly_opaque();
        }
        glPopMatrix(1);
        for (int i = 0; i < NUM_STREAM; i++) {
            float x = fmodf(g_stream[i][0] + g_t * 6.0f + 25.0f, 50.0f) - 25.0f;
            draw_pt_tri(x, g_stream[i][1], g_stream[i][2], 0.30f, 0x88c0ff);
        }
        break;
    }
    case 8: { /* Profondita' Oceaniche (camino idrotermale) */
        set_clear_hex(0x03162a);
        poly_opaque();
        draw_quad_xz(0, 0, 0, 80, 80, 0x2a2f33);
        draw_frustum(0, 3.0f, -9.0f, 1.0f, 2.5f, 6.0f, 8, 0x35322e, 0);
        draw_cyl(0, 6.05f, -9.0f, 1.1f, 0.3f, 8, 0xff7a2a, 1);
        for (int i = 0; i < NUM_PLUME; i++) {
            float y = 6.0f + fmodf(g_plume[i][1] - 6.0f + g_t * 3.0f, 8.0f);
            draw_pt_tri(g_plume[i][0], y, g_plume[i][2], 0.32f, 0xffa060);
        }
        for (int i = 0; i < 12; i++) {
            float a = i * 0.523f;
            float r = 3.2f + (i % 3) * 0.55f;
            float h = 0.8f + (i % 4) * 0.3f;
            draw_cyl(cosf(a) * r, h * 0.5f, -9.0f + sinf(a) * r, 0.12f, h, 5, 0xd0201a, 0);
            draw_octa(cosf(a) * r, h + 0.12f, -9.0f + sinf(a) * r, 0.14f, 0.14f, 0.14f, 0xffffff, 0);
        }
        break;
    }
    case 9: { /* SETI */
        set_clear_hex(0x0b1030);
        poly_opaque();
        draw_quad_xz(0, 0, 0, 90, 90, 0x14301a);
        draw_stars(g_t);
        draw_octa(18.0f, 34.0f, -50.0f, 4.0f, 4.0f, 4.0f, 0xffe46b, 0);
        draw_frustum(0, 2.0f, -10.0f, 0.25f, 0.40f, 4.0f, 6, 0xcccccc, 0);
        glPushMatrix();
        glTranslatef(0.0f, 4.4f, -10.0f);
        rotX(-28.0f);
        draw_frustum(0, 0.0f, 0, 3.6f, 0.6f, 1.8f, 10, 0xf2f2f2, 0);
        glPopMatrix(1);
        for (int i = 0; i < 3; i++) {
            float k = fmodf(g_t * 0.5f + (float)i / 3.0f, 1.0f);
            poly_trans((int)(24.0f * (1.0f - k) + 2.0f), 1 + i);
            glPushMatrix();
            glTranslatef(0.0f, 7.5f + k * 9.0f, -10.0f);
            rotX(90.0f);
            draw_torus_xy(0, 0, 0, 1.0f + k * 7.0f, 0.14f, 14, 4, 0x6fd0ff);
            glPopMatrix(1);
        }
        poly_opaque();
        break;
    }
    case 10: { /* Definizione di Vita */
        set_clear_hex(0x102a26);
        poly_opaque();
        draw_quad_xz(0, 0, 0, 80, 80, 0x1d4a40);
        glPushMatrix();
        glTranslatef(-1.0f, 3.6f, -9.0f);
        rotY(sinf(g_t * 0.5f) * 24.0f);
        rotZ(g_t * 36.0f);
        draw_torus_xy(0, 0, 0, 3.0f, 0.26f, 12, 5, 0x3ddc84);
        for (int i = 0; i < 4; i++) {
            float a = i * PI * 0.5f;
            glPushMatrix();
            glTranslatef(cosf(a) * 3.0f, sinf(a) * 3.0f, 0.0f);
            rotZ(a * RAD2DEG);
            draw_cone(0, 0, 0, 0.45f, 1.0f, 5, 0xffc83d);
            glPopMatrix(1);
        }
        draw_octa(0, 0, 0, 0.55f, 0.55f, 0.55f, 0xffffff, 0);
        poly_trans(11, 1);
        draw_sphere(0, 0, 0, 1.4f, 1.4f, 1.4f, 4, 6, 0x8fffd0, 0);
        poly_opaque();
        glPopMatrix(1);

        /* Fiamma: sistema non vivente */
        draw_box(5.5f, 0.5f, -6.0f, 1.4f, 1.0f, 1.4f, 0x666666);
        draw_cyl(5.5f, 1.4f, -6.0f, 0.25f, 0.8f, 6, 0xf0f0f0, 1);
        draw_cone(5.5f, 2.1f, -6.0f, 0.24f, 0.65f + sinf(g_t * 14.0f) * 0.14f, 6, 0xff9a2a);
        break;
    }
    case 11: { /* La Coscienza (Io e Noi) */
        set_clear_hex(0x180f2e);
        poly_opaque();
        draw_quad_xz(0, 0, 0, 80, 80, 0x1a1a33);
        draw_stars(g_t);
        /* Figura "Io" */
        draw_cyl(0, 0.9f, -8.0f, 0.36f, 0.9f, 7, 0x6a5acd, 1);
        draw_octa(0, 1.65f, -8.0f, 0.30f, 0.30f, 0.30f, 0x8b7be8, 1);
        draw_box(0, 0.4f, -7.7f, 0.9f, 0.15f, 0.7f, 0x6a5acd);
        /* Anello "Noi" */
        glPushMatrix();
        glTranslatef(0.0f, 2.2f, -8.0f);
        rotY(g_t * 24.0f);
        for (int i = 0; i < 20; i++) {
            float a = (float)i * TWO_PI / 20.0f;
            draw_octa(cosf(a) * 4.5f, sinf(a * 2.0f) * 1.1f, sinf(a) * 4.5f,
                      0.26f, 0.26f, 0.26f, (i & 1) ? 0xffc83d : 0x6fd0ff, 0);
        }
        glPopMatrix(1);
        {
            float hs = 6.2f + sinf(g_t) * 0.35f;
            poly_trans(6, 1);
            draw_sphere(0, 2.0f, -8.0f, hs, hs, hs, 4, 8, 0xa090ff, 0);
            poly_opaque();
        }
        break;
    }
    }
}

/* -------------------- Rendering UI su schermo inferiore -------------------- */

static int g_row = 0;

static void add_btn(int y0, int y1, int id) {
    if (g_btn_count < 8) {
        g_btns[g_btn_count].y0 = y0;
        g_btns[g_btn_count].y1 = y1;
        g_btns[g_btn_count].id = id;
        g_btn_count++;
    }
}

static void print_wrapped(const char *prefix, const char *cont_indent, const char *txt, int max_col) {
    int p_len = (int)strlen(prefix);
    int c_len = (int)strlen(cont_indent);
    const char *p = txt;
    int first = 1;

    while (*p && g_row < 23) {
        int lim = max_col - (first ? p_len : c_len);
        if (lim < 4) lim = 4;

        int take = 0;
        int last_sp = -1;
        while (p[take] && p[take] != '\n' && take < lim) {
            if (p[take] == ' ') last_sp = take;
            take++;
        }
        int cut = take;
        if (p[take] && p[take] != '\n' && last_sp > 0) {
            cut = last_sp;
        }
        iprintf("%s%.*s\n", first ? prefix : cont_indent, cut, p);
        g_row++;
        first = 0;

        p += cut;
        while (*p == ' ') p++;
        if (*p == '\n') p++;
    }
}

static void draw_header(void) {
    iprintf("\x1b[33mTerra e Cielo\x1b[39m        * %2d / 12\n", g_done_count);
    iprintf("\x1b[36m-------------------------------\x1b[39m\n");
    g_row = 2;
}

static void draw_ui(void) {
    consoleClear();
    g_row = 0;
    g_btn_count = 0;

    if (g_mode == MODE_TITLE) {
        iprintf("\n");
        iprintf("\x1b[33m    === TERRA E CIELO ===\x1b[39m\n\n");
        iprintf("     di Pietro Tempesta,\n");
        iprintf("       Mirko Domina e\n");
        iprintf("      Federico Sorrenti\n\n");
        g_row = 7;

        int y0 = g_row;
        iprintf("   %s\x1b[33m[ Gioca ]\x1b[39m\n", (g_title_sel == 0) ? ">> " : "   ");
        add_btn(y0, y0 + 1, 0);
        g_row++;
        iprintf("\n"); g_row++;

        y0 = g_row;
        iprintf("   %s[ Come si gioca ]\n", (g_title_sel == 1) ? ">> " : "   ");
        add_btn(y0, y0 + 1, 1);
        g_row++;

        if (g_show_howto) {
            iprintf("\n"); g_row++;
            print_wrapped("", "", "Un bar ad Acitrezza, quattro autori, dodici capitoli. Visita i luoghi e rispondi ai quiz.", 31);
            iprintf("\n"); g_row++;
            iprintf("\x1b[36mSu/Giu\x1b[39m:cammina \x1b[36mSx/Dx\x1b[39m:gira\n");
            iprintf("\x1b[36mL/R\x1b[39m:guarda \x1b[36mA\x1b[39m:entra \x1b[36mTouch\x1b[39m:usa\n");
        } else {
            iprintf("\n\n\n\n\n   Usa Su/Giu + A o tocca.\n");
        }
    }
    else if (g_mode == MODE_INTRO || g_mode == MODE_WIN) {
        const DlgLine *arr = (g_mode == MODE_INTRO) ? INTRO_DLG : WIN_DLG;
        int total = (g_mode == MODE_INTRO) ? 4 : 2;
        const DlgLine *dl = &arr[g_dlg_idx];

        draw_header();
        iprintf("\n\x1b[%dm%s:\x1b[39m\n\n", dl->ansi_col, dl->speaker);
        g_row += 3;
        print_wrapped(" ", " ", dl->text, 31);
        iprintf("\n\n");
        g_row += 2;
        int y0 = g_row;
        iprintf("   \x1b[33m[ A / Tocca: %s ]\x1b[39m\n", (g_dlg_idx < total - 1) ? "Avanti" : "Ok");
        add_btn(y0, 23, 0);
        g_row++;
    }
    else if (g_mode == MODE_PLAY && g_cur < 0) {
        draw_header();
        iprintf("Bar di Acitrezza\n");
        g_row++;
        print_wrapped("", "", "Cammina verso i pilastri dorati davanti alle vetrate sui faraglioni.", 31);
        iprintf("\n"); g_row++;

        iprintf("Capitoli:\n"); g_row++;
        for (int i = 0; i < 12; i++) {
            iprintf("\x1b[%dm%s%2d\x1b[39m ", g_done[i] ? 32 : 33, g_done[i] ? "+" : ".", i + 1);
            if ((i % 6) == 5) { iprintf("\n"); g_row++; }
        }
        iprintf("\n"); g_row++;

        if (g_near >= 0) {
            int y0 = g_row;
            iprintf("\x1b[32m>> [A o Tocca] Entra:\x1b[39m\n");
            g_row++;
            {
                char buf[48];
                snprintf(buf, sizeof(buf), "%d. %s", g_near + 1, CHAPTER_TITLES[g_near]);
                print_wrapped("   ", "   ", buf, 31);
            }
            add_btn(y0, g_row - 1, 100 + g_near);
        } else {
            iprintf("\x1b[36mAvvicinati a un pilastro\x1b[39m\n");
            g_row += 2;
        }
        iprintf("\n\x1b[36mSu/Giu\x1b[39m:muovi \x1b[36mSx/Dx\x1b[39m:gira\n");
        iprintf("\x1b[36mL/R\x1b[39m:alza/abbassa \x1b[36mTouch\x1b[39m:guarda\n");
        iprintf("\x1b[36mSELECT\x1b[39m:Menu principale\n");
    }
    else if (g_mode == MODE_PLAY && g_cur >= 0) {
        int i = g_cur;
        draw_header();
        {
            char hdr[64];
            snprintf(hdr, sizeof(hdr), "Cap.%d - %s", i + 1, CHAPTER_TITLES[i]);
            iprintf("\x1b[33m");
            print_wrapped("", "", hdr, 31);
            iprintf("\x1b[39m");
        }
        print_wrapped("", "", QUIZ_Q[i], 31);
        iprintf("\n"); g_row++;

        if (!g_q_solved) {
            for (int k = 0; k < 4; k++) {
                int y0 = g_row;
                char pfx[6];
                pfx[0] = (g_q_sel == k) ? '>' : ' ';
                pfx[1] = (char)('A' + k);
                pfx[2] = ')';
                pfx[3] = ' ';
                pfx[4] = '\0';
                if (g_q_sel == k) iprintf("\x1b[33m");
                print_wrapped(pfx, "    ", QUIZ_OPTS[i][k], 31);
                if (g_q_sel == k) iprintf("\x1b[39m");
                add_btn(y0, g_row - 1, k);
            }
            if (g_q_wrong) {
                iprintf("\x1b[31mNon e' cosi'. Riprova!\x1b[39m\n");
                g_row++;
            }
            iprintf("\n\x1b[36mSu/Giu+A/Tocca\x1b[39m:risp \x1b[36mB\x1b[39m:bar\n");
            iprintf("\x1b[36mSx/Dx\x1b[39m:gira \x1b[36mL/R\x1b[39m:zoom\n");
        } else {
            iprintf("\x1b[32mGiusto! (%c)\x1b[39m\n", 'A' + QUIZ_ANS[i]);
            g_row++;
            print_wrapped("", "", QUIZ_EXPL[i], 31);
            iprintf("\n"); g_row++;
            int y0 = g_row;
            iprintf("  \x1b[33m[ A / Tocca: Torna al bar ]\x1b[39m\n");
            add_btn(y0, 23, 200);
        }
    }

    g_ui_dirty = 0;
}

/* -------------------- Flusso di gioco -------------------- */

static void enter_chapter(int idx) {
    g_cur = idx;
    g_px = 0.0f;
    g_pz = 8.0f;
    g_yaw = 0.0f;
    g_pit = 0.0f;
    g_bminx = -12.0f; g_bmaxx = 12.0f;
    g_bminz = -12.0f; g_bmaxz = 12.0f;
    g_q_sel = 0;
    g_q_solved = 0;
    g_q_wrong = 0;
    g_near = -1;
    g_prev_near = -1;
    g_ui_dirty = 1;
}

static void back_to_bar(void) {
    int prev = g_cur;
    g_cur = -1;
    g_bminx = -9.0f; g_bmaxx = 9.0f;
    g_bminz = -4.8f; g_bmaxz = 10.6f;
    g_px = -9.0f + ((prev >= 0) ? prev * 1.64f : 9.0f);
    g_pz = -1.0f;
    g_yaw = 0.0f;
    g_pit = 0.0f;
    g_near = -1;
    g_prev_near = -1;
    if (g_done_count >= 12) {
        g_mode = MODE_WIN;
        g_dlg_idx = 0;
    }
    g_ui_dirty = 1;
}

static void go_menu(void) {
    g_mode = MODE_TITLE;
    g_cur = -1;
    g_near = -1;
    g_prev_near = -1;
    g_done_count = 0;
    for (int i = 0; i < 12; i++) g_done[i] = 0;
    g_title_sel = 0;
    g_show_howto = 0;
    g_bminx = -9.0f; g_bmaxx = 9.0f;
    g_bminz = -4.8f; g_bmaxz = 10.6f;
    g_px = 0.0f; g_pz = 6.5f;
    g_yaw = 0.0f; g_pit = 0.04f;
    g_ui_dirty = 1;
}

static void start_game(void) {
    g_mode = MODE_INTRO;
    g_dlg_idx = 0;
    g_px = 0.0f; g_pz = 8.0f;
    g_yaw = 0.0f; g_pit = 0.0f;
    g_ui_dirty = 1;
}

static void answer_quiz(int k) {
    if (g_q_solved) {
        back_to_bar();
        return;
    }
    if (k == QUIZ_ANS[g_cur]) {
        g_q_solved = 1;
        g_q_wrong = 0;
        if (!g_done[g_cur]) {
            g_done[g_cur] = 1;
            g_done_count++;
        }
    } else {
        g_q_wrong = 1;
    }
    g_ui_dirty = 1;
}

static void update_input(void) {
    scanKeys();
    u32 kd = keysDown();
    u32 kh = keysHeld();
    touchPosition touch;
    int hit_btn = -1;

    if (kd & KEY_TOUCH) {
        touchRead(&touch);
        int ty = touch.py / 8;
        for (int i = 0; i < g_btn_count; i++) {
            if (ty >= g_btns[i].y0 && ty <= g_btns[i].y1) {
                hit_btn = g_btns[i].id;
                break;
            }
        }
        if (hit_btn < 0) {
            g_dragging = 1;
            g_last_tx = touch.px;
            g_last_ty = touch.py;
        }
    } else if (!(kh & KEY_TOUCH)) {
        g_dragging = 0;
    }

    if (g_dragging && (kh & KEY_TOUCH) && g_mode == MODE_PLAY) {
        touchRead(&touch);
        g_yaw -= (touch.px - g_last_tx) * 0.012f;
        g_pit = clampf(g_pit - (touch.py - g_last_ty) * 0.008f, -0.7f, 0.9f);
        g_last_tx = touch.px;
        g_last_ty = touch.py;
    }

    if (g_mode == MODE_TITLE) {
        if (kd & KEY_UP)   { g_title_sel = 0; g_ui_dirty = 1; }
        if (kd & KEY_DOWN) { g_title_sel = 1; g_ui_dirty = 1; }
        if (hit_btn == 0 || ((kd & (KEY_A | KEY_START)) && g_title_sel == 0)) {
            start_game();
        } else if (hit_btn == 1 || ((kd & (KEY_A | KEY_START)) && g_title_sel == 1)) {
            g_show_howto = !g_show_howto;
            g_title_sel = 1;
            g_ui_dirty = 1;
        }
    }
    else if (g_mode == MODE_INTRO) {
        if (hit_btn == 0 || (kd & (KEY_A | KEY_START))) {
            g_dlg_idx++;
            if (g_dlg_idx >= 4) {
                g_mode = MODE_PLAY;
                g_cur = -1;
            }
            g_ui_dirty = 1;
        }
    }
    else if (g_mode == MODE_WIN) {
        if (hit_btn == 0 || (kd & (KEY_A | KEY_START))) {
            g_dlg_idx++;
            if (g_dlg_idx >= 2) {
                go_menu();
            } else {
                g_ui_dirty = 1;
            }
        }
    }
    else if (g_mode == MODE_PLAY && g_cur < 0) {
        if (kd & KEY_SELECT) { go_menu(); return; }
        if (kh & KEY_LEFT)  g_yaw += 0.032f;
        if (kh & KEY_RIGHT) g_yaw -= 0.032f;
        if (kh & KEY_L)     g_pit = clampf(g_pit - 0.02f, -0.7f, 0.9f);
        if (kh & KEY_R)     g_pit = clampf(g_pit + 0.02f, -0.7f, 0.9f);

        float f = 0.0f;
        if (kh & KEY_UP)   f += 1.0f;
        if (kh & KEY_DOWN) f -= 1.0f;
        if (f != 0.0f) {
            g_px = clampf(g_px - sinf(g_yaw) * f * 0.11f, g_bminx, g_bmaxx);
            g_pz = clampf(g_pz - cosf(g_yaw) * f * 0.11f, g_bminz, g_bmaxz);
        }

        g_near = -1;
        if (g_pz < -0.5f) {
            for (int i = 0; i < 12; i++) {
                if (fabsf(g_px + 9.0f - i * 1.64f) < 0.9f && fabsf(g_pz + 3.5f) < 1.6f) {
                    g_near = i;
                    break;
                }
            }
        }
        if (g_near != g_prev_near) {
            g_prev_near = g_near;
            g_ui_dirty = 1;
        }
        if ((kd & KEY_A) && g_near >= 0) {
            enter_chapter(g_near);
        } else if (hit_btn >= 100 && hit_btn < 112) {
            enter_chapter(hit_btn - 100);
        }
    }
    else if (g_mode == MODE_PLAY && g_cur >= 0) {
        if (kd & KEY_B) { back_to_bar(); return; }
        if (kh & KEY_LEFT)  g_yaw += 0.028f;
        if (kh & KEY_RIGHT) g_yaw -= 0.028f;
        if (kh & KEY_L) {
            g_px = clampf(g_px - sinf(g_yaw) * 0.12f, g_bminx, g_bmaxx);
            g_pz = clampf(g_pz - cosf(g_yaw) * 0.12f, g_bminz, g_bmaxz);
        }
        if (kh & KEY_R) {
            g_px = clampf(g_px + sinf(g_yaw) * 0.12f, g_bminx, g_bmaxx);
            g_pz = clampf(g_pz + cosf(g_yaw) * 0.12f, g_bminz, g_bmaxz);
        }

        if (!g_q_solved) {
            if (kd & KEY_UP)   { g_q_sel = (g_q_sel + 3) & 3; g_ui_dirty = 1; }
            if (kd & KEY_DOWN) { g_q_sel = (g_q_sel + 1) & 3; g_ui_dirty = 1; }
            if (kd & KEY_A)    answer_quiz(g_q_sel);
            else if (hit_btn >= 0 && hit_btn < 4) {
                g_q_sel = hit_btn;
                answer_quiz(hit_btn);
            }
        } else {
            if ((kd & KEY_A) || hit_btn == 200) back_to_bar();
        }
    }
}

/* -------------------- Funzione principale -------------------- */

int main(void) {
    PrintConsole bottomScreen;

    /* Schermo superiore: motore 3D hardware */
    lcdMainOnTop();
    videoSetMode(MODE_0_3D);

    /* Schermo inferiore: console testo 4bpp + sfondo blu notte */
    videoSetModeSub(MODE_0_2D);
    vramSetBankC(VRAM_C_SUB_BG);
    consoleInit(&bottomScreen, 3, BgType_Text4bpp, BgSize_T_256x256, 31, 0, false, true);
    consoleSelect(&bottomScreen);
    BG_PALETTE_SUB[0] = RGB15(1, 4, 6);

    /* Inizializzazione OpenGL-like di libnds */
    glInit();
    glEnable(GL_ANTIALIAS);
    glEnable(GL_BLEND);
    glClearColor(19, 25, 29, 31);
    glClearPolyID(63);
    glClearDepth(0x7FFF);
    glViewport(0, 0, 255, 191);

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(65.0f, 256.0f / 192.0f, 0.35f, 220.0f);
    glMatrixMode(GL_MODELVIEW);

    init_scene_data();
    go_menu();

    while (pmMainLoop()) {
        g_t += 0.016f;
        if ((g_frame++ % 60) == 0) {
            time_t now = time(NULL);
            struct tm *ti = localtime(&now);
            if (ti) {
                g_hour = ti->tm_hour;
                g_min = ti->tm_min;
            }
        }

        update_input();

        if (g_mode == MODE_TITLE) {
            g_px = 0.0f;
            g_pz = 6.5f;
            g_yaw = g_t * 0.08f;
            g_pit = 0.04f;
        }

        /* Rendering 3D */
        glMatrixMode(GL_MODELVIEW);
        glLoadIdentity();
        rotX(-g_pit * RAD2DEG);
        rotY(-g_yaw * RAD2DEG);
        glTranslatef(-g_px, -1.6f, -g_pz);

        if (g_cur < 0) {
            draw_bar();
        } else {
            draw_location(g_cur);
        }

        if (g_ui_dirty) {
            draw_ui();
        }

        glFlush(0);
        swiWaitForVBlank();
    }

    return 0;
}
