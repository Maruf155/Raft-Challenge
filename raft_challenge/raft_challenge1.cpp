/*
 =====================================================================
   RAFT CHALLENGE  -  3D Single Player River Game
   C++ + OpenGL + GLUT + GLU  (Code::Blocks)
 =====================================================================
   Ekta raft, ekta character, nodi diye finish line e jete hobe.
   Kata (spike), choto gol kata (spiky ball) ar pathor e lagle raft
   er durability kombe. Durability 0 hole GAME OVER.

   CONTROL (shudhu 4 ta key):
     Character sensu (folding fan) diye batas kore, raft ulto dike jay:
     W = pichon dik e batas  -> raft SOMNE jay
     S = samne dik e batas   -> raft PECHONE jay
     A = dan dik e batas     -> raft BAM e jay
     D = bam dik e batas     -> raft DAN e jay
     (ekshathe onek key chaple direction + ghurani control kora jay)
     P / ESC = Pause,  ENTER / SPACE = Start / Restart,  mouse click o cholbe

   Compile (Code::Blocks):
     Settings > Compiler > Linker settings > Link libraries e dao:
        freeglut  opengl32  glu32
     Jodi tomar setup e freeglut na thake, GLUT version: glut32 glu32 opengl32
 =====================================================================
*/
#include <GL/glut.h>
#include <GL/glu.h>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cctype>
#include <vector>
#include <string>
#include <algorithm>
using namespace std;

const float PI_ = 3.14159265f;
const float LEN = 500.0f;     // nodir lomba (finish line)
const float RR  = 1.5f;       // raft er radius
int winW = 1280, winH = 720;

// ---------------------------------------------------------------- nodir shape
float cxf(float d) { float k = d / 40.0f; if (k > 1) k = 1;
    return (14 * sin(d * .018f) + 7 * sin(d * .045f + 1) - 5.89f) * k; }       // nodir kendro (x)
float cdf(float d) { return cxf(d + .5f) - cxf(d - .5f); }                       // nodir dhal
float wdf(float d) { float s = sin(d * .035f); if (s < 0) s = 0;                 // nodir ordho-choura
    float v = 8.5f - 3.4f * s * s + max(0.0f, (40 - d) / 10.0f); return min(9.0f, v); }

unsigned seedv = 7;
float rnd() { seedv = seedv * 1103515245u + 12345u; return ((seedv >> 8) & 0xFFFF) / 65536.0f; }

// ---------------------------------------------------------------- game data
struct Obs  { float x, z, r; int type; float sc, rot; };   // 0 rock, 1 bank spike, 2 spiky ball
struct Tree { float x, y, z, s; };
struct Part { float x, y, z, vx, vy, vz, life; };
vector<Obs> obs; vector<Tree> trees;
float BD[16][3];                                            // spiky ball er kata direction
const int NP = 320; Part parts[NP]; int pidx = 0;

enum State { MENU, PLAY, PAUSE, OVER, WIN };
State st = MENU;
bool kW = false, kA = false, kS = false, kD = false;
float px, pz, vx, vz, yaw, om, dur, tm, icd, shake, pf;     // raft state
float gT = 0, bestT = -1;
float fanAmt[4] = {0, 0, 0, 0};                              // W,A,S,D er sensu koto khola
float camx = 0, camy = 5.2f, camz = 6.5f, lkx = 0, lky = .8f, lkz = -11;
GLUquadric* quad;
int btnX, btnY, btnW, btnH; int btnAct = 0;                  // overlay button

// ---------------------------------------------------------------- world build
void buildWorld() {
    for (int i = 0; i < 16; i++) { float x = rnd() - .5f, y = rnd() - .5f, z = rnd() - .5f, l = sqrt(x*x + y*y + z*z) + 1e-4f;
        BD[i][0] = x / l; BD[i][1] = y / l; BD[i][2] = z / l; }
    for (int i = 0; i < 110; i++) {                          // gach
        float d = rnd() * (LEN + 50), s = rnd() < .5f ? -1.0f : 1.0f, o = wdf(d) + 5 + rnd() * 18;
        Tree t; t.x = cxf(d) + s * o; t.y = 2.4f + (o - 4) * .292f; t.z = -d; t.s = .8f + rnd() * .9f; trees.push_back(t);
    }
    for (float d = 30; d < LEN - 8; d += 3.6f)               // nodir dhare kata (spike)
        for (int s = -1; s <= 1; s += 2) if (rnd() < .55f) {
            Obs o; o.x = cxf(d) + s * (wdf(d) - .6f); o.z = -d; o.r = .45f; o.type = 1; o.sc = .8f + rnd() * .6f; o.rot = 0; obs.push_back(o); }
    for (float d = 48; d < LEN - 25; d += 11 + rnd() * 6) {  // pathor ar choto gol kata
        float w = wdf(d);
        if (rnd() < .6f) { float r = 1 + rnd() * .6f; Obs o; o.x = cxf(d) + (rnd() * 2 - 1) * (w - 3.4f); o.z = -d; o.r = r * .95f; o.type = 0; o.sc = r; o.rot = rnd() * 360; obs.push_back(o); }
        else for (int n = 0; n < 2; n++) { Obs o; o.x = cxf(d) + (rnd() * 2 - 1) * (w - 3.6f); o.z = -d - n * 3; o.r = .7f; o.type = 2; o.sc = 1; o.rot = rnd() * 360; obs.push_back(o); }
    }
}

