/************************************************************************/
/*       Program  "night_city.c"                                        */
/*                                                                      */
/*       夜の街ウォークスルー                                           */
/*       OpenGL / GLUT による3Dインタラクティブ作品                     */
/*                                                                      */
/*       操作方法:                                                      */
/*         W / S    : 前進 / 後退                                       */
/*         A / D    : 左右移動                                           */
/*         ← →    : 視点の左右回転                                     */
/*         ↑ ↓    : 視点の上下回転                                     */
/*         ESC      : 終了                                               */
/*                                                                      */
/*       イベント:                                                       */
/*         Z= 10付近 : 白いボールが落ちてくる                            */
/*         Z=  0付近 : 女の人が登場、近づくとメッセージが出る            */
/*         Z=-15付近 : 画面がフラッシュする                              */
/*         Z=-22     : ゴール → スタートに戻る                          */
/*                                                                      */
/************************************************************************/
#include <stdlib.h>
#include <math.h>
#include <stdio.h>
#include "GL/glut.h"
#include <GL/gl.h>
#include <GL/glu.h>
#include <time.h>

#define KEY_ESC 27
#define PI      3.14159265358979323846

/* =========================================================
   グローバル変数
   ========================================================= */

   /* カメラ */
static float camX = 0.0f, camZ = 40.0f;
static float camY = 1.7f;
static float yaw = 180.0f;
static float pitch = 0.0f;
static float moveSpeed = 0.015f;
static float turnSpeed = 0.1f;

/* キー状態 */
static int keyW = 0, keyS = 0, keyA = 0, keyD = 0;
static int keyLeft = 0, keyRight = 0, keyUp = 0, keyDown = 0;

/* イベント管理 */
static float startZ = 40.0f;
static float GOAL_Z = -22.0f;
static int   stage = 0;       /* 0=通常 1=リンゴ 2=女の人 3=フラッシュ */

/* リンゴ */
static float appleX, appleY, appleZ;
static int   appleActive = 0;
static int   appleDone = 0;
static float appleTimer = 3.0f;

/* 女の人 */
static float womanZ = -10.0f;
static int   showMsg = 0;

/* フラッシュ */
static int   lightningOn = 0;
static float lightningTimer = 3.0f;

/* テクスチャID */
#define TEX_ROAD   1
#define TEX_WALL   2
#define TEX_WINDOW 3
#define TEX_SKY    4

/* =========================================================
   プロトタイプ宣言
   ========================================================= */
void display(void);
void myInit(char* progname);
void myReshape(int w, int h);
void myKbd(unsigned char key, int x, int y);
void myKbdUp(unsigned char key, int x, int y);
void mySpecial(int key, int x, int y);
void mySpecialUp(int key, int x, int y);
void myIdle(void);
void makeTextures(void);
void drawGround(void);
void drawSky(void);
void drawBuilding(float x, float z, float w, float d, float h);
void drawStreetLamp(float x, float z);
void drawApples(void);
void drawWoman(void);
void drawFlash(void);
void setupFog(void);
void setupMoonLight(void);
void setupLamps(void);

/* =========================================================
   テクスチャ生成
   ========================================================= */

   /* アスファルト */
static void makeRoadTex(void)
{
    int W = 64, H = 64, i, j;
    static unsigned char data[64][64][3];
    srand(42);
    for (i = 0; i < H; i++) for (j = 0; j < W; j++) {
        int v = 38 + rand() % 20;
        data[i][j][0] = data[i][j][1] = data[i][j][2] = v;
    }
    glBindTexture(GL_TEXTURE_2D, TEX_ROAD);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, W, H, 0, GL_RGB, GL_UNSIGNED_BYTE, data);
    glTexEnvf(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
}

/* コンクリート壁 */
static void makeWallTex(void)
{
    int W = 64, H = 64, i, j;
    static unsigned char data[64][64][3];
    srand(7);
    for (i = 0; i < H; i++) for (j = 0; j < W; j++) {
        int v = 55 + rand() % 25;
        if (i % 8 == 0 || (j % 16 == 0 && i % 8 > 3)) v = 35;
        data[i][j][0] = data[i][j][1] = v;
        data[i][j][2] = v + 5;
    }
    glBindTexture(GL_TEXTURE_2D, TEX_WALL);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, W, H, 0, GL_RGB, GL_UNSIGNED_BYTE, data);
    glTexEnvf(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
}

