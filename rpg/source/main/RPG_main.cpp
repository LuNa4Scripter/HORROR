#include "raylib.h"
#include "raymath.h"
#include "rlgl.h"

const float GRAVITY = -24.0f;
const float JUMP_FORCE = 9.5f;
const float PLAYER_RADIUS = 0.8f;
const int RENDER_DISTANCE = 110;
const int MAX_RAIN = 400;
const int MAX_GHOSTS = 3;

struct RainDrop {
    Vector3 position;
    float speed;
};

struct GhostAI {
    Vector3 position;
    float rotation;
    float speed;
    bool isActive;
};

float GetTerrainHeight(float x, float z) {
    if (x > -30.0f && x < 30.0f) {
        return sinf(x * 0.4f) * cosf(z * 0.4f) * 0.2f;
    }
    float mountains = sinf(x * 0.01f) * cosf(z * 0.01f) * 45.0f + cosf(x * 0.02f) * 15.0f;
    float hills = sinf(x * 0.08f) * cosf(z * 0.08f) * 6.0f + sinf(z * 0.04f) * 3.0f;
    float selector = sinf(x * 0.003f) * cosf(z * 0.003f);
    
    float height = 0.0f;
    if (selector > 0.1f) {
        float weight = (selector - 0.1f) * 3.0f;
        if (weight > 1.0f) weight = 1.0f;
        height = mountains * weight + hills * (1.0f - weight);
    } else {
        height = hills;
    }
    height += sinf(x * 0.4f) * cosf(z * 0.4f) * 0.5f;
    return height;
}

void HandleCollision(Vector3& position, Vector3& velocity, bool& isGrounded, float deltaTime) {
    velocity.y += GRAVITY * deltaTime;
    position = Vector3Add(position, Vector3Scale(velocity, deltaTime));
    float terrainHeight = GetTerrainHeight(position.x, position.z);

    if (position.y - PLAYER_RADIUS < terrainHeight) {
        position.y = terrainHeight + PLAYER_RADIUS;
        if (velocity.y < 0) {
            velocity.y = 0;
            isGrounded = true;
        }
        velocity.x *= 0.75f;
        velocity.z *= 0.75f;
    } else {
        isGrounded = false;
    }
}

Color ApplyFlashlightAndFog(Color sourceColor, Vector3 targetPos, Vector3 camPos, Vector3 camForward, float maxDistance, Color fogColor) {
    Vector3 toTarget = Vector3Subtract(targetPos, camPos);
    float distance = Vector3Length(toTarget);
    if (distance > maxDistance) return fogColor;
    if (distance > 0.1f) toTarget = Vector3Normalize(toTarget);
    
    float dotProduct = Vector3DotProduct(camForward, toTarget);
    float coneAngle = 0.80f; 
    float lightIntensity = 0.15f; 

    if (dotProduct > coneAngle) {
        float limbFactor = (dotProduct - coneAngle) / (1.0f - coneAngle);
        float distanceAttenuation = 1.0f - (distance / maxDistance);
        if (distanceAttenuation < 0.0f) distanceAttenuation = 0.0f;
        lightIntensity += limbFactor * distanceAttenuation * 1.6f;
        if (lightIntensity > 1.0f) lightIntensity = 1.0f;
    }

    return {
        (unsigned char)(fogColor.r + (sourceColor.r - fogColor.r) * lightIntensity),
        (unsigned char)(fogColor.g + (sourceColor.g - fogColor.g) * lightIntensity),
        (unsigned char)(fogColor.b + (sourceColor.b - fogColor.b) * lightIntensity),
        255
    };
}

