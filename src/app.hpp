#pragma once

#include "utils.hpp"
#include "raylib.h"
#include <math.h>
#include <algorithm>
#include <vector>
#include <fstream>
#include <iostream>

class App {
public:
    const float SCREEN_HEIGHT = 600;
    const float SCREEN_WIDTH = SCREEN_HEIGHT * 16 / 9;

    App() {
        SetConfigFlags(FLAG_WINDOW_RESIZABLE);
        InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT, "Sticky Ball game");
        // SetTargetFPS(60);

        camera.offset = Vector2{SCREEN_WIDTH / 2, SCREEN_HEIGHT / 2},
        camera.zoom = 1;

        loadMap();
        gameLoop();
    }
    ~App() {
        CloseWindow();
    }
private:
    const float GRAVITY = 9.8 * 200;
    const float JUMP_HEIGHT = 200;
    const float CAMERA_STIFFNESS = 2.5f;
    const float DRAG = 2.5f;
    const float BALL_RADIUS = 20.0f;
    const Rectangle final_block = {1800, -3720, 80, 40};

    Camera2D camera = {};
    Vector2 ball_velocity = {};
    Vector2 ball_pos = {};
    Vector2 eye_pos = {};

    std::vector<Rectangle> map;
    float time_elapsed = 0;
    bool is_game_over = false;
    bool editor_mode = false;

    void update() {
        if (IsKeyPressed(KEY_F) || IsKeyPressed(KEY_F11)) {
            ToggleFullscreen();
        }

        if (IsWindowResized()) {
            camera.zoom = std::max(1.0f * GetScreenHeight() / SCREEN_HEIGHT, 1.0f * GetScreenWidth() / SCREEN_WIDTH);
            camera.offset = Vector2{.5f * GetScreenWidth(), .5f * GetScreenHeight()};
        }

        if (IsKeyPressed(KEY_X)) {
            // editor_mode = !editor_mode;
            camera.zoom = 1;
        }

        if (editor_mode) {
            buildMap();
            return;
        }

        if (IsKeyDown(KEY_LEFT_CONTROL) && IsKeyPressed(KEY_R)) {
            ball_pos = {};
            time_elapsed = 0.0f;
            is_game_over = false;
        }

        float delta_t = GetFrameTime();
        if (is_game_over) {
            camera.target += CAMERA_STIFFNESS * delta_t * (ball_pos - camera.target);
            return;
        }

        bool is_stuck = false;
        Vector2 normal = {0, 0};
        time_elapsed += delta_t;
        auto mouse_pos = GetScreenToWorld2D(GetMousePosition(), camera);

        for (auto rec: map) {
            if (!CheckCollisionCircleRec(ball_pos, BALL_RADIUS, rec)) {
                continue;
            }

            float x = fmax(0.0f, ball_pos.x - rec.x - rec.width);
            x = fmin(x, ball_pos.x - rec.x);

            float y = fmax(0.0f, ball_pos.y - rec.y - rec.height);
            y = fmin(y, ball_pos.y - rec.y);

            normal = UnitVector({x, y});

            ball_velocity = {};
            is_stuck = true;
            break;
        }

        if (!is_stuck) {
            if (CheckCollisionCircleRec(ball_pos, BALL_RADIUS, final_block)) {
                is_game_over = true;
            }

            ball_velocity.y += GRAVITY * delta_t;
            ball_velocity -= DRAG * ball_velocity * delta_t;
        }
        else if (IsMouseButtonPressed(MouseButton::MOUSE_BUTTON_LEFT)) {
            Vector2 direction = UnitVector(mouse_pos - ball_pos);

            if (VectorDot(normal, direction) > 0.0f) {
                static const float JUMP_VELOCITY = sqrtf(2 * GRAVITY * JUMP_HEIGHT);
                ball_velocity = JUMP_VELOCITY * direction;
            }
        }

        ball_pos += ball_velocity * delta_t;
        camera.target += CAMERA_STIFFNESS * delta_t * (ball_pos - camera.target);

        Vector2 eye_target_pos = mouse_pos - ball_pos;
        if (is_stuck && VectorDot(eye_target_pos, normal) <= 0.0f) {
            eye_target_pos = 0.125 * BALL_RADIUS * normal;
        }
        else if (VectorLength(eye_target_pos) > 0.25f * BALL_RADIUS) {
            eye_target_pos = 0.3f * BALL_RADIUS * UnitVector(eye_target_pos);
        }
        eye_pos += 0.125 * (eye_target_pos - eye_pos);
    }

    void draw() {
        BeginDrawing();
        ClearBackground({144, 196, 255, 255});

        BeginMode2D(camera);
        {
            for (auto rect : map) {
                DrawRectangleRec(rect, LIME);
                rect.y += 7;
                rect.height -= 7;
                DrawRectangleRec(rect, DARKBROWN);
            }

            DrawRectangleRec(final_block, is_game_over ? RED : BLACK);
            DrawCircleV(ball_pos, BALL_RADIUS, BLUE);
            DrawCircleV(ball_pos + eye_pos, 0.5f * BALL_RADIUS, WHITE);
            DrawCircleV(ball_pos + eye_pos, 0.2f * BALL_RADIUS, BLACK);
        }
        EndMode2D();

        if (is_game_over) {
            DrawText("🎉🎉 You got stuck 🎉🎉", 100, 50, 32, YELLOW);
        }

        auto minutes = std::to_string(int(time_elapsed / 60));
        auto seconds = std::to_string(int(time_elapsed) % 60);
        DrawText((minutes + ":" + seconds).c_str(), 10, 10, 20, BLACK);
        EndDrawing();
    }

    void gameLoop() {
        while (!WindowShouldClose()) {
            update();
            draw();
        }
    }

    void buildMap() {
        static Vector2 down_point = {0,0};
        static bool is_down = false;

        float delta_t = GetFrameTime();
        auto mouse_pos = GetScreenToWorld2D(GetMousePosition(), camera);

        camera.zoom *= 1.0f + 0.1f * GetMouseWheelMove();

        if (IsMouseButtonPressed(MouseButton::MOUSE_BUTTON_LEFT)) {
            is_down = true;
            down_point = mouse_pos;
            map.push_back({down_point.x, down_point.y, 0, 0});
        }
        if (IsMouseButtonDown(MouseButton::MOUSE_BUTTON_MIDDLE)) {
            camera.target -= GetMouseDelta() / camera.zoom;
        }
        if (IsMouseButtonReleased(MouseButton::MOUSE_BUTTON_LEFT)) {
            is_down = false;
        }
        if (IsMouseButtonDown(MouseButton::MOUSE_BUTTON_RIGHT)) {
            for (int i=0; i<map.size(); i++) {
                if (!CheckCollisionCircleRec(mouse_pos, 1, map[i])) {
                    continue;
                }

                std::swap(map[i], map.back());
                map.pop_back();
                break;
            }
        }
        if (IsKeyPressed(KEY_S)) {
            saveMap();
        }

        if (is_down) {
            map.back().y = fmin(down_point.y, mouse_pos.y);
            map.back().x = fmin(down_point.x, mouse_pos.x);
            map.back().height = fabs(mouse_pos.y - down_point.y);
            map.back().width = fabs(mouse_pos.x - down_point.x);
        }
    }

    void saveMap() {
        try
        {
            std::ofstream f("map.txt");
            for (auto rec: map) {
                f << rec.x << ' ' << rec.y << ' ' << rec.width << ' ' << rec.height << '\n';
            }
            std::clog << "Map saved\n";
        }
        catch(const std::exception& e)
        {
            std::cerr << e.what() << '\n';
        }
    }
    void loadMap() {
        try
        {
            std::ifstream f("../map.txt");
            while (f.good()) {
                Rectangle rec;
                f >> rec.x >> rec.y >> rec.width >> rec.height;
                map.push_back(rec);
            }
        }
        catch(const std::exception& e)
        {
            std::cerr << e.what() << '\n';
        }
    }
};
