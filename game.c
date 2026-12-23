// Build command (Linux):
//   gcc game.c -o game -lraylib -lm -lpthread -ldl -lrt -lX11
//
// File layout (mirrors potential C++ OOP classes):
//   1. Assets        -> AssetManager
//   2. Initialization
//   3. Spawning & Firing Helpers
//   4. Update Systems (Player, Camera, Weapons, Bullets, Waves, Boss)
//   5. Rendering     (Map, Enemies, Boss, Bullets, Player, HUD, Overlays)
//   6. main()        -> Game loop

#include "game.h"
#include <math.h>
#include <string.h>

// ─── 1. Assets ────────────────────────────────────────────────────────────────

struct Assets loadAssets(void)
{
    struct Assets assets = { 0 };

    // Map textures
    assets.map_night = LoadTexture(ASSETS_DIR "/maps/map1_night_desert.png");
    assets.map_day   = LoadTexture(ASSETS_DIR "/maps/map2_day_desert.png");

    // Weapon sound effects
    assets.snd_rifle   = LoadSound(ASSETS_DIR "/sounds/weapon_rifle.mp3");
    assets.snd_smg     = LoadSound(ASSETS_DIR "/sounds/weapon_smg.mp3");
    assets.snd_sniper  = LoadSound(ASSETS_DIR "/sounds/weapon_sniper.mp3");
    assets.snd_shotgun = LoadSound(ASSETS_DIR "/sounds/weapon_shotgun.mp3");

    // Misc sound effects
    assets.snd_player_hurt = LoadSound(ASSETS_DIR "/sounds/player_hurt.mp3");
    assets.snd_game_over   = LoadSound(ASSETS_DIR "/sounds/game_over.mp3");

    // Music streams
    assets.mus_phase1  = LoadMusicStream(ASSETS_DIR "/sounds/music_phase1.mp3");
    assets.mus_boss    = LoadMusicStream(ASSETS_DIR "/sounds/music_boss.mp3");
    assets.mus_running = LoadMusicStream(ASSETS_DIR "/sounds/music_running.mp3");

    return assets;
}

void unloadAssets(struct Assets* assets)
{
    UnloadTexture(assets->map_night);
    UnloadTexture(assets->map_day);

    UnloadSound(assets->snd_rifle);
    UnloadSound(assets->snd_smg);
    UnloadSound(assets->snd_sniper);
    UnloadSound(assets->snd_shotgun);
    UnloadSound(assets->snd_player_hurt);
    UnloadSound(assets->snd_game_over);

    UnloadMusicStream(assets->mus_phase1);
    UnloadMusicStream(assets->mus_boss);
    UnloadMusicStream(assets->mus_running);
}

// ─── 2. Initialization ────────────────────────────────────────────────────────

void initPlayer(struct player* p)
{
    p->x = 400.0f;
    p->y = 225.0f;
    p->speed = 200.0f;
    p->health = PLAYER_MAX_HEALTH;
    p->currentframe = 0;
    p->frameTimer = 0.0f;

    p->walkingframes[0] = LoadTexture(ASSETS_DIR "/player/walk_1.png");
    p->walkingframes[1] = LoadTexture(ASSETS_DIR "/player/walk_2.png");
    p->walkingframes[2] = LoadTexture(ASSETS_DIR "/player/walk_3.png");
    p->deadsprite       = LoadTexture(ASSETS_DIR "/player/dead.png");
}

void initWeapons(struct weapon weapons[WEAPON_COUNT])
{
    //                              name,      dmg, speed,   rate, last,  sniper, shotgun
    weapons[0] = (struct weapon){ "Pistol",   10,  500.0f, 0.20f, 0.0f, false,  false };
    weapons[1] = (struct weapon){ "SMG",       5,  650.0f, 0.10f, 0.0f, false,  false };
    weapons[2] = (struct weapon){ "Sniper",   60, 1500.0f, 0.60f, 0.0f, true,   false };
    weapons[3] = (struct weapon){ "Rifle",    20,  550.0f, 0.20f, 0.0f, false,  false };
    weapons[4] = (struct weapon){ "Shotgun",   8,  400.0f, 0.50f, 0.0f, false,  true  };

    weapons[0].weapon_texture    = LoadTexture(ASSETS_DIR "/weapons/pistol.png");
    weapons[0].crosshair_texture = LoadTexture(ASSETS_DIR "/weapons/pistol_crosshair.png");
    weapons[1].weapon_texture    = LoadTexture(ASSETS_DIR "/weapons/smg.png");
    weapons[1].crosshair_texture = LoadTexture(ASSETS_DIR "/weapons/smg_crosshair.png");
    weapons[2].weapon_texture    = LoadTexture(ASSETS_DIR "/weapons/sniper.png");
    weapons[2].crosshair_texture = LoadTexture(ASSETS_DIR "/weapons/sniper_crosshair.png");
    weapons[3].weapon_texture    = LoadTexture(ASSETS_DIR "/weapons/rifle.png");
    weapons[3].crosshair_texture = LoadTexture(ASSETS_DIR "/weapons/rifle_crosshair.png");
    weapons[4].weapon_texture    = LoadTexture(ASSETS_DIR "/weapons/shotgun.png");
    weapons[4].crosshair_texture = LoadTexture(ASSETS_DIR "/weapons/shotgun_crosshair.png");
}