void DrawWanderingGhost(Vector3 pos, float angle, float time, Vector3 playerPos, Vector3 camPos, Vector3 camForward, Color fogColor, float maxDist) {
    float dist = Vector3Distance(playerPos, pos);
    if (dist > maxDist) return;

    Color shadowColor = ApplyFlashlightAndFog({ 15, 5, 5, 235 }, pos, camPos, camForward, maxDist, fogColor);
    Color coreRed = ApplyFlashlightAndFog({ 255, 0, 0, 255 }, pos, camPos, camForward, maxDist, fogColor);
    Color paleBone = ApplyFlashlightAndFog({ 130, 120, 120, 255 }, pos, camPos, camForward, maxDist, fogColor);

    Vector3 toGhost = Vector3Normalize(Vector3Subtract(pos, camPos));
    if (Vector3DotProduct(camForward, toGhost) < 0.80f) {
        float ghostDistFactor = 1.0f - (dist / maxDist);
        if (ghostDistFactor < 0) ghostDistFactor = 0;
        coreRed = { (unsigned char)(255 * ghostDistFactor), 0, 0, 255 };
    }

    float floatAnim = sinf(time * 3.5f) * 0.4f;
    float jitterX = sinf(time * 45.0f) * 0.06f;

    rlPushMatrix();
    rlTranslatef(pos.x + jitterX, pos.y + floatAnim + 2.5f, pos.z);
    rlRotatef(angle * RAD2DEG, 0.0f, 1.0f, 0.0f);

    DrawCylinder({ 0.0f, 1.5f, 0.0f }, 0.1f, 1.4f, 4.0f, 5, shadowColor);
    Vector3 headPos = { 0.0f, 3.8f, 0.0f };
    DrawCylinder(headPos, 0.0f, 0.65f, 1.3f, 4, paleBone);

    float limbWave = sinf(time * 8.0f) * 0.6f;
    rlPushMatrix(); rlTranslatef(1.2f, 2.2f, 0.0f); rlRotatef((40.0f + limbWave * RAD2DEG), 0.0f, 0.0f, 1.0f);
    DrawCylinder({ 0.0f, -1.8f, 0.0f }, 0.2f, 0.05f, 3.5f, 6, shadowColor);
    DrawCylinder({ 0.0f, -3.5f, 0.3f }, 0.0f, 0.08f, 1.2f, 3, coreRed); rlPopMatrix();

    rlPushMatrix(); rlTranslatef(-1.2f, 2.2f, 0.0f); rlRotatef((-40.0f - limbWave * RAD2DEG), 0.0f, 0.0f, 1.0f);
    DrawCylinder({ 0.0f, -1.8f, 0.0f }, 0.2f, 0.05f, 3.5f, 6, shadowColor);
    DrawCylinder({ 0.0f, -3.5f, 0.3f }, 0.0f, 0.08f, 1.2f, 3, coreRed); rlPopMatrix();

    float eyePulse = 0.15f + sinf(time * 30.0f) * 0.04f;
    DrawCube({ 0.28f, 3.8f, 0.45f }, eyePulse, 0.4f, 0.1f, coreRed);
    DrawCube({ -0.28f, 3.8f, 0.45f }, eyePulse, 0.4f, 0.1f, coreRed);
    DrawCube({ 0.0f, 3.2f, 0.51f }, 0.12f, 0.7f, 0.05f, { 0, 0, 0, 255 });

    rlPopMatrix();
}

void DrawNatureTree(Vector3 pos, Vector3 playerPos, Vector3 camPos, Vector3 camForward, Color fogColor, float maxDist, int seedValue) {
    float dist = Vector3Distance(playerPos, pos); 
    if (dist > maxDist) return;

    Color trunkColor = ApplyFlashlightAndFog({ 25, 20, 20, 255 }, pos, camPos, camForward, maxDist, fogColor); 
    Color leavesColor1, leavesColor2;
    
    if (seedValue % 3 == 0) {
        leavesColor1 = ApplyFlashlightAndFog({ 35, 10, 10, 255 }, pos, camPos, camForward, maxDist, fogColor); 
        leavesColor2 = ApplyFlashlightAndFog({ 50, 12, 12, 255 }, pos, camPos, camForward, maxDist, fogColor);
    } else {
        leavesColor1 = ApplyFlashlightAndFog({ 20, 10, 35, 255 }, pos, camPos, camForward, maxDist, fogColor); 
        leavesColor2 = ApplyFlashlightAndFog({ 28, 15, 50, 255 }, pos, camPos, camForward, maxDist, fogColor);
    }

    float treeHeight = 5.0f + (float)(seedValue % 4);
    DrawCylinder(pos, 0.3f, 0.18f, treeHeight, 6, trunkColor);
    DrawCylinder({ pos.x, pos.y + treeHeight * 0.5f, pos.z }, 0.0f, 1.8f, treeHeight * 0.5f, 5, leavesColor1);
    DrawCylinder({ pos.x, pos.y + treeHeight * 0.8f, pos.z }, 0.0f, 1.3f, treeHeight * 0.4f, 5, leavesColor2);
}