// ---------------------------------------------------------------- reset / state
void reset() { px = 0; pz = -3; vx = 0; vz = -3; yaw = 0; om = 0; dur = 100; tm = 0; icd = 0; shake = 0; pf = 0;
    for (int i = 0; i < NP; i++) parts[i].life = 0; }
void startGame() { reset(); st = PLAY; }
void togglePause() { if (st == PLAY) st = PAUSE; else if (st == PAUSE) st = PLAY; }

void emit(float x, float y, float z, float vx_, float vy_, float vz_, float l) {
    Part& p = parts[pidx++ % NP]; p.x = x; p.y = y; p.z = z; p.vx = vx_; p.vy = vy_; p.vz = vz_; p.life = l; }
float rf() { return rand() / (float)RAND_MAX - .5f; }

void endGame(bool win) {
    st = win ? WIN : OVER;
    if (win && (bestT < 0 || tm < bestT)) bestT = tm;
}
void hitRaft(float nx, float nz, float vn, float mult) {      // collision damage
    if (icd > 0) return;
    float dmg = min(30.0f, (2 + vn * 3.2f) * mult);            // choto dhakka = kom, joror dhakka = beshi
    dur -= dmg; icd = .35f; shake = min(1.0f, .25f + dmg / 25);
    for (int i = 0; i < 14; i++) emit(px - nx * 1.3f, .4f, pz - nz * 1.3f, rf() * 5, 2 + rand() % 3, rf() * 5, .7f);
    if (dur <= 0) { dur = 0; endGame(false); }
}
void pushOut(float ox, float oz, float r, float mult) {       // circle collision
    float dx = px - ox, dz = pz - oz, dd = sqrt(dx * dx + dz * dz);
    if (dd >= RR + r || dd < 1e-4f) return;
    float nx = dx / dd, nz = dz / dd; px = ox + nx * (RR + r); pz = oz + nz * (RR + r);
    float vn = vx * nx + vz * nz;
    if (vn < 0) { vx -= 1.6f * vn * nx; vz -= 1.6f * vn * nz; hitRaft(nx, nz, -vn, mult); }
}

// ---------------------------------------------------------------- physics step
void step(float dt) {
    if (st != PLAY) return;
    tm += dt; icd -= dt; shake = max(0.0f, shake - dt * 2.5f); pf -= dt;
    const float A = 8; float d = -pz;
    bool any = kW || kA || kS || kD;
    if (kW) { vz -= A * dt; if (pf <= 0) for (int i = 0; i < 3; i++) emit(px, 1.0f, pz + 1.9f, rf(), .3f + rand() % 2 * .5f, 4 + rf(), .45f); }
    if (kS) { vz += A * dt; if (pf <= 0) for (int i = 0; i < 3; i++) emit(px, 1.0f, pz - 1.9f, rf(), .3f + rand() % 2 * .5f, -4 + rf(), .45f); }
    if (kA) { vx -= A * dt; om += 2.2f * dt; if (pf <= 0) for (int i = 0; i < 3; i++) emit(px + 1.9f, 1.0f, pz, 4 + rf(), .3f + rand() % 2 * .5f, rf(), .45f); }
    if (kD) { vx += A * dt; om -= 2.2f * dt; if (pf <= 0) for (int i = 0; i < 3; i++) emit(px - 1.9f, 1.0f, pz, -4 + rf(), .3f + rand() % 2 * .5f, rf(), .45f); }
    if (any && pf <= 0) pf = .12f;

    // river current + drag (ghorshon) -> dhire dhire speed kome
    float sp = 2.6f + min(2.5f, d / 150) + (9 - wdf(d)) * .35f, c1 = cdf(d), n = sqrt(c1 * c1 + 1);
    vx += (sp * c1 / n - vx) * 1.1f * dt; vz += (-sp / n - vz) * 1.1f * dt;
    om -= om * 1.2f * dt; yaw += om * dt; px += vx * dt; pz += vz * dt;

    // bank wall
    float e = px - cxf(-pz), lim = wdf(-pz) - RR;
    if (fabs(e) > lim) { float s = e > 0 ? 1.0f : -1.0f; px = cxf(-pz) + s * lim;
        if (vx * s > 0) { float im = vx * s; vx = -vx * .35f; vz *= .97f; hitRaft(-s, 0, im, .8f); } }
    for (size_t i = 0; i < obs.size(); i++) if (fabs(obs[i].z - pz) < 4) pushOut(obs[i].x, obs[i].z, obs[i].r, obs[i].type >= 1 ? (obs[i].type == 1 ? 1.5f : 1.5f) : 1.1f);
    if (-pz >= LEN) endGame(true);
}