void initEnemyTemplates(struct enemy* blue, struct enemy* yellow,
                        struct enemy* gold, struct enemy* boss)
{
    //                              name,   x, y, speed, hp,  damage
    *blue   = (struct enemy){ "Blue", 0, 0, 100,  50, 10 };
    *yellow = (struct enemy){ "Red",  0, 0, 120,  75, 15 }; // NOTE: named "Red" in original
    *gold   = (struct enemy){ "Gold", 0, 0,  80, 100, 20 };
    *boss   = (struct enemy){ "Boss", 0, 0,  60, BOSS_MAX_HEALTH, 30 };

    blue->frames[0]   = LoadTexture(ASSETS_DIR "/enemies/blue/walk_1.png");
    blue->frames[1]   = LoadTexture(ASSETS_DIR "/enemies/blue/walk_2.png");
    blue->frames[2]   = LoadTexture(ASSETS_DIR "/enemies/blue/walk_3.png");
    blue->deadsprite  = LoadTexture(ASSETS_DIR "/enemies/blue/dead.png");

    // NOTE: variable is `yellow` (original color) but its display name is "Red".
    yellow->frames[0]  = LoadTexture(ASSETS_DIR "/enemies/red/walk_1.png");
    yellow->frames[1]  = LoadTexture(ASSETS_DIR "/enemies/red/walk_2.png");
    yellow->frames[2]  = LoadTexture(ASSETS_DIR "/enemies/red/walk_3.png");
    yellow->deadsprite = LoadTexture(ASSETS_DIR "/enemies/red/dead.png");

    gold->frames[0]  = LoadTexture(ASSETS_DIR "/enemies/gold/walk_1.png");
    gold->frames[1]  = LoadTexture(ASSETS_DIR "/enemies/gold/walk_2.png");
    gold->frames[2]  = LoadTexture(ASSETS_DIR "/enemies/gold/walk_3.png");
    gold->deadsprite = LoadTexture(ASSETS_DIR "/enemies/gold/dead.png");

    boss->frames[0]  = LoadTexture(ASSETS_DIR "/enemies/boss/walk_1.png");
    boss->frames[1]  = LoadTexture(ASSETS_DIR "/enemies/boss/walk_2.png");
    boss->frames[2]  = LoadTexture(ASSETS_DIR "/enemies/boss/walk_3.png");
    boss->deadsprite = LoadTexture(ASSETS_DIR "/enemies/boss/dead.png");
    boss->active     = false; // activated when entering PHASE_BOSS
}

void initBulletPool(struct bullet* pool, int poolSize)
{
    for (int i = 0; i < poolSize; i++) {
        pool[i].active = false;
    }
}

void initEnemyPool(struct enemy* pool, int poolSize)
{
    for (int i = 0; i < poolSize; i++) {
        pool[i].active     = false;
        pool[i].isDead     = false;
        pool[i].deathTimer = 0.0f;
    }
}

// ─── 3. Spawning & Firing Helpers ─────────────────────────────────────────────

// Copies an enemy template into pool[index] and places it on a random map edge.
void spawnEnemy(struct enemy* pool, int index, const struct enemy* tmpl,
                float boundMin, float boundMax)
{
    pool[index]            = *tmpl;
    pool[index].active     = true;
    pool[index].isDead     = false;
    pool[index].deathTimer = 0.0f;

    int edge  = GetRandomValue(0, 3);
    float pos = (float)GetRandomValue((int)boundMin, (int)boundMax);

    /*       TOP (0)
        ┌───────────────┐
    LEFT│               │RIGHT
     (2)│               │(3)
        └───────────────┘
           BOTTOM (1)    */
    if      (edge == 0) { pool[index].x = pos;      pool[index].y = boundMin; }
    else if (edge == 1) { pool[index].x = pos;      pool[index].y = boundMax; }
    else if (edge == 2) { pool[index].x = boundMin; pool[index].y = pos;      }
    else                { pool[index].x = boundMax; pool[index].y = pos;      }
}

// Activates the first free bullet slot in `pool` traveling at `angle` (radians).
void fireEnemyBullet(struct bullet* pool, int poolSize,
                     float fromX, float fromY, float angle, float speed)
{
    for (int i = 0; i < poolSize; i++) {
        if (pool[i].active) continue;

        pool[i].active   = true;
        pool[i].hastrail = false;
        pool[i].x        = fromX;
        pool[i].y        = fromY;
        pool[i].prevX    = fromX;
        pool[i].prevY    = fromY;
        pool[i].dx       = cosf(angle) * speed;
        pool[i].dy       = sinf(angle) * speed;
        break;
    }
}

// ─── 4. Update Systems ────────────────────────────────────────────────────────

void handleWeaponSwitch(struct player* p, const struct weapon weapons[WEAPON_COUNT])
{
    if (IsKeyPressed(KEY_ONE))   p->currentweapon = weapons[0]; // Pistol
    if (IsKeyPressed(KEY_TWO))   p->currentweapon = weapons[1]; // SMG
    if (IsKeyPressed(KEY_THREE)) p->currentweapon = weapons[2]; // Sniper
    if (IsKeyPressed(KEY_FOUR))  p->currentweapon = weapons[3]; // Rifle
    if (IsKeyPressed(KEY_FIVE))  p->currentweapon = weapons[4]; // Shotgun
}