void DrawCountryHouse(Vector3 pos, Vector3 playerPos, Vector3 camPos, Vector3 camForward, Color fogColor, float maxDist, int seedValue) {
    float dist = Vector3Distance(playerPos, pos);
    if (dist > maxDist) return;
    
    Color wallColor = ApplyFlashlightAndFog({ 35, 35, 40, 255 }, pos, camPos, camForward, maxDist, fogColor); 
    Color roofColor = ApplyFlashlightAndFog({ 45, 15, 15, 255 }, pos, camPos, camForward, maxDist, fogColor); 
    Color doorColor = ApplyFlashlightAndFog({ 25, 20, 15, 255 }, pos, camPos, camForward, maxDist, fogColor);
    Color windowColor = ApplyFlashlightAndFog({ 160, 30, 5, 200 }, pos, camPos, camForward, maxDist, fogColor); 

    DrawCube({ pos.x, pos.y + 2.5f, pos.z }, 6.0f, 5.0f, 6.0f, wallColor);
    DrawCylinder({ pos.x, pos.y + 5.0f + 1.4f, pos.z }, 0.0f, 4.8f, 2.8f, 4, roofColor);
    DrawCube({ pos.x, pos.y + 1.25f, pos.z + 3.01f }, 1.4f, 2.5f, 0.15f, doorColor);
    DrawCube({ pos.x + 3.01f, pos.y + 2.8f, pos.z }, 0.15f, 1.6f, 1.8f, windowColor);
}

void DrawRealisticBloodStain(Vector3 pos, float radius, int seed, Vector3 camPos, Vector3 camForward, Color fogColor, float maxDist) {
    Color baseBlood = ApplyFlashlightAndFog({ 45, 2, 2, 255 }, pos, camPos, camForward, maxDist, fogColor); 
    Color freshBlood = ApplyFlashlightAndFog({ 125, 8, 8, 255 }, pos, camPos, camForward, maxDist, fogColor); 

    rlPushMatrix();
    rlTranslatef(pos.x, pos.y + 0.02f, pos.z);
    
    DrawCylinder({ 0.0f, 0.01f, 0.0f }, radius, radius * 0.9f, 0.03f, 8, baseBlood);
    DrawCylinder({ 0.0f, 0.02f, 0.0f }, radius * 0.6f, radius * 0.5f, 0.03f, 6, freshBlood);

    int splatters = 3 + (seed % 4);
    for (int i = 0; i < splatters; i++) {
        float angle = (float)(seed * (i + 1) % 360) * DEG2RAD;
        float dist = radius * (1.1f + (float)(seed % 3) * 0.15f);
        float splatSize = 0.08f + (float)(i % 3) * 0.05f;
        Vector3 splatOffset = { sinf(angle) * dist, 0.015f, cosf(angle) * dist };
        DrawCube(splatOffset, splatSize, 0.02f, splatSize, baseBlood);
    }
    rlPopMatrix();
}