// ---------------------------------------------------------------- 3D drawing
void box(float w, float h, float d, float r, float g, float b, float x, float y, float z) {
    glPushMatrix(); glTranslatef(x, y, z); glScalef(w, h, d); glColor3f(r, g, b); glutSolidCube(1); glPopMatrix(); }

void drawWorld(float pd) {
    int i0 = max(0, (int)((pd - 25) / 2)), i1 = min((int)((LEN + 60) / 2), (int)((pd + 140) / 2));
    glNormal3f(0, 1, 0);
    for (int i = i0; i < i1; i++) {                          // pani (animated dheu)
        float d0 = i * 2.0f, d1 = d0 + 2; glBegin(GL_QUAD_STRIP);
        for (int k = 0; k <= 8; k++) for (int e = 0; e < 2; e++) {
            float d = e ? d1 : d0, c = cxf(d), w = wdf(d) + .3f, x = c - w + 2 * w * k / 8.0f;
            float s = sin(d * .9f - gT * 3 + x * 1.3f) * .5f + .5f;
            glColor3f(.08f + .12f * s, .5f + .2f * s, .85f + .1f * s); glVertex3f(x, 0, -d); }
        glEnd();
    }
    static const float off[4] = {30, 4, .4f, -.2f}, hh[4] = {10, 2.4f, 1, -.3f};
    static const float cc[4][3] = {{.18f,.48f,.16f},{.34f,.69f,.23f},{.47f,.8f,.3f},{.54f,.42f,.29f}};
    for (int side = -1; side <= 1; side += 2)               // dui pasher bank
        for (int i = i0; i < i1; i++) {
            float d0 = i * 2.0f, d1 = d0 + 2; glBegin(GL_QUAD_STRIP);
            for (int k = 0; k < 4; k++) for (int e = 0; e < 2; e++) {
                float d = e ? d1 : d0; glColor3fv(cc[k]); glVertex3f(cxf(d) + side * (wdf(d) + off[k]), hh[k], -d); }
            glEnd();
        }
}
void drawFinish() {
    float c = cxf(LEN), w = wdf(LEN);
    for (int s = -1; s <= 1; s += 2) { glPushMatrix(); glTranslatef(c + s * w, 0, -LEN); glRotatef(-90, 1, 0, 0); glColor3f(.42f, .27f, .13f); gluCylinder(quad, .35, .35, 8, 8, 1); glPopMatrix(); }
    glDisable(GL_LIGHTING); glBegin(GL_QUADS);
    for (int i = 0; i < 16; i++) for (int j = 0; j < 4; j++) {
        if ((i + j) % 2) glColor3f(1, 1, 1); else glColor3f(.07f, .07f, .07f);
        float x0 = c - w + 2 * w * i / 16.0f, x1 = c - w + 2 * w * (i + 1) / 16.0f, y0 = 5.6f + j * .65f;
        glVertex3f(x0, y0, -LEN); glVertex3f(x1, y0, -LEN); glVertex3f(x1, y0 + .65f, -LEN); glVertex3f(x0, y0 + .65f, -LEN); }
    glEnd(); glEnable(GL_LIGHTING);
}
void drawObstacles(float pd) {
    for (size_t i = 0; i < obs.size(); i++) {
        const Obs& o = obs[i]; float dd = -o.z - pd; if (dd < -15 || dd > 140) continue;
        glPushMatrix(); glTranslatef(o.x, 0, o.z);
        if (o.type == 0) {                                   // pathor
            glTranslatef(0, o.sc * .2f, 0); glRotatef(o.rot, 0, 1, 0); glScalef(o.sc * .58f, o.sc * .46f, o.sc * .58f);
            glColor3f(.55f, .57f, .62f); glutSolidDodecahedron();
        } else if (o.type == 1) {                            // nodir dharer kata
            glRotatef(-90, 1, 0, 0); glColor3f(.62f, .65f, .7f); glutSolidCone(.5, 1.9 * o.sc, 6, 1);
        } else {                                             // choto gol kata
            glTranslatef(0, .5f, 0); glRotatef(o.rot, 0, 1, 0);
            glColor3f(.23f, .24f, .28f); glutSolidSphere(.45, 12, 10);
            for (int k = 0; k < 16; k++) {
                glPushMatrix(); glRotatef(acos(BD[k][2]) * 180 / PI_, -BD[k][1], BD[k][0], 0);
                glTranslatef(0, 0, .42f); glColor3f(.85f, .15f, .15f); glutSolidCone(.14, .55, 5, 1); glPopMatrix(); }
        }
        glPopMatrix();
    }
    for (size_t i = 0; i < trees.size(); i++) {              // gach
        const Tree& t = trees[i]; float dd = -t.z - pd; if (dd < -15 || dd > 140) continue;
        glPushMatrix(); glTranslatef(t.x, t.y, t.z); glScalef(t.s, t.s, t.s);
        glColor3f(.42f, .27f, .13f); glPushMatrix(); glRotatef(-90, 1, 0, 0); gluCylinder(quad, .3, .25, 1.2, 6, 1); glPopMatrix();
        glColor3f(.12f, .48f, .22f);
        glPushMatrix(); glTranslatef(0, 1, 0); glRotatef(-90, 1, 0, 0); glutSolidCone(1.6, 4, 8, 1); glPopMatrix();
        glPushMatrix(); glTranslatef(0, 2.8f, 0); glRotatef(-90, 1, 0, 0); glutSolidCone(1.1, 3, 8, 1); glPopMatrix();
        glPopMatrix();
    }
}
// ---------------------------------------------------------------- sensu (folding fan) + haat
void limb(float x1, float y1, float z1, float x2, float y2, float z2, float r) {          // duto point er majhe cylinder
    float dx = x2 - x1, dy = y2 - y1, dz = z2 - z1, l = sqrt(dx * dx + dy * dy + dz * dz); if (l < 1e-4f) return;
    glPushMatrix(); glTranslatef(x1, y1, z1);
    if (fabs(dx) + fabs(dy) < 1e-4f) glRotatef(dz < 0 ? 180.0f : 0.0f, 1, 0, 0);
    else glRotatef(acos(dz / l) * 180 / PI_, -dy, dx, 0);
    gluCylinder(quad, r, r, l, 8, 1); glPopMatrix(); }