void updatePlayer(struct player* p, GameState currentState, float dt,
                  const struct Assets* assets)
{
    bool isMoving = false;

    // WASD movement (blocked once dead)
    if (p->health > 0) {
        if (IsKeyDown(KEY_D)) { p->x += p->speed * dt; isMoving = true; }
        if (IsKeyDown(KEY_A)) { p->x -= p->speed * dt; isMoving = true; }
        if (IsKeyDown(KEY_W)) { p->y -= p->speed * dt; isMoving = true; }
        if (IsKeyDown(KEY_S)) { p->y += p->speed * dt; isMoving = true; }
    }

    // Clamp player inside the active map's walkable rectangle
    float minBound = (currentState == STATE_MAP1) ? MAP1_BOUND_MIN : MAP2_BOUND_MIN;
    float maxBound = (currentState == STATE_MAP1) ? MAP1_BOUND_MAX : MAP2_BOUND_MAX;
    if (p->x < minBound) p->x = minBound;
    if (p->x > maxBound) p->x = maxBound;
    if (p->y < minBound) p->y = minBound;
    if (p->y > maxBound) p->y = maxBound;

    // Walk cycle animation & footstep audio
    if (isMoving) {
        p->frameTimer += dt;
        if (p->frameTimer >= ANIM_FRAME_DURATION) {
            p->currentframe = (p->currentframe + 1) % ANIM_FRAME_COUNT;
            p->frameTimer   = 0.0f;
        }
        if (!IsMusicStreamPlaying(assets->mus_running)) PlayMusicStream(assets->mus_running);
    } else {
        p->currentframe = 0;
        if (IsMusicStreamPlaying(assets->mus_running)) StopMusicStream(assets->mus_running);
    }
}

void updateCameraFollow(Camera2D* camera, const struct player* p,
                        Vector2 mouseWorld, float dt)
{
    // Bias camera slightly toward the mouse cursor for look-ahead aiming
    Vector2 target = {
        p->x * 0.80f + mouseWorld.x * 0.20f,
        p->y * 0.80f + mouseWorld.y * 0.20f
    };

    float smoothness = 5.0f * dt;
    camera->target.x += (target.x - camera->target.x) * smoothness;
    camera->target.y += (target.y - camera->target.y) * smoothness;
}

void handlePlayerShooting(struct player* p, struct bullet* bullets,
                          Vector2 mouseWorld, float currentTime,
                          const struct Assets* assets)
{
    if (!IsMouseButtonDown(MOUSE_LEFT_BUTTON)) return;
    if (currentTime - p->currentweapon.lastfiretime < p->currentweapon.firerate) return;

    int shotCount = p->currentweapon.isShotgun ? SHOTGUN_PELLET_COUNT : 1;
    float baseAngle = atan2f(mouseWorld.y - p->y, mouseWorld.x - p->x);

    for (int shot = 0; shot < shotCount; shot++) {
        for (int i = 0; i < MAX_PLAYER_BULLETS; i++) {
            if (bullets[i].active) continue;

            float finalAngle = baseAngle;
            if (p->currentweapon.isShotgun) {
                float spread = (float)GetRandomValue(-SHOTGUN_SPREAD_DEG, SHOTGUN_SPREAD_DEG);
                finalAngle += spread * DEG2RAD;
            }

            bullets[i].active   = true;
            bullets[i].hastrail = p->currentweapon.isSniper;
            bullets[i].x        = p->x;
            bullets[i].y        = p->y;
            bullets[i].prevX    = p->x;
            bullets[i].prevY    = p->y;
            bullets[i].dx       = cosf(finalAngle) * p->currentweapon.bulletspeed;
            bullets[i].dy       = sinf(finalAngle) * p->currentweapon.bulletspeed;
            break;
        }
    }

    p->currentweapon.lastfiretime = currentTime;

    // Weapon audio (NOTE: SMG, Rifle, and Pistol all currently play snd_rifle)
    if      (p->currentweapon.isSniper)                         PlaySound(assets->snd_sniper);
    else if (p->currentweapon.isShotgun)                        PlaySound(assets->snd_shotgun);
    else if (strcmp(p->currentweapon.name, "SMG")    == 0)      PlaySound(assets->snd_rifle);
    else if (strcmp(p->currentweapon.name, "Rifle")  == 0)      PlaySound(assets->snd_rifle);
    else if (strcmp(p->currentweapon.name, "Pistol") == 0)      PlaySound(assets->snd_rifle);
}

void updateBullets(struct bullet* pool, int poolSize, float dt,
                   float minX, float maxX, float minY, float maxY)
{
    for (int i = 0; i < poolSize; i++) {
        if (!pool[i].active) continue;

        pool[i].prevX = pool[i].x;
        pool[i].prevY = pool[i].y;
        pool[i].x    += pool[i].dx * dt;
        pool[i].y    += pool[i].dy * dt;

        // Deactivate bullets that leave the cull box
        if (pool[i].x < minX || pool[i].x > maxX ||
            pool[i].y < minY || pool[i].y > maxY) {
            pool[i].active = false;
        }
    }
}