void DrawDroppedWeapon(Vector3 pos, int type, Vector3 camPos, Vector3 camForward, Color fogColor, float maxDist) {
    Color ironColor = ApplyFlashlightAndFog({ 110, 110, 115, 255 }, pos, camPos, camForward, maxDist, fogColor);
    Color woodColor = ApplyFlashlightAndFog({ 65, 40, 25, 255 }, pos, camPos, camForward, maxDist, fogColor);
    Color bloodCoat = ApplyFlashlightAndFog({ 85, 4, 4, 255 }, pos, camPos, camForward, maxDist, fogColor);

    rlPushMatrix();
    rlTranslatef(pos.x, pos.y + 0.12f, pos.z);
    
    if (type % 2 == 0) {
        rlRotatef(35.0f, 0.0f, 1.0f, 0.0f);
        DrawCube({ 0.0f, 0.0f, 0.0f }, 0.07f, 0.07f, 1.2f, woodColor);
        DrawCube({ 0.0f, 0.14f, 0.48f }, 0.04f, 0.4f, 0.28f, ironColor);
        DrawCube({ 0.0f, 0.24f, 0.54f }, 0.05f, 0.15f, 0.15f, bloodCoat); 
    } else {
        rlRotatef(125.0f, 0.0f, 1.0f, 0.0f);
        DrawCube({ 0.0f, 0.0f, -0.25f }, 0.05f, 0.09f, 0.35f, woodColor);
        DrawCube({ 0.0f, 0.0f, 0.28f }, 0.02f, 0.07f, 0.7f, ironColor);
        DrawCube({ 0.0f, 0.01f, 0.42f }, 0.03f, 0.03f, 0.25f, bloodCoat); 
    }
    rlPopMatrix();
}

void DrawHumanModel(Vector3 pos, float rot, float anim, float speed, bool onGround) {
    rlPushMatrix();
    rlTranslatef(pos.x, pos.y, pos.z);
    rlRotatef(rot * RAD2DEG + 180.0f, 0.0f, 1.0f, 0.0f);

    Color clothesColor = { 40, 55, 90, 255 };
    Color skinColor = { 225, 185, 160, 255 };

    DrawCube({ 0.0f, 1.1f, 0.0f }, 0.7f, 0.9f, 0.4f, clothesColor);
    DrawSphere({ 0.0f, 1.8f, 0.0f }, 0.26f, skinColor);

    float leftLegMove = sinf(anim) * 0.4f;
    float rightLegMove = -sinf(anim) * 0.4f;

    DrawCube({ -0.18f, 0.35f, leftLegMove * 0.3f }, 0.22f, 0.7f, 0.22f, { 25, 35, 60, 255 });
    DrawCube({ 0.18f, 0.35f, rightLegMove * 0.3f }, 0.22f, 0.7f, 0.22f, { 25, 35, 60, 255 });

    DrawCube({ -0.46f, 1.1f, rightLegMove * 0.2f }, 0.16f, 0.6f, 0.16f, skinColor);
    DrawCube({ 0.46f, 1.1f, leftLegMove * 0.2f }, 0.16f, 0.6f, 0.16f, skinColor);

    rlPopMatrix();
}

