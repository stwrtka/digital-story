#include <stdio.h>
#include <stdlib.h> 
#include <math.h>
#include "raylib/src/raylib.h"
#include "raylib/src/rlgl.h"

#if defined(PLATFORM_WEB)
    #include <emscripten/emscripten.h>
#endif

#define ENEMY_MAX_BULLETS 30
#define MAX_ENEMY 20
#define ENEMY_SPAWN_RATE 25
#define ENEMY_SIZE 50

#define PLAYER_MAX_HELATH 50
#define PLAYER_MAX_BULLETS 60
#define PLAYER_SPEED 10
#define PLAYER_SIZE 25
#define PLAYER_SAFE 60

#define BULLET_SIZE 15

#define TEXT_SIZE 30
#define START_TIME 90

//player
typedef struct Player
{
   Rectangle rect;
    Texture2D sprite;
    Texture2D playerBulletSprite;

   int speed;
   int health;
   bool hit;

   Vector2 pos;
} Player;

//bullet
typedef struct Bullet{
    Rectangle rect;
    bool active;
    int speed;
} Bullet;

//enemy
typedef struct Enemy{
    Rectangle rect;
    int speed; //left and right speed
    bool active;
    Bullet enemyBullets[ENEMY_MAX_BULLETS];
    int shootTimer;
    int bulletFreq;

    Texture2D sprite;
    Texture2D enemyBulletSprite;
} Enemy;

const int screenWidth = 900;
const int screenHeight = 650;

bool startGame;
int timeRemaining;
int second;
int currentScore;
int spawnTimer;
int hitTimer;

Player player;
Bullet playerBullet[PLAYER_MAX_BULLETS];
Enemy enemies[MAX_ENEMY];

void UpdateDrawFrame(void)
{
    if(IsKeyPressed(KEY_L))
    {
        startGame = true;
    }

    if(startGame == true) //let player move arround and interact
    {
        //Timer
        if(second == 0)
        {
            second = 60;
            timeRemaining--;
        }
        second--;

        //PLAYER: movement
        if(IsKeyDown(KEY_A)) player.pos.x -= player.speed;
        if(IsKeyDown(KEY_D)) player.pos.x += player.speed;
        if(IsKeyDown(KEY_S)) player.pos.y += player.speed;
        if(IsKeyDown(KEY_W)) player.pos.y -= player.speed;

        //PLAYER: bounds for the window
        if(player.pos.x < 0) player.pos.x = 0;
        if(player.pos.x + player.sprite.width > screenWidth) player.pos.x = screenWidth - player.sprite.width;
        if(player.pos.y < 0) player.pos.y = 0;
        if(player.pos.y + player.sprite.height > screenHeight) player.pos.y = screenHeight - player.sprite.height;

        //PLAYER: Bounding recs
        player.rect = (Rectangle){player.pos.x, player.pos.y, (float)player.sprite.width, (float)player.sprite.height};

        //PLAYER: shoot/create
        if((IsKeyPressed(KEY_SPACE) || IsKeyPressed(KEY_P)))
        {
            for(int i = 0; i < PLAYER_MAX_BULLETS; i++)
            {
                if(!playerBullet[i].active)
                {
                    //bullet bounding rec
                    playerBullet[i].rect = (Rectangle){player.pos.x + player.playerBulletSprite.width / 2 - 5, player.pos.y, (float)player.playerBulletSprite.width, (float)player.playerBulletSprite.height};
                    playerBullet[i].active = true;
                    break;
                }
            }
        }

        //PLAYER: update bullets
        for(int i = 0; i < PLAYER_MAX_BULLETS; i++)
        {
            if(playerBullet[i].active)
            {
                playerBullet[i].rect.y -= 10;
                if(playerBullet[i].rect.y < 0) playerBullet[i].active = false;
            }
        }

        //ENEMY: spawn
        spawnTimer++;
        if(spawnTimer >= ENEMY_SPAWN_RATE)
        {
            spawnTimer = 0;
            for(int i = 0; i < MAX_ENEMY; i++)
            {
                if(!enemies[i].active)
                {
                    enemies[i].rect = (Rectangle){rand() % (screenWidth/2), rand() % (screenHeight/6) + 1, ENEMY_SIZE, ENEMY_SIZE};
                    enemies[i].active = true;
                    enemies[i].shootTimer = 0;
                    break;
                }
            }   
        }

        //ENEMY: movement (left and right; x)
        for(int i = 0; i < MAX_ENEMY; i++)
        {
            if(enemies[i].active)
            {
                if(enemies[i].rect.x < screenWidth)
                {
                    enemies[i].rect.x += enemies[i].speed;
                }
                else
                {
                    enemies[i].active = false;
                }
            }
        }

        //ENEMY: shoot bullets
        for(int i = 0; i < MAX_ENEMY; i++)
        {
            if(!enemies[i].active) continue;
            enemies[i].shootTimer++;
            if(enemies[i].shootTimer >= enemies[i].bulletFreq)
            {
                enemies[i].shootTimer = 0;
                for(int j = 0; j < ENEMY_MAX_BULLETS; j++)
                {
                    if(!enemies[i].enemyBullets[j].active)
                    {
                        enemies[i].enemyBullets[j].rect = (Rectangle){enemies[i].rect.x + enemies[i].enemyBulletSprite.width / 2 - 38, enemies[i].rect.y, (float)enemies[i].enemyBulletSprite.width, (float)enemies[i].enemyBulletSprite.height};
                        enemies[i].enemyBullets[j].active = true;
                        break;
                    }
                }
            }
        }

        //ENEMY: update bullets
        for(int i = 0; i < MAX_ENEMY; i++)
        {
            for(int j = 0; j < ENEMY_MAX_BULLETS; j++)
            {
                if(enemies[i].enemyBullets[j].active)
                {
                    enemies[i].enemyBullets[j].rect.y += enemies[i].enemyBullets[j].speed;
                    if(enemies[i].enemyBullets[j].rect.y > screenHeight)
                    {
                        enemies[i].enemyBullets[j].active = false;
                    }
                }
            }
        }

        //PLAYER & ENEMY: player bullet hits enemy
        for(int i = 0; i < PLAYER_MAX_BULLETS; i++)
        {
            if(!playerBullet[i].active) continue;
            for(int j = 0; j < MAX_ENEMY; j++)
            {
                if(!enemies[j].active) continue;
                if(CheckCollisionRecs(playerBullet[i].rect, enemies[j].rect))   
                {
                    playerBullet[i].active = false;
                    enemies[j].active = false;
                    currentScore++;
                    break;
                }
            }
        }
    
        //PLAYER & ENEMY: enemy bullet hits player
        player.hit = false;
        hitTimer++;
        for(int i = 0; i < MAX_ENEMY && !player.hit; i++)
        {
            for(int j = 0; j < ENEMY_MAX_BULLETS && !player.hit; j++)
            {
                if(!enemies[i].active) continue;
                if(CheckCollisionRecs(enemies[i].enemyBullets[j].rect, player.rect) && hitTimer >= PLAYER_SAFE)
                {
                    enemies[i].enemyBullets[j].active = false;
                    player.health-= 1; 
                    player.hit = true;
                    hitTimer = 0;
                    break;
                }
            }
        }
    }

    BeginDrawing();
    ClearBackground(RAYWHITE);
    if(startGame != true)
    {
        int textWidth = MeasureText("Press L to start", 40);
        DrawText("Press L to start", screenWidth/2 - textWidth/2, screenHeight/2 - 20, TEXT_SIZE, BLACK);
    }
    else
    {
        if(player.health > 0 && timeRemaining > 0)
        {
            DrawTexture(player.sprite, (int)player.pos.x, (int)player.pos.y, WHITE);

            for(int i = 0; i < PLAYER_MAX_BULLETS; i++)
            {
                if(playerBullet[i].active)
                {
                    DrawTexture(player.playerBulletSprite, (int)playerBullet[i].rect.x, playerBullet[i].rect.y, WHITE);
                }
            }

            for(int i = 0; i < MAX_ENEMY; i++)
            {
                if(enemies[i].active)
                {
                    DrawTexture(enemies[i].sprite, (int)enemies[i].rect.x, (int)enemies[i].rect.y, WHITE);
                }
            }
                

            for(int i = 0; i < MAX_ENEMY; i++)
            {
                for(int j = 0; j < ENEMY_MAX_BULLETS; j++)
                {
                    if(enemies[i].enemyBullets[j].active)
                    {
                        DrawTexture(enemies[i].enemyBulletSprite, (int)enemies[i].enemyBullets[j].rect.x,(int)enemies[i].enemyBullets[j].rect.y, WHITE);
                    }
                }
            }
            
        
            DrawText(TextFormat("Time: %d", timeRemaining), 100, 590, TEXT_SIZE, BLACK);
            DrawText(TextFormat("Score: %d", currentScore), 400, 590, TEXT_SIZE, BLACK);
            DrawText(TextFormat("Health: %i", player.health), 630, 590, TEXT_SIZE, BLACK);
            DrawFPS(10, 10);
        }
        
        else
        {
            int textWidth = MeasureText("GAME OVER", 40);
            DrawText("GAME OVER", screenWidth/2 - textWidth/2, screenHeight/2 - 20, TEXT_SIZE, BLACK);
            DrawText(TextFormat("SCORE: %d", currentScore), screenWidth/2 - textWidth/2, screenHeight/2 - 50, TEXT_SIZE, BLACK);
        }
            
    }
    EndDrawing();

}