/* 窓 (点灯・消灯ランダム) */
static void makeWindowTex(void)
{
    int W = 32, H = 32, i, j;
    static unsigned char data[32][32][3];
    int cols = 4, rows = 4, cw = W / cols, ch = H / rows;
    srand(123);
    for (i = 0; i < H; i++) for (j = 0; j < W; j++) {
        int inner = (j % cw > 1 && j % cw < cw - 2 && i % ch>1 && i % ch < ch - 2);
        (void)cols; (void)rows;
        if (!inner) {
            data[i][j][0] = 30; data[i][j][1] = 30; data[i][j][2] = 35;
        }
        else {
            int lit = (rand() % 100 < 60);
            if (lit) {
                if (rand() % 2) { data[i][j][0] = 220; data[i][j][1] = 190; data[i][j][2] = 100; }
                else { data[i][j][0] = 160; data[i][j][1] = 200; data[i][j][2] = 230; }
            }
            else {
                data[i][j][0] = 8; data[i][j][1] = 8; data[i][j][2] = 15;
            }
        }
    }
    glBindTexture(GL_TEXTURE_2D, TEX_WINDOW);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, W, H, 0, GL_RGB, GL_UNSIGNED_BYTE, data);
    glTexEnvf(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_DECAL);
}

/* 夜空 + 星 */
static void makeSkyTex(void)
{
    int W = 128, H = 128, i, j;
    static unsigned char data[128][128][3];
    srand(999);
    for (i = 0; i < H; i++) for (j = 0; j < W; j++) {
        data[i][j][0] = 5; data[i][j][1] = 5; data[i][j][2] = 20;
    }
    {
        int n;
        for (n = 0; n < 200; n++) {
            int si = rand() % H, sj = rand() % W;
            int sv = 80 + rand() % 96;
            data[si][sj][0] = data[si][sj][1] = data[si][sj][2] = sv;
        }
    }
    glBindTexture(GL_TEXTURE_2D, TEX_SKY);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, W, H, 0, GL_RGB, GL_UNSIGNED_BYTE, data);
    glTexEnvf(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_DECAL);
}

void makeTextures(void)
{
    glGenTextures(4, (GLuint[]) { TEX_ROAD, TEX_WALL, TEX_WINDOW, TEX_SKY });
    makeRoadTex();
    makeWallTex();
    makeWindowTex();
    makeSkyTex();
}

/* =========================================================
   フォグ設定
   ========================================================= */
void setupFog(void)
{
    float fogColor[] = { 0.02f, 0.02f, 0.08f, 1.0f };
    glEnable(GL_FOG);
    glFogi(GL_FOG_MODE, GL_LINEAR);
    glFogfv(GL_FOG_COLOR, fogColor);
    glFogf(GL_FOG_START, 15.0f);
    glFogf(GL_FOG_END, 55.0f);
    glHint(GL_FOG_HINT, GL_NICEST);
}

/* =========================================================
   光源設定
   ========================================================= */

   /* 月光 */
void setupMoonLight(void)
{
    float pos[] = { -30.0f, 60.0f, -40.0f, 0.0f };
    float diff[] = { 0.10f, 0.12f, 0.20f, 1.0f };
    float spec[] = { 0.05f, 0.05f, 0.10f, 1.0f };
    float amb[] = { 0.04f, 0.04f, 0.08f, 1.0f };
    glEnable(GL_LIGHT0);
    glLightfv(GL_LIGHT0, GL_POSITION, pos);
    glLightfv(GL_LIGHT0, GL_DIFFUSE, diff);
    glLightfv(GL_LIGHT0, GL_SPECULAR, spec);
    glLightfv(GL_LIGHT0, GL_AMBIENT, amb);
}

/* 街灯スポットライト */
void setupLamps(void)
{
    float lamps[][2] = {
        {-4.0f,-5.0f},{4.0f,-5.0f}, {-4.0f,-15.0f},{4.0f,-15.0f},
        {-4.0f,-25.0f},{4.0f,-25.0f}, {-4.0f,5.0f},{4.0f,5.0f},
        {-4.0f,15.0f},{4.0f,15.0f}, {-4.0f,25.0f},{4.0f,25.0f},
    };
    int n = sizeof(lamps) / sizeof(lamps[0]);
    int i;
    for (i = 0; i < n && i < 7; i++) {
        GLenum lightID = GL_LIGHT1 + i;
        float pos[] = { lamps[i][0] + 1.2f, 5.0f, lamps[i][1], 1.0f };
        float dir[] = { 0.0f, -1.0f, 0.0f };
        float diff[] = { 1.0f, 0.95f, 0.7f, 1.0f };
        float spec[] = { 0.8f, 0.7f,  0.4f, 1.0f };
        float amb[] = { 0.0f, 0.0f,  0.0f, 1.0f };
        glEnable(lightID);
        glLightfv(lightID, GL_POSITION, pos);
        glLightfv(lightID, GL_SPOT_DIRECTION, dir);
        glLightf(lightID, GL_SPOT_CUTOFF, 35.0f);
        glLightf(lightID, GL_SPOT_EXPONENT, 5.0f);
        glLightfv(lightID, GL_DIFFUSE, diff);
        glLightfv(lightID, GL_SPECULAR, spec);
        glLightfv(lightID, GL_AMBIENT, amb);
        glLightf(lightID, GL_CONSTANT_ATTENUATION, 0.5f);
        glLightf(lightID, GL_LINEAR_ATTENUATION, 0.05f);
        glLightf(lightID, GL_QUADRATIC_ATTENUATION, 0.01f);
    }
}

