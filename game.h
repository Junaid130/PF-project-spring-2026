#ifndef GAME_H
#define GAME_H

#include <raylib.h>
#include <stdbool.h>

// ─── Screen & World Constants ─────────────────────────────────────────────────

#define SCREEN_WIDTH   1280
#define SCREEN_HEIGHT   720

// Root folder for every image, sound, and music file.
// Asset layout:
//   assets/maps/       map1_night_desert.png, map2_day_desert.png
//   assets/enemies/    blue|red|gold|boss/{walk_1,walk_2,walk_3,dead}.png
//   assets/player/     walk_1.png, walk_2.png, walk_3.png, dead.png
//   assets/weapons/    pistol|smg|sniper|rifle|shotgun{,_crosshair}.png
//   assets/sounds/     weapon_*.mp3, player_hurt.mp3, game_over.mp3, music_*.mp3
#define ASSETS_DIR "assets"

// Map layout: 42 x 42 tiles, 30 px each -> 1260 x 1260 px world
#define MAP_TILE_SIZE    30
#define MAP_COLS         42
#define MAP_ROWS         42
#define MAP_PIXEL_SIZE 1260

// Walkable arena bounds (manually tuned to match each map's borders)
#define MAP1_BOUND_MIN   75.0f
#define MAP1_BOUND_MAX 1185.0f

#define MAP2_BOUND_MIN   45.0f
#define MAP2_BOUND_MAX 1215.0f

// ─── Pool Sizes & Wave Tuning ─────────────────────────────────────────────────

#define MAX_PLAYER_BULLETS  500
#define MAX_ENEMY_BULLETS   200
#define MAX_ENEMIES          20
#define TOTAL_WAVES           5
#define WEAPON_COUNT          5
#define ANIM_FRAME_COUNT      3

// ─── Gameplay Timers & Distances ──────────────────────────────────────────────

#define DEATH_LINGER_TIME        2.0f
#define INTERMISSION_DURATION    2.5f
#define ANIM_FRAME_DURATION      0.15f

#define PLAYER_MAX_HEALTH        100
#define PLAYER_ENEMY_HIT_CD      0.6f   // damage cooldown on enemy contact
#define PLAYER_BOSS_HIT_CD       0.2f   // damage cooldown on boss projectiles

#define SHOTGUN_PELLET_COUNT     6
#define SHOTGUN_SPREAD_DEG      10

#define ENEMY_CONTACT_RADIUS    35.0f
#define ENEMY_BULLET_HIT_RADIUS 20.0f
#define BOSS_BULLET_HIT_RADIUS  32.0f
#define PLAYER_EBULLET_RADIUS   18.0f

#define BOSS_MAX_HEALTH         500
#define BOSS_ORBIT_RADIUS       240.0f
#define BOSS_ORBIT_SPEED        0.35f   // radians per second
#define BOSS_PATTERN_DURATION   5.0f
#define BOSS_BULLET_SPEED       200.0f

// ─── Enums ────────────────────────────────────────────────────────────────────

// Which map texture & boundary box is currently active.
typedef enum {
    STATE_MAP1 = 0, // Purple night desert (waves 1-5)
    STATE_MAP2 = 1  // Sandy day desert (boss arena)
} GameState;

// High-level state machine for the match.
typedef enum {
    PHASE_FIGHTING,     // Active enemy wave
    PHASE_INTERMISSION, // Short "ROUND CLEAR" pause between waves
    PHASE_BOSS,         // Final boss fight on Map 2
    PHASE_GAMEOVER,     // Player died (after death linger finishes)
    PHASE_WIN           // Boss defeated
} RoundPhase;

// ─── Data Structs (natural candidates for C++ classes) ────────────────────────

// NOTE: In the C version, weapons share one struct with boolean flags
// (isSniper, isShotgun). In C++, this maps cleanly to a Weapon base class
// or subclasses with virtual fire().
struct weapon {
    char name[20];
    int damage;
    float bulletspeed;
    float firerate;       // minimum seconds between shots
    float lastfiretime;   // timestamp (GetTime()) of last shot
    bool isSniper;        // draws bullet trail + sniper sound
    bool isShotgun;       // fires SHOTGUN_PELLET_COUNT pellets with spread
    Texture2D weapon_texture;
    Texture2D crosshair_texture;
};

struct player {
    float x;
    float y;
    float speed;
    int health;
    struct weapon currentweapon; // NOTE: copied by value on switch, resetting lastfiretime
    Texture2D walkingframes[ANIM_FRAME_COUNT];
    int currentframe;
    float frameTimer;
    Texture2D deadsprite;
};