void drawFan(float amt, float phase) {                    // local +z = batas er dik; handle origin e
    float spread = 12 + 68 * amt;                          // amt koma = bondho, beshi = khola
    glPushMatrix();
    glRotatef(-22, 1, 0, 0);
    glRotatef(38 * sin(gT * 20 + phase) * amt, 0, 1, 0);   // sensu nara (swish swish)
    box(.06f, .32f, .06f, .45f, .28f, .12f, 0, -.16f, 0);  // handle
    glDisable(GL_LIGHTING);
    const int P = 8; const float R = .85f;
    for (int i = 0; i < P; i++) {
        float a0 = (-spread + 2 * spread * i / P) * PI_ / 180, a1 = (-spread + 2 * spread * (i + 1) / P) * PI_ / 180;
        if (i % 2) glColor3f(.9f, .15f, .2f); else glColor3f(1, .95f, .85f);
        glBegin(GL_TRIANGLES); glVertex3f(0, 0, 0); glVertex3f(R * sin(a0), R * cos(a0), 0); glVertex3f(R * sin(a1), R * cos(a1), 0); glEnd();
    }
    glColor3f(.3f, .15f, .05f); glBegin(GL_LINES);          // sensu er sholaka (rib)
    for (int i = 0; i <= P; i++) { float a = (-spread + 2 * spread * i / P) * PI_ / 180; glVertex3f(0, 0, 0); glVertex3f(R * sin(a), R * cos(a), 0); }
    glEnd(); glEnable(GL_LIGHTING);
    glPopMatrix();
}
void drawRaft() {
    glPushMatrix();
    glTranslatef(px, .12f + .07f * sin(gT * 2.6f), pz);
    glRotatef(-vx * .7f, 0, 0, 1); glRotatef(vz * .35f, 1, 0, 0); glRotatef(yaw * 180 / PI_, 0, 1, 0);
    glPushMatrix(); glTranslatef(0, .3f, 0); glRotatef(90, 1, 0, 0); glColor3f(.91f, .45f, .11f); glutSolidTorus(.38, 1.45, 12, 36); glPopMatrix();
    for (int k = 0; k < 4; k++) { glPushMatrix(); glRotatef(k * 90 + 17, 0, 1, 0); glTranslatef(1.45f, .3f, 0); glScalef(1, 1, 1.9f);
        glColor3f(1, 1, 1); glutSolidSphere(.41, 10, 8); glPopMatrix(); }
    glPushMatrix(); glTranslatef(0, .2f, 0); glRotatef(-90, 1, 0, 0); glColor3f(.69f, .48f, .27f);
    gluCylinder(quad, 1.3, 1.3, .25, 28, 1); glTranslatef(0, 0, .25f); gluDisk(quad, 0, 1.3, 28, 1); glPopMatrix();
    for (int k = -1; k <= 1; k++) box(2.4f, .03f, .05f, .45f, .3f, .15f, 0, .46f, k * .6f);
    // character (ekjon matro)
    glPushMatrix(); glTranslatef(0, .45f, 0); glRotatef(-yaw * 180 / PI_, 0, 1, 0);   // character sobsomoy samne mukh kore thake
    box(.22f, .5f, .25f, .1f, .1f, .13f, -.17f, .75f, 0); box(.22f, .5f, .25f, .1f, .1f, .13f, .17f, .75f, 0);
    box(.26f, .14f, .4f, 1, 1, 1, -.17f, .5f, -.05f);   box(.26f, .14f, .4f, 1, 1, 1, .17f, .5f, -.05f);
    box(.62f, .62f, .38f, .14f, .14f, .17f, 0, 1.3f, 0);
    box(.17f, .55f, .2f, .14f, .14f, .17f, -.4f, 1.28f, 0); box(.17f, .55f, .2f, .14f, .14f, .17f, .4f, 1.28f, 0);
    glColor3f(.95f, .75f, .6f); glPushMatrix(); glTranslatef(0, 1.9f, 0); glutSolidSphere(.4, 16, 12); glPopMatrix();
    glColor3f(.16f, .09f, .06f); glPushMatrix(); glTranslatef(0, 1.97f, .06f); glScalef(1, .95f, .95f); glutSolidSphere(.44, 16, 12); glPopMatrix();
    // sensu diye batas: je dik e batas, oi dik e haat barano + sensu nara; raft ulto dike jay
    static const float DX[4] = {0, 1, 0, -1}, DZ[4] = {1, 0, -1, 0};
    for (int s = -1; s <= 1; s += 2) box(.07f, .3f, .07f, .8f, .1f, .15f, s * .42f, .95f, .1f);   // bondho sensu
    for (int i = 0; i < 4; i++) if (fanAmt[i] > .02f) {
        float a = fanAmt[i], sx = (DX[i] != 0) ? (DX[i] > 0 ? .4f : -.4f) : (DZ[i] > 0 ? .4f : -.4f);
        float hx = sx * (1 - a) + (DX[i] * 1.05f + (DX[i] == 0 ? sx * .5f : 0)) * a, hy = .95f + .3f * a, hz = .1f * (1 - a) + DZ[i] * 1.05f * a;
        glColor3f(.14f, .14f, .17f); limb(sx, 1.28f, 0, hx, hy, hz, .09f);
        glColor3f(.95f, .75f, .6f); glPushMatrix(); glTranslatef(hx, hy, hz); glutSolidSphere(.1, 8, 6);
        glRotatef(atan2(DX[i], DZ[i]) * 180 / PI_, 0, 1, 0); drawFan(a, i * 1.7f); glPopMatrix();
    }
    glPopMatrix(); glPopMatrix();
}
void drawParticles() {
    glDisable(GL_LIGHTING); glPointSize(6); glColor3f(1, 1, 1); glBegin(GL_POINTS);
    for (int i = 0; i < NP; i++) if (parts[i].life > 0) glVertex3f(parts[i].x, parts[i].y, parts[i].z);
    glEnd(); glEnable(GL_LIGHTING);
}

