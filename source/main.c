// SPDX-License-Identifier: CC0-1.0
// Built as a prototype for Gang Beasts DSi

#include <NEMain.h>
#include <math.h>

#include "robot_bin.h"
#include "texture.h"

#define MAX_AI 4
#define TOTAL_WAVES 4
#define FLOOR_HEIGHT (-1.0f)
#define FLOOR_EDGE 5.0f
#define FALL_DEATH_HEIGHT (-4.0f)
#define ATTACK_RANGE 0.95f

typedef enum
{
    LEVEL_ARENA,
    LEVEL_AQUARIUM,
    LEVEL_BUOY,
    LEVEL_WHEEL,
    LEVEL_TRAWLER,
    LEVEL_INCINERATOR,
    LEVEL_COUNT
} LevelType;

typedef struct
{
    float x, y, z;
    float velocityY;
    float knockX, knockZ;
    float sinkDepth;
    unsigned attackCooldown;
    int alive;
} Character;

typedef struct
{
    float x, y, z;
    float velocityY;
    float knockX, knockZ;
    float sinkDepth;
    unsigned attackCooldown;
    unsigned stunFrames;
    int alive;
    int retaliationTarget;
} AICharacter;

static const char *levelNames[LEVEL_COUNT] = {
    "Arena", "Aquarium", "Buoy", "Wheel", "Trawler", "Incinerator"
};

static LevelType currentLevel = LEVEL_ARENA;
static float cameraX = -10.0f;
static float cameraZ = 0.0f;

typedef struct
{
    NE_Camera *camera;
    NE_Model *playerModel;
    NE_Model *aiModels[MAX_AI];
} SceneData;

static int IsOnPlatform(float x, float z)
{
    return x > -FLOOR_EDGE && x < FLOOR_EDGE &&
           z > -FLOOR_EDGE && z < FLOOR_EDGE;
}

static int IsWaterLevel(LevelType level)
{
    return level == LEVEL_AQUARIUM || level == LEVEL_BUOY ||
           level == LEVEL_WHEEL || level == LEVEL_TRAWLER;
}

static int IsHazardArea(float x, float z)
{
    return x > 1.5f && x < FLOOR_EDGE && z > -4.7f && z < 4.7f;
}

static float Distance(float ax, float az, float bx, float bz)
{
    float dx = ax - bx;
    float dz = az - bz;
    return sqrtf(dx * dx + dz * dz);
}

static void DrawQuad(float x1, float z1, float x2, float z2, v16 color)
{
    NE_PolyFormat(31, 0, NE_LIGHT_0, NE_CULL_NONE, 0);
    NE_PolyBegin(GL_QUAD);
    NE_PolyColor(color);
    NE_PolyVertex(x1, FLOOR_HEIGHT - 0.01f, z1);
    NE_PolyVertex(x1, FLOOR_HEIGHT - 0.01f, z2);
    NE_PolyVertex(x2, FLOOR_HEIGHT - 0.01f, z2);
    NE_PolyVertex(x2, FLOOR_HEIGHT - 0.01f, z1);
    NE_PolyEnd();
}

static void DrawFloor(void)
{
    NE_PolyFormat(31, 0, NE_LIGHT_0, NE_CULL_NONE, 0);
    NE_PolyNormal(0, -1, 0);
    DrawQuad(-FLOOR_EDGE, -FLOOR_EDGE,
             FLOOR_EDGE, FLOOR_EDGE, NE_Blue);

    if (currentLevel == LEVEL_INCINERATOR)
        DrawQuad(1.5f, -4.7f, FLOOR_EDGE, 4.7f, NE_Red);
    else if (IsWaterLevel(currentLevel))
        DrawQuad(1.5f, -4.7f, FLOOR_EDGE, 4.7f, NE_Cyan);
}