void DrawHorrorJumpscare(float timeRemaining, float totalTime) {
    float elapsed = totalTime - timeRemaining;
    float intensity = (timeRemaining / totalTime);
    int shakeX = GetRandomValue(-65, 65) * intensity;
    int shakeY = GetRandomValue(-65, 65) * intensity;
    int cx = GetScreenWidth() / 2 + shakeX;
    int cy = GetScreenHeight() / 2 + shakeY;
    
    DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), { 3, 0, 0, 255 });
    Color ghostSkin = { (unsigned char)(110 - (int)(elapsed * 25)), (unsigned char)(115 - (int)(elapsed * 25)), (unsigned char)(110 - (int)(elapsed * 25)), 255 };

    DrawTriangle({ (float)cx, (float)cy - 340 }, { (float)cx - 300, (float)cy + 120 }, { (float)cx + 300, (float)cy + 120 }, ghostSkin);
    DrawCircle(cx, cy - 110, 190, ghostSkin);

    int leftEyeX = cx - 95; int rightEyeX = cx + 95; int eyeY = cy - 130;
    DrawEllipse(leftEyeX, eyeY, 80, 105, { 0, 0, 0, 255 });
    DrawEllipse(rightEyeX, eyeY, 80, 105, { 0, 0, 0, 255 });
    
    int pupilR = 28 + (sinf(elapsed * 60.0f) * 7);
    DrawCircle(leftEyeX + GetRandomValue(-18, 18), eyeY + GetRandomValue(-18, 18), pupilR, { 255, 0, 0, 255 });
    DrawCircle(rightEyeX + GetRandomValue(-18, 18), eyeY + GetRandomValue(-18, 18), pupilR, { 255, 0, 0, 255 });

    int mouthW = 130 + (elapsed * 35);
    int mouthH = 100 * (elapsed * 5.0f > 2.3f ? 2.3f : elapsed * 5.0f);
    DrawEllipse(cx, cy + 80 + (mouthH / 2), mouthW, mouthH, { 0, 0, 0, 255 });

    for (int i = 0; i < 65; i++) {
        int bx = cx - mouthW + (i * (mouthW * 2 / 65));
        int byStart = cy + 80;
        int byEnd = byStart + GetRandomValue(35, 120) + (int)(elapsed * 420.0f);
        if (byEnd > GetScreenHeight()) byEnd = GetScreenHeight();
        DrawLineEx({ (float)bx, (float)byStart }, { (float)bx, (float)byEnd }, (float)GetRandomValue(5, 12), { 120, 0, 0, 255 });
    }
}