// ---------------------------------------------------------------- 2D HUD
void text(float x, float y, const string& s, void* f = GLUT_BITMAP_HELVETICA_18) {
    glRasterPos2f(x, y); for (size_t i = 0; i < s.size(); i++) glutBitmapCharacter(f, s[i]); }
void textC(float cx, float y, const string& s, void* f = GLUT_BITMAP_HELVETICA_18) {
    text(cx - glutBitmapLength(f, (const unsigned char*)s.c_str()) / 2.0f, y, s, f); }
void rect(float x, float y, float w, float h) { glBegin(GL_QUADS); glVertex2f(x, y); glVertex2f(x + w, y); glVertex2f(x + w, y + h); glVertex2f(x, y + h); glEnd(); }
void star(float cx, float cy, float R, bool on) {
    glBegin(GL_TRIANGLE_FAN); if (on) glColor3f(1, .85f, .1f); else glColor3f(.4f, .4f, .4f); glVertex2f(cx, cy);
    for (int i = 0; i <= 10; i++) { float a = PI_ / 2 + i * PI_ / 5, r = (i % 2 == 0) ? R : R * .4f; glVertex2f(cx + r * cos(a), cy + r * sin(a)); }
    glEnd(); }
void heart(float cx, float cy, float s) {
    glColor3f(.92f, .1f, .15f); glBegin(GL_POLYGON);
    for (int i = 0; i < 40; i++) { float t = i * 2 * PI_ / 40;
        glVertex2f(cx + s * 16 * pow(sin(t), 3), cy + s * (13 * cos(t) - 5 * cos(2 * t) - 2 * cos(3 * t) - cos(4 * t))); }
    glEnd(); }