void updateWaveSystem(struct enemy* enemies, struct bullet* bullets,
                      struct player* p, struct BossState* boss,
                      const struct enemy* blue, const struct enemy* yellow,
                      const struct enemy* gold, const int roundConfig[TOTAL_WAVES][3],
                      int currentRound, bool* needsSpawn,
                      int* enemyFrame, float* enemyFrameTimer,
                      float* playerDmgCooldown, float* intermissionTimer,
                      RoundPhase* phase, GameState* currentState,
                      bool* playerDeathPlaying, float* playerDeathTimer,
                      const struct Assets* assets, float dt)
{
    if (*phase != PHASE_FIGHTING || *currentState != STATE_MAP1) return;

    // 1. Spawn the current wave if requested
    if (*needsSpawn) {
        *needsSpawn = false;
        int slot = 0;

        for (int n = 0; n < roundConfig[currentRound][0]; n++, slot++)
            spawnEnemy(enemies, slot, blue,   MAP1_BOUND_MIN, MAP1_BOUND_MAX);
        for (int n = 0; n < roundConfig[currentRound][1]; n++, slot++)
            spawnEnemy(enemies, slot, yellow, MAP1_BOUND_MIN, MAP1_BOUND_MAX);
        for (int n = 0; n < roundConfig[currentRound][2]; n++, slot++)
            spawnEnemy(enemies, slot, gold,   MAP1_BOUND_MIN, MAP1_BOUND_MAX);
    }

    // 2. Advance shared enemy walk animation frame
    *enemyFrameTimer += dt;
    if (*enemyFrameTimer >= ANIM_FRAME_DURATION) {
        *enemyFrame      = (*enemyFrame + 1) % ANIM_FRAME_COUNT;
        *enemyFrameTimer = 0.0f;
    }

    // 3. Move enemies toward player & apply contact damage
    for (int i = 0; i < MAX_ENEMIES; i++) {
        if (!enemies[i].active) continue;

        float toPlayerX = p->x - enemies[i].x;
        float toPlayerY = p->y - enemies[i].y;
        float dist      = sqrtf(toPlayerX * toPlayerX + toPlayerY * toPlayerY);

        if (dist > 1.0f) { // guard against divide-by-zero
            enemies[i].x += (toPlayerX / dist) * enemies[i].speed * dt;
            enemies[i].y += (toPlayerY / dist) * enemies[i].speed * dt;
        }

        if (dist < ENEMY_CONTACT_RADIUS && *playerDmgCooldown <= 0.0f) {
            p->health          -= enemies[i].damage;
            *playerDmgCooldown  = PLAYER_ENEMY_HIT_CD;
            PlaySound(assets->snd_player_hurt);
        }
    }

    // 4. Player bullets vs. enemies
    for (int b = 0; b < MAX_PLAYER_BULLETS; b++) {
        if (!bullets[b].active) continue;

        for (int e = 0; e < MAX_ENEMIES; e++) {
            if (!enemies[e].active) continue;

            float dx = bullets[b].x - enemies[e].x;
            float dy = bullets[b].y - enemies[e].y;
            if (sqrtf(dx * dx + dy * dy) < ENEMY_BULLET_HIT_RADIUS) {
                enemies[e].health -= p->currentweapon.damage;
                bullets[b].active  = false;

                if (enemies[e].health <= 0) {
                    enemies[e].active     = false;
                    enemies[e].isDead     = true;
                    enemies[e].deathTimer = 0.0f;
                }
                break; // one bullet hits at most one enemy
            }
        }
    }

    // 5. Tick corpse linger timers
    for (int i = 0; i < MAX_ENEMIES; i++) {
        if (!enemies[i].isDead) continue;
        enemies[i].deathTimer += dt;
        if (enemies[i].deathTimer >= DEATH_LINGER_TIME) {
            enemies[i].isDead = false;
        }
    }

    // 6. Check wave completion -> intermission or boss transition
    bool anyAlive = false;
    for (int i = 0; i < MAX_ENEMIES; i++) {
        if (enemies[i].active) { anyAlive = true; break; }
    }

    if (!anyAlive) {
        if (currentRound < TOTAL_WAVES - 1) {
            *phase             = PHASE_INTERMISSION;
            *intermissionTimer = 0.0f;
        } else {
            // Transition from Map 1 waves to Map 2 boss arena
            *phase        = PHASE_BOSS;
            *currentState = STATE_MAP2;
            StopMusicStream(assets->mus_phase1);
            PlayMusicStream(assets->mus_boss);

            p->x = MAP_PIXEL_SIZE / 2.0f;
            p->y = MAP_PIXEL_SIZE / 2.0f + 300.0f;

            boss->entity.active = true;
            boss->entity.health = BOSS_MAX_HEALTH;
            boss->entity.x      = MAP_PIXEL_SIZE / 2.0f;
            boss->entity.y      = MAP2_BOUND_MIN + 120.0f;

            // Clear stray player bullets for a clean arena start
            initBulletPool(bullets, MAX_PLAYER_BULLETS);
        }
    }

    // 7. Trigger player death linger (NOTE: snd_game_over is only played in boss phase in original)
    if (p->health <= 0 && !*playerDeathPlaying) {
        *playerDeathPlaying = true;
        *playerDeathTimer   = 0.0f;
    }
}