/* =========================================================
   描画関数
   ========================================================= */

   /* 地面 */
void drawGround(void)
{
    float size = 80.0f, rep = 10.0f, z;
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, TEX_ROAD);
    glBegin(GL_QUADS);
    glTexCoord2f(0, 0);     glVertex3f(-size, 0, -size);
    glTexCoord2f(rep, 0);   glVertex3f(size, 0, -size);
    glTexCoord2f(rep, rep); glVertex3f(size, 0, size);
    glTexCoord2f(0, rep);   glVertex3f(-size, 0, size);
    glEnd();
    glDisable(GL_TEXTURE_2D);
    glColor3f(0.9f, 0.9f, 0.9f);
    for (z = -40.0f; z < 40.0f; z += 5.0f) {
        glBegin(GL_QUADS);
        glVertex3f(-0.15f, 0.01f, z);     glVertex3f(0.15f, 0.01f, z);
        glVertex3f(0.15f, 0.01f, z + 3.0f); glVertex3f(-0.15f, 0.01f, z + 3.0f);
        glEnd();
    }
}

/* 空 */
void drawSky(void)
{
    float R = 90.0f;
    int i, j, slices = 20, stacks = 10;
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, TEX_SKY);
    glDisable(GL_LIGHTING);
    glDisable(GL_FOG);
    glColor3f(1, 1, 1);
    for (i = 0; i < stacks; i++) {
        float phi0 = PI * i / stacks - PI / 2.0f;
        float phi1 = PI * (i + 1.0f) / stacks - PI / 2.0f;
        glBegin(GL_QUAD_STRIP);
        for (j = 0; j <= slices; j++) {
            float theta = 2.0f * PI * j / slices;
            float ct = cosf(theta), st = sinf(theta);
            float cp0 = cosf(phi0), sp0 = sinf(phi0);
            float cp1 = cosf(phi1), sp1 = sinf(phi1);
            glTexCoord2f((float)j / slices, (float)i / stacks);
            glVertex3f(R * cp0 * ct, R * sp0, R * cp0 * st);
            glTexCoord2f((float)j / slices, (float)(i + 1) / stacks);
            glVertex3f(R * cp1 * ct, R * sp1, R * cp1 * st);
        }
        glEnd();
    }
    glEnable(GL_FOG);
    glDisable(GL_TEXTURE_2D);
    glEnable(GL_LIGHTING);
}

