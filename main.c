#include <pspkernel.h>
#include <pspdisplay.h>
#include <pspgu.h>
#include <pspgum.h>
#include <pspctrl.h>
#include <math.h>

PSP_MODULE_INFO("LAST DAY - PSP Survival 3D", 0, 1, 0);
PSP_MAIN_THREAD_ATTR(THREAD_ATTR_USER | THREAD_ATTR_VFPU);

#define W 480
#define H 272
#define STRIDE 512
#define LIST_BYTES (256 * 1024)

static unsigned int __attribute__((aligned(16))) list[LIST_BYTES];

typedef struct {
    unsigned int color;
    float x, y, z;
} Vertex;

typedef struct {
    unsigned int color;
    float x, y;
} Vertex2D;

static void cube(float x, float y, float z, float sx, float sy, float sz,
                 unsigned int color)
{
    Vertex v[36] __attribute__((aligned(16))) = {
        {color,-1,-1, 1},{color, 1,-1, 1},{color, 1, 1, 1},
        {color,-1,-1, 1},{color, 1, 1, 1},{color,-1, 1, 1},
        {color, 1,-1,-1},{color,-1,-1,-1},{color,-1, 1,-1},
        {color, 1,-1,-1},{color,-1, 1,-1},{color, 1, 1,-1},
        {color,-1,-1,-1},{color,-1,-1, 1},{color,-1, 1, 1},
        {color,-1,-1,-1},{color,-1, 1, 1},{color,-1, 1,-1},
        {color, 1,-1, 1},{color, 1,-1,-1},{color, 1, 1,-1},
        {color, 1,-1, 1},{color, 1, 1,-1},{color, 1, 1, 1},
        {color,-1, 1, 1},{color, 1, 1, 1},{color, 1, 1,-1},
        {color,-1, 1, 1},{color, 1, 1,-1},{color,-1, 1,-1},
        {color,-1,-1,-1},{color, 1,-1,-1},{color, 1,-1, 1},
        {color,-1,-1,-1},{color, 1,-1, 1},{color,-1,-1, 1}
    };
    ScePspFVector3 p = {x,y,z};
    ScePspFVector3 s = {sx,sy,sz};
    sceGumMatrixMode(GU_MODEL);
    sceGumPushMatrix();
    sceGumLoadIdentity();
    sceGumTranslate(&p);
    sceGumScale(&s);
    sceGumDrawArray(GU_TRIANGLES,
        GU_COLOR_8888 | GU_VERTEX_32BITF | GU_TRANSFORM_3D,
        36, 0, v);
    sceGumPopMatrix();
}

static void quad2d(float x1, float y1, float x2, float y2, unsigned int color)
{
    Vertex2D q[2] __attribute__((aligned(16))) = {
        {color,x1,y1}, {color,x2,y2}
    };
    sceGuDrawArray(GU_SPRITES,
        GU_COLOR_8888 | GU_VERTEX_32BITF | GU_TRANSFORM_2D,
        2, 0, q);
}

static void bar(float x, float y, float width, float value,
                unsigned int color)
{
    quad2d(x, y, x + width, y + 7, 0xff202020);
    if (value < 0.0f) value = 0.0f;
    if (value > 100.0f) value = 100.0f;
    quad2d(x + 1, y + 1, x + 1 + (width - 2) * value / 100.0f,
           y + 6, color);
}

static float clampf(float v, float lo, float hi)
{
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}

