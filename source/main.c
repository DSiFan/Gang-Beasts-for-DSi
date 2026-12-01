// SPDX-License-Identifier: CC0-1.0
//
// SPDX-FileContributor: Antonio Niño Díaz, 2008-2024
//
// This file is part of Nitro Engine

#include <NEMain.h>

#include "robot_bin.h"
#include "texture.h"

typedef struct
{
    NE_Camera *Camera;
    NE_Model *Model;
} SceneData;

void DrawFloor(void)
{
    NE_PolyFormat(31, 0, NE_LIGHT_0, NE_CULL_NONE, 0);
    NE_PolyNormal(0, -1, 0);
    NE_PolyBegin(GL_QUAD);

        NE_PolyColor(NE_Blue);
        NE_PolyVertex(-5, -1, -5);
        NE_PolyVertex(-5, -1, 5);
        NE_PolyVertex(5, -1, 5);
        NE_PolyVertex(5, -1, -5);

    NE_PolyEnd();
}

void Draw3DScene(void *arg)
{
    SceneData *Scene = arg;

    NE_CameraUse(Scene->Camera);
    DrawFloor();
    NE_ModelDraw(Scene->Model);
}

int main(int argc, char *argv[])
{
    SceneData Scene = {0};

    irqEnable(IRQ_HBLANK);
    irqSet(IRQ_VBLANK, NE_VBLFunc);
    irqSet(IRQ_HBLANK, NE_HBLFunc);

    NE_Init3D();

    NE_TextureSystemReset(0, 0, NE_VRAM_AB);
    consoleDemoInit();

    Scene.Model = NE_ModelCreate(NE_Static);
    Scene.Camera = NE_CameraCreate();
    NE_Material *Material = NE_MaterialCreate();

    NE_CameraSet(Scene.Camera,
                 -8, 3, 0,
                  0, 3, 0,
                  0, 1, 0);

    NE_ModelLoadStaticMesh(Scene.Model, robot_bin);

    NE_MaterialTexLoad(Material, NE_A1RGB5, 256, 256,
                       NE_TEXGEN_TEXCOORD, textureBitmap);
    NE_ModelSetMaterial(Scene.Model, Material);

    NE_LightSet(0, NE_White, -0.5, -0.5, -0.5);

    enum
    {
        HOLD_FRAMES = 12
    };

    unsigned leftHoldFrames = 0;
    unsigned rightHoldFrames = 0;
    unsigned jumpHoldFrames = 0;
    unsigned leanHoldFrames = 0;

    float playerX = 0.0f;
    float playerY = -1.0f;
    float playerZ = 0.0f;
    float playerVelocityY = 0.0f;

    const float floorHeight = -1.0f;

    while (1)
    {
        NE_WaitForVBL(0);

        scanKeys();

        uint32_t held = keysHeld();
        uint32_t pressed = keysDown();

        unsigned leftPunch = 0;
        unsigned rightPunch = 0;
        unsigned jump = 0;
        unsigned kick = 0;

        // L: tap = left punch; hold = left grab
        if (held & KEY_L)
        {
            leftHoldFrames++;
        }
        else
        {
            if (leftHoldFrames > 0 &&
                leftHoldFrames < HOLD_FRAMES)
            {
                leftPunch = 1;
            }

            leftHoldFrames = 0;
        }

        // R: tap = right punch; hold = right grab
        if (held & KEY_R)
        {
            rightHoldFrames++;
        }
        else
        {
            if (rightHoldFrames > 0 &&
                rightHoldFrames < HOLD_FRAMES)
            {
                rightPunch = 1;
            }

            rightHoldFrames = 0;
        }

        // B: tap = jump; hold = sit
        if (held & KEY_B)
        {
            jumpHoldFrames++;
        }
        else
        {
            if (jumpHoldFrames > 0 &&
                jumpHoldFrames < HOLD_FRAMES)
            {
                jump = 1;
            }

            jumpHoldFrames = 0;
        }

        // Y: tap = kick; hold = lean forward
        if (held & KEY_Y)
        {
            leanHoldFrames++;
        }
        else
        {
            if (leanHoldFrames > 0 &&
                leanHoldFrames < HOLD_FRAMES)
            {
                kick = 1;
            }

            leanHoldFrames = 0;
        }

        // Move the player around a small test arena.
        const float moveSpeed = 0.1f;
        const float arenaLimit = 4.0f;

        if (held & KEY_UP)
            playerX += moveSpeed;
        if (held & KEY_DOWN)
            playerX -= moveSpeed;
        if (held & KEY_RIGHT)
            playerZ += moveSpeed;
        if (held & KEY_LEFT)
            playerZ -= moveSpeed;

        // Keep the player inside the test arena.
        if (playerX > arenaLimit) playerX = arenaLimit;
        if (playerX < -arenaLimit) playerX = -arenaLimit;
        if (playerZ > arenaLimit) playerZ = arenaLimit;
        if (playerZ < -arenaLimit) playerZ = -arenaLimit;

        // Apply one jump impulse, then gravity and floor collision.
        if (jump && playerY <= floorHeight)
            playerVelocityY = 0.25f;

        playerVelocityY -= 0.012f;
        playerY += playerVelocityY;

        if (playerY < floorHeight)
        {
            playerY = floorHeight;
            playerVelocityY = 0.0f;
        }

        NE_ModelSetCoord(Scene.Model, playerX, playerY, playerZ);

        printf("\x1b[0;0H"
               "L: %s\n"
               "R: %s\n"
               "B: %s\n"
               "Y: %s\n"
               "A: %s\n"
               "X: %s\n"
               "Pad: move",
               leftHoldFrames >= HOLD_FRAMES ?
                   "GRAB LEFT" :
                   leftPunch ? "LEFT PUNCH" : "READY",
               rightHoldFrames >= HOLD_FRAMES ?
                   "GRAB RIGHT" :
                   rightPunch ? "RIGHT PUNCH" : "READY",
               jumpHoldFrames >= HOLD_FRAMES ?
                   "SIT" :
                   jump ? "JUMP" : "READY",
               leanHoldFrames >= HOLD_FRAMES ?
                   "LEAN" :
                   kick ? "KICK" : "READY",
               pressed & KEY_A ? "HEADBUTT" : "READY",
               pressed & KEY_X ? "LIFT" : "READY");

        NE_ProcessArg(Draw3DScene, &Scene);
    }

    return 0;
}