string fmt(float s) { char b[16]; sprintf(b, "%02d:%02d", (int)s / 60, (int)s % 60); return b; }
void button(float cx, float cy, const char* label, int act) {
    btnW = 240; btnH = 56; btnX = (int)(cx - btnW / 2); btnY = (int)cy; btnAct = act;
    glColor3f(.72f, .42f, 0); rect(btnX, btnY - 5, btnW, btnH); glColor3f(1, .69f, .18f); rect(btnX, btnY, btnW, btnH);
    glColor3f(.23f, .14f, 0); textC(cx, cy + 20, label, GLUT_BITMAP_TIMES_ROMAN_24); }
void panel(float w, float h) { float x = winW / 2.0f - w / 2, y = winH / 2.0f - h / 2;
    glColor4f(.07f, .12f, .25f, .88f); rect(x, y, w, h); glColor3f(1, 1, 1); glBegin(GL_LINE_LOOP);
    glVertex2f(x, y); glVertex2f(x + w, y); glVertex2f(x + w, y + h); glVertex2f(x, y + h); glEnd(); }

void drawHUD() {
    glMatrixMode(GL_PROJECTION); glPushMatrix(); glLoadIdentity(); gluOrtho2D(0, winW, 0, winH);
    glMatrixMode(GL_MODELVIEW); glPushMatrix(); glLoadIdentity();
    glDisable(GL_DEPTH_TEST); glDisable(GL_LIGHTING); glDisable(GL_FOG); glEnable(GL_BLEND);
    float cx = winW / 2.0f, top = (float)winH;
    if (st != MENU) {
        glColor4f(.1f, .15f, .3f, .85f); rect(20, top - 70, 170, 50);                       // timer
        glColor3f(1, 1, 1); text(40, top - 54, fmt(tm), GLUT_BITMAP_TIMES_ROMAN_24);
        float pr = min(1.0f, -pz / LEN);                                                    // distance progress
        glColor4f(.1f, .15f, .3f, .85f); rect(cx - 250, top - 62, 500, 32);
        glColor3f(.3f, .8f, .2f); rect(cx - 247, top - 59, 494 * pr, 26);
        char b[16]; sprintf(b, "%d%%", (int)(pr * 100)); glColor3f(1, 1, 1); textC(cx, top - 54, b);
        text(cx + 205, top - 54, "FINISH", GLUT_BITMAP_HELVETICA_12);
        heart(winW - 330, top - 45, 1.0f);                                                  // durability
        glColor4f(.1f, .15f, .3f, .85f); rect(winW - 300, top - 58, 280, 28);
        glColor3f(1 - dur / 100, .25f + dur / 100 * .6f, .15f); rect(winW - 297, top - 55, 274 * dur / 100, 22);
        glColor3f(1, 1, 1); text(winW - 300, top - 78, "Raft Durability", GLUT_BITMAP_HELVETICA_12);
        glColor4f(.1f, .15f, .3f, .8f); rect(20, top - 190, 170, 105);                       // key hints
        glColor3f(1, 1, 1); text(32, top - 108, "W - Forward"); text(32, top - 132, "S - Backward");
        text(32, top - 156, "A - Left"); text(32, top - 180, "D - Right");
        glColor4f(.1f, .15f, .3f, .9f); rect(20, 20, 56, 56); glColor3f(1, 1, 1); rect(36, 32, 8, 32); rect(52, 32, 8, 32);   // pause btn
    }
    btnAct = 0;
    if (st == MENU) { panel(560, 330);
        glColor3f(1, .69f, .18f); textC(cx, winH / 2.0f + 100, "RAFT CHALLENGE", GLUT_BITMAP_TIMES_ROMAN_24);
        glColor3f(1, 1, 1); textC(cx, winH / 2.0f + 60, "Ekta raft, ekta character. Finish line e pouchao!");
        textC(cx, winH / 2.0f + 30, "W A S D diye fuu dao. Kata, pathor, gol kata ar nodir dhar e lagle raft bhangbe.");
        textC(cx, winH / 2.0f, "ENTER / SPACE = Start     P = Pause", GLUT_BITMAP_HELVETICA_12);
        button(cx, winH / 2.0f - 90, "Start Game", 1); }
    if (st == PAUSE) { panel(400, 230); glColor3f(1, .69f, .18f); textC(cx, winH / 2.0f + 50, "PAUSED", GLUT_BITMAP_TIMES_ROMAN_24); button(cx, winH / 2.0f - 50, "Resume", 2); }
    if (st == OVER) { panel(520, 300); glColor3f(1, .3f, .25f); textC(cx, winH / 2.0f + 90, "GAME OVER", GLUT_BITMAP_TIMES_ROMAN_24);
        glColor3f(1, 1, 1); char b[96]; sprintf(b, "Raft bhenge gelo %d%% poth e.   Time %s", (int)(min(1.0f, -pz / LEN) * 100), fmt(tm).c_str());
        textC(cx, winH / 2.0f + 40, b); button(cx, winH / 2.0f - 70, "Restart", 1); }
    if (st == WIN) { panel(520, 340); glColor3f(1, .85f, .2f); textC(cx, winH / 2.0f + 110, "FINISH!", GLUT_BITMAP_TIMES_ROMAN_24);
        int ns = dur > 66 ? 3 : dur > 33 ? 2 : 1; for (int i = 0; i < 3; i++) star(cx - 50 + i * 50, winH / 2.0f + 65, 20, i < ns);
        glColor3f(1, 1, 1); char b[96]; sprintf(b, "Time %s    Raft %d%%    Best %s", fmt(tm).c_str(), (int)dur, fmt(bestT).c_str());
        textC(cx, winH / 2.0f + 10, b); button(cx, winH / 2.0f - 90, "Play Again", 1); }
    glDisable(GL_BLEND); glEnable(GL_DEPTH_TEST); glEnable(GL_LIGHTING); glEnable(GL_FOG);
    glMatrixMode(GL_PROJECTION); glPopMatrix(); glMatrixMode(GL_MODELVIEW); glPopMatrix();
}

