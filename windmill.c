#include <SDL2/SDL.h>
#include <SDL2/SDL_opengl.h>
#include <stdio.h>
#include <stdbool.h>
#include <math.h>
#include <time.h>
#include <stdlib.h>

#ifndef M_PI
    #define M_PI 3.14159265358979323846
#endif

typedef struct {
    float x, y;
} Point;

// Estado global
Point *points = NULL;
int pointCount = 0;
int pointCapacity = 10;

void add_point(float x, float y) {
    if (pointCount >= pointCapacity) {
        pointCapacity *= 2;
        points = realloc(points, sizeof(Point) * pointCapacity);
    }
    points[pointCount].x = x;
    points[pointCount].y = y;
    pointCount++;
}

float normalizeAngle(float angle) {
    while (angle < 0) angle += (float)M_PI;
    while (angle >= (float)M_PI) angle -= (float)M_PI;
    return angle;
}

void draw_circle(float cx, float cy, float r, int num_segments) {
    glBegin(GL_TRIANGLE_FAN);
    glVertex2f(cx, cy);
    for (int i = 0; i <= num_segments; i++) {
        float theta = 2.0f * 3.1415926f * (float)i / (float)num_segments;
        glVertex2f(cx + r * cosf(theta), cy + r * sinf(theta));
    }
    glEnd();
}

int main(int argc, char* argv[]) {
    if (SDL_Init(SDL_INIT_VIDEO) < 0) return 1;

    SDL_Window* window = SDL_CreateWindow("IMO Windmill C/SDL2/OpenGL",
                                          SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                                          1000, 800, SDL_WINDOW_OPENGL | SDL_WINDOW_SHOWN);

    SDL_GLContext glContext = SDL_GL_CreateContext(window);
    
    // Configuración básica de OpenGL
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(0, 1000, 800, 0, -1, 1); // Voltear Y para que coincida con coordenadas de ventana
    glMatrixMode(GL_MODELVIEW);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    points = malloc(sizeof(Point) * pointCapacity);
    srand(time(NULL));

    // Puntos iniciales
    for (int i = 0; i < 3; i++) {
        add_point(200.0f + (rand() % 600), 200.0f + (rand() % 400));
    }

    int pivotIdx = 0;
    float lineAngle = 0.0f;
    float rotationSpeed = 0.015f;
    bool running = true;

    while (running) {
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_QUIT) running = false;
            if (event.type == SDL_MOUSEBUTTONDOWN) {
                if (event.button.button == SDL_BUTTON_LEFT) {
                    add_point((float)event.button.x, (float)event.button.y);
                }
            }
        }

        // Lógica del Molino (Windmill Logic)
        if (pivotIdx != -1 && pointCount > 1) {
            int nextPivot = -1;
            float minDiff = 1e9;
            Point p1 = points[pivotIdx];

            for (int i = 0; i < pointCount; i++) {
                if (i == pivotIdx) continue;

                float angleToPoint = atan2f(points[i].y - p1.y, points[i].x - p1.x);
                float normAngleToPoint = normalizeAngle(angleToPoint);
                float normCurrentLine = normalizeAngle(lineAngle);

                float diff = normAngleToPoint - normCurrentLine;
                if (diff <= 0) diff += (float)M_PI;

                if (diff < minDiff) {
                    minDiff = diff;
                    nextPivot = i;
                }
            }

            if (nextPivot != -1 && minDiff < rotationSpeed) {
                pivotIdx = nextPivot;
                lineAngle = normalizeAngle(atan2f(points[nextPivot].y - p1.y, 
                                                 points[nextPivot].x - p1.x) + 0.001f);
            } else {
                lineAngle += rotationSpeed;
            }
        }

        // Renderizado
        glClearColor(0.04f, 0.04f, 0.06f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);

        // Dibujar Recta
        if (pivotIdx != -1) {
            float len = 1500.0f;
            float dx = cosf(lineAngle) * len;
            float dy = sinf(lineAngle) * len;
            Point p = points[pivotIdx];

            glColor4f(0.4f, 1.0f, 0.4f, 0.7f);
            glBegin(GL_LINES);
                glVertex2f(p.x - dx, p.y - dy);
                glVertex2f(p.x + dx, p.y + dy);
            glEnd();
        }

        // Dibujar Puntos
        for (int i = 0; i < pointCount; i++) {
            if (i == pivotIdx) {
                glColor3f(1.0f, 0.0f, 0.0f);
                draw_circle(points[i].x, points[i].y, 8.0f, 20);
            } else {
                glColor3f(1.0f, 1.0f, 1.0f);
                draw_circle(points[i].x, points[i].y, 4.0f, 12);
            }
        }

        SDL_GL_SwapWindow(window);
        SDL_Delay(16); // ~60 FPS
    }

    free(points);
    SDL_GL_DeleteContext(glContext);
    SDL_DestroyWindow(window);
    SDL_Quit();

    return 0;
}