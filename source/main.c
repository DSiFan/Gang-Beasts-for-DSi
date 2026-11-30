#include <nds.h>

static void vertex(const int p[3]) {
    glVertex3v16(inttov16(p[0]), inttov16(p[1]), inttov16(p[2]));
}

static void quad(const int a[3], const int b[3],
                 const int c[3], const int d[3]) {
    vertex(a); vertex(b); vertex(c);
    vertex(a); vertex(c); vertex(d);
}

static void drawBox(int x1, int y1, int z1,
                    int x2, int y2, int z2,
                    u16 color) {
    const int v000[3] = {x1, y1, z1};
    const int v100[3] = {x2, y1, z1};
    const int v110[3] = {x2, y2, z1};
    const int v010[3] = {x1, y2, z1};
    const int v001[3] = {x1, y1, z2};
    const int v101[3] = {x2, y1, z2};
    const int v111[3] = {x2, y2, z2};
    const int v011[3] = {x1, y2, z2};

    glColor(color);
    glBegin(GL_TRIANGLES);

    quad(v000, v100, v110, v010); // front
    quad(v101, v001, v011, v111); // back
    quad(v001, v000, v010, v011); // left
    quad(v100, v101, v111, v110); // right
    quad(v010, v110, v111, v011); // top
    quad(v001, v101, v100, v000); // bottom

    glEnd();
}

int main(void) {
    videoSetMode(MODE_0_3D);
    glInit();

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(70, 256.0 / 192.0, 0.1, 100.0);

    glMatrixMode(GL_MODELVIEW);
    glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE);

    while (1) {
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        glLoadIdentity();

        // Head, body, arms, and legs. All shapes are original placeholders.
        drawBox(-1,  2, -8,  1,  4, -6, RGB15(25, 20, 12)); // head
        drawBox(-1,  0, -8,  1,  2, -6, RGB15(8, 18, 28));  // body
        drawBox(-2,  0, -8, -1,  2, -6, RGB15(25, 20, 12)); // left arm
        drawBox( 1,  0, -8,  2,  2, -6, RGB15(25, 20, 12)); // right arm
        drawBox(-1, -2, -8,  0,  0, -6, RGB15(10, 10, 12)); // left leg
        drawBox( 0, -2, -8,  1,  0, -6, RGB15(10, 10, 12)); // right leg

        glFlush(0);
        swiWaitForVBlank();
    }

    return 0;
}