int main()
{
    InitWindow(screenWidth, screenHeight, "Digital Story");
    SetTargetFPS(60);

    //start game
    startGame = false;

        //Timer
        timeRemaining = START_TIME;
        second = 60;
        currentScore = 0;
        spawnTimer = 0;
        hitTimer = 0;

        // Player setup
        player.pos = (Vector2){screenWidth/2, screenHeight/2};

        player.sprite = LoadTexture("assets/player.png");
        player.playerBulletSprite = LoadTexture("assets/player bullet.png");

        player.speed = PLAYER_SPEED;
        player.health = PLAYER_MAX_HELATH;
        player.hit = false;

        for(int i = 0; i < PLAYER_MAX_BULLETS; i++)
        {
            playerBullet[i].active = false;
        }

        //Enemy setup
        for(int i = 0; i < MAX_ENEMY; i++)
        {
            enemies[i].sprite = LoadTexture("assets/enemy.png");
            enemies[i].enemyBulletSprite = LoadTexture("assets/enemy bullet.png");

            enemies[i].active = false;
            enemies[i].speed = rand() % 5 + 5;
            for(int j = 0; j < ENEMY_MAX_BULLETS; j++)
            {
                enemies[i].enemyBullets[j].active = false;
                enemies[i].enemyBullets[j].speed = rand() % 5 + 10;
            }
            enemies[i].bulletFreq = rand() % 10 + 50;
        }
    

#if defined(PLATFORM_WEB)
    emscripten_set_main_loop(UpdateDrawFrame, 60, 1);
#else
    while (!WindowShouldClose())
        UpdateDrawFrame();
#endif
    //clean up
    UnloadTexture(player.sprite);
    UnloadTexture(player.playerBulletSprite);
    for(int i = 0; i < MAX_ENEMY; i++)
    {
        UnloadTexture(enemies[i].sprite);
        UnloadTexture(enemies[i].enemyBulletSprite);
    }
    CloseWindow();
    return 0;
}