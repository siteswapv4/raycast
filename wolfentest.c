#define SDL_MAIN_USE_CALLBACKS
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>

#define WINDOW_NAME "example"
static int WINDOW_WIDTH = 512;
static int WINDOW_HEIGHT = 448;

#define MAP_WIDTH 8
#define MAP_HEIGHT 8

#define ANGLE_INCREMENT 0.05f
#define POSITION_INCREMENT 0.1f

#define FOV (SDL_PI_F / 3.0f)

static const int MAP[MAP_WIDTH * MAP_HEIGHT] = {
    1,1,1,2,1,1,1,1,
    1,0,0,0,0,0,0,1,
    1,0,0,0,0,2,2,2,
    1,0,0,0,0,0,0,1,
    1,0,0,0,0,0,0,1,
    1,0,0,0,0,0,0,1,
    1,0,0,0,0,0,0,1,
    1,1,1,1,1,1,1,1
};

typedef struct AppState
{
    SDL_Renderer* renderer;
    SDL_Window* window;
    
    SDL_FPoint position;
    float angle;
}AppState;

SDL_FPoint GetWallPosition(const int* map, int map_width, int map_height, SDL_FPoint player_position, float ray_angle)
{
    float rayX = player_position.x;
    float rayY = player_position.y;

    float stepSize = 0.02f; 
    float dx = SDL_cosf(ray_angle) * stepSize;
    float dy = SDL_sinf(ray_angle) * stepSize;

    while (true)
    {
        int mx = (int)rayX;
        int my = (int)rayY;

        if (mx < 0 || my < 0 || mx >= map_width || my >= map_height)
            break;

        if (map[my * map_width + mx] > 0)
        {
            return (SDL_FPoint){rayX, rayY};
        }

        rayX += dx;
        rayY += dy;
    }

    return (SDL_FPoint){rayX, rayY};
}

float GetWallDistance(SDL_FPoint wall, SDL_FPoint player, float angle)
{
    float dx = wall.x - player.x;
    float dy = wall.y - player.y;
    float dist = SDL_sqrtf(dx * dx + dy * dy);

    return dist * SDL_cosf(angle);
}

SDL_Color GetWallColor(const int* map, int map_width, int map_height, SDL_FPoint wall, float distance)
{
    SDL_Point int_wall = { (int)wall.x, (int)wall.y };

    SDL_Color baseColor;

    switch (map[int_wall.y * map_width + int_wall.x])
    {
        case 1:
            baseColor = (SDL_Color){180, 180, 200, 255};
            break;
        case 2:
            baseColor = (SDL_Color){200, 80, 60, 255};
            break;
        default:
            baseColor = (SDL_Color){255, 255, 255, 255};
            break;
    }

    float shade = 1.0f / (1.0f + (distance * 0.1f));

    baseColor.r = (Uint8)(baseColor.r * shade);
    baseColor.g = (Uint8)(baseColor.g * shade);
    baseColor.b = (Uint8)(baseColor.b * shade);

    return baseColor;
}

void DrawLine(SDL_Renderer* renderer, int x, float distance, SDL_Color color)
{
    if (distance <= 0.0f) distance = 0.01f;
    int wallHeight = (int)(WINDOW_HEIGHT / distance);

    int startY = (WINDOW_HEIGHT / 2.0f) - (wallHeight / 2);
    int endY   = (WINDOW_HEIGHT / 2.0f) + (wallHeight / 2);

    SDL_FRect rect = {x, startY, 1, endY - startY};
    SDL_SetRenderDrawColor(renderer, color.r, color.g, color.b, color.a);
    SDL_RenderFillRect(renderer, &rect);
}

void DrawSky(SDL_Renderer* renderer)
{
    SDL_SetRenderDrawColor(renderer, 150, 150, 150, 255);
    SDL_FRect rect = {0.0f, 0.0f, WINDOW_WIDTH, WINDOW_HEIGHT / 2.0f};
    SDL_RenderFillRect(renderer, &rect);
}

void DrawGround(SDL_Renderer* renderer)
{
    SDL_SetRenderDrawColor(renderer, 60, 40, 30, 255);
    SDL_FRect rect = {0.0f, WINDOW_HEIGHT / 2.0f, WINDOW_WIDTH, WINDOW_HEIGHT / 2.0f};
    SDL_RenderFillRect(renderer, &rect);
}