// ---------------------------------------------------------------- display
void display() {
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glMatrixMode(GL_MODELVIEW); glLoadIdentity();
    float sx = shake > 0 ? rf() * shake : 0, sy = shake > 0 ? rf() * shake : 0;
    gluLookAt(camx + sx, camy + sy, camz, lkx, lky, lkz, 0, 1, 0);
    GLfloat lp[] = {.4f, 1, .3f, 0}; glLightfv(GL_LIGHT0, GL_POSITION, lp);
    float pd = -pz;
    drawWorld(pd); drawObstacles(pd); if (pd > LEN - 150) drawFinish();
    drawRaft(); drawParticles(); drawHUD();
    glutSwapBuffers();
}
void reshape(int w, int h) {
    winW = w; winH = h ? h : 1; glViewport(0, 0, winW, winH);
    glMatrixMode(GL_PROJECTION); glLoadIdentity(); gluPerspective(60, winW / (double)winH, .1, 300); glMatrixMode(GL_MODELVIEW);
}

// ---------------------------------------------------------------- timer (animation loop)
int lastMs = 0; float acc = 0;
void timer(int) {
    int now = glutGet(GLUT_ELAPSED_TIME); float fd = min(.05f, (now - lastMs) / 1000.0f); lastMs = now;
    gT += fd; acc += fd;
    bool ks[4] = {kW, kA, kS, kD};                                                            // sensu khola/bondho animation
    for (int i = 0; i < 4; i++) fanAmt[i] += (((ks[i] && st == PLAY) ? 1.0f : 0.0f) - fanAmt[i]) * min(1.0f, fd * 14);
    while (acc >= 1 / 60.0f) { step(1 / 60.0f); acc -= 1 / 60.0f; }
    if (st == MENU) { px = sin(gT * .3f) * 2; pz = -3; yaw = gT * .2f; vx = vz = 0; }
    if (st == PLAY && sqrt(vx * vx + vz * vz) > 2 && rand() % 10 < 9) emit(px + rf() * 2, .2f, pz + 1.6f, rf() * 2, 1 + rand() % 2, 2 + rand() % 3, .6f);
    for (int i = 0; i < NP; i++) if (parts[i].life > 0) {
        Part& p = parts[i]; p.life -= fd; p.x += p.vx * fd; p.y += p.vy * fd; p.z += p.vz * fd; p.vy -= 6 * fd; if (p.y < .05f) p.life = 0; }
    float k = 1 - exp(-4 * fd), k2 = 1 - exp(-5 * fd);                                        // smooth camera
    camx += (px * .92f - camx) * k; camy += (5.2f - camy) * k; camz += (pz + 9.5f - camz) * k;
    lkx += (px - lkx) * k2; lky += (.8f - lky) * k2; lkz += (pz - 8 - lkz) * k2;
    glutPostRedisplay(); glutTimerFunc(16, timer, 0);
}

