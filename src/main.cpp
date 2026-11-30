#include "raylib.h"
#define RAYGUI_IMPLEMENTATION
#include "raygui.h"
#include <cmath>
#include <vector>
#include <raymath.h>
#include <iostream>

using std::vector;

void GenerateWater();
void HandleWaterDraw();
void UpdateObjects(float dt);
void DrawUI();

struct Column {
    float targetHeight;
    float height;
    float velocity;
};

const int screenWidth = 1200;
const int screenHeight = 700;
const float spacing = 5.0f;
const int columnCount = static_cast<int>((screenWidth / spacing) + 1);
const float targetHeight = screenHeight - 150;
std::vector<Column> columns(columnCount, { targetHeight, targetHeight, 0.0f });
std::vector<Vector2> splinePoints(columnCount + 2);

float damping = 0.035f;  
float stiffnessK = 0.025f;
float spread = 0.25f;    
float gravity = 500.0f;  
float waterDensity = 1.0f;
float splashFactor = 0.15;
float waterDrag = 0.95f; 

float mass = 1.5f;        
float volume = 10.0f;     
float objectScale = 50.0f;

struct Object {
    float mass;
    float volume;
    Vector2 position;
    Texture2D texture;
    Vector2 scale;
    Vector2 velocity;
    bool wasInWater = false;

    void Update(float dt) {
        velocity.y += gravity * dt;

        int colIndex = static_cast<int>(position.x / spacing);
        colIndex = static_cast<int>(Clamp(static_cast<float>(colIndex), 0.0f, static_cast<float>(columnCount - 1)));

        float waterSurfaceY = columns[colIndex].height;
        float rockBottomY = position.y + (scale.y / 2.0f);

        bool isInWater = (rockBottomY > waterSurfaceY);

        if (isInWater) {
            if (!wasInWater) {
                columns[colIndex].velocity += velocity.y * splashFactor;
            }

            float submergedDepth = rockBottomY - waterSurfaceY;
            float submergedRatio = Clamp(submergedDepth / scale.y, 0.0f, 1.0f);

            float buoyantForce = (volume * submergedRatio) * waterDensity * gravity;
            float buoyantAccel = buoyantForce / mass;

            velocity.y -= buoyantAccel * dt;

            velocity.x *= waterDrag;
            velocity.y *= waterDrag;
        }

        wasInWater = isInWater;

        position.x += velocity.x * dt;
        position.y += velocity.y * dt;

        float floorY = screenHeight - (scale.y / 2.0f);
        if (position.y > floorY) {
            position.y = floorY;
            velocity.y = 0.0f;
        }

        Rectangle src = {0, 0, (float)texture.width, (float)texture.height};
        Rectangle dest = {position.x, position.y, scale.x, scale.y};
        Vector2 origin = {scale.x / 2.0f, scale.y / 2.0f};
        DrawTexturePro(texture, src, dest, origin, 0.0f, WHITE);
    }
};

vector<Object> objects;

int main() {
    InitWindow(screenWidth, screenHeight, "Raylib stuff - Physics Sandbox");
    SetTargetFPS(60);
    Font defaultFont = LoadFontEx("C:/Users/prash/AppData/Local/Microsoft/Windows/Fonts/Comfortaa-VariableFont_wght.ttf", 48, 0, 0);
    SetTextureFilter(defaultFont.texture, TEXTURE_FILTER_BILINEAR);
    Texture2D rockTex = LoadTexture("assets/Rock.png");

    while (!WindowShouldClose()) {
        float dt = GetFrameTime();
        GenerateWater();

        BeginDrawing();
            ClearBackground(RAYWHITE);
            UpdateObjects(dt);
            HandleWaterDraw();
            DrawUI();
        EndDrawing();

        if (IsKeyPressed(KEY_SPACE)) {
            Vector2 mousePos = GetMousePosition();
            objects.push_back({mass, volume, mousePos, rockTex, {objectScale, objectScale}, {0.0f, 0.0f}});
        }
        if (IsKeyPressed(KEY_C)) {
            objects.clear();
        }
    }

    UnloadFont(defaultFont);
    UnloadTexture(rockTex);
    CloseWindow();
    return 0;
}