int main(void)
{
    float px = 0.0f, pz = 0.0f;
    float zx = 8.0f, zz = -7.0f;
    float health = 100.0f, food = 100.0f, water = 100.0f;
    float day = 0.0f;
    int frame = 0, damage_wait = 0;
    int supply_a = 1, supply_b = 1;
    SceCtrlData pad;
    ScePspFVector3 cam, target, up = {0.0f,1.0f,0.0f};

    sceCtrlSetSamplingCycle(0);
    sceCtrlSetSamplingMode(PSP_CTRL_MODE_ANALOG);

    sceGuInit();
    sceGuStart(GU_DIRECT, list);
    sceGuDrawBuffer(GU_PSM_8888, (void *)0, STRIDE);
    sceGuDispBuffer(W, H, (void *)(STRIDE * H * 4), STRIDE);
    sceGuDepthBuffer((void *)(STRIDE * H * 8), STRIDE);
    sceGuOffset(2048 - W/2, 2048 - H/2);
    sceGuViewport(2048, 2048, W, H);
    sceGuDepthRange(65535, 0);
    sceGuScissor(0, 0, W, H);
    sceGuEnable(GU_SCISSOR_TEST);
    sceGuEnable(GU_DEPTH_TEST);
    sceGuDepthFunc(GU_GEQUAL);
    sceGuFrontFace(GU_CW);
    sceGuEnable(GU_CULL_FACE);
    sceGuShadeModel(GU_SMOOTH);
    sceGuDisable(GU_TEXTURE_2D);
    sceGuClearColor(0xff879c9c);
    sceGuClearDepth(0);
    sceGuFinish();
    sceGuSync(0,0);
    sceDisplayWaitVblankStart();
    sceGuDisplay(GU_TRUE);

    while (1) {
        float dx = 0.0f, dz = 0.0f;
        float dist, step;
        sceCtrlReadBufferPositive(&pad, 1);

        if (pad.Buttons & PSP_CTRL_START) break;

        if (pad.Buttons & PSP_CTRL_LEFT) dx -= 1.0f;
        if (pad.Buttons & PSP_CTRL_RIGHT) dx += 1.0f;
        if (pad.Buttons & PSP_CTRL_UP) dz -= 1.0f;
        if (pad.Buttons & PSP_CTRL_DOWN) dz += 1.0f;
        if (pad.Lx < 105) dx -= (105.0f-pad.Lx)/105.0f;
        if (pad.Lx > 150) dx += (pad.Lx-150.0f)/105.0f;
        if (pad.Ly < 105) dz -= (105.0f-pad.Ly)/105.0f;
        if (pad.Ly > 150) dz += (pad.Ly-150.0f)/105.0f;

        px = clampf(px + dx * 0.10f, -18.0f, 18.0f);
        pz = clampf(pz + dz * 0.10f, -18.0f, 18.0f);

        /* The infected slowly follows the survivor. */
        dist = sqrtf((px-zx)*(px-zx) + (pz-zz)*(pz-zz));
        if (dist > 0.001f) {
            step = (dist > 1.4f) ? 0.035f : 0.0f;
            zx += ((px-zx)/dist) * step;
            zz += ((pz-zz)/dist) * step;
        }

        if (dist < 1.25f && damage_wait <= 0) {
            health -= 7.0f;
            damage_wait = 45;
        }
        if (damage_wait > 0) damage_wait--;

        /* Survival needs gradually decrease. */
        if ((frame % 90) == 0) food -= 0.7f;
        if ((frame % 75) == 0) water -= 0.8f;
        if (food <= 0.0f || water <= 0.0f) {
            if ((frame % 45) == 0) health -= 1.0f;
        }

        /* Two supply crates restore basic needs when touched. */
        if (supply_a && (px+5)*(px+5) + (pz-4)*(pz-4) < 1.8f) {
            food = clampf(food + 35.0f, 0, 100);
            supply_a = 0;
        }
        if (supply_b && (px-5)*(px-5) + (pz+5)*(pz+5) < 1.8f) {
            water = clampf(water + 35.0f, 0, 100);
            supply_b = 0;
        }

        health = clampf(health, 0, 100);
        food = clampf(food, 0, 100);
        water = clampf(water, 0, 100);
        day += 0.0008f;
        frame++;

        cam.x = px; cam.y = 5.2f; cam.z = pz + 8.5f;
        target.x = px; target.y = 0.9f; target.z = pz;

        sceGuStart(GU_DIRECT, list);
        sceGuClear(GU_COLOR_BUFFER_BIT | GU_DEPTH_BUFFER_BIT);

        sceGumMatrixMode(GU_PROJECTION);
        sceGumLoadIdentity();
        sceGumPerspective(55.0f, 16.0f/9.0f, 0.5f, 100.0f);
        sceGumMatrixMode(GU_VIEW);
        sceGumLoadIdentity();
        sceGumLookAt(&cam, &target, &up);

        /* Ground, path, buildings and trees. */
        cube(0,-0.25f,0, 22,0.2f,22, 0xff52664c);
        cube(0,-0.02f,0, 2.2f,0.03f,22, 0xff55534d);
        cube(-8,1.7f,-6, 2.4f,1.7f,2.4f, 0xff77716a);
        cube( 8,2.0f,-9, 2.8f,2.0f,2.8f, 0xff6a7777);
        cube(-10,1.4f,8, 2.0f,1.4f,2.0f, 0xff766b58);
        cube( 10,1.6f,7, 2.2f,1.6f,2.2f, 0xff777064);

        cube(-15,1.0f,-13,0.45f,1.0f,0.45f,0xff594532);
        cube(-15,2.2f,-13,1.5f,1.5f,1.5f,0xff31563a);
        cube(15,1.0f,-12,0.45f,1.0f,0.45f,0xff594532);
        cube(15,2.2f,-12,1.5f,1.5f,1.5f,0xff31563a);
        cube(-15,1.0f,13,0.45f,1.0f,0.45f,0xff594532);
        cube(-15,2.2f,13,1.5f,1.5f,1.5f,0xff31563a);
        cube(15,1.0f,13,0.45f,1.0f,0.45f,0xff594532);
        cube(15,2.2f,13,1.5f,1.5f,1.5f,0xff31563a);

        /* Supply crates: green food and blue water. */
        if (supply_a) cube(-5,0.45f,4,0.42f,0.42f,0.42f,0xff55aa55);
        if (supply_b) cube(5,0.45f,-5,0.42f,0.42f,0.42f,0xff5599dd);

        /* Survivor: blue body, light head. */
        cube(px,0.78f,pz,0.34f,0.72f,0.30f,0xff397dbb);
        cube(px,1.68f,pz,0.25f,0.25f,0.25f,0xffd5b99b);

        /* Infected: muted green body and head. */
        cube(zx,0.78f,zz,0.38f,0.72f,0.34f,0xff526d45);
        cube(zx,1.68f,zz,0.27f,0.27f,0.27f,0xffa4b18b);

        /* 2D status bars. */
        sceGumMatrixMode(GU_PROJECTION);
        sceGumLoadIdentity();
        sceGumOrtho(0,W,H,0,-1,1);
        sceGumMatrixMode(GU_VIEW);
        sceGumLoadIdentity();
        sceGumMatrixMode(GU_MODEL);
        sceGumLoadIdentity();
        sceGuDisable(GU_DEPTH_TEST);
        bar(12,12,105,health,0xff3333dd);
        bar(12,23,105,food,0xff33bb55);
        bar(12,34,105,water,0xffddaa33);
        sceGuEnable(GU_DEPTH_TEST);

        sceGuFinish();
        sceGuSync(0,0);
        sceDisplayWaitVblankStart();
        sceGuSwapBuffers();
    }

    sceGuDisplay(GU_FALSE);
    sceGuTerm();
    sceKernelExitGame();
    return 0;
}