/* 建物1棟 */
void drawBuilding(float x, float z, float w, float d, float h)
{
    float x0 = x - w / 2, x1 = x + w / 2, z0 = z - d / 2, z1 = z + d / 2, y0 = 0.0f, y1 = h;
    float repW = w * 0.6f, repD = d * 0.6f, repH = h * 0.4f, repWin = h * 0.25f;
    glEnable(GL_TEXTURE_2D);

    /* 正面 */
    glBindTexture(GL_TEXTURE_2D, TEX_WALL);
    glBegin(GL_QUADS);
    glTexCoord2f(0, 0); glVertex3f(x0, y0, z1); glTexCoord2f(repW, 0); glVertex3f(x1, y0, z1);
    glTexCoord2f(repW, repH); glVertex3f(x1, y1, z1); glTexCoord2f(0, repH); glVertex3f(x0, y1, z1);
    glEnd();
    glBindTexture(GL_TEXTURE_2D, TEX_WINDOW);
    glBegin(GL_QUADS);
    glTexCoord2f(0, 0); glVertex3f(x0 + 0.1f, y0 + 0.5f, z1 + 0.01f);
    glTexCoord2f(repW, 0); glVertex3f(x1 - 0.1f, y0 + 0.5f, z1 + 0.01f);
    glTexCoord2f(repW, repWin); glVertex3f(x1 - 0.1f, y1 - 0.3f, z1 + 0.01f);
    glTexCoord2f(0, repWin); glVertex3f(x0 + 0.1f, y1 - 0.3f, z1 + 0.01f);
    glEnd();

    /* 背面 */
    glBindTexture(GL_TEXTURE_2D, TEX_WALL);
    glBegin(GL_QUADS);
    glTexCoord2f(0, 0); glVertex3f(x1, y0, z0); glTexCoord2f(repW, 0); glVertex3f(x0, y0, z0);
    glTexCoord2f(repW, repH); glVertex3f(x0, y1, z0); glTexCoord2f(0, repH); glVertex3f(x1, y1, z0);
    glEnd();
    glBindTexture(GL_TEXTURE_2D, TEX_WINDOW);
    glBegin(GL_QUADS);
    glTexCoord2f(0, 0); glVertex3f(x1 - 0.1f, y0 + 0.5f, z0 - 0.01f);
    glTexCoord2f(repW, 0); glVertex3f(x0 + 0.1f, y0 + 0.5f, z0 - 0.01f);
    glTexCoord2f(repW, repWin); glVertex3f(x0 + 0.1f, y1 - 0.3f, z0 - 0.01f);
    glTexCoord2f(0, repWin); glVertex3f(x1 - 0.1f, y1 - 0.3f, z0 - 0.01f);
    glEnd();

    /* 右面 */
    glBindTexture(GL_TEXTURE_2D, TEX_WALL);
    glBegin(GL_QUADS);
    glTexCoord2f(0, 0); glVertex3f(x1, y0, z1); glTexCoord2f(repD, 0); glVertex3f(x1, y0, z0);
    glTexCoord2f(repD, repH); glVertex3f(x1, y1, z0); glTexCoord2f(0, repH); glVertex3f(x1, y1, z1);
    glEnd();
    glBindTexture(GL_TEXTURE_2D, TEX_WINDOW);
    glBegin(GL_QUADS);
    glTexCoord2f(0, 0); glVertex3f(x1 + 0.01f, y0 + 0.5f, z1 - 0.1f);
    glTexCoord2f(repD, 0); glVertex3f(x1 + 0.01f, y0 + 0.5f, z0 + 0.1f);
    glTexCoord2f(repD, repWin); glVertex3f(x1 + 0.01f, y1 - 0.3f, z0 + 0.1f);
    glTexCoord2f(0, repWin); glVertex3f(x1 + 0.01f, y1 - 0.3f, z1 - 0.1f);
    glEnd();

    /* 左面 */
    glBindTexture(GL_TEXTURE_2D, TEX_WALL);
    glBegin(GL_QUADS);
    glTexCoord2f(0, 0); glVertex3f(x0, y0, z0); glTexCoord2f(repD, 0); glVertex3f(x0, y0, z1);
    glTexCoord2f(repD, repH); glVertex3f(x0, y1, z1); glTexCoord2f(0, repH); glVertex3f(x0, y1, z0);
    glEnd();
    glBindTexture(GL_TEXTURE_2D, TEX_WINDOW);
    glBegin(GL_QUADS);
    glTexCoord2f(0, 0); glVertex3f(x0 - 0.01f, y0 + 0.5f, z0 + 0.1f);
    glTexCoord2f(repD, 0); glVertex3f(x0 - 0.01f, y0 + 0.5f, z1 - 0.1f);
    glTexCoord2f(repD, repWin); glVertex3f(x0 - 0.01f, y1 - 0.3f, z1 - 0.1f);
    glTexCoord2f(0, repWin); glVertex3f(x0 - 0.01f, y1 - 0.3f, z0 + 0.1f);
    glEnd();

    /* 屋上 */
    glBindTexture(GL_TEXTURE_2D, TEX_WALL);
    glBegin(GL_QUADS);
    glTexCoord2f(0, 0); glVertex3f(x0, y1, z0); glTexCoord2f(repW, 0); glVertex3f(x1, y1, z0);
    glTexCoord2f(repW, repD); glVertex3f(x1, y1, z1); glTexCoord2f(0, repD); glVertex3f(x0, y1, z1);
    glEnd();
    glDisable(GL_TEXTURE_2D);
}

