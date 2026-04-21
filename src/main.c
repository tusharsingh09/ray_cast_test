#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>

#include <stdio.h>
#include <stdlib.h>

#include <math.h>
#define PI 3.14159265

#define min(a, b) ((a>=b)?(b):(a))

#define CELL_SIZE 64
#define CAMERA_SIZE 16

static SDL_Window *window;
static SDL_Renderer *renderer;
static uint8_t running;

#define MAPX 8
#define MAPY 8

// grid
static uint8_t map[MAPX * MAPY] = {
    1, 1, 1, 1, 1, 1, 1, 1,
    1, 0, 0, 0, 0, 0, 0, 1,
    1, 0, 0, 1, 1, 0, 0, 1,
    1, 0, 0, 1, 1, 0, 0, 1,
    1, 0, 0, 0, 0, 0, 0, 1,
    1, 0, 0, 0, 1, 0, 0, 1,
    1, 0, 0, 0, 1, 0, 0, 1,
    1, 1, 1, 1, 1, 1, 1, 1,
}; 

void draw_grid(void);
static inline uint8_t has_wall_at(int16_t x, int16_t y){
    return map[(int)floor(x/CELL_SIZE) + (int)floor(y/CELL_SIZE) * MAPX];
}

// -- camera --

#define FOV PI/1.5
#define NUM_RAYS 2

static uint16_t cx = 100, cy= 200;
static SDL_FRect camera_rect;
static float ca = 1000*PI; // camera angle

static uint8_t facing_up, facing_down;
static uint8_t facing_right, facing_left;

void draw_camera(void);
void camera_forward(void);
void camera_backward(void);

// -- rays --
static int32_t rx, ry;
uint16_t draw_rays(float angle);

// -- main scene --
#define SCENE_X (CELL_SIZE * MAPX)
#define SCENE_Y 260
#define BAR_WIDTH 8
#define SCENE_CENTER (SCENE_X + NUM_RAYS/2 * BAR_WIDTH)

static uint16_t heights[NUM_RAYS];
void draw_bars(float angle);

int main(int argc, char* argv[]) {
    SDL_Init(SDL_INIT_VIDEO);
    running = 1;
    window = SDL_CreateWindow("Window", 640, 520, SDL_WINDOW_RESIZABLE);
    renderer = SDL_CreateRenderer(window, NULL);

    camera_rect =(SDL_FRect){cx, cy, CAMERA_SIZE, CAMERA_SIZE}; 

    while(running){
        SDL_Event e;
        while(SDL_PollEvent(&e)){
            if(e.type == SDL_EVENT_QUIT) running = 0;
            if(e.type == SDL_EVENT_KEY_DOWN){
                if(e.key.scancode == SDL_SCANCODE_ESCAPE) running = false;
                if(e.key.scancode == SDL_SCANCODE_W) camera_forward();
                if(e.key.scancode == SDL_SCANCODE_S) camera_backward();
                if(e.key.scancode == SDL_SCANCODE_A) ca -= 2*PI/360*5;
                if(e.key.scancode == SDL_SCANCODE_D) ca += 2*PI/360*5;
            }
        }

        SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
        SDL_RenderClear(renderer);

        draw_grid();
        for(uint8_t i = 0; i < NUM_RAYS/2; i++){
            heights[NUM_RAYS/2+i] = draw_rays(ca + FOV/30*i);
            heights[NUM_RAYS/2-i] = draw_rays(ca - FOV/30*i);
        }
        draw_camera();
        draw_bars(ca);
        SDL_RenderPresent(renderer);
    }

    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}

void draw_camera(void){
    // camera_rect = (SDL_FRect){cx-CAMERA_SIZE/2, cy-CAMERA_SIZE/2, CAMERA_SIZE, CAMERA_SIZE};
    // SDL_SetRenderDrawColor(renderer, 255, 0, 0, 255);
    // SDL_RenderFillRect(renderer, &camera_rect);
    SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
    SDL_RenderLine(renderer, cx, cy, cx+25*cos(ca), cy+25*sin(ca));

    /*
    if(cx >= MAPX * CELL_SIZE - CELL_SIZE) cx = MAPX * CELL_SIZE;
    if(cy >= MAPY * CELL_SIZE - CELL_SIZE) cy = MAPY * CELL_SIZE;

    if(cx <= CELL_SIZE) cx = CELL_SIZE;
    if(cy <= CELL_SIZE) cy = CELL_SIZE;
    */
    ca = fmod(ca, 2*PI);
    if(ca <= 0) ca = 2*PI + ca;

    if(has_wall_at(cx, cy)){
        if(facing_right){
            
        }
        if(facing_left){

        }
        if(facing_down){

        }
        if(facing_up){
            
        }
    }
}

void camera_forward(void){
    cx += 5 * cos(ca);
    cy += 5 * sin(ca);
}

void camera_backward(void){
    cx -= 5 * cos(ca);
    cy -= 5 * sin(ca);
}