static void Draw3DScene(void *arg)
{
    SceneData *scene = arg;
    NE_CameraUse(scene->camera);
    DrawFloor();
    NE_ModelDraw(scene->playerModel);
    for (int i = 0; i < MAX_AI; i++)
        NE_ModelDraw(scene->aiModels[i]);
}

static void ResetWave(AICharacter ai[MAX_AI], int wave)
{
    static const int counts[TOTAL_WAVES] = {2, 3, 4, 4};
    for (int i = 0; i < MAX_AI; i++)
    {
        ai[i].alive = i < counts[wave - 1];
        ai[i].x = (i & 1) ? 3.4f : -3.4f;
        ai[i].z = (i < 2) ? -2.7f : 2.7f;
        ai[i].y = FLOOR_HEIGHT;
        ai[i].velocityY = 0.0f;
        ai[i].knockX = 0.0f;
        ai[i].knockZ = 0.0f;
        ai[i].sinkDepth = 0.0f;
        ai[i].attackCooldown = 25 + i * 12;
        ai[i].stunFrames = 0;
        ai[i].retaliationTarget = -1;
    }
}

static int LivingAI(const AICharacter ai[MAX_AI])
{
    int count = 0;
    for (int i = 0; i < MAX_AI; i++)
        if (ai[i].alive)
            count++;
    return count;
}

static void HitAI(AICharacter *target,
                  float sourceX, float sourceZ, float strength)
{
    if (!target->alive)
        return;

    float dx = target->x - sourceX;
    float dz = target->z - sourceZ;
    float length = sqrtf(dx * dx + dz * dz);
    if (length < 0.01f)
    {
        dx = 1.0f;
        dz = 0.0f;
        length = 1.0f;
    }

    target->knockX += (dx / length) * strength;
    target->knockZ += (dz / length) * strength;
    target->velocityY = 0.11f;
    target->stunFrames = 24;
}

static void PlayerAttack(Character *player, AICharacter ai[MAX_AI],
                         uint32_t pressed)
{
    float strength = 0.0f;
    if (pressed & KEY_A) strength = 0.24f;
    else if (pressed & KEY_X) strength = 0.32f;
    else if (pressed & KEY_Y) strength = 0.28f;
    else if (pressed & KEY_L) strength = 0.20f;
    else if (pressed & KEY_R) strength = 0.20f;

    if (strength == 0.0f || player->attackCooldown != 0)
        return;

    int closest = -1;
    float closestDistance = ATTACK_RANGE;
    for (int i = 0; i < MAX_AI; i++)
    {
        if (!ai[i].alive)
            continue;
        float d = Distance(player->x, player->z, ai[i].x, ai[i].z);
        if (d < closestDistance)
        {
            closestDistance = d;
            closest = i;
        }
    }

    if (closest >= 0)
    {
        HitAI(&ai[closest], player->x, player->z, strength);
        player->attackCooldown = 18;
    }
}