/* 街灯 */
void drawStreetLamp(float x, float z)
{
    GLUquadric* q = gluNewQuadric();
    float poleH = 5.0f;
    glPushMatrix();
    glTranslatef(x, 0.0f, z); glRotatef(-90.0f, 1, 0, 0);
    glColor3f(0.3f, 0.3f, 0.32f);
    gluCylinder(q, 0.06, 0.06, poleH, 8, 1);
    glPopMatrix();
    glPushMatrix();
    glTranslatef(x, poleH, z); glRotatef(90.0f, 0, 1, 0); glRotatef(-90.0f, 1, 0, 0);
    glColor3f(0.3f, 0.3f, 0.32f);
    gluCylinder(q, 0.04, 0.04, 1.2f, 6, 1);
    glPopMatrix();
    glPushMatrix();
    glTranslatef(x + 1.2f, poleH, z);
    glColor3f(1.0f, 0.95f, 0.7f);
    glutSolidSphere(0.18, 10, 10);
    glPopMatrix();
    gluDeleteQuadric(q);
}

/* リンゴ */
void drawApples(void)
{
    if (!appleActive) return;
    glDisable(GL_LIGHTING); glDisable(GL_TEXTURE_2D); glDisable(GL_FOG);
    glPushMatrix();
    glTranslatef(appleX, appleY, appleZ);
    glColor3f(1.0f, 1.0f, 1.0f);
    glutSolidSphere(0.35f, 12, 12);
    glColor3f(0.3f, 0.15f, 0.0f);
    glBegin(GL_LINES); glVertex3f(0, 0.35f, 0); glVertex3f(0, 0.7f, 0); glEnd();
    glPopMatrix();
    glEnable(GL_FOG); glEnable(GL_LIGHTING);
}

/* 女の人 */
void drawWoman(void)
{
    static float hairAngle = 0.0f, skirtAngle = 0.0f;
    hairAngle += 0.5f; skirtAngle += 0.3f;

    glDisable(GL_LIGHTING); glDisable(GL_TEXTURE_2D); glDisable(GL_FOG);
    glPushMatrix();
    glTranslatef(1.5f, 0.0f, womanZ);

    /* 頭 */
    glColor3f(1.0f, 0.8f, 0.7f);
    glPushMatrix(); glTranslatef(0.0f, 1.75f, 0.0f); glutSolidSphere(0.22f, 12, 12); glPopMatrix();

    /* 目 */
    glColor3f(0.1f, 0.1f, 0.1f);  /* ← この行を追加 */
    glPushMatrix(); glTranslatef(-0.07f, 1.77f, 0.21f); glutSolidSphere(0.03f, 6, 6); glPopMatrix();
    glPushMatrix(); glTranslatef(0.07f, 1.77f, 0.21f); glutSolidSphere(0.03f, 6, 6); glPopMatrix();
    /* 口 */
    glColor3f(0.8f, 0.3f, 0.3f);  /* ← この行を追加 */
    glPushMatrix(); glTranslatef(0.0f, 1.68f, 0.21f); glutSolidSphere(0.025f, 6, 6); glPopMatrix();

    /* 髪 */
    glColor3f(0.15f, 0.1f, 0.1f);
    {
        int k, segs = 6;
        for (k = 0; k < segs; k++) {
            float a = PI + PI * k / (segs - 1);
            float bx = cosf(a) * 0.18f, bz = sinf(a) * 0.18f;
            float wv = sinf(hairAngle * PI / 180.0f + k * 0.4f) * 0.04f;
            glBegin(GL_QUADS);
            glVertex3f(bx - 0.03f, 1.88f, bz); glVertex3f(bx + 0.03f, 1.88f, bz);
            glVertex3f(bx + 0.02f + wv, 0.6f, bz + 0.05f); glVertex3f(bx - 0.02f + wv, 0.6f, bz + 0.05f);
            glEnd();
        }
    }

    /* 首 */
    glColor3f(1.0f, 0.8f, 0.7f);
    {
        GLUquadric* q = gluNewQuadric();
        glPushMatrix(); glTranslatef(0.0f, 1.53f, 0.0f); glRotatef(-90.0f, 1, 0, 0);
        gluCylinder(q, 0.07f, 0.07f, 0.2f, 8, 1); glPopMatrix(); gluDeleteQuadric(q);
    }

    /* 胴体 */
    glColor3f(0.6f, 0.08f, 0.08f);
    {
        GLUquadric* q = gluNewQuadric();
        glPushMatrix(); glTranslatef(0.0f, 0.85f, 0.0f); glRotatef(-90.0f, 1, 0, 0);
        gluCylinder(q, 0.16f, 0.13f, 0.65f, 10, 1); glPopMatrix(); gluDeleteQuadric(q);
    }

    /* 腕 */
    glColor3f(1.0f, 0.8f, 0.7f);
    {
        GLUquadric* q = gluNewQuadric(); int side;
        for (side = -1; side <= 1; side += 2) {
            glPushMatrix(); 
            glTranslatef(side * 0.30f, 0.7f, 0.0f);
            glRotatef(side * 15.0f, 0, 0, 1);   /* 横への広がりを小さく */
            glRotatef(-90.0f, 1, 0, 0);         /* 腕を下向きに */
            gluCylinder(q, 0.055f, 0.045f, 0.8f, 8, 1); glPopMatrix();
        } gluDeleteQuadric(q);
    }

    /* スカート */
    {
        int k, segs = 10; float sy = 0.82f, ey = 0.0f, topR = 0.14f, botR = 0.38f;
        for (k = 0; k < segs; k++) {
            float a0 = 2.0f * PI * k / segs, a1 = 2.0f * PI * (k + 1.0f) / segs;
            float w0 = sinf(skirtAngle * PI / 180.0f + a0 * 2.0f) * 0.06f;
            float w1 = sinf(skirtAngle * PI / 180.0f + a1 * 2.0f) * 0.06f;
            float t = (float)k / segs;
            glColor3f(0.55f + t * 0.05f, 0.06f, 0.06f);
            glBegin(GL_QUADS);
            glVertex3f(cosf(a0) * topR, sy, sinf(a0) * topR);
            glVertex3f(cosf(a1) * topR, sy, sinf(a1) * topR);
            glVertex3f(cosf(a1) * (botR + w1), ey, sinf(a1) * (botR + w1));
            glVertex3f(cosf(a0) * (botR + w0), ey, sinf(a0) * (botR + w0));
            glEnd();
        }
    }

    /* 足 */
    glColor3f(1.0f, 0.8f, 0.7f);
    {
        GLUquadric* q = gluNewQuadric(); int side;
        for (side = -1; side <= 1; side += 2) {
            glPushMatrix(); glTranslatef(side * 0.08f, 0.0f, 0.0f); glRotatef(-90.0f, 1, 0, 0);
            gluCylinder(q, 0.055f, 0.045f, 0.75f, 8, 1); glPopMatrix();
        } gluDeleteQuadric(q);
    }

    glPopMatrix();
    glEnable(GL_FOG); glEnable(GL_LIGHTING);
}