// ---------------------------------------------------------------- input
void keyboard(unsigned char k, int, int) {
    k = (unsigned char)tolower(k);
    if (k == 'w') kW = true; if (k == 'a') kA = true; if (k == 's') kS = true; if (k == 'd') kD = true;
    if (k == 'p') togglePause();
    if (k == 27) { if (st == PLAY || st == PAUSE) togglePause(); else exit(0); }
    if (k == 13 || k == ' ') { if (st == MENU || st == OVER || st == WIN) startGame(); else if (st == PAUSE) togglePause(); }
}
void keyboardUp(unsigned char k, int, int) {
    k = (unsigned char)tolower(k);
    if (k == 'w') kW = false; if (k == 'a') kA = false; if (k == 's') kS = false; if (k == 'd') kD = false;
}
void mouse(int b, int s, int mx, int my) {
    if (b != GLUT_LEFT_BUTTON || s != GLUT_DOWN) return;
    int y = winH - my;
    if (btnAct && mx >= btnX && mx <= btnX + btnW && y >= btnY && y <= btnY + btnH) { if (btnAct == 1) startGame(); else togglePause(); return; }
    if (st == PLAY && mx >= 20 && mx <= 76 && y >= 20 && y <= 76) togglePause();
}

// ---------------------------------------------------------------- init / main
void init() {
    glClearColor(.56f, .83f, 1, 1);
    glEnable(GL_DEPTH_TEST); glEnable(GL_LIGHTING); glEnable(GL_LIGHT0); glEnable(GL_NORMALIZE);
    glEnable(GL_COLOR_MATERIAL); glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);
    GLfloat amb[] = {.5f, .5f, .5f, 1}, dif[] = {.85f, .85f, .8f, 1};
    glLightfv(GL_LIGHT0, GL_AMBIENT, amb); glLightfv(GL_LIGHT0, GL_DIFFUSE, dif);
    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glEnable(GL_FOG); GLfloat fc[] = {.56f, .83f, 1, 1}; glFogfv(GL_FOG_COLOR, fc);
    glFogi(GL_FOG_MODE, GL_LINEAR); glFogf(GL_FOG_START, 35); glFogf(GL_FOG_END, 150);
    quad = gluNewQuadric();
    buildWorld(); reset(); st = MENU;
}
int main(int argc, char** argv) {
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH);
    glutInitWindowSize(winW, winH); glutInitWindowPosition(60, 30);
    glutCreateWindow("Raft Challenge - OpenGL C++");
    init();
    glutDisplayFunc(display); glutReshapeFunc(reshape);
    glutKeyboardFunc(keyboard); glutKeyboardUpFunc(keyboardUp); glutMouseFunc(mouse);
    glutIgnoreKeyRepeat(1);
    lastMs = glutGet(GLUT_ELAPSED_TIME); glutTimerFunc(16, timer, 0);
    glutMainLoop();
    return 0;
}