static void UpdateAI(AICharacter ai[MAX_AI], Character *player)
{
    for (int i = 0; i < MAX_AI; i++)
    {
        if (!ai[i].alive)
            continue;

        if (ai[i].attackCooldown > 0)
            ai[i].attackCooldown--;
        if (ai[i].stunFrames > 0)
            ai[i].stunFrames--;

        float targetX = player->x;
        float targetZ = player->z;

        int target = ai[i].retaliationTarget;
        if (target >= 0 && target < MAX_AI && ai[target].alive)
        {
            targetX = ai[target].x;
            targetZ = ai[target].z;
        }
        else
        {
            ai[i].retaliationTarget = -1;
        }

        float dx = targetX - ai[i].x;
        float dz = targetZ - ai[i].z;
        float distance = sqrtf(dx * dx + dz * dz);

        if (ai[i].stunFrames == 0 && distance > 0.45f)
        {
            ai[i].x += (dx / (distance == 0.0f ? 1.0f : distance)) * 0.060f;
            ai[i].z += (dz / (distance == 0.0f ? 1.0f : distance)) * 0.060f;
        }

        if (distance < ATTACK_RANGE && ai[i].attackCooldown == 0)
        {
            ai[i].attackCooldown = 48;

            if (target >= 0 && target < MAX_AI && ai[target].alive)
            {
                HitAI(&ai[target], ai[i].x, ai[i].z, 0.16f);
                ai[target].retaliationTarget = i;

                for (int j = 0; j < MAX_AI; j++)
                {
                    if (j != i && j != target && ai[j].alive &&
                        Distance(ai[i].x, ai[i].z, ai[j].x, ai[j].z) < 0.55f)
                    {
                        HitAI(&ai[j], ai[i].x, ai[i].z, 0.12f);
                        ai[j].retaliationTarget = i;
                        break;
                    }
                }
            }
            else if (player->alive)
            {
                float pdx = player->x - ai[i].x;
                float pdz = player->z - ai[i].z;
                float plen = sqrtf(pdx * pdx + pdz * pdz);
                if (plen < 0.01f) plen = 1.0f;
                player->knockX += (pdx / plen) * 0.18f;
                player->knockZ += (pdz / plen) * 0.18f;

                for (int j = 0; j < MAX_AI; j++)
                {
                    if (j != i && ai[j].alive &&
                        Distance(ai[i].x, ai[i].z, ai[j].x, ai[j].z) < 0.55f)
                    {
                        HitAI(&ai[j], ai[i].x, ai[i].z, 0.12f);
                        ai[j].retaliationTarget = i;
                        break;
                    }
                }
            }
        }

        ai[i].x += ai[i].knockX;
        ai[i].z += ai[i].knockZ;
        ai[i].knockX *= 0.88f;
        ai[i].knockZ *= 0.88f;

        if (currentLevel == LEVEL_INCINERATOR && IsHazardArea(ai[i].x, ai[i].z))
            ai[i].alive = 0;
        else if (IsWaterLevel(currentLevel) && IsHazardArea(ai[i].x, ai[i].z))
        {
            ai[i].sinkDepth += 0.008f;
            ai[i].y = FLOOR_HEIGHT - ai[i].sinkDepth;
            if (ai[i].y <= FALL_DEATH_HEIGHT)
                ai[i].alive = 0;
        }
        else
        {
            if (ai[i].sinkDepth > 0.0f)
            {
                ai[i].sinkDepth -= 0.025f;
                if (ai[i].sinkDepth < 0.0f) ai[i].sinkDepth = 0.0f;
                ai[i].y = FLOOR_HEIGHT - ai[i].sinkDepth;
            }
            ai[i].velocityY -= 0.012f;
            ai[i].y += ai[i].velocityY;
            if (IsOnPlatform(ai[i].x, ai[i].z) && ai[i].y < FLOOR_HEIGHT)
            {
                ai[i].y = FLOOR_HEIGHT;
                ai[i].velocityY = 0.0f;
            }
        }

        if (ai[i].x < -FLOOR_EDGE || ai[i].x > FLOOR_EDGE ||
            ai[i].z < -FLOOR_EDGE || ai[i].z > FLOOR_EDGE ||
            ai[i].y <= FALL_DEATH_HEIGHT)
            ai[i].alive = 0;

        if (!ai[i].alive)
            ai[i].retaliationTarget = -1;
    }

    for (int i = 0; i < MAX_AI; i++)
        if (ai[i].retaliationTarget >= 0 &&
            !ai[ai[i].retaliationTarget].alive)
            ai[i].retaliationTarget = -1;
}