/* 画面フラッシュ */
void drawFlash(void)
{
    int w, h;
    if (!lightningOn) return;
    w = glutGet(GLUT_WINDOW_WIDTH);
    h = glutGet(GLUT_WINDOW_HEIGHT);
    glDisable(GL_LIGHTING); glDisable(GL_DEPTH_TEST); glDisable(GL_FOG);
    glMatrixMode(GL_PROJECTION);
    glPushMatrix(); glLoadIdentity(); gluOrtho2D(0, w, 0, h);
    glMatrixMode(GL_MODELVIEW);
    glPushMatrix(); glLoadIdentity();
    glColor4f(1.0f, 1.0f, 1.0f, 0.6f);
    glBegin(GL_QUADS);
    glVertex2i(0, 0); glVertex2i(w, 0); glVertex2i(w, h); glVertex2i(0, h);
    glEnd();
    glPopMatrix();
    glMatrixMode(GL_PROJECTION); glPopMatrix();
    glMatrixMode(GL_MODELVIEW);
    glEnable(GL_DEPTH_TEST); glEnable(GL_FOG); glEnable(GL_LIGHTING);
}

/* =========================================================
   display コールバック
   ========================================================= */
void display(void)
{
    float buildings[][5] = {
        {-9.0f,-8.0f,4.0f,4.0f,14.0f},{-15.0f,-6.0f,5.0f,4.0f,10.0f},
        {-9.0f,-18.0f,3.5f,5.0f,18.0f},{-14.0f,-22.0f,4.0f,4.0f,8.0f},
        {-21.0f,-10.0f,6.0f,5.0f,12.0f},{-21.0f,-24.0f,5.0f,5.0f,16.0f},
        {9.0f,-8.0f,4.0f,4.0f,12.0f},{15.0f,-6.0f,5.0f,4.0f,16.0f},
        {9.0f,-18.0f,3.5f,5.0f,10.0f},{14.0f,-22.0f,4.0f,4.0f,20.0f},
        {21.0f,-10.0f,6.0f,5.0f,9.0f},{21.0f,-24.0f,5.0f,5.0f,14.0f},
        {-9.0f,8.0f,4.0f,4.0f,11.0f},{-15.0f,6.0f,5.0f,4.0f,17.0f},
        {-9.0f,18.0f,3.5f,5.0f,13.0f},{9.0f,8.0f,4.0f,4.0f,15.0f},
        {15.0f,6.0f,5.0f,4.0f,8.0f},{9.0f,18.0f,3.5f,5.0f,19.0f},
        {-21.0f,12.0f,6.0f,5.0f,10.0f},{21.0f,12.0f,6.0f,5.0f,13.0f},
        {-21.0f,25.0f,5.0f,5.0f,18.0f},{21.0f,25.0f,5.0f,5.0f,11.0f},
    };
    float lamps[][2] = {
        {-4.0f,-5.0f},{4.0f,-5.0f},{-4.0f,-15.0f},{4.0f,-15.0f},
        {-4.0f,-25.0f},{4.0f,-25.0f},{-4.0f,5.0f},{4.0f,5.0f},
        {-4.0f,15.0f},{4.0f,15.0f},{-4.0f,25.0f},{4.0f,25.0f},
    };
    int nb = sizeof(buildings) / sizeof(buildings[0]);
    int nl = sizeof(lamps) / sizeof(lamps[0]);
    float rad, dx, dz;
    int i;

    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glLoadIdentity();

    /* カメラ */
    rad = (float)(yaw * PI / 180.0);
    {
        float prad = (float)(pitch * PI / 180.0), cp = cosf(prad);
        dx = sinf(rad) * cp; dz = cosf(rad) * cp;
        gluLookAt(camX, camY, camZ, camX + dx, camY + sinf(prad), camZ + dz, 0.0, 1.0, 0.0);
    }

    setupMoonLight();
    setupLamps();

    /* 空 */
    glDisable(GL_LIGHTING); glDisable(GL_DEPTH_TEST);
    drawSky();

    /* シーン */
    glEnable(GL_DEPTH_TEST); glEnable(GL_LIGHTING); glEnable(GL_NORMALIZE);
    {
        float md[] = { 0.8f,0.8f,0.8f,1.0f }, ms[] = { 0.3f,0.3f,0.3f,1.0f }, ma[] = { 0.1f,0.1f,0.15f,1.0f };
        glMaterialfv(GL_FRONT_AND_BACK, GL_DIFFUSE, md);
        glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, ms);
        glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT, ma);
        glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, 32.0f);
    }

    drawGround();
    for (i = 0; i < nb; i++)
        drawBuilding(buildings[i][0], buildings[i][1], buildings[i][2], buildings[i][3], buildings[i][4]);
    glDisable(GL_LIGHTING);
    for (i = 0; i < nl; i++) drawStreetLamp(lamps[i][0], lamps[i][1]);
    glEnable(GL_LIGHTING);

    /* イベント */
    if (stage >= 1) drawApples();
    if (stage >= 2) drawWoman();
    if (stage >= 3) drawFlash();

    /* メッセージ */
    if (showMsg) {
        int w = glutGet(GLUT_WINDOW_WIDTH), h = glutGet(GLUT_WINDOW_HEIGHT);
        const char* msg = "こんばんは";
        glDisable(GL_LIGHTING); glDisable(GL_DEPTH_TEST);
        glMatrixMode(GL_PROJECTION); glPushMatrix(); glLoadIdentity(); gluOrtho2D(0, w, 0, h);
        glMatrixMode(GL_MODELVIEW); glPushMatrix(); glLoadIdentity();
        glColor3f(1.0f, 1.0f, 1.0f);
        glRasterPos2i(w / 2 - 60, h / 2);
        while (*msg) glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18, *msg++);
        glPopMatrix(); glMatrixMode(GL_PROJECTION); glPopMatrix(); glMatrixMode(GL_MODELVIEW);
        glEnable(GL_DEPTH_TEST); glEnable(GL_LIGHTING);
    }

    glutSwapBuffers();
}