int main() {
    const int defaultScreenWidth = 1280;
    const int defaultScreenHeight = 720;
    
    // 창 크기 조절 가능 플래그 부여 및 창 생성
    SetConfigFlags(FLAG_WINDOW_RESIZABLE);
    InitWindow(defaultScreenWidth, defaultScreenHeight, "Raylib 3D Horror - Blood Road Nightmare");

    Camera3D camera = { 0 };
    camera.position = { 0.0f, 20.0f, 30.0f };
    camera.target = { 0.0f, 0.0f, 0.0f };
    camera.up = { 0.0f, 1.0f, 0.0f };
    camera.fovy = 55.0f;
    camera.projection = CAMERA_PERSPECTIVE;

    Vector3 playerPosition = { 0.0f, 5.0f, 0.0f };
    Vector3 playerVelocity = { 0.0f, 0.0f, 0.0f };
    bool isGrounded = false;
    float playerRotation = 0.0f;
    float animationTime = 0.0f;

    float cameraAngleH = 0.0f;
    float cameraAngleV = 0.3f;
    float cameraRadius = 15.0f;

    bool jumpscareActive = false;
    float jumpscareTimer = 0.0f;
    const float TOTAL_JUMPSCARE_TIME = 3.0f;

    RainDrop rain[MAX_RAIN];
    for (int i = 0; i < MAX_RAIN; i++) {
        rain[i].position = { (float)GetRandomValue(-70, 70), (float)GetRandomValue(20, 60), (float)GetRandomValue(-70, 70) };
        rain[i].speed = (float)GetRandomValue(25, 45);
    }

    GhostAI ghosts[MAX_GHOSTS];
    for (int i = 0; i < MAX_GHOSTS; i++) {
        ghosts[i].position = { (float)GetRandomValue(-25, 25), 0.0f, (float)GetRandomValue(-40, 40) };
        ghosts[i].position.y = GetTerrainHeight(ghosts[i].position.x, ghosts[i].position.z);
        ghosts[i].rotation = 0.0f;
        ghosts[i].speed = 6.0f + (float)GetRandomValue(0, 2); 
        ghosts[i].isActive = true;
    }

    Color skyColor = { 10, 8, 12, 255 };

    DisableCursor();
    SetTargetFPS(60);

    while (!WindowShouldClose()) {
        float dt = GetFrameTime();

        // F11 누르면 전체화면과 기본 해상도(1280x720) 토글 전환
        if (IsKeyPressed(KEY_F11)) {
            if (!IsWindowFullscreen()) {
                int monitor = GetCurrentMonitor();
                SetWindowSize(GetMonitorWidth(monitor), GetMonitorHeight(monitor));
                ToggleFullscreen();
            } else {
                ToggleFullscreen();
                SetWindowSize(defaultScreenWidth, defaultScreenHeight);
            }
        }

        if (jumpscareActive) {
            jumpscareTimer -= dt;
            if (jumpscareTimer <= 0.0f) jumpscareActive = false;
            BeginDrawing();
            ClearBackground(BLACK);
            DrawHorrorJumpscare(jumpscareTimer, TOTAL_JUMPSCARE_TIME);
            EndDrawing();
            continue;
        }

        Vector2 mouseDelta = GetMouseDelta();
        cameraAngleH -= mouseDelta.x * 0.0025f;
        cameraAngleV += mouseDelta.y * 0.0025f;
        if (cameraAngleV > 1.4f)  cameraAngleV = 1.4f;
        if (cameraAngleV < -0.1f) cameraAngleV = -0.1f;

        Vector3 forward = { sinf(cameraAngleH), 0.0f, cosf(cameraAngleH) };
        Vector3 right = { cosf(cameraAngleH), 0.0f, -sinf(cameraAngleH) };

        Vector3 moveDir = { 0.0f, 0.0f, 0.0f };
        if (IsKeyDown(KEY_W)) moveDir = Vector3Add(moveDir, forward);
        if (IsKeyDown(KEY_S)) moveDir = Vector3Subtract(moveDir, forward);
        if (IsKeyDown(KEY_A)) moveDir = Vector3Add(moveDir, right);
        if (IsKeyDown(KEY_D)) moveDir = Vector3Subtract(moveDir, right);

        float currentMoveSpeed = IsKeyDown(KEY_LEFT_SHIFT) ? 34.0f : 20.0f;
        float currentSpeed = 0.0f;
        if (Vector3Length(moveDir) > 0) {
            moveDir = Vector3Normalize(moveDir);
            playerVelocity.x = moveDir.x * currentMoveSpeed;
            playerVelocity.z = moveDir.z * currentMoveSpeed;
            playerRotation = atan2f(moveDir.x, moveDir.z);
            currentSpeed = Vector3Length({playerVelocity.x, 0, playerVelocity.z});
            animationTime += dt * (currentSpeed * (IsKeyDown(KEY_LEFT_SHIFT) ? 0.7f : 0.45f));
        } else {
            playerVelocity.x *= 0.7f;
            playerVelocity.z *= 0.7f;
        }

        if (IsKeyPressed(KEY_SPACE) && isGrounded) {
            playerVelocity.y = JUMP_FORCE;
            isGrounded = false;
        }

        HandleCollision(playerPosition, playerVelocity, isGrounded, dt);
        Vector3 camForward = Vector3Normalize(Vector3Subtract(camera.target, camera.position));

        for (int i = 0; i < MAX_GHOSTS; i++) {
            if (!ghosts[i].isActive) continue;

            Vector3 toPlayer = Vector3Subtract(playerPosition, ghosts[i].position);
            toPlayer.y = 0; 
            float distToPlayer = Vector3Length(toPlayer);

            if (distToPlayer > RENDER_DISTANCE - 10) {
                float spawnAngle = cameraAngleH + (float)GetRandomValue(-15, 15) * 0.1f;
                ghosts[i].position.x = playerPosition.x + sinf(spawnAngle) * 55.0f;
                ghosts[i].position.z = playerPosition.z + cosf(spawnAngle) * 55.0f;
                ghosts[i].position.y = GetTerrainHeight(ghosts[i].position.x, ghosts[i].position.z);
                continue;
            }

            if (distToPlayer > 0.1f) {
                toPlayer = Vector3Normalize(toPlayer);
                ghosts[i].position.x += toPlayer.x * ghosts[i].speed * dt;
                ghosts[i].position.z += toPlayer.z * ghosts[i].speed * dt;
                ghosts[i].position.y = GetTerrainHeight(ghosts[i].position.x, ghosts[i].position.z);
                ghosts[i].rotation = atan2f(toPlayer.x, toPlayer.z);
            }

            if (distToPlayer < 3.8f) {
                jumpscareActive = true;
                jumpscareTimer = TOTAL_JUMPSCARE_TIME;
                ghosts[i].position = { playerPosition.x + (float)GetRandomValue(-50, 50), 0.0f, playerPosition.z + (float)GetRandomValue(-50, 50) };
                ghosts[i].position.y = GetTerrainHeight(ghosts[i].position.x, ghosts[i].position.z);
            }
        }

        camera.target = Vector3Add(playerPosition, {0.0f, 1.2f, 0.0f});
        camera.position.x = playerPosition.x - sinf(cameraAngleH) * cosf(cameraAngleV) * cameraRadius;
        camera.position.y = playerPosition.y + sinf(cameraAngleV) * cameraRadius + 1.2f;
        camera.position.z = playerPosition.z - cosf(cameraAngleH) * cosf(cameraAngleV) * cameraRadius;

        float cameraTerrainHeight = GetTerrainHeight(camera.position.x, camera.position.z);
        if (camera.position.y < cameraTerrainHeight + 1.5f) camera.position.y = cameraTerrainHeight + 1.5f;

        for (int i = 0; i < MAX_RAIN; i++) {
            rain[i].position.y -= rain[i].speed * dt;
            if (rain[i].position.y < GetTerrainHeight(rain[i].position.x, rain[i].position.z)) {
                rain[i].position.x = playerPosition.x + GetRandomValue(-70, 70);
                rain[i].position.z = playerPosition.z + GetRandomValue(-70, 70);
                rain[i].position.y = playerPosition.y + GetRandomValue(25, 55);
            }
        }

        BeginDrawing();
        ClearBackground(skyColor);
        BeginMode3D(camera);

            DrawHumanModel(playerPosition, playerRotation, animationTime, currentSpeed, isGrounded);

            for (int i = 0; i < MAX_GHOSTS; i++) {
                DrawWanderingGhost(ghosts[i].position, ghosts[i].rotation, GetTime(), playerPosition, camera.position, camForward, skyColor, (float)RENDER_DISTANCE);
            }

            int startX = ((int)playerPosition.x / 4) * 4 - RENDER_DISTANCE;
            int endX = ((int)playerPosition.x / 4) * 4 + RENDER_DISTANCE;
            int startZ = ((int)playerPosition.z / 4) * 4 - RENDER_DISTANCE;
            int endZ = ((int)playerPosition.z / 4) * 4 + RENDER_DISTANCE;

            for (int x = startX; x < endX; x += 4) {
                for (int z = startZ; z < endZ; z += 4) {
                    float fx = (float)x; float fz = (float)z;
                    Vector3 p1 = { fx,        GetTerrainHeight(fx, fz),        fz };
                    Vector3 p2 = { fx + 4.0f, GetTerrainHeight(fx + 4.0f, fz),        fz };
                    Vector3 p3 = { fx,        GetTerrainHeight(fx, fz + 4.0f), fz + 4.0f };
                    Vector3 p4 = { fx + 4.0f, GetTerrainHeight(fx + 4.0f, fz + 4.0f), fz + 4.0f };

                    float dist = Vector3Distance(playerPosition, p1);
                    if (dist > RENDER_DISTANCE) continue;

                    Color landColor = { 15, 20, 15, 255 }; 
                    bool isRoad = false;
                    int seed = (x * 17 + z * 31);

                    if (fx >= -5.0f && fx <= 5.0f) {
                        isRoad = true;
                        landColor = { 32, 32, 35, 255 };
                        if (fx >= -0.3f && fx <= 0.3f && ((int)(fz / 6) % 2 == 0)) {
                            landColor = { 210, 170, 30, 255 };
                        }
                    } 
                    else if (fx >= -25.0f && fx <= 25.0f) {
                        if (((int)(fx / 6) + (int)(fz / 6)) % 2 == 0) {
                            landColor = { 35, 25, 18, 255 };
                        } else {
                            landColor = { 28, 22, 16, 255 };
                        }
                    } 
                    else if (p1.y > 20.0f) {
                        landColor = { 30, 30, 35, 255 }; 
                    }

                    landColor = ApplyFlashlightAndFog(landColor, p1, camera.position, camForward, (float)RENDER_DISTANCE, skyColor);

                    DrawTriangle3D(p1, p3, p2, landColor);
                    DrawTriangle3D(p2, p3, p4, landColor);

                    if (seed % 19 == 0 && p1.y < 15.0f) {
                        Vector3 bloodPos = { p1.x + 2.0f, GetTerrainHeight(p1.x + 2.0f, p1.z + 2.0f), p1.z + 2.0f };
                        float bloodRadius = 0.6f + (float)(seed % 5) * 0.25f;
                        DrawRealisticBloodStain(bloodPos, bloodRadius, seed, camera.position, camForward, skyColor, (float)RENDER_DISTANCE);
                    }

                    if (!isRoad) {
                        if (fx >= -25.0f && fx <= 25.0f) {
                            if (seed % 7 == 0) {
                                Vector3 cropPos = { p1.x + 2.0f, p1.y + 0.4f, p1.z + 2.0f };
                                Color cropColor = ApplyFlashlightAndFog({ 40, 10, 10, 255 }, cropPos, camera.position, camForward, (float)RENDER_DISTANCE, skyColor);
                                DrawCube(cropPos, 0.2f, 0.8f, 0.2f, cropColor);
                            }
                            if (seed % 37 == 0) {
                                Vector3 weaponPos = { p1.x + 1.5f, GetTerrainHeight(p1.x + 1.5f, p1.z + 1.5f), p1.z + 1.5f };
                                DrawRealisticBloodStain(weaponPos, 1.4f, seed + 1, camera.position, camForward, skyColor, (float)RENDER_DISTANCE);
                                DrawDroppedWeapon(weaponPos, seed, camera.position, camForward, skyColor, (float)RENDER_DISTANCE);
                            }
                        } else {
                            if (seed % 47 == 0 && p1.y > -1.0f && p1.y < 18.0f) {
                                Vector3 treePos = { p1.x, GetTerrainHeight(p1.x, p1.z), p1.z };
                                DrawNatureTree(treePos, playerPosition, camera.position, camForward, skyColor, (float)RENDER_DISTANCE, seed);
                            } 
                            else if (seed % 89 == 0 && p1.y > 0.0f && p1.y < 8.0f) {
                                Vector3 housePos = { p1.x, GetTerrainHeight(p1.x, p1.z), p1.z };
                                DrawCountryHouse(housePos, playerPosition, camera.position, camForward, skyColor, (float)RENDER_DISTANCE, seed);
                            }
                        }
                    }
                }
            }

            for (int i = 0; i < MAX_RAIN; i++) {
                Color rainColor = ApplyFlashlightAndFog({ 110, 120, 140, 140 }, rain[i].position, camera.position, camForward, (float)RENDER_DISTANCE, BLANK);
                DrawLine3D(rain[i].position, Vector3Subtract(rain[i].position, {0, 0.8f, 0}), rainColor);
            }

        EndMode3D();

        DrawText("SURVIVE THE NIGHT - RURAL ROAD", 10, 10, 20, { 180, 0, 0, 255 });
        DrawText("Press F11 to Toggle Fullscreen", 10, GetScreenHeight() - 30, 16, LIGHTGRAY);
        EndDrawing();
    }

    CloseWindow();
    return 0;
}