void RenderGame(AppState* app)
{
    DrawSky(app->renderer);
    DrawGround(app->renderer);
    
    for (int x = 0; x < WINDOW_WIDTH; x++)
    {
        float rayAngle = app->angle - (FOV / 2.0f) + ((float)x / WINDOW_WIDTH) * FOV;
        SDL_FPoint wall = GetWallPosition(MAP, MAP_WIDTH, MAP_HEIGHT, app->position, rayAngle);

        float rawDistance = SDL_sqrtf((wall.x - app->position.x) * (wall.x - app->position.x) +
                                      (wall.y - app->position.y) * (wall.y - app->position.y));

        float correctedDistance = rawDistance * SDL_cosf(rayAngle - app->angle);

        SDL_Color color = GetWallColor(MAP, MAP_WIDTH, MAP_HEIGHT, wall, correctedDistance);
        DrawLine(app->renderer, x, correctedDistance, color);
    }
}

bool IsWallAt(const int* map, int map_width, int map_height, float x, float y)
{
    int mx = (int)x;
    int my = (int)y;

    if (mx < 0 || my < 0 || mx >= map_width || my >= map_height)
        return true;

    return (map[my * map_width + mx] > 0);
}

SDL_AppResult SDL_AppInit(void** user_data, int argc, char* argv[])
{
    AppState* app = SDL_calloc(1, sizeof(AppState));
    *user_data = app;
    
    SDL_Init(SDL_INIT_VIDEO);
    SDL_CreateWindowAndRenderer(WINDOW_NAME, WINDOW_WIDTH, WINDOW_HEIGHT, SDL_WINDOW_RESIZABLE, &app->window, &app->renderer);
    SDL_SetRenderVSync(app->renderer, true);
    
    app->position.x = MAP_WIDTH / 2.0f;
    app->position.y = MAP_HEIGHT / 2.0f;
    app->angle = 0.0f;

    return SDL_APP_CONTINUE;
}

SDL_AppResult SDL_AppEvent(void* user_data, SDL_Event* event)
{
    AppState* app = user_data;
    
    if (event->type == SDL_EVENT_QUIT)
    {
        return SDL_APP_SUCCESS;
    }
    
    if ((event->type == SDL_EVENT_KEY_DOWN) && (!event->key.repeat))
    {
        if (event->key.scancode == SDL_SCANCODE_F11)
        {
            SDL_SetWindowFullscreen(app->window, !(SDL_GetWindowFlags(app->window) & SDL_WINDOW_FULLSCREEN));
        }
    }
    
    return SDL_APP_CONTINUE;
}

SDL_AppResult SDL_AppIterate(void* user_data)
{
    AppState* app = user_data;
    SDL_GetWindowSize(app->window, &WINDOW_WIDTH, &WINDOW_HEIGHT);
    
    const bool* keyboard = SDL_GetKeyboardState(NULL);
    
    if (keyboard[SDL_SCANCODE_LEFT])  { app->angle -= ANGLE_INCREMENT; }
    if (keyboard[SDL_SCANCODE_RIGHT]) { app->angle += ANGLE_INCREMENT; }
    
    float dx = SDL_cosf(app->angle) * POSITION_INCREMENT;
    float dy = SDL_sinf(app->angle) * POSITION_INCREMENT;

    float nextX = app->position.x;
    float nextY = app->position.y;

    if (keyboard[SDL_SCANCODE_UP]) {
        nextX += dx;
        nextY += dy;
    }
    if (keyboard[SDL_SCANCODE_DOWN]) {
        nextX -= dx;
        nextY -= dy;
    }

    const float radius = 0.2f;

    if (!IsWallAt(MAP, MAP_WIDTH, MAP_HEIGHT, nextX, app->position.y))
        app->position.x = nextX;

    if (!IsWallAt(MAP, MAP_WIDTH, MAP_HEIGHT, app->position.x, nextY))
        app->position.y = nextY;
    
    SDL_SetRenderDrawColor(app->renderer, 0, 0, 0, 255);
    SDL_RenderClear(app->renderer);
    
    RenderGame(app);
    
    SDL_RenderPresent(app->renderer);
    
    return SDL_APP_CONTINUE;
}

void SDL_AppQuit(void* user_data, SDL_AppResult result)
{
    AppState* app = user_data;
    
    SDL_free(app);
}