void DrawUI() {
    DrawRectangle(10, 10, 740, 175, Fade(LIGHTGRAY, 0.75f));
    DrawRectangleLines(10, 10, 740, 175, GRAY);

    GuiSlider(Rectangle{ 110, 20, 180, 20 }, "Mass", TextFormat("%.1f", mass), &mass, 0.1f, 100.0f);
    GuiSlider(Rectangle{ 110, 50, 180, 20 }, "Volume", TextFormat("%.1f", volume), &volume, 0.1f, 100.0f);
    GuiSlider(Rectangle{ 110, 80, 180, 20 }, "Scale", TextFormat("%.0f", objectScale), &objectScale, 15.0f, 150.0f);
    GuiSlider(Rectangle{ 110, 110, 180, 20 }, "Gravity", TextFormat("%.0f", gravity), &gravity, 0.0f, 2000.0f);
    GuiSlider(Rectangle{ 110, 140, 180, 20 }, "Water Density", TextFormat("%.2f", waterDensity), &waterDensity, 0.1f, 5.0f);

    GuiSlider(Rectangle{ 460, 20, 180, 20 }, "Damping", TextFormat("%.3f", damping), &damping, 0.005f, 0.25f);
    GuiSlider(Rectangle{ 460, 50, 180, 20 }, "Tension (k)", TextFormat("%.3f", stiffnessK), &stiffnessK, 0.005f, 0.15f);
    GuiSlider(Rectangle{ 460, 80, 180, 20 }, "Wave Spread", TextFormat("%.3f", spread), &spread, 0.01f, 0.45f);
    GuiSlider(Rectangle{ 460, 110, 180, 20 }, "Splash Force", TextFormat("%.2f", splashFactor), &splashFactor, 0.0f, 1.0f);
    GuiSlider(Rectangle{ 460, 140, 180, 20 }, "Water Drag", TextFormat("%.3f", waterDrag), &waterDrag, 0.80f, 0.999f);

    mass = Clamp(mass, 0.1f, 100.0f);
    damping = Clamp(damping, 0.005f, 0.25f);
    stiffnessK = Clamp(stiffnessK, 0.005f, 0.15f);
    spread = Clamp(spread, 0.01f, 0.45f);

    DrawText("SPACE: Spawn Object | C: Clear Objects", 770, 20, 18, DARKGRAY);
}

void GenerateWater() {
    for (int i = 0; i < columnCount; i++) {
        float displacement = columns[i].targetHeight - columns[i].height;
        float accel = (stiffnessK * displacement) - (damping * columns[i].velocity);
        columns[i].velocity += accel;
        columns[i].height += columns[i].velocity;
    }

    vector<float> leftDelta(columnCount, 0.0f);
    vector<float> rightDelta(columnCount, 0.0f);

    for (int pass = 0; pass < 8; pass++) {
        for (int i = 0; i < columnCount; i++) {
            if (i > 0) {
                float deltaHeight = spread * (columns[i].height - columns[i - 1].height);
                leftDelta[i] = deltaHeight;
                columns[i - 1].velocity += leftDelta[i];
            }
            if (i < columnCount - 1) {
                float deltaHeight = spread * (columns[i].height - columns[i + 1].height);
                rightDelta[i] = deltaHeight;
                columns[i + 1].velocity += rightDelta[i];
            }
        }
        for (int i = 0; i < columnCount; i++) {
            if (i > 0) {
                columns[i - 1].height += leftDelta[i];
            }
            if (i < columnCount - 1) {
                columns[i + 1].height += rightDelta[i];
            }
        }
    }
}

void HandleWaterDraw() {
    splinePoints[0] = { 0.0f, columns[0].height };
    for (int i = 0; i < columnCount; i++) {
        splinePoints[i + 1] = { i * spacing, columns[i].height };
    }
    splinePoints[columnCount + 1] = { (columnCount - 1) * spacing, columns[columnCount - 1].height };
    Color waterFill = ColorAlpha(BLUE, 0.6f);
    for (int i = 0; i < columnCount - 1; i++) {
        Vector2 topLeft     = splinePoints[i + 1];
        Vector2 topRight    = splinePoints[i + 2];
        Vector2 bottomLeft  = { topLeft.x, static_cast<float>(screenHeight) };
        Vector2 bottomRight = { topRight.x, static_cast<float>(screenHeight) };

        DrawTriangle(topLeft, bottomLeft, topRight, waterFill);
        DrawTriangle(topRight, bottomLeft, bottomRight, waterFill);
    }
    DrawSplineCatmullRom(
        splinePoints.data(),
        static_cast<int>(splinePoints.size()),
        5.0f,
        BLUE
    );
}

void UpdateObjects(float dt) {
    for (Object& o : objects) {
        o.Update(dt);
    }
}