void updateBoss(struct BossState* boss, struct bullet* ebullets,
                struct bullet* bullets, struct player* p,
                float* playerDmgCooldown, RoundPhase* phase,
                bool* playerDeathPlaying, float* playerDeathTimer,
                const struct Assets* assets, float dt)
{
    if (*phase != PHASE_BOSS || !boss->entity.active) return;

    // 1. Orbit around the center of Map 2
    float arenaX     = MAP_PIXEL_SIZE / 2.0f;
    float arenaY     = MAP_PIXEL_SIZE / 2.0f;
    float orbitAngle = atan2f(boss->entity.y - arenaY, boss->entity.x - arenaX)
                       + BOSS_ORBIT_SPEED * dt;
    boss->entity.x = arenaX + cosf(orbitAngle) * BOSS_ORBIT_RADIUS;
    boss->entity.y = arenaY + sinf(orbitAngle) * BOSS_ORBIT_RADIUS;

    // 2. Boss walk animation
    boss->frameTimer += dt;
    if (boss->frameTimer >= ANIM_FRAME_DURATION) {
        boss->frame      = (boss->frame + 1) % ANIM_FRAME_COUNT;
        boss->frameTimer = 0.0f;
    }

    // 3. Cycle attack pattern every BOSS_PATTERN_DURATION seconds
    boss->patternTimer += dt;
    if (boss->patternTimer >= BOSS_PATTERN_DURATION) {
        boss->pattern      = (boss->pattern + 1) % 3;
        boss->patternTimer = 0.0f;
        boss->shootTimer   = 0.0f;
    }

    // 4. Fire current attack pattern
    boss->shootTimer += dt;

    if (boss->pattern == 0 && boss->shootTimer >= 0.15f) {
        // Pattern 0: Rotating 8-way spiral
        boss->spiralAngle += 22.5f * DEG2RAD;
        for (int shot = 0; shot < 8; shot++) {
            float angle = boss->spiralAngle + shot * (360.0f / 8.0f) * DEG2RAD;
            fireEnemyBullet(ebullets, MAX_ENEMY_BULLETS,
                            boss->entity.x, boss->entity.y, angle, BOSS_BULLET_SPEED);
        }
        boss->shootTimer = 0.0f;
    } else if (boss->pattern == 1 && boss->shootTimer >= 0.55f) {
        // Pattern 1: 5-shot aimed spread toward the player
        float aimAngle = atan2f(p->y - boss->entity.y, p->x - boss->entity.x);
        for (int shot = -2; shot <= 2; shot++) {
            float angle = aimAngle + shot * 12.0f * DEG2RAD;
            fireEnemyBullet(ebullets, MAX_ENEMY_BULLETS,
                            boss->entity.x, boss->entity.y, angle, BOSS_BULLET_SPEED);
        }
        boss->shootTimer = 0.0f;
    } else if (boss->pattern == 2 && boss->shootTimer >= 0.85f) {
        // Pattern 2: 12-way radial ring blast
        for (int shot = 0; shot < 12; shot++) {
            float angle = shot * (360.0f / 12.0f) * DEG2RAD;
            fireEnemyBullet(ebullets, MAX_ENEMY_BULLETS,
                            boss->entity.x, boss->entity.y, angle, BOSS_BULLET_SPEED);
        }
        boss->shootTimer = 0.0f;
    }

    // 5. Move enemy bullets
    updateBullets(ebullets, MAX_ENEMY_BULLETS, dt,
                  -200.0f, MAP_PIXEL_SIZE + 200.0f,
                  -200.0f, MAP_PIXEL_SIZE + 200.0f);

    // 6. Player bullets vs. boss
    for (int b = 0; b < MAX_PLAYER_BULLETS; b++) {
        if (!bullets[b].active) continue;
        float dx = bullets[b].x - boss->entity.x;
        float dy = bullets[b].y - boss->entity.y;
        if (sqrtf(dx * dx + dy * dy) < BOSS_BULLET_HIT_RADIUS) {
            boss->entity.health -= p->currentweapon.damage;
            bullets[b].active    = false;
        }
    }

    // 7. Boss bullets vs. player
    for (int i = 0; i < MAX_ENEMY_BULLETS; i++) {
        if (!ebullets[i].active) continue;
        float dx = ebullets[i].x - p->x;
        float dy = ebullets[i].y - p->y;
        if (sqrtf(dx * dx + dy * dy) < PLAYER_EBULLET_RADIUS && *playerDmgCooldown <= 0.0f) {
            p->health          -= boss->entity.damage;
            ebullets[i].active  = false;
            *playerDmgCooldown  = PLAYER_BOSS_HIT_CD;
        }
    }

    // 8. Win / loss checks
    if (boss->entity.health <= 0) {
        boss->entity.active = false;
        *phase = PHASE_WIN;
    }

    if (p->health <= 0 && !*playerDeathPlaying) {
        *playerDeathPlaying = true;
        *playerDeathTimer   = 0.0f;
        PlaySound(assets->snd_game_over);
        StopMusicStream(assets->mus_phase1);
        StopMusicStream(assets->mus_boss);
    }
}

// ─── 5. Rendering ─────────────────────────────────────────────────────────────

void drawMap(GameState currentState, const struct Assets* assets)
{
    Texture2D map = (currentState == STATE_MAP1) ? assets->map_night : assets->map_day;
    DrawTexture(map, 0, 0, WHITE);
}