/* =========================================================
   myIdle コールバック
   ========================================================= */
void myIdle(void)
{
    float rad = (float)(yaw * PI / 180.0);
    float dx = sinf(rad), dz = cosf(rad), sx = dz, sz = -dx;

    if (keyLeft)  yaw += turnSpeed;
    if (keyRight) yaw -= turnSpeed;
    if (keyUp) { pitch += turnSpeed; if (pitch > 89.0f) pitch = 89.0f; }
    if (keyDown) { pitch -= turnSpeed; if (pitch < -89.0f) pitch = -89.0f; }
    if (keyW) { camX += dx * moveSpeed; camZ += dz * moveSpeed; }
    if (keyS) { camX -= dx * moveSpeed; camZ -= dz * moveSpeed; }
    if (keyA) { camX += sx * moveSpeed; camZ += sz * moveSpeed; }
    if (keyD) { camX -= sx * moveSpeed; camZ -= sz * moveSpeed; }

    /* ステージ更新 */
    if (camZ < -15.0f) stage = 3;
    else if (camZ < 0.0f) stage = 2;
    else if (camZ < 10.0f) stage = 1;
    else                 stage = 0;

    /* ゴール */
    if (camZ < GOAL_Z) {
        camX = 0.0f; camZ = startZ; yaw = 180.0f; pitch = 0.0f;
        stage = 0; lightningOn = 0; lightningTimer = 3.0f;
        showMsg = 0; appleDone = 0;
    }

    /* リンゴ */
    if (stage >= 1 && !appleDone) {
        appleTimer -= 0.016f;
        if (!appleActive && appleTimer <= 0.0f) {
            float r2 = (float)(yaw * PI / 180.0);
            appleX = camX + sinf(r2) * 3.0f; appleY = 12.0f; appleZ = camZ + cosf(r2) * 3.0f;
            appleActive = 1; appleDone = 1;
        }
    }
    if (appleActive) { appleY -= 0.1f; if (appleY < 0.0f) appleActive = 0; }

    /* 女の人メッセージ */
    if (stage >= 2) {
        float dzw = camZ - womanZ;
        showMsg = (dzw > -5.0f && dzw < 5.0f) ? 1 : 0;
    }
    else { showMsg = 0; }

    /* フラッシュ */
    lightningOn = (stage >= 3) ? 1 : 0;

    glutPostRedisplay();
}