// Used for both player bullets and boss (enemy) bullets.
struct bullet {
    float x;
    float y;
    float prevX;    // previous frame position (used for sniper trail line)
    float prevY;
    float dx;       // velocity X (px/sec)
    float dy;       // velocity Y (px/sec)
    bool active;
    bool hastrail;
};

// Used for wave enemies and as the underlying entity inside BossState.
struct enemy {
    char name[20];
    float x;
    float y;
    float speed;
    int health;
    int damage;
    Texture2D frames[ANIM_FRAME_COUNT];
    bool active;
    Texture2D deadsprite;
    float deathTimer;
    bool isDead;    // true while lingering as a corpse sprite
};

// Groups the boss entity with its AI pattern timers and animation state.
struct BossState {
    struct enemy entity;
    float shootTimer;       // time since last volley
    float patternTimer;     // time spent in current attack pattern
    int pattern;            // 0 = spiral, 1 = aimed burst, 2 = ring blast
    float spiralAngle;      // accumulating rotation for spiral pattern
    int frame;
    float frameTimer;
};

// All shared audio & map assets. Maps naturally to an RAII AssetManager in C++.
struct Assets {
    Texture2D map_night;   // Map 1: purple night desert (waves 1-5)
    Texture2D map_day;     // Map 2: sandy day desert (boss arena)

    Sound snd_rifle;
    Sound snd_smg;         // NOTE: loaded and unloaded, currently unused (SMG plays snd_rifle)
    Sound snd_sniper;
    Sound snd_shotgun;
    Sound snd_player_hurt;
    Sound snd_game_over;

    Music mus_phase1;
    Music mus_boss;
    Music mus_running;
};

// ─── Function Declarations ────────────────────────────────────────────────────

// Assets
struct Assets loadAssets(void);
void unloadAssets(struct Assets* assets);

// Initialization
void initPlayer(struct player* p);
void initWeapons(struct weapon weapons[WEAPON_COUNT]);
void initEnemyTemplates(struct enemy* blue, struct enemy* yellow,
                        struct enemy* gold, struct enemy* boss);
void initBulletPool(struct bullet* pool, int poolSize);
void initEnemyPool(struct enemy* pool, int poolSize);

// Spawning & Shooting
void spawnEnemy(struct enemy* pool, int index, const struct enemy* tmpl,
                float boundMin, float boundMax);
void fireEnemyBullet(struct bullet* pool, int poolSize,
                     float fromX, float fromY, float angle, float speed);

// Per-frame Update Helpers
void handleWeaponSwitch(struct player* p, const struct weapon weapons[WEAPON_COUNT]);
void updatePlayer(struct player* p, GameState currentState, float dt,
                  const struct Assets* assets);
void updateCameraFollow(Camera2D* camera, const struct player* p,
                        Vector2 mouseWorld, float dt);
void handlePlayerShooting(struct player* p, struct bullet* bullets,
                          Vector2 mouseWorld, float currentTime,
                          const struct Assets* assets);
void updateBullets(struct bullet* pool, int poolSize, float dt,
                   float minX, float maxX, float minY, float maxY);

void updateWaveSystem(struct enemy* enemies, struct bullet* bullets,
                      struct player* p, struct BossState* boss,
                      const struct enemy* blue, const struct enemy* yellow,
                      const struct enemy* gold, const int roundConfig[TOTAL_WAVES][3],
                      int currentRound, bool* needsSpawn,
                      int* enemyFrame, float* enemyFrameTimer,
                      float* playerDmgCooldown, float* intermissionTimer,
                      RoundPhase* phase, GameState* currentState,
                      bool* playerDeathPlaying, float* playerDeathTimer,
                      const struct Assets* assets, float dt);

void updateBoss(struct BossState* boss, struct bullet* ebullets,
                struct bullet* bullets, struct player* p,
                float* playerDmgCooldown, RoundPhase* phase,
                bool* playerDeathPlaying, float* playerDeathTimer,
                const struct Assets* assets, float dt);

// Rendering Helpers
void drawMap(GameState currentState, const struct Assets* assets);
void drawEnemies(const struct enemy* enemies, int enemyFrame);
void drawBoss(const struct BossState* boss);
void drawBullets(const struct bullet* playerBullets, const struct bullet* enemyBullets);
void drawPlayer(const struct player* p, Vector2 mouseWorld, bool playerDeathPlaying);
void drawHUD(const struct player* p, const struct BossState* boss,
             RoundPhase phase, int currentRound, Vector2 mouseScreen);
void drawOverlays(RoundPhase phase, int currentRound, float intermissionTimer);

#endif // GAME_H