void drawEnemies(const struct enemy* enemies, int enemyFrame)
{
    for (int i = 0; i < MAX_ENEMIES; i++) {
        // Corpse sprite during death linger
        if (enemies[i].isDead) {
            const Texture2D* corpse = &enemies[i].deadsprite;
            DrawTexturePro(*corpse,
                (Rectangle){ 0, 0, (float)corpse->width, (float)corpse->height },
                (Rectangle){ enemies[i].x, enemies[i].y,
                             (float)corpse->width * 1.5f, (float)corpse->height * 1.5f },
                (Vector2){ (float)corpse->width * 0.75f, (float)corpse->height * 0.75f },
                0.0f, WHITE);
            continue;
        }

        if (!enemies[i].active) continue;

        // Live animated sprite
        Texture2D frame = enemies[i].frames[enemyFrame];
        DrawTexturePro(frame,
            (Rectangle){ 0, 0, (float)frame.width, (float)frame.height },
            (Rectangle){ enemies[i].x, enemies[i].y,
                         (float)frame.width * 1.5f, (float)frame.height * 1.5f },
            (Vector2){ (float)frame.width * 0.75f, (float)frame.height * 0.75f },
            0.0f, WHITE);

        // World-space health bar (NOTE: maxHP is inferred from damage in the original;
        // storing maxHealth directly on Enemy in C++ avoids this hack.)
        int barWidth  = 40;
        int maxHP     = (enemies[i].damage == 10) ? 50
                      : (enemies[i].damage == 15) ? 75 : 100;
        int fillWidth = (int)(barWidth * ((float)enemies[i].health / maxHP));
        DrawRectangle((int)enemies[i].x - barWidth / 2, (int)enemies[i].y - 32, barWidth,  5, DARKGRAY);
        DrawRectangle((int)enemies[i].x - barWidth / 2, (int)enemies[i].y - 32, fillWidth, 5, GREEN);
    }
}

void drawBoss(const struct BossState* boss)
{
    Texture2D frame = boss->entity.frames[boss->frame];
    DrawTexturePro(frame,
        (Rectangle){ 0, 0, (float)frame.width, (float)frame.height },
        (Rectangle){ boss->entity.x, boss->entity.y,
                     (float)frame.width * 3.0f, (float)frame.height * 3.0f },
        (Vector2){ (float)frame.width * 1.5f, (float)frame.height * 1.5f },
        0.0f, RED);

    // World-space health bar above boss
    int bossBarW    = 90;
    int bossBarFill = (int)(bossBarW * ((float)boss->entity.health / (float)BOSS_MAX_HEALTH));
    if (bossBarFill < 0) bossBarFill = 0;
    DrawRectangle((int)boss->entity.x - bossBarW / 2, (int)boss->entity.y - 72, bossBarW,    8, DARKGRAY);
    DrawRectangle((int)boss->entity.x - bossBarW / 2, (int)boss->entity.y - 72, bossBarFill, 8, MAROON);
}

void drawBullets(const struct bullet* playerBullets, const struct bullet* enemyBullets)
{
    // Boss projectiles
    for (int i = 0; i < MAX_ENEMY_BULLETS; i++) {
        if (!enemyBullets[i].active) continue;
        DrawCircle((int)enemyBullets[i].x, (int)enemyBullets[i].y, 8, ORANGE);
        DrawCircle((int)enemyBullets[i].x, (int)enemyBullets[i].y, 4, YELLOW);
    }

    // Player bullets (+ sniper trail)
    for (int i = 0; i < MAX_PLAYER_BULLETS; i++) {
        if (!playerBullets[i].active) continue;
        if (playerBullets[i].hastrail) {
            DrawLineEx((Vector2){ playerBullets[i].prevX, playerBullets[i].prevY },
                       (Vector2){ playerBullets[i].x,     playerBullets[i].y },
                       1.0f, RED);
        }
        DrawCircle((int)playerBullets[i].x, (int)playerBullets[i].y, 5, BLACK);
    }
}

void drawPlayer(const struct player* p, Vector2 mouseWorld, bool playerDeathPlaying)
{
    if (playerDeathPlaying) {
        Texture2D dead = p->deadsprite;
        DrawTexturePro(dead,
            (Rectangle){ 0, 0, (float)dead.width, (float)dead.height },
            (Rectangle){ p->x, p->y, (float)dead.width * 2.0f, (float)dead.height * 2.0f },
            (Vector2){ (float)dead.width, (float)dead.height },
            0.0f, WHITE);
        return;
    }

    // Flip sprite horizontally when aiming left
    float flip = (mouseWorld.x < p->x) ? -1.0f : 1.0f;
    Texture2D frame = p->walkingframes[p->currentframe];

    DrawTexturePro(frame,
        (Rectangle){ 0.0f, 0.0f, (float)frame.width * flip, (float)frame.height },
        (Rectangle){ p->x, p->y, (float)frame.width * 2.0f, (float)frame.height * 2.0f },
        (Vector2){ (float)frame.width, (float)frame.height },
        0.0f, WHITE);

    // Draw equipped weapon rotated toward the mouse cursor
    float angle   = atan2f(mouseWorld.y - p->y, mouseWorld.x - p->x) * RAD2DEG;
    float flipY   = (mouseWorld.x < p->x) ? -1.0f : 1.0f;
    Texture2D tex = p->currentweapon.weapon_texture;

    DrawTexturePro(tex,
        (Rectangle){ 0.0f, 0.0f, (float)tex.width, (float)tex.height * flipY },
        (Rectangle){ p->x, p->y + 5.0f, (float)tex.width * 1.5f, (float)tex.height * 1.5f },
        (Vector2){ 0.0f, (float)(tex.height * 1.5f) / 2.0f },
        angle, WHITE);
}