/* =========================================================
   キーボード
   ========================================================= */
void myKbd(unsigned char key, int x, int y)
{
    switch (key) {
    case KEY_ESC: exit(0); break;
    case 'w': case 'W': keyW = 1; break;
    case 's': case 'S': keyS = 1; break;
    case 'a': case 'A': keyA = 1; break;
    case 'd': case 'D': keyD = 1; break;
    }
}

void myKbdUp(unsigned char key, int x, int y)
{
    switch (key) {
    case 'w': case 'W': keyW = 0; break;
    case 's': case 'S': keyS = 0; break;
    case 'a': case 'A': keyA = 0; break;
    case 'd': case 'D': keyD = 0; break;
    }
}

void mySpecial(int key, int x, int y)
{
    if (key == GLUT_KEY_LEFT)  keyLeft = 1;
    if (key == GLUT_KEY_RIGHT) keyRight = 1;
    if (key == GLUT_KEY_UP)    keyUp = 1;
    if (key == GLUT_KEY_DOWN)  keyDown = 1;
}

void mySpecialUp(int key, int x, int y)
{
    if (key == GLUT_KEY_LEFT)  keyLeft = 0;
    if (key == GLUT_KEY_RIGHT) keyRight = 0;
    if (key == GLUT_KEY_UP)    keyUp = 0;
    if (key == GLUT_KEY_DOWN)  keyDown = 0;
}

/* =========================================================
   Reshape
   ========================================================= */
void myReshape(int w, int h)
{
    if (h == 0) h = 1;
    glViewport(0, 0, w, h);
    glMatrixMode(GL_PROJECTION); glLoadIdentity();
    gluPerspective(60.0, (double)w / (double)h, 0.1, 200.0);
    glMatrixMode(GL_MODELVIEW);
}

/* =========================================================
   初期化
   ========================================================= */
void myInit(char* progname)
{
    glutInitWindowPosition(100, 100);
    glutInitWindowSize(800, 600);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGBA | GLUT_DEPTH);
    glutCreateWindow(progname);
    glClearColor(0.02f, 0.02f, 0.08f, 1.0f);
    glShadeModel(GL_SMOOTH);
    makeTextures();
    setupFog();
    appleActive = 0; appleTimer = 3.0f;
    srand((unsigned)time(NULL));
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
}

/* =========================================================
   main
   ========================================================= */
void main(int argc, char** argv)
{
    glutInit(&argc, argv);
    myInit("夜の街ウォークスルー");
    glutReshapeFunc(myReshape);
    glutDisplayFunc(display);
    glutIdleFunc(myIdle);
    glutKeyboardFunc(myKbd);
    glutKeyboardUpFunc(myKbdUp);
    glutSpecialFunc(mySpecial);
    glutSpecialUpFunc(mySpecialUp);
    glutMainLoop();
}