void draw_grid(void){
    SDL_SetRenderDrawColor(renderer, 255, 0, 0, 255);
    SDL_FRect rect;
    for(uint8_t i = 0; i < MAPX; i++){
        for(uint8_t j = 0; j < MAPY; j++){
            rect = (SDL_FRect){i*CELL_SIZE + 1, j*CELL_SIZE + 1, CELL_SIZE - 1, CELL_SIZE - 1};
            if(map[i + j * MAPX]) SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
            else SDL_SetRenderDrawColor(renderer, 100, 100, 100, 255);
            SDL_RenderFillRect(renderer, &rect);
        }
    }
}

uint16_t draw_rays(float camera_angle){
    // final horizontal and vertical hits
    int32_t hitX_h, hitY_h;
    int32_t hitX_v, hitY_v;

    // reuse these
    int32_t yn, xn;
    int32_t xstep, ystep;

    // -- horizontal intersection --
    facing_down = ((fmod(camera_angle, 2*PI) < PI) && (fmod(camera_angle, 2*PI) > 0));
    // facing_up = ((fmod(camera_angle, 2*PI) > PI) && (fmod(camera_angle, 2*PI) < 2*PI));
    facing_up = !facing_down;

    if(facing_down) yn = (floor(cy/CELL_SIZE) * CELL_SIZE) + CELL_SIZE;
    else if (facing_up) yn = (floor(cy/CELL_SIZE) * CELL_SIZE) - 1;
    xn = cx + (yn - cy)/tan(fmod(camera_angle, 2*PI));

    if(facing_up) ystep = -CELL_SIZE;
    if(facing_down) ystep = CELL_SIZE;
    xstep = ystep/tan(fmod(camera_angle, 2*PI));
    
    for(int8_t i = 0; i<MAPX; i++)
        if(has_wall_at(xn + i*xstep, yn + i*ystep)){
            hitX_h = xn+i*xstep;
            hitY_h = yn+i*ystep;
            i=MAPX;
        }

    SDL_SetRenderDrawColor(renderer, 0, 0, 255, 255);
    // SDL_RenderLine(renderer, cx, cy, xn, yn);
    SDL_RenderLine(renderer, cx, cy, hitX_h, hitY_h);

    // -- vertical intersection --
    facing_right = ((fmod(camera_angle, 2*PI) < 0.5*PI) || (fmod(camera_angle, 2*PI) > 1.5*PI));
    facing_left = !facing_right;
    if(facing_right) xn = floor(cx/CELL_SIZE) * CELL_SIZE + CELL_SIZE;
    else if(facing_left) xn = floor(cx/CELL_SIZE) * CELL_SIZE - 1;
    yn = cy + (cx - xn) * tan(-fmod(camera_angle, 2*PI));

    if(facing_right) xstep = CELL_SIZE;
    if(facing_left) xstep = -CELL_SIZE;
    ystep = xstep * tan(camera_angle);

    for(int8_t i = 0; i<MAPY; i++)
        if(has_wall_at(xn + i*xstep, yn + i*ystep)){
            hitX_v = xn+i*xstep;
            hitY_v = yn+i*ystep;
            i=MAPX;
        }

    SDL_SetRenderDrawColor(renderer, 255, 0, 0, 255);
    // SDL_RenderLine(renderer, cx, cy, xn, yn);
    // SDL_RenderLine(renderer, cx, cy, hitX_v, hitY_v);

    int16_t lh, lv;
    lh = sqrt( abs(cx-hitX_h)*abs(cx-hitX_h) + abs(cy-hitY_h)*abs(cy-hitY_h) );
    lv = sqrt( abs(cx-hitX_v)*abs(cx-hitX_v) + abs(cy-hitY_v)*abs(cy-hitY_v) );

    SDL_SetRenderDrawColor(renderer, 255, 0, 0, 255);
    if(lh >= lv){
        SDL_RenderLine(renderer, cx, cy, hitX_v, hitY_v);
        rx = hitX_v;
        ry = hitY_v;
    } else {
        rx = hitX_h;
        ry = hitY_h;
    }
    SDL_RenderLine(renderer, cx, cy, rx, ry);

    printf("%f (%d, %d) \n", camera_angle, rx, ry);

    return min(lv, lh) * cos(ca - camera_angle);
}

void draw_bars(float angle){
    SDL_FRect rect;
    rect.w = BAR_WIDTH;
    
    int16_t max = 250;

    float darkness = 0;

    for(uint8_t i = 0; i < NUM_RAYS; i++){
        rect.x = SCENE_X + i * BAR_WIDTH;
        rect.h = (max - heights[i]);
        rect.y = SCENE_Y - rect.h/2;
        darkness = rect.h/max;

        if(heights[i] > max) heights[i] = heights[i-1];
        SDL_SetRenderDrawColor(renderer, 255*darkness, 255*darkness, 0, 255);
        SDL_RenderFillRect(renderer, &rect);
    }
}