void drawHUD(const struct player* p, const struct BossState* boss,
             RoundPhase phase, int currentRound, Vector2 mouseScreen)
{
    // Custom crosshair at screen mouse position
    Texture2D ch = p->currentweapon.crosshair_texture;
    DrawTexture(ch, (int)mouseScreen.x - ch.width / 2, (int)mouseScreen.y - ch.height / 2, WHITE);

    // Weapon info & controls hint
    DrawText(TextFormat("Weapon: %s", p->currentweapon.name), 10, 10, 20, DARKGRAY);
    DrawText("Hold Left Click to Shoot | Press 1-5 to switch", 10, 40, 20, LIGHTGRAY);

    // Player health bar (bottom-left)
    int hpFill = (int)(200 * ((float)p->health / (float)PLAYER_MAX_HEALTH));
    if (hpFill < 0) hpFill = 0;
    DrawRectangle(10, SCREEN_HEIGHT - 28, 200, 18, DARKGRAY);
    DrawRectangle(10, SCREEN_HEIGHT - 28, hpFill, 18, p->health > 40 ? GREEN : RED);
    DrawText(TextFormat("HP: %d", p->health > 0 ? p->health : 0),
             10, SCREEN_HEIGHT - 50, 20, WHITE);

    // Round counter (top-right during wave phases)
    if (phase == PHASE_FIGHTING || phase == PHASE_INTERMISSION) {
        DrawText(TextFormat("Round: %d / %d", currentRound + 1, TOTAL_WAVES),
                 SCREEN_WIDTH - 210, 10, 24, YELLOW);
    }

    // Boss health bar & active pattern label (top-center)
    if (phase == PHASE_BOSS && boss->entity.active) {
        int bsFill = (int)(500 * ((float)boss->entity.health / (float)BOSS_MAX_HEALTH));
        if (bsFill < 0) bsFill = 0;
        DrawRectangle(SCREEN_WIDTH / 2 - 250, 10, 500, 22, DARKGRAY);
        DrawRectangle(SCREEN_WIDTH / 2 - 250, 10, bsFill, 22, MAROON);
        DrawText("BOSS", SCREEN_WIDTH / 2 - 22, 13, 20, WHITE);

        const char* patNames[] = { "Spiral", "Aimed Burst", "Ring Blast" };
        DrawText(TextFormat("[ %s ]", patNames[boss->pattern]),
                 SCREEN_WIDTH / 2 - 55, 40, 18, ORANGE);
    }
}

void drawOverlays(RoundPhase phase, int currentRound, float intermissionTimer)
{
    if (phase == PHASE_INTERMISSION) {
        DrawRectangle(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, (Color){ 0, 0, 0, 130 });
        DrawText(TextFormat("ROUND %d CLEAR!", currentRound + 1),
                 SCREEN_WIDTH / 2 - 195, SCREEN_HEIGHT / 2 - 36, 52, YELLOW);
        DrawText(TextFormat("Next round in %.0f...", INTERMISSION_DURATION - intermissionTimer),
                 SCREEN_WIDTH / 2 - 130, SCREEN_HEIGHT / 2 + 28, 28, WHITE);
    }

    if (phase == PHASE_GAMEOVER) {
        DrawRectangle(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, (Color){ 0, 0, 0, 170 });
        DrawText("GAME OVER", SCREEN_WIDTH / 2 - 180, SCREEN_HEIGHT / 2 - 50, 72, RED);
        // NOTE: "6 rounds" counts the 5 waves + boss stage
        DrawText(TextFormat("Survived %d / 6 rounds", currentRound + 1),
                 SCREEN_WIDTH / 2 - 165, SCREEN_HEIGHT / 2 + 40, 28, LIGHTGRAY);
        DrawText("Close the window to quit",
                 SCREEN_WIDTH / 2 - 130, SCREEN_HEIGHT / 2 + 84, 22, GRAY);
    }

    if (phase == PHASE_WIN) {
        DrawRectangle(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, (Color){ 0, 0, 0, 170 });
        DrawText("YOU WIN!", SCREEN_WIDTH / 2 - 150, SCREEN_HEIGHT / 2 - 56, 80, GOLD);
        DrawText("The desert is safe for now...",
                 SCREEN_WIDTH / 2 - 210, SCREEN_HEIGHT / 2 + 44, 28, WHITE);
        DrawText("Close the window to quit",
                 SCREEN_WIDTH / 2 - 130, SCREEN_HEIGHT / 2 + 86, 22, GRAY);
    }
}

// ─── 6. Main Game Loop ────────────────────────────────────────────────────────