int main(int argc, char *argv[])
{
    (void)argc;
    (void)argv;

    SceneData scene = {0};

    irqEnable(IRQ_HBLANK);
    irqSet(IRQ_VBLANK, NE_VBLFunc);
    irqSet(IRQ_HBLANK, NE_HBLFunc);

    NE_Init3D();
    NE_TextureSystemReset(0, 0, NE_VRAM_AB);
    consoleDemoInit();

    scene.camera = NE_CameraCreate();
    scene.playerModel = NE_ModelCreate(NE_Static);
    NE_Material *material = NE_MaterialCreate();

    NE_CameraSet(scene.camera,
                 cameraX, 5.0f, cameraZ,
                 0.0f, 2.0f, 0.0f,
                 0.0f, 1.0f, 0.0f);

    NE_ModelLoadStaticMesh(scene.playerModel, robot_bin);
    NE_MaterialTexLoad(material, NE_A1RGB5, 256, 256,
                       NE_TEXGEN_TEXCOORD, textureBitmap);
    NE_ModelSetMaterial(scene.playerModel, material);

    for (int i = 0; i < MAX_AI; i++)
    {
        scene.aiModels[i] = NE_ModelCreate(NE_Static);
        NE_ModelLoadStaticMesh(scene.aiModels[i], robot_bin);
        NE_ModelSetMaterial(scene.aiModels[i], material);
    }

    NE_LightSet(0, NE_White, -0.5f, -0.5f, -0.5f);

    Character player = {0};
    player.x = 0.0f;
    player.y = FLOOR_HEIGHT;
    player.z = 0.0f;
    player.alive = 1;

    AICharacter ai[MAX_AI];
    int wave = 1;
    int gameOver = 0;
    int victory = 0;
    int lastClimbSide = 0;
    ResetWave(ai, wave);

    while (1)
    {
        NE_WaitForVBL(0);
        scanKeys();

        uint32_t held = keysHeld();
        uint32_t pressed = keysDown();

        if ((pressed & KEY_SELECT) && !gameOver && !victory)
        {
            currentLevel = (LevelType)((currentLevel + 1) % LEVEL_COUNT);
            player.x = 0.0f;
            player.y = FLOOR_HEIGHT;
            player.z = 0.0f;
            player.sinkDepth = 0.0f;
        }

        if (player.alive && !gameOver && !victory)
        {
            float speed = IsWaterLevel(currentLevel) &&
                          IsHazardArea(player.x, player.z) ? 0.080f : 0.10f;

            if (held & KEY_UP) player.x += speed;
            if (held & KEY_DOWN) player.x -= speed;
            if (held & KEY_RIGHT) player.z += speed;
            if (held & KEY_LEFT) player.z -= speed;

            int climbSide = 0;
            if (held & KEY_B)
            {
                if (pressed & KEY_L) climbSide = 1;
                if (pressed & KEY_R) climbSide = 2;

                if (climbSide != 0 && climbSide != lastClimbSide)
                {
                    int nearEdge =
                        (player.x > FLOOR_EDGE - 0.65f && player.z > -FLOOR_EDGE && player.z < FLOOR_EDGE) ||
                        (player.x < -FLOOR_EDGE + 0.65f && player.z > -FLOOR_EDGE && player.z < FLOOR_EDGE) ||
                        (player.z > FLOOR_EDGE - 0.65f && player.x > -FLOOR_EDGE && player.x < FLOOR_EDGE) ||
                        (player.z < -FLOOR_EDGE + 0.65f && player.x > -FLOOR_EDGE && player.x < FLOOR_EDGE);

                    if (nearEdge && player.y < FLOOR_HEIGHT)
                    {
                        player.y += 0.20f;
                        player.velocityY = 0.0f;
                        player.sinkDepth = 0.0f;

                        if (player.y >= FLOOR_HEIGHT)
                        {
                            player.y = FLOOR_HEIGHT;
                            if (player.x > FLOOR_EDGE - 0.65f)
                                player.x = FLOOR_EDGE - 0.35f;
                            if (player.x < -FLOOR_EDGE + 0.65f)
                                player.x = -FLOOR_EDGE + 0.35f;
                            if (player.z > FLOOR_EDGE - 0.65f)
                                player.z = FLOOR_EDGE - 0.35f;
                            if (player.z < -FLOOR_EDGE + 0.65f)
                                player.z = -FLOOR_EDGE + 0.35f;
                        }
                    }
                    lastClimbSide = climbSide;
                }
            }
            else
            {
                lastClimbSide = 0;
            }

            if (currentLevel == LEVEL_INCINERATOR && IsHazardArea(player.x, player.z))
            {
                player.alive = 0;
                gameOver = 1;
            }
            else if (IsWaterLevel(currentLevel) && IsHazardArea(player.x, player.z))
            {
                player.sinkDepth += 0.008f;
                player.y = FLOOR_HEIGHT - player.sinkDepth;
                if (player.y <= FALL_DEATH_HEIGHT)
                {
                    player.alive = 0;
                    gameOver = 1;
                }
            }
            else
            {
                if (player.sinkDepth > 0.0f)
                {
                    player.sinkDepth -= 0.025f;
                    if (player.sinkDepth < 0.0f) player.sinkDepth = 0.0f;
                }

                if (held & KEY_B)
                {
                    // Jump is a short tap. The hold state is reserved for climbing.
                    // Actual tap detection will be stronger once the input state is split.
                }

                player.velocityY -= 0.012f;
                player.y += player.velocityY;

                if (IsOnPlatform(player.x, player.z) && player.y < FLOOR_HEIGHT)
                {
                    player.y = FLOOR_HEIGHT;
                    player.velocityY = 0.0f;
                }
            }

            player.x += player.knockX;
            player.z += player.knockZ;
            player.knockX *= 0.88f;
            player.knockZ *= 0.88f;

            if (player.y <= FALL_DEATH_HEIGHT ||
                player.x < -FLOOR_EDGE - 1.5f || player.x > FLOOR_EDGE + 1.5f ||
                player.z < -FLOOR_EDGE - 1.5f || player.z > FLOOR_EDGE + 1.5f)
            {
                player.alive = 0;
                gameOver = 1;
            }

            if (player.attackCooldown > 0)
                player.attackCooldown--;
            PlayerAttack(&player, ai, pressed);

            UpdateAI(ai, &player);

            if (!player.alive)
                gameOver = 1;

            if (!gameOver && LivingAI(ai) == 0)
            {
                if (wave >= TOTAL_WAVES)
                    victory = 1;
                else
                {
                    wave++;
                    player.x = 0.0f;
                    player.y = FLOOR_HEIGHT;
                    player.z = 0.0f;
                    player.velocityY = 0.0f;
                    player.knockX = 0.0f;
                    player.knockZ = 0.0f;
                    player.sinkDepth = 0.0f;
                    player.alive = 1;
                    ResetWave(ai, wave);
                }
            }
        }

        if (player.alive)
            NE_ModelSetCoord(scene.playerModel, player.x, player.y, player.z);
        else
            NE_ModelSetCoord(scene.playerModel, 20.0f, -20.0f, 20.0f);

        for (int i = 0; i < MAX_AI; i++)
        {
            if (ai[i].alive)
                NE_ModelSetCoord(scene.aiModels[i], ai[i].x, ai[i].y, ai[i].z);
            else
                NE_ModelSetCoord(scene.aiModels[i], 20.0f, -20.0f, 20.0f);
        }

        printf("\x1b[0;0H"
               "Wave %d/%d - %s\n"
               "Player: %s  AI alive: %d\n"
               "D-pad: move/swim\n"
               "Hold B + alternate L/R: climb\n"
               "L/R: punch  A: headbutt  X: push  Y: kick\n"
               "SELECT: level/hazard test\n"
               "%s",
               wave, TOTAL_WAVES, levelNames[currentLevel],
               player.alive ? "ALIVE" : "ELIMINATED",
               LivingAI(ai),
               gameOver ? "GAME OVER - AI TEAM WINS" :
               victory ? "VICTORY - HUMANS WIN" : "");

        NE_ProcessArg(Draw3DScene, &scene);
    }

    return 0;
}