int main(void)
{
    // Window & audio setup
    InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT, "PF project demo");
    HideCursor();
    SetTargetFPS(60);
    InitAudioDevice();

    struct Assets assets = loadAssets();
    PlayMusicStream(assets.mus_phase1);

    // Core entities & templates
    struct player player1;
    initPlayer(&player1);

    struct weapon weapons[WEAPON_COUNT];
    initWeapons(weapons);
    player1.currentweapon = weapons[0]; // start with Pistol

    struct enemy blue, yellow, gold;
    struct BossState boss = { 0 };
    initEnemyTemplates(&blue, &yellow, &gold, &boss.entity);

    // Pools
    struct bullet bullets[MAX_PLAYER_BULLETS];
    struct bullet ebullets[MAX_ENEMY_BULLETS];
    struct enemy  enemies[MAX_ENEMIES];
    initBulletPool(bullets, MAX_PLAYER_BULLETS);
    initBulletPool(ebullets, MAX_ENEMY_BULLETS);
    initEnemyPool(enemies, MAX_ENEMIES);

    // Camera setup
    Camera2D camera = { 0 };
    camera.target   = (Vector2){ player1.x, player1.y };
    camera.offset   = (Vector2){ SCREEN_WIDTH / 2.0f, SCREEN_HEIGHT / 2.0f };
    camera.zoom     = 1.0f;

    // Wave table: { blue, yellow, gold } counts for each of the 5 waves
    const int roundConfig[TOTAL_WAVES][3] = {
        { 2, 0, 0 },
        { 3, 2, 0 },
        { 4, 2, 1 },
        { 4, 4, 2 },
        { 6, 4, 3 },
    };

    // Match state
    GameState  currentState       = STATE_MAP1;
    RoundPhase phase              = PHASE_FIGHTING;
    int        currentRound       = 0;
    bool       needsSpawn         = true;
    int        enemyFrame         = 0;
    float      enemyFrameTimer    = 0.0f;
    float      playerDmgCooldown  = 0.0f;
    float      intermissionTimer  = 0.0f;
    float      playerDeathTimer   = 0.0f;
    bool       playerDeathPlaying = false;

    // Main loop
    while (!WindowShouldClose()) {
        float dt          = GetFrameTime();
        float currentTime = (float)GetTime();

        UpdateMusicStream(assets.mus_phase1);
        UpdateMusicStream(assets.mus_boss);
        UpdateMusicStream(assets.mus_running);

        Vector2 mouseScreen = GetMousePosition();
        Vector2 mouseWorld  = GetScreenToWorld2D(mouseScreen, camera);
        playerDmgCooldown  -= dt;

        // ── Update ────────────────────────────────────────────────────────────
        handleWeaponSwitch(&player1, weapons);
        updatePlayer(&player1, currentState, dt, &assets);
        updateCameraFollow(&camera, &player1, mouseWorld, dt);
        handlePlayerShooting(&player1, bullets, mouseWorld, currentTime, &assets);
        updateBullets(bullets, MAX_PLAYER_BULLETS, dt, -3000.0f, 4000.0f, -3000.0f, 4000.0f);

        updateWaveSystem(enemies, bullets, &player1, &boss,
                         &blue, &yellow, &gold, roundConfig,
                         currentRound, &needsSpawn,
                         &enemyFrame, &enemyFrameTimer,
                         &playerDmgCooldown, &intermissionTimer,
                         &phase, &currentState,
                         &playerDeathPlaying, &playerDeathTimer,
                         &assets, dt);

        if (phase == PHASE_INTERMISSION) {
            intermissionTimer += dt;
            if (intermissionTimer >= INTERMISSION_DURATION) {
                currentRound++;
                needsSpawn = true;
                phase      = PHASE_FIGHTING;
            }
        }

        if (playerDeathPlaying) {
            playerDeathTimer += dt;
            if (playerDeathTimer >= DEATH_LINGER_TIME) {
                phase = PHASE_GAMEOVER;
            }
        }

        updateBoss(&boss, ebullets, bullets, &player1,
                   &playerDmgCooldown, &phase,
                   &playerDeathPlaying, &playerDeathTimer,
                   &assets, dt);

        // ── Draw ──────────────────────────────────────────────────────────────
        BeginDrawing();
            ClearBackground(BLACK);

            BeginMode2D(camera);
                drawMap(currentState, &assets);
                if (phase == PHASE_FIGHTING || phase == PHASE_INTERMISSION) {
                    drawEnemies(enemies, enemyFrame);
                }
                if (phase == PHASE_BOSS && boss.entity.active) {
                    drawBoss(&boss);
                }
                drawBullets(bullets, ebullets);
                drawPlayer(&player1, mouseWorld, playerDeathPlaying);
            EndMode2D();

            drawHUD(&player1, &boss, phase, currentRound, mouseScreen);
            drawOverlays(phase, currentRound, intermissionTimer);
        EndDrawing();
    }

    // Cleanup
    for (int i = 0; i < WEAPON_COUNT; i++) {
        UnloadTexture(weapons[i].weapon_texture);
        UnloadTexture(weapons[i].crosshair_texture);
    }

    UnloadTexture(player1.deadsprite);
    UnloadTexture(blue.deadsprite);
    UnloadTexture(yellow.deadsprite);
    UnloadTexture(gold.deadsprite);
    UnloadTexture(boss.entity.deadsprite);

    for (int i = 0; i < ANIM_FRAME_COUNT; i++) {
        UnloadTexture(player1.walkingframes[i]);
        UnloadTexture(blue.frames[i]);
        UnloadTexture(yellow.frames[i]);
        UnloadTexture(gold.frames[i]);
        UnloadTexture(boss.entity.frames[i]);
    }

    unloadAssets(&assets);
    CloseAudioDevice();
    CloseWindow();
    return 0;
}
