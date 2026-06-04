#include <GL/glut.h>
#include <GL/gl.h>
#include <GL/glu.h>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <cstdio>
#include <ctime>
#include <vector>
#include <string>
#include <algorithm>
#include <queue>

// ============================================================
// CONSTANTS
// ============================================================
#define WINDOW_W 1280
#define WINDOW_H 720
#define PI 3.14159265358979323846f

// Maze
#define MAZE_ROWS 45
#define MAZE_COLS 45
#define CELL_SIZE 4.0f
#define WALL_HEIGHT 5.5f

// Player
#define PLAYER_SPEED 0.08f
#define PLAYER_RUN_SPEED 0.16f
#define PLAYER_HEIGHT 1.7f
#define MOUSE_SENSITIVITY 0.15f
#define MAX_ENERGY 100
#define MAX_AMMO 30
#define RELOAD_TIME 2000

// Combat
#define ENEMY_TOUCH_RANGE 1.8f
#define GUN_RANGE 50.0f
#define DAMAGE_COOLDOWN 1.0f

// ============================================================
// ENUMS
// ============================================================
enum GameState
{
    MENU,
    OUTSIDE,
    INSIDE,
    PAUSE,
    WIN,
    GAME_OVER
};
enum EnemyType
{
    SKELETON,
    WRAITH,
    SPIDER,
    GHOST
};
enum TrapType
{
    SPIKE_TRAP,
    POISON_GAS,
    FALLING_ROCKS
};
enum ParticleType
{
    DUST,
    EMBER,
    BLOOD_PARTICLE,
    SPARK
};

// ============================================================
// STRUCTURES
// ============================================================
struct Vec3
{
    float x, y, z;
    Vec3(float x = 0, float y = 0, float z = 0) : x(x), y(y), z(z) {}
    Vec3 operator+(const Vec3 &o) const { return Vec3(x + o.x, y + o.y, z + o.z); }
    Vec3 operator-(const Vec3 &o) const { return Vec3(x - o.x, y - o.y, z - o.z); }
    Vec3 operator*(float s) const { return Vec3(x * s, y * s, z * s); }
    float length() const { return sqrtf(x * x + y * y + z * z); }
    Vec3 normalize() const
    {
        float l = length();
        if (l < 0.0001f)
            return Vec3();
        return Vec3(x / l, y / l, z / l);
    }
    float dot(const Vec3 &o) const { return x * o.x + y * o.y + z * o.z; }
};

struct Player
{
    Vec3 pos;
    float yaw, pitch;
    int energy;
    int ammo;
    int score;
    bool isRunning;
    bool isReloading;
    int reloadStart;
    bool keys[256];
    float damageCooldown;
    float screenShake;
    float bloodOverlay;
    float heartbeatPhase;
    int keysCollected;
    bool hasGoldKey, hasSilverKey;
    float jumpScareTimer;
    float breathFog;

    Player() : yaw(0), pitch(0), energy(MAX_ENERGY), ammo(MAX_AMMO),
               score(0), isRunning(false), isReloading(false), reloadStart(0),
               damageCooldown(0), screenShake(0), bloodOverlay(0),
               heartbeatPhase(0), keysCollected(0), hasGoldKey(false),
               hasSilverKey(false), jumpScareTimer(0), breathFog(0)
    {
        memset(keys, 0, sizeof(keys));
    }
};

struct Enemy
{
    Vec3 pos;
    Vec3 spawnPos;
    EnemyType type;
    int hp, maxHp;
    float speed;
    bool alive;
    int damageAmount;
    int scoreValue;
    float hitFlashTimer;
    bool movingForward;
    int patrolAxis;
    float patrolRange;
    float animPhase;
    float detectionRange;
    bool isChasing;
    float spawnTimer; // for random spawning
    bool isSpawning;  // spawn animation
    float spawnAnimTimer;
    float deathTimer; // death animation
    bool isDying;

    Enemy() : hp(3), maxHp(3), speed(0.02f), alive(true), damageAmount(20),
              scoreValue(100), hitFlashTimer(0), movingForward(true), patrolAxis(0),
              patrolRange(8.0f), animPhase(0), detectionRange(15.0f), isChasing(false),
              spawnTimer(0), isSpawning(false), spawnAnimTimer(0), deathTimer(0), isDying(false) {}
};

struct Trap
{
    Vec3 pos;
    TrapType type;
    bool active;
    bool triggered;
    float cooldown;
    float animTimer;
    int damage;

    Trap() : active(true), triggered(false), cooldown(0), animTimer(0), damage(15) {}
};

struct Particle
{
    Vec3 pos, vel;
    float life, maxLife;
    float size;
    float r, g, b, a;
    ParticleType type;
    bool alive;

    Particle() : life(0), maxLife(1), size(0.1f), r(1), g(1), b(1), a(1), alive(false) {}
};

struct Torch
{
    Vec3 pos;
    float flickerPhase;
    float intensity;
};

struct Cloud
{
    float x, y, z, speed, size;
};
struct Bird
{
    float x, y, z, speed, wingPhase;
};

struct Skull
{
    Vec3 pos;
    float rotation;
    float scale;
};

struct BloodSplatter
{
    Vec3 pos;
    float size;
    int wallFace; // 0=floor, 1=north, 2=south, 3=east, 4=west
};

struct Cobweb
{
    Vec3 pos;
    float size;
    int corner; // which corner of cell
};

struct WallEyes
{
    Vec3 pos;
    float blinkTimer;
    bool isOpen;
};

struct LockedDoor
{
    int row, col;
    bool needsGoldKey;
    bool isOpen;
    float openAnim;
};

struct KeyItem
{
    Vec3 pos;
    bool isGold;
    bool collected;
    float bobPhase;
};

struct Potion
{
    Vec3 pos;
    bool collected;
    float bobPhase;
    bool isDropped;
};

// ============================================================
// GLOBALS
// ============================================================
GameState gameState = MENU;
Player player;
std::vector<Enemy> enemies;
std::vector<Trap> traps;
std::vector<Particle> particles;
std::vector<Torch> torches;
std::vector<Cloud> clouds;
std::vector<Bird> birds;
std::vector<Skull> skulls;
std::vector<BloodSplatter> bloodSplatters;
std::vector<Cobweb> cobwebs;
std::vector<WallEyes> wallEyes;
std::vector<LockedDoor> lockedDoors;
std::vector<KeyItem> keyItems;
std::vector<Potion> potions;

int maze[MAZE_ROWS][MAZE_COLS];
bool visited[MAZE_ROWS][MAZE_COLS];

int lastMouseX, lastMouseY;
bool firstMouse = true;
bool mouseCaptured = false;

int lastTime = 0;
GameState prevGameState = OUTSIDE;
float deltaTime = 0;
float gameTime = 0;

// Gun
float gunRecoil = 0;
float muzzleFlashTimer = 0;

// Mummy
Vec3 mummyPos;
float mummyRotation = 0;

// Horror effects
float lightningTimer = 0;
float lightningFlash = 0;
float ambientPulse = 0;
float globalFogDensity = 0.015f;
float jumpScareAlpha = 0;
float whisperTimer = 0;
float creeakTimer = 0;
bool screenFlicker = false;
float flickerTimer = 0;
float enemySpawnTimer = 0;
float horrorEventTimer = 0;

// Spawn system
float nextSpawnTime = 15.0f;
int maxEnemies = 30;

// ============================================================
// PARTICLE SYSTEM
// ============================================================
#define MAX_PARTICLES 500

void initParticles()
{
    particles.resize(MAX_PARTICLES);
}

void spawnParticle(Vec3 pos, Vec3 vel, float life, float size,
                   float r, float g, float b, float a, ParticleType type)
{
    for (auto &p : particles)
    {
        if (!p.alive)
        {
            p.pos = pos;
            p.vel = vel;
            p.life = life;
            p.maxLife = life;
            p.size = size;
            p.r = r;
            p.g = g;
            p.b = b;
            p.a = a;
            p.type = type;
            p.alive = true;
            return;
        }
    }
}

void spawnBloodBurst(Vec3 pos, int count)
{
    for (int i = 0; i < count; i++)
    {
        Vec3 vel(
            ((rand() % 100) - 50) / 50.0f * 2.0f,
            (rand() % 100) / 100.0f * 3.0f,
            ((rand() % 100) - 50) / 50.0f * 2.0f);
        float life = 0.5f + (rand() % 100) / 100.0f;
        spawnParticle(pos, vel, life, 0.05f + (rand() % 10) / 100.0f,
                      0.6f + (rand() % 40) / 100.0f, 0, 0, 1.0f, BLOOD_PARTICLE);
    }
}

void spawnEmbers(Vec3 pos, int count)
{
    for (int i = 0; i < count; i++)
    {
        Vec3 vel(
            ((rand() % 100) - 50) / 200.0f,
            0.5f + (rand() % 100) / 100.0f,
            ((rand() % 100) - 50) / 200.0f);
        spawnParticle(pos, vel, 1.0f + (rand() % 200) / 100.0f, 0.03f,
                      1.0f, 0.5f + (rand() % 50) / 100.0f, 0, 0.9f, EMBER);
    }
}

void spawnDust(Vec3 pos, int count)
{
    for (int i = 0; i < count; i++)
    {
        Vec3 vel(
            ((rand() % 100) - 50) / 300.0f,
            0.1f + (rand() % 50) / 200.0f,
            ((rand() % 100) - 50) / 300.0f);
        spawnParticle(pos, vel, 2.0f + (rand() % 300) / 100.0f, 0.02f + (rand() % 5) / 100.0f,
                      0.6f, 0.5f, 0.4f, 0.3f, DUST);
    }
}

void updateParticles(float dt)
{
    for (auto &p : particles)
    {
        if (!p.alive)
            continue;
        p.life -= dt;
        if (p.life <= 0)
        {
            p.alive = false;
            continue;
        }

        p.pos = p.pos + p.vel * dt;
        p.vel.y -= 2.0f * dt; // gravity

        if (p.type == EMBER)
        {
            p.vel.y += 3.0f * dt; // embers float up
            p.a = p.life / p.maxLife;
        }
        else if (p.type == DUST)
        {
            p.vel.y += 1.0f * dt;
            p.a = 0.3f * (p.life / p.maxLife);
        }
        else if (p.type == BLOOD_PARTICLE)
        {
            if (p.pos.y < 0.05f)
            {
                p.pos.y = 0.05f;
                p.vel = Vec3(0, 0, 0);
            }
            p.a = p.life / p.maxLife;
        }
    }
}

void drawParticles()
{
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDisable(GL_LIGHTING);

    glPointSize(3.0f);
    glBegin(GL_POINTS);
    for (auto &p : particles)
    {
        if (!p.alive)
            continue;
        glColor4f(p.r, p.g, p.b, p.a);
        glVertex3f(p.pos.x, p.pos.y, p.pos.z);
    }
    glEnd();

    // Larger particles as quads
    for (auto &p : particles)
    {
        if (!p.alive || p.size < 0.04f)
            continue;
        glColor4f(p.r, p.g, p.b, p.a);
        glPushMatrix();
        glTranslatef(p.pos.x, p.pos.y, p.pos.z);
        // Billboard
        float mv[16];
        glGetFloatv(GL_MODELVIEW_MATRIX, mv);
        mv[0] = 1;
        mv[1] = 0;
        mv[2] = 0;
        mv[4] = 0;
        mv[5] = 1;
        mv[6] = 0;
        mv[8] = 0;
        mv[9] = 0;
        mv[10] = 1;
        float s = p.size;
        glBegin(GL_QUADS);
        glVertex3f(-s, -s, 0);
        glVertex3f(s, -s, 0);
        glVertex3f(s, s, 0);
        glVertex3f(-s, s, 0);
        glEnd();
        glPopMatrix();
    }
    glDisable(GL_BLEND);
}

// ============================================================
// HELPERS
// ============================================================
void setColor(float r, float g, float b, float a = 1.0f) { glColor4f(r, g, b, a); }
void setColorHex(int hex, float a = 1.0f)
{
    glColor4f(((hex >> 16) & 0xFF) / 255.0f, ((hex >> 8) & 0xFF) / 255.0f, (hex & 0xFF) / 255.0f, a);
}

void drawBox(float x, float y, float z, float sx, float sy, float sz)
{
    glPushMatrix();
    glTranslatef(x, y, z);
    glScalef(sx, sy, sz);
    glutSolidCube(1.0);
    glPopMatrix();
}

void drawText(float x, float y, const char *text, void *font = GLUT_BITMAP_HELVETICA_18)
{
    glRasterPos2f(x, y);
    for (const char *c = text; *c; c++)
        glutBitmapCharacter(font, *c);
}

void drawTextLarge(float x, float y, const char *text)
{
    drawText(x, y, text, GLUT_BITMAP_TIMES_ROMAN_24);
}

void begin2D()
{
    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    gluOrtho2D(0, WINDOW_W, 0, WINDOW_H);
    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_LIGHTING);
}

void end2D()
{
    glEnable(GL_DEPTH_TEST);
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);
    glPopMatrix();
}

// ============================================================
// MAZE GENERATION
// ============================================================
void carveMaze(int r, int c)
{
    visited[r][c] = true;
    maze[r][c] = 0;
    int dirs[4][2] = {{-2, 0}, {2, 0}, {0, -2}, {0, 2}};
    for (int i = 3; i > 0; i--)
    {
        int j = rand() % (i + 1);
        std::swap(dirs[i][0], dirs[j][0]);
        std::swap(dirs[i][1], dirs[j][1]);
    }
    for (int i = 0; i < 4; i++)
    {
        int nr = r + dirs[i][0], nc = c + dirs[i][1];
        if (nr >= 1 && nr < MAZE_ROWS - 1 && nc >= 1 && nc < MAZE_COLS - 1 && !visited[nr][nc])
        {
            maze[r + dirs[i][0] / 2][c + dirs[i][1] / 2] = 0;
            carveMaze(nr, nc);
        }
    }
}

void generateMaze()
{
    for (int r = 0; r < MAZE_ROWS; r++)
        for (int c = 0; c < MAZE_COLS; c++)
            maze[r][c] = 1;
    memset(visited, 0, sizeof(visited));
    carveMaze(1, 1);

    maze[1][0] = 0;
    maze[1][1] = 0;

    // Central chamber
    int cR = MAZE_ROWS / 2;
    int cC = MAZE_COLS / 2;
    if (cR % 2 == 0)
        cR++;
    if (cC % 2 == 0)
        cC++;
    for (int r = cR - 4; r <= cR + 4; r++)
        for (int c = cC - 4; c <= cC + 4; c++)
            if (r >= 1 && r < MAZE_ROWS - 1 && c >= 1 && c < MAZE_COLS - 1)
                maze[r][c] = 0;

    // Paths to chamber
    for (int r = cR - 7; r <= cR + 7; r++)
        if (r >= 1 && r < MAZE_ROWS - 1)
            maze[r][cC] = 0;
    for (int c = cC - 7; c <= cC + 7; c++)
        if (c >= 1 && c < MAZE_COLS - 1)
            maze[cR][c] = 0;

    // Extra passages
    for (int i = 0; i < 80; i++)
    {
        int r = 2 + rand() % (MAZE_ROWS - 4), c = 2 + rand() % (MAZE_COLS - 4);
        if (maze[r][c] == 1)
        {
            int n = 0;
            if (maze[r - 1][c] == 0)
                n++;
            if (maze[r + 1][c] == 0)
                n++;
            if (maze[r][c - 1] == 0)
                n++;
            if (maze[r][c + 1] == 0)
                n++;
            if (n >= 2)
                maze[r][c] = 0;
        }
    }

    mummyPos = Vec3(cC * CELL_SIZE + CELL_SIZE / 2, 0, cR * CELL_SIZE + CELL_SIZE / 2);
}

// ============================================================
// COLLISION
// ============================================================
bool isWall(float wx, float wz)
{
    int c = (int)(wx / CELL_SIZE), r = (int)(wz / CELL_SIZE);
    if (r < 0 || r >= MAZE_ROWS || c < 0 || c >= MAZE_COLS)
        return true;
    // Check locked doors
    for (auto &d : lockedDoors)
        if (d.row == r && d.col == c && !d.isOpen)
            return true;
    return maze[r][c] == 1;
}

bool canMoveTo(float x, float z, float radius = 0.4f)
{
    return !isWall(x - radius, z - radius) && !isWall(x + radius, z - radius) &&
           !isWall(x - radius, z + radius) && !isWall(x + radius, z + radius);
}

// ============================================================
// SETUP HORROR ELEMENTS
// ============================================================
void setupSkulls()
{
    skulls.clear();
    for (int r = 2; r < MAZE_ROWS - 2; r++)
        for (int c = 2; c < MAZE_COLS - 2; c++)
        {
            if (maze[r][c] == 0 && rand() % 20 == 0)
            {
                Skull s;
                s.pos = Vec3(c * CELL_SIZE + (rand() % 30) / 10.0f, 0.1f, r * CELL_SIZE + (rand() % 30) / 10.0f);
                s.rotation = (float)(rand() % 360);
                s.scale = 0.15f + (rand() % 10) / 100.0f;
                skulls.push_back(s);
            }
        }
}

void setupBloodSplatters()
{
    bloodSplatters.clear();
    for (int r = 2; r < MAZE_ROWS - 2; r++)
        for (int c = 2; c < MAZE_COLS - 2; c++)
        {
            if (maze[r][c] == 0 && rand() % 15 == 0)
            {
                BloodSplatter b;
                b.pos = Vec3(c * CELL_SIZE + CELL_SIZE / 2, 0.02f, r * CELL_SIZE + CELL_SIZE / 2);
                b.size = 0.5f + (rand() % 20) / 10.0f;
                b.wallFace = rand() % 5;
                if (b.wallFace > 0)
                    b.pos.y = 1.0f + (rand() % 30) / 10.0f;
                bloodSplatters.push_back(b);
            }
        }
}

void setupCobwebs()
{
    cobwebs.clear();
    for (int r = 1; r < MAZE_ROWS - 1; r++)
        for (int c = 1; c < MAZE_COLS - 1; c++)
        {
            if (maze[r][c] == 0 && rand() % 12 == 0)
            {
                // Check if corner (adjacent to 2 walls)
                int walls = 0;
                if (r > 0 && maze[r - 1][c] == 1)
                    walls++;
                if (r < MAZE_ROWS - 1 && maze[r + 1][c] == 1)
                    walls++;
                if (c > 0 && maze[r][c - 1] == 1)
                    walls++;
                if (c < MAZE_COLS - 1 && maze[r][c + 1] == 1)
                    walls++;
                if (walls >= 2)
                {
                    Cobweb w;
                    w.pos = Vec3(c * CELL_SIZE + CELL_SIZE / 2, WALL_HEIGHT - 0.5f, r * CELL_SIZE + CELL_SIZE / 2);
                    w.size = 1.0f + (rand() % 15) / 10.0f;
                    w.corner = rand() % 4;
                    cobwebs.push_back(w);
                }
            }
        }
}

void setupWallEyes()
{
    wallEyes.clear();
    for (int r = 3; r < MAZE_ROWS - 3; r++)
        for (int c = 3; c < MAZE_COLS - 3; c++)
        {
            if (maze[r][c] == 1 && rand() % 25 == 0)
            {
                // Check if this wall faces an open cell
                bool facesOpen = false;
                if (r > 0 && maze[r - 1][c] == 0)
                    facesOpen = true;
                if (r < MAZE_ROWS - 1 && maze[r + 1][c] == 0)
                    facesOpen = true;
                if (c > 0 && maze[r][c - 1] == 0)
                    facesOpen = true;
                if (c < MAZE_COLS - 1 && maze[r][c + 1] == 0)
                    facesOpen = true;
                if (facesOpen)
                {
                    WallEyes e;
                    e.pos = Vec3(c * CELL_SIZE + CELL_SIZE / 2, 2.0f + (rand() % 20) / 10.0f, r * CELL_SIZE + CELL_SIZE / 2);
                    e.blinkTimer = (rand() % 500) / 100.0f;
                    e.isOpen = true;
                    wallEyes.push_back(e);
                }
            }
        }
}

void setupTraps()
{
    traps.clear();
    for (int r = 4; r < MAZE_ROWS - 4; r++)
        for (int c = 4; c < MAZE_COLS - 4; c++)
        {
            if (maze[r][c] == 0 && rand() % 30 == 0)
            {
                Trap t;
                t.pos = Vec3(c * CELL_SIZE + CELL_SIZE / 2, 0, r * CELL_SIZE + CELL_SIZE / 2);
                t.type = (TrapType)(rand() % 3);
                t.damage = (t.type == SPIKE_TRAP) ? 25 : (t.type == POISON_GAS) ? 10
                                                                                : 20;
                traps.push_back(t);
            }
        }
}

// ============================================================
// POTION SYSTEM
// ============================================================
void setupPotions()
{
    potions.clear();
    for (int r = 2; r < MAZE_ROWS - 2; r++)
        for (int c = 2; c < MAZE_COLS - 2; c++)
        {
            if (maze[r][c] == 0 && rand() % 18 == 0)
            {
                Potion p;
                p.pos = Vec3(c * CELL_SIZE + CELL_SIZE / 2, 0.5f,
                             r * CELL_SIZE + CELL_SIZE / 2);
                p.collected = false;
                p.bobPhase = (rand() % 628) / 100.0f;
                p.isDropped = false;
                potions.push_back(p);
            }
        }
}

void dropPotion(Vec3 pos)
{
    if (rand() % 100 >= 35)
        return; // 35% chance
    Potion p;
    p.pos = Vec3(pos.x, 0.5f, pos.z);
    p.collected = false;
    p.bobPhase = (rand() % 628) / 100.0f;
    p.isDropped = true;
    potions.push_back(p);
}

void drawPotions()
{
    float time = glutGet(GLUT_ELAPSED_TIME) / 1000.0f;
    glDisable(GL_LIGHTING);

    for (auto &p : potions)
    {
        if (p.collected)
            continue;
        float dx = p.pos.x - player.pos.x, dz = p.pos.z - player.pos.z;
        if (dx * dx + dz * dz > 400)
            continue;

        float bob = sinf(time * 2.5f + p.bobPhase) * 0.12f;
        float rot = time * 120;

        glPushMatrix();
        glTranslatef(p.pos.x, p.pos.y + bob, p.pos.z);
        glRotatef(rot, 0, 1, 0);

        // Outer glow
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE);
        float glow = 0.4f + 0.3f * sinf(time * 3 + p.bobPhase);
        setColor(0.0f, 1.0f, 0.3f, glow * 0.4f);
        glutSolidSphere(0.45f, 8, 8);
        glDisable(GL_BLEND);

        // Bottle body (green)
        setColor(0.1f, 0.7f, 0.2f);
        drawBox(0, 0, 0, 0.18f, 0.35f, 0.18f);

        // Bottle neck
        setColor(0.15f, 0.8f, 0.25f);
        drawBox(0, 0.22f, 0, 0.09f, 0.14f, 0.09f);

        // Cork
        setColor(0.55f, 0.35f, 0.1f);
        drawBox(0, 0.32f, 0, 0.08f, 0.07f, 0.08f);

        // Inner liquid glow
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE);
        setColor(0.2f, 1.0f, 0.4f, 0.5f + 0.3f * sinf(time * 4));
        drawBox(0, 0.02f, 0, 0.1f, 0.25f, 0.1f);
        glDisable(GL_BLEND);

        // "+15" floating text effect (small cross symbol)
        setColor(1, 1, 1);
        glLineWidth(2);
        glBegin(GL_LINES);
        glVertex3f(0, 0.55f, 0);
        glVertex3f(0, 0.7f, 0);
        glVertex3f(-0.075f, 0.625f, 0);
        glVertex3f(0.075f, 0.625f, 0);
        glEnd();
        glLineWidth(1);

        glPopMatrix();
    }
    glEnable(GL_LIGHTING);
}

void updatePotions()
{
    for (auto &p : potions)
    {
        if (p.collected)
            continue;
        float dx = p.pos.x - player.pos.x;
        float dz = p.pos.z - player.pos.z;
        if (dx * dx + dz * dz < 2.5f)
        {
            p.collected = true;
            int heal = 30;
            player.energy = std::min(player.energy + heal, MAX_ENERGY);
            player.score += 25;
        }
    }
}

void setupLockedDoors()
{
    lockedDoors.clear();
    keyItems.clear();

    int startR = 1, startC = 1;
    int cR = MAZE_ROWS / 2;
    if (cR % 2 == 0)
        cR++;
    int cC = MAZE_COLS / 2;
    if (cC % 2 == 0)
        cC++;

    // BFS: start থেকে mummy পর্যন্ত রাস্তা আছে কিনা check করে
    // blockR/blockC = এই cell বন্ধ ধরে check করো
    auto canReachMummy = [&](int blockR, int blockC) -> bool
    {
        std::vector<std::vector<bool>> vis(MAZE_ROWS, std::vector<bool>(MAZE_COLS, false));
        std::queue<std::pair<int, int>> q;
        q.push({startR, startC});
        vis[startR][startC] = true;
        int dr[] = {-1, 1, 0, 0};
        int dc[] = {0, 0, -1, 1};
        while (!q.empty())
        {
            auto cur = q.front();
            q.pop();
            int r = cur.first, c = cur.second;
            if (r == cR && c == cC)
                return true;
            for (int d = 0; d < 4; d++)
            {
                int nr = r + dr[d], nc = c + dc[d];
                if (nr < 0 || nr >= MAZE_ROWS || nc < 0 || nc >= MAZE_COLS)
                    continue;
                if (vis[nr][nc] || maze[nr][nc] == 1)
                    continue;
                if (nr == blockR && nc == blockC)
                    continue; // এই cell বন্ধ
                vis[nr][nc] = true;
                q.push({nr, nc});
            }
        }
        return false;
    };

    // Door candidates: narrow passage AND mummy এখনো reachable থাকলেই নেবো
    std::vector<std::pair<int, int>> doorCandidates;
    for (int r = 8; r < MAZE_ROWS - 8; r++)
        for (int c = 8; c < MAZE_COLS - 8; c++)
        {
            if (maze[r][c] != 0)
                continue;

            bool narrowH = maze[r - 1][c] == 1 && maze[r + 1][c] == 1 && maze[r][c - 1] == 0 && maze[r][c + 1] == 0;
            bool narrowV = maze[r][c - 1] == 1 && maze[r][c + 1] == 1 && maze[r - 1][c] == 0 && maze[r + 1][c] == 0;
            if (!narrowH && !narrowV)
                continue;

            // Door বসালেও mummy reachable থাকতে হবে
            if (!canReachMummy(r, c))
                continue;

            // Start এবং mummy থেকে দূরে হতে হবে
            float dStart = sqrtf((float)(r - startR) * (r - startR) + (float)(c - startC) * (c - startC));
            float dMummy = sqrtf((float)(r - cR) * (r - cR) + (float)(c - cC) * (c - cC));
            if (dStart < 10 || dMummy < 8)
                continue;

            doorCandidates.push_back({r, c});
        }

    for (int i = 0; i < 2 && !doorCandidates.empty(); i++)
    {
        int idx = rand() % doorCandidates.size();
        LockedDoor d;
        d.row = doorCandidates[idx].first;
        d.col = doorCandidates[idx].second;
        d.needsGoldKey = (i == 0);
        d.isOpen = false;
        d.openAnim = 0;
        lockedDoors.push_back(d);
        doorCandidates.erase(doorCandidates.begin() + idx);
    }

    // Keys: door-এর সাথে same side-এ রাখো (door block ছাড়া reachable)
    std::vector<std::pair<int, int>> keyCandidates;
    for (int r = 3; r < MAZE_ROWS - 3; r++)
        for (int c = 3; c < MAZE_COLS - 3; c++)
        {
            if (maze[r][c] != 0)
                continue;
            float dStart = sqrtf((float)(r - startR) * (r - startR) + (float)(c - startC) * (c - startC));
            if (dStart < 10)
                continue;
            // Key টা start থেকে reachable হতে হবে (কোনো door block ছাড়াই)
            bool reachable = true;
            for (auto &d : lockedDoors)
            {
                // BFS করে check: door বন্ধ রেখেও key reachable?
                if (!canReachMummy(d.row, d.col))
                {
                    reachable = false;
                    break;
                }
            }
            if (reachable)
                keyCandidates.push_back({r, c});
        }

    for (int i = 0; i < 2 && !keyCandidates.empty(); i++)
    {
        int idx = rand() % keyCandidates.size();
        KeyItem k;
        k.pos = Vec3(keyCandidates[idx].second * CELL_SIZE + CELL_SIZE / 2, 0.8f,
                     keyCandidates[idx].first * CELL_SIZE + CELL_SIZE / 2);
        k.isGold = (i == 0);
        k.collected = false;
        k.bobPhase = (float)(rand() % 628) / 100.0f;
        keyItems.push_back(k);
        keyCandidates.erase(keyCandidates.begin() + idx);
    }
}

void setupTorches()
{
    torches.clear();
    for (int r = 1; r < MAZE_ROWS - 1; r++)
        for (int c = 1; c < MAZE_COLS - 1; c++)
        {
            if (maze[r][c] == 0 && (r + c) % 5 == 0)
            {
                if (maze[r - 1][c] == 1 || maze[r + 1][c] == 1 || maze[r][c - 1] == 1 || maze[r][c + 1] == 1)
                {
                    Torch t;
                    t.pos = Vec3(c * CELL_SIZE + CELL_SIZE / 2, WALL_HEIGHT * 0.7f, r * CELL_SIZE + CELL_SIZE / 2);
                    t.flickerPhase = (rand() % 1000) / 100.0f;
                    t.intensity = 0.8f + (rand() % 40) / 100.0f;
                    torches.push_back(t);
                }
            }
        }
}

// ============================================================
// ENEMY SETUP & SPAWNING
// ============================================================
void setupEnemies()
{
    enemies.clear();

    std::vector<std::pair<int, int>> openCells;
    for (int r = 3; r < MAZE_ROWS - 3; r++)
        for (int c = 3; c < MAZE_COLS - 3; c++)
        {
            if (maze[r][c] == 0)
            {
                float dist = sqrtf((float)(r - 1) * (r - 1) + (float)(c - 1) * (c - 1));
                if (dist > 6)
                    openCells.push_back({r, c});
            }
        }

    auto spawnEnemy = [&](EnemyType type, int count)
    {
        for (int i = 0; i < count && openCells.size() > 0; i++)
        {
            int idx = rand() % openCells.size();
            auto cell = openCells[idx];
            openCells.erase(openCells.begin() + idx);

            Enemy e;
            e.type = type;
            e.pos = Vec3(cell.second * CELL_SIZE + CELL_SIZE / 2, 0, cell.first * CELL_SIZE + CELL_SIZE / 2);
            e.spawnPos = e.pos;
            e.patrolAxis = rand() % 2;
            e.patrolRange = 4.0f + (rand() % 80) / 10.0f;
            e.animPhase = (rand() % 628) / 100.0f;

            switch (type)
            {
            case SKELETON:
                e.hp = 3;
                e.maxHp = 3;
                e.speed = 0.025f;
                e.damageAmount = 20;
                e.scoreValue = 100;
                e.detectionRange = 12.0f;
                break;
            case WRAITH:
                e.hp = 2;
                e.maxHp = 2;
                e.speed = 0.045f;
                e.damageAmount = 30;
                e.scoreValue = 150;
                e.detectionRange = 18.0f;
                break;
            case SPIDER:
                e.hp = 1;
                e.maxHp = 1;
                e.speed = 0.06f;
                e.damageAmount = 15;
                e.scoreValue = 75;
                e.detectionRange = 10.0f;
                break;
            case GHOST:
                e.hp = 4;
                e.maxHp = 4;
                e.speed = 0.03f;
                e.damageAmount = 35;
                e.scoreValue = 200;
                e.detectionRange = 20.0f;
                break;
            }
            enemies.push_back(e);
        }
    };

    spawnEnemy(SKELETON, 10);
    spawnEnemy(WRAITH, 5);
    spawnEnemy(SPIDER, 8);
    spawnEnemy(GHOST, 3);
}

void spawnRandomEnemy()
{
    if ((int)enemies.size() >= maxEnemies)
        return;

    // Find cell near player but not visible
    int pr = (int)(player.pos.z / CELL_SIZE);
    int pc = (int)(player.pos.x / CELL_SIZE);

    std::vector<std::pair<int, int>> candidates;
    for (int r = pr - 15; r <= pr + 15; r++)
        for (int c = pc - 15; c <= pc + 15; c++)
        {
            if (r < 2 || r >= MAZE_ROWS - 2 || c < 2 || c >= MAZE_COLS - 2)
                continue;
            if (maze[r][c] != 0)
                continue;
            float dist = sqrtf((float)(r - pr) * (r - pr) + (float)(c - pc) * (c - pc));
            if (dist > 8 && dist < 15)
                candidates.push_back({r, c});
        }

    if (candidates.empty())
        return;

    int idx = rand() % candidates.size();
    auto cell = candidates[idx];

    Enemy e;
    int typeRoll = rand() % 100;
    if (typeRoll < 35)
        e.type = SKELETON;
    else if (typeRoll < 55)
        e.type = WRAITH;
    else if (typeRoll < 80)
        e.type = SPIDER;
    else
        e.type = GHOST;

    e.pos = Vec3(cell.second * CELL_SIZE + CELL_SIZE / 2, 0, cell.first * CELL_SIZE + CELL_SIZE / 2);
    e.spawnPos = e.pos;
    e.patrolAxis = rand() % 2;
    e.patrolRange = 4.0f + (rand() % 60) / 10.0f;
    e.animPhase = (rand() % 628) / 100.0f;
    e.isSpawning = true;
    e.spawnAnimTimer = 1.5f;

    switch (e.type)
    {
    case SKELETON:
        e.hp = 3;
        e.maxHp = 3;
        e.speed = 0.025f;
        e.damageAmount = 20;
        e.scoreValue = 100;
        e.detectionRange = 12.0f;
        break;
    case WRAITH:
        e.hp = 2;
        e.maxHp = 2;
        e.speed = 0.045f;
        e.damageAmount = 30;
        e.scoreValue = 150;
        e.detectionRange = 18.0f;
        break;
    case SPIDER:
        e.hp = 1;
        e.maxHp = 1;
        e.speed = 0.06f;
        e.damageAmount = 15;
        e.scoreValue = 75;
        e.detectionRange = 10.0f;
        break;
    case GHOST:
        e.hp = 4;
        e.maxHp = 4;
        e.speed = 0.03f;
        e.damageAmount = 35;
        e.scoreValue = 200;
        e.detectionRange = 20.0f;
        break;
    }

    enemies.push_back(e);
}

// ============================================================
// OUTSIDE SCENE
// ============================================================
void setupOutside()
{
    clouds.clear();
    for (int i = 0; i < 15; i++)
    {
        Cloud c;
        c.x = (rand() % 400) - 200;
        c.y = 60.0f + (rand() % 30);
        c.z = (rand() % 400) - 200;
        c.speed = 0.005f + (rand() % 100) / 10000.0f;
        c.size = 5.0f + (rand() % 10);
        clouds.push_back(c);
    }
    birds.clear();
    for (int i = 0; i < 8; i++)
    {
        Bird b;
        b.x = (rand() % 300) - 150;
        b.y = 45.0f + (rand() % 20);
        b.z = (rand() % 300) - 150;
        b.speed = 0.03f + (rand() % 100) / 5000.0f;
        b.wingPhase = (rand() % 628) / 100.0f;
        birds.push_back(b);
    }
}

// ============================================================
// DRAWING - SKY, SUN, CLOUDS, BIRDS, GROUND, PYRAMID
// ============================================================
void drawSky()
{
    glDisable(GL_DEPTH_TEST);
    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    gluOrtho2D(0, 1, 0, 1);
    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();
    glBegin(GL_QUADS);
    setColorHex(0x1E3F6E);
    glVertex2f(0, 1);
    glVertex2f(1, 1);
    setColorHex(0x87CEEB);
    glVertex2f(1, 0.3f);
    glVertex2f(0, 0.3f);
    glEnd();
    glBegin(GL_QUADS);
    setColorHex(0x87CEEB);
    glVertex2f(0, 0.3f);
    glVertex2f(1, 0.3f);
    setColorHex(0xE8C872);
    glVertex2f(1, 0);
    glVertex2f(0, 0);
    glEnd();
    glPopMatrix();
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);
    glEnable(GL_DEPTH_TEST);
}

void drawSun()
{
    glPushMatrix();
    glTranslatef(100, 80, -100);
    setColorHex(0xFFD700);
    glutSolidSphere(8, 20, 20);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE);
    setColor(1, 0.95f, 0.5f, 0.3f);
    glutSolidSphere(12, 20, 20);
    setColor(1, 0.9f, 0.4f, 0.15f);
    glutSolidSphere(18, 20, 20);
    glDisable(GL_BLEND);
    glPopMatrix();
}

void drawClouds()
{
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    for (auto &c : clouds)
    {
        glPushMatrix();
        glTranslatef(c.x, c.y, c.z);
        setColor(0.95f, 0.95f, 0.97f, 0.85f);
        glutSolidSphere(c.size, 10, 10);
        glTranslatef(c.size * 0.7f, -0.5f, 0);
        glutSolidSphere(c.size * 0.8f, 10, 10);
        glTranslatef(-c.size * 1.4f, 0.3f, 0);
        glutSolidSphere(c.size * 0.7f, 10, 10);
        glPopMatrix();
    }
    glDisable(GL_BLEND);
}

void drawBirds()
{
    for (auto &b : birds)
    {
        glPushMatrix();
        glTranslatef(b.x, b.y, b.z);
        setColor(0.1f, 0.1f, 0.1f);
        float w = sinf(b.wingPhase) * 0.5f;
        glLineWidth(2);
        glBegin(GL_LINES);
        glVertex3f(-1, w, 0);
        glVertex3f(0, 0, 0);
        glVertex3f(0, 0, 0);
        glVertex3f(1, w, 0);
        glEnd();
        glLineWidth(1);
        glPopMatrix();
    }
}

void drawDesertGround()
{
    for (int x = -200; x < 200; x += 10)
        for (int z = -200; z < 200; z += 10)
        {
            float dh = sinf(x * 0.05f) * cosf(z * 0.03f) * 2.0f;
            float cv = 0.02f * sinf(x * 0.1f + z * 0.07f);
            glBegin(GL_QUADS);
            setColor(0.76f + cv, 0.58f + cv, 0.42f + cv);
            glVertex3f(x, dh, z);
            glVertex3f(x + 10, sinf((x + 10) * 0.05f) * cosf(z * 0.03f) * 2.0f, z);
            glVertex3f(x + 10, sinf((x + 10) * 0.05f) * cosf((z + 10) * 0.03f) * 2.0f, z + 10);
            glVertex3f(x, sinf(x * 0.05f) * cosf((z + 10) * 0.03f) * 2.0f, z + 10);
            glEnd();
        }
}

void drawPyramid()
{
    float base = 80, height = 60, half = base / 2;
    int tiers = 20;
    for (int t = 0; t < tiers; t++)
    {
        float t0 = (float)t / tiers, t1 = (float)(t + 1) / tiers;
        float h0 = t0 * height, h1 = t1 * height;
        float s0 = half * (1 - t0), s1 = half * (1 - t1);
        float sh = 0.85f - t0 * 0.15f;

        setColor(0.91f * sh, 0.84f * sh, 0.64f * sh);
        glBegin(GL_QUADS);
        glVertex3f(-s0, h0, s0);
        glVertex3f(s0, h0, s0);
        glVertex3f(s1, h1, s1);
        glVertex3f(-s1, h1, s1);
        glEnd();
        setColor(0.77f * sh, 0.66f * sh, 0.51f * sh);
        glBegin(GL_QUADS);
        glVertex3f(-s0, h0, -s0);
        glVertex3f(s0, h0, -s0);
        glVertex3f(s1, h1, -s1);
        glVertex3f(-s1, h1, -s1);
        glEnd();
        setColor(0.82f * sh, 0.73f * sh, 0.55f * sh);
        glBegin(GL_QUADS);
        glVertex3f(-s0, h0, -s0);
        glVertex3f(-s0, h0, s0);
        glVertex3f(-s1, h1, s1);
        glVertex3f(-s1, h1, -s1);
        glEnd();
        setColor(0.86f * sh, 0.78f * sh, 0.59f * sh);
        glBegin(GL_QUADS);
        glVertex3f(s0, h0, -s0);
        glVertex3f(s0, h0, s0);
        glVertex3f(s1, h1, s1);
        glVertex3f(s1, h1, -s1);
        glEnd();

        glColor3f(0.55f, 0.45f, 0.33f);
        glBegin(GL_LINES);
        glVertex3f(-s0, h0, s0 + 0.05f);
        glVertex3f(s0, h0, s0 + 0.05f);
        for (float bx = -s0; bx < s0; bx += 4.0f)
        {
            float bx1 = bx + (t % 2) * 2.0f;
            glVertex3f(bx1, h0, s0 + 0.05f);
            glVertex3f(bx1, h1, s1 + 0.05f);
        }
        glEnd();
    }

    // Entrance
    setColor(0.1f, 0.08f, 0.05f);
    float dW = 3, dH = 4.5f;
    glBegin(GL_QUADS);
    glVertex3f(-dW / 2, 0, half + 0.1f);
    glVertex3f(dW / 2, 0, half + 0.1f);
    glVertex3f(dW / 2, dH, half + 0.1f);
    glVertex3f(-dW / 2, dH, half + 0.1f);
    glEnd();

    setColorHex(0xC4A882);
    drawBox(-dW / 2 - 1, 2.5f, half + 0.5f, 1.5f, 5, 1.5f);
    drawBox(dW / 2 + 1, 2.5f, half + 0.5f, 1.5f, 5, 1.5f);

    // Shadow
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    setColor(0.3f, 0.25f, 0.15f, 0.4f);
    glBegin(GL_TRIANGLES);
    glVertex3f(half, 0.05f, half);
    glVertex3f(half + 50, 0.05f, half);
    glVertex3f(half, 0.05f, -half);
    glEnd();
    glDisable(GL_BLEND);
}

// ============================================================
// DRAW MAZE
// ============================================================
void drawMazeWalls()
{
    for (int r = 0; r < MAZE_ROWS; r++)
        for (int c = 0; c < MAZE_COLS; c++)
        {
            if (maze[r][c] != 1)
                continue;
            float x = c * CELL_SIZE + CELL_SIZE / 2, z = r * CELL_SIZE + CELL_SIZE / 2;
            float dx = x - player.pos.x, dz = z - player.pos.z;
            if (dx * dx + dz * dz > 2500)
                continue;

            float var = sinf(r * 3.7f + c * 2.3f) * 0.05f;
            float wx = c * CELL_SIZE, wz = r * CELL_SIZE;

            // Top
            glBegin(GL_QUADS);
            setColor(0.42f + var, 0.35f + var, 0.24f + var);
            glVertex3f(wx, WALL_HEIGHT, wz);
            glVertex3f(wx + CELL_SIZE, WALL_HEIGHT, wz);
            glVertex3f(wx + CELL_SIZE, WALL_HEIGHT, wz + CELL_SIZE);
            glVertex3f(wx, WALL_HEIGHT, wz + CELL_SIZE);
            glEnd();

            if (r + 1 < MAZE_ROWS && maze[r + 1][c] == 0)
            {
                glBegin(GL_QUADS);
                setColor(0.40f + var, 0.33f + var, 0.22f + var);
                glVertex3f(wx, 0, wz + CELL_SIZE);
                glVertex3f(wx + CELL_SIZE, 0, wz + CELL_SIZE);
                glVertex3f(wx + CELL_SIZE, WALL_HEIGHT, wz + CELL_SIZE);
                glVertex3f(wx, WALL_HEIGHT, wz + CELL_SIZE);
                glEnd();
                if ((r * 7 + c * 13) % 5 == 0)
                {
                    glEnable(GL_BLEND);
                    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
                    setColor(0.2f, 0.15f, 0.1f, 0.3f);
                    float hx = wx + 0.5f + (float)((r * c) % 3), hy = 1.0f + (float)((r + c) % 3) * 0.5f;
                    glBegin(GL_QUADS);
                    glVertex3f(hx, hy, wz + CELL_SIZE + 0.01f);
                    glVertex3f(hx + 1.5f, hy, wz + CELL_SIZE + 0.01f);
                    glVertex3f(hx + 1.5f, hy + 2, wz + CELL_SIZE + 0.01f);
                    glVertex3f(hx, hy + 2, wz + CELL_SIZE + 0.01f);
                    glEnd();
                    glDisable(GL_BLEND);
                }
            }
            if (r - 1 >= 0 && maze[r - 1][c] == 0)
            {
                glBegin(GL_QUADS);
                setColor(0.38f + var, 0.31f + var, 0.20f + var);
                glVertex3f(wx, 0, wz);
                glVertex3f(wx + CELL_SIZE, 0, wz);
                glVertex3f(wx + CELL_SIZE, WALL_HEIGHT, wz);
                glVertex3f(wx, WALL_HEIGHT, wz);
                glEnd();
            }
            if (c - 1 >= 0 && maze[r][c - 1] == 0)
            {
                glBegin(GL_QUADS);
                setColor(0.36f + var, 0.29f + var, 0.19f + var);
                glVertex3f(wx, 0, wz);
                glVertex3f(wx, 0, wz + CELL_SIZE);
                glVertex3f(wx, WALL_HEIGHT, wz + CELL_SIZE);
                glVertex3f(wx, WALL_HEIGHT, wz);
                glEnd();
            }
            if (c + 1 < MAZE_COLS && maze[r][c + 1] == 0)
            {
                glBegin(GL_QUADS);
                setColor(0.37f + var, 0.30f + var, 0.20f + var);
                glVertex3f(wx + CELL_SIZE, 0, wz);
                glVertex3f(wx + CELL_SIZE, 0, wz + CELL_SIZE);
                glVertex3f(wx + CELL_SIZE, WALL_HEIGHT, wz + CELL_SIZE);
                glVertex3f(wx + CELL_SIZE, WALL_HEIGHT, wz);
                glEnd();
            }
        }
}

void drawMazeFloorCeiling()
{
    for (int r = 0; r < MAZE_ROWS; r++)
        for (int c = 0; c < MAZE_COLS; c++)
        {
            if (maze[r][c] != 0)
                continue;
            float x = c * CELL_SIZE, z = r * CELL_SIZE;
            float dx = x + CELL_SIZE / 2 - player.pos.x, dz = z + CELL_SIZE / 2 - player.pos.z;
            if (dx * dx + dz * dz > 2500)
                continue;

            float fv = sinf(r * 5.1f + c * 3.7f) * 0.03f;
            setColor(0.36f + fv, 0.29f + fv, 0.20f + fv);
            glBegin(GL_QUADS);
            glVertex3f(x, 0, z);
            glVertex3f(x + CELL_SIZE, 0, z);
            glVertex3f(x + CELL_SIZE, 0, z + CELL_SIZE);
            glVertex3f(x, 0, z + CELL_SIZE);
            glEnd();

            glColor3f(0.2f, 0.15f, 0.1f);
            glBegin(GL_LINES);
            glVertex3f(x + CELL_SIZE / 2, 0.01f, z);
            glVertex3f(x + CELL_SIZE / 2, 0.01f, z + CELL_SIZE);
            glVertex3f(x, 0.01f, z + CELL_SIZE / 2);
            glVertex3f(x + CELL_SIZE, 0.01f, z + CELL_SIZE / 2);
            glEnd();

            setColor(0.16f + fv, 0.12f + fv, 0.08f + fv);
            glBegin(GL_QUADS);
            glVertex3f(x, WALL_HEIGHT, z);
            glVertex3f(x + CELL_SIZE, WALL_HEIGHT, z);
            glVertex3f(x + CELL_SIZE, WALL_HEIGHT, z + CELL_SIZE);
            glVertex3f(x, WALL_HEIGHT, z + CELL_SIZE);
            glEnd();
        }
}

// ============================================================
// DRAW HORROR ELEMENTS
// ============================================================
void drawSkulls()
{
    for (auto &s : skulls)
    {
        float dx = s.pos.x - player.pos.x, dz = s.pos.z - player.pos.z;
        if (dx * dx + dz * dz > 400)
            continue;

        glPushMatrix();
        glTranslatef(s.pos.x, s.pos.y, s.pos.z);
        glRotatef(s.rotation, 0, 1, 0);
        glScalef(s.scale, s.scale, s.scale);

        // Skull shape
        setColor(0.85f, 0.82f, 0.75f);
        glutSolidSphere(0.8, 8, 8); // cranium

        // Jaw
        setColor(0.8f, 0.77f, 0.7f);
        drawBox(0, -0.5f, 0.3f, 0.5f, 0.3f, 0.4f);

        // Eye sockets
        setColor(0.05f, 0.02f, 0.0f);
        drawBox(-0.25f, 0.1f, 0.65f, 0.2f, 0.2f, 0.1f);
        drawBox(0.25f, 0.1f, 0.65f, 0.2f, 0.2f, 0.1f);

        // Nose hole
        drawBox(0, -0.1f, 0.7f, 0.1f, 0.15f, 0.1f);

        glPopMatrix();
    }
}

void drawBloodSplatters()
{
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    for (auto &b : bloodSplatters)
    {
        float dx = b.pos.x - player.pos.x, dz = b.pos.z - player.pos.z;
        if (dx * dx + dz * dz > 400)
            continue;

        setColor(0.4f, 0.0f, 0.0f, 0.6f);

        if (b.wallFace == 0)
        {
            // Floor splatter
            glBegin(GL_TRIANGLE_FAN);
            glVertex3f(b.pos.x, 0.02f, b.pos.z);
            for (int i = 0; i <= 12; i++)
            {
                float a = i * PI * 2 / 12;
                float r = b.size * (0.6f + 0.4f * sinf(a * 3 + b.pos.x));
                glVertex3f(b.pos.x + cosf(a) * r, 0.02f, b.pos.z + sinf(a) * r);
            }
            glEnd();
        }
        else
        {
            // Wall splatter
            glPushMatrix();
            glTranslatef(b.pos.x, b.pos.y, b.pos.z);

            // Drip effect
            setColor(0.35f, 0.0f, 0.0f, 0.5f);
            glBegin(GL_TRIANGLE_FAN);
            glVertex3f(0, 0, 0);
            for (int i = 0; i <= 8; i++)
            {
                float a = i * PI * 2 / 8;
                float rx = cosf(a) * b.size * 0.5f;
                float ry = sinf(a) * b.size * 0.5f - (sinf(a) > 0 ? 0 : b.size * 0.8f); // drip down
                glVertex3f(rx, ry, 0.02f);
            }
            glEnd();

            glPopMatrix();
        }
    }
    glDisable(GL_BLEND);
}

void drawCobwebs()
{
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    for (auto &w : cobwebs)
    {
        float dx = w.pos.x - player.pos.x, dz = w.pos.z - player.pos.z;
        if (dx * dx + dz * dz > 400)
            continue;

        glPushMatrix();
        glTranslatef(w.pos.x, w.pos.y, w.pos.z);

        setColor(0.8f, 0.8f, 0.78f, 0.35f);
        glLineWidth(1);

        // Radial web pattern
        for (int i = 0; i < 8; i++)
        {
            float a = i * PI / 4;
            glBegin(GL_LINES);
            glVertex3f(0, 0, 0);
            glVertex3f(cosf(a) * w.size, -sinf(a) * w.size * 0.3f, sinf(a) * w.size * 0.5f);
            glEnd();
        }

        // Concentric rings
        for (float r = 0.3f; r < w.size; r += 0.3f)
        {
            glBegin(GL_LINE_LOOP);
            for (int i = 0; i < 12; i++)
            {
                float a = i * PI * 2 / 12;
                float wobble = 0.05f * sinf(a * 3 + w.pos.x);
                glVertex3f(cosf(a) * (r + wobble), -sinf(a) * r * 0.2f, sinf(a) * (r + wobble) * 0.5f);
            }
            glEnd();
        }

        glPopMatrix();
    }
    glDisable(GL_BLEND);
}

void drawWallEyes()
{
    float time = glutGet(GLUT_ELAPSED_TIME) / 1000.0f;

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE);

    for (auto &e : wallEyes)
    {
        float dx = e.pos.x - player.pos.x, dz = e.pos.z - player.pos.z;
        float dist = dx * dx + dz * dz;
        if (dist > 300)
            continue;

        if (!e.isOpen)
            continue;

        // Determine which face to draw on
        int er = (int)(e.pos.z / CELL_SIZE), ec = (int)(e.pos.x / CELL_SIZE);
        float wx = ec * CELL_SIZE, wz = er * CELL_SIZE;

        // Glowing red/orange eyes
        float glow = 0.5f + 0.5f * sinf(time * 2.0f + e.blinkTimer);
        float lookAngle = atan2f(player.pos.x - e.pos.x, player.pos.z - e.pos.z);
        float eyeShift = sinf(lookAngle) * 0.05f;

        // Draw on the face that's open
        if (er > 0 && maze[er - 1][ec] == 0)
        {
            setColor(0.8f * glow, 0.15f * glow, 0.0f, 0.7f * glow);
            drawBox(wx + CELL_SIZE / 2 - 0.3f + eyeShift, e.pos.y, wz - 0.01f, 0.12f, 0.08f, 0.02f);
            drawBox(wx + CELL_SIZE / 2 + 0.3f + eyeShift, e.pos.y, wz - 0.01f, 0.12f, 0.08f, 0.02f);
        }
        if (er < MAZE_ROWS - 1 && maze[er + 1][ec] == 0)
        {
            setColor(0.8f * glow, 0.15f * glow, 0.0f, 0.7f * glow);
            drawBox(wx + CELL_SIZE / 2 - 0.3f + eyeShift, e.pos.y, wz + CELL_SIZE + 0.01f, 0.12f, 0.08f, 0.02f);
            drawBox(wx + CELL_SIZE / 2 + 0.3f + eyeShift, e.pos.y, wz + CELL_SIZE + 0.01f, 0.12f, 0.08f, 0.02f);
        }
        if (ec > 0 && maze[er][ec - 1] == 0)
        {
            setColor(0.8f * glow, 0.15f * glow, 0.0f, 0.7f * glow);
            drawBox(wx - 0.01f, e.pos.y, wz + CELL_SIZE / 2 - 0.3f + eyeShift, 0.02f, 0.08f, 0.12f);
            drawBox(wx - 0.01f, e.pos.y, wz + CELL_SIZE / 2 + 0.3f + eyeShift, 0.02f, 0.08f, 0.12f);
        }
        if (ec < MAZE_COLS - 1 && maze[er][ec + 1] == 0)
        {
            setColor(0.8f * glow, 0.15f * glow, 0.0f, 0.7f * glow);
            drawBox(wx + CELL_SIZE + 0.01f, e.pos.y, wz + CELL_SIZE / 2 - 0.3f + eyeShift, 0.02f, 0.08f, 0.12f);
            drawBox(wx + CELL_SIZE + 0.01f, e.pos.y, wz + CELL_SIZE / 2 + 0.3f + eyeShift, 0.02f, 0.08f, 0.12f);
        }
    }
    glDisable(GL_BLEND);
}

void drawTraps()
{
    float time = glutGet(GLUT_ELAPSED_TIME) / 1000.0f;

    for (auto &t : traps)
    {
        if (!t.active)
            continue;
        float dx = t.pos.x - player.pos.x, dz = t.pos.z - player.pos.z;
        if (dx * dx + dz * dz > 400)
            continue;

        glPushMatrix();
        glTranslatef(t.pos.x, 0, t.pos.z);

        switch (t.type)
        {
        case SPIKE_TRAP:
        {
            // Floor plate
            setColor(0.3f, 0.25f, 0.18f);
            drawBox(0, 0.02f, 0, 1.5f, 0.04f, 1.5f);

            // Cracks around plate
            setColor(0.15f, 0.1f, 0.05f);
            glBegin(GL_LINES);
            glVertex3f(-0.8f, 0.03f, -0.8f);
            glVertex3f(-0.6f, 0.03f, -0.5f);
            glVertex3f(0.7f, 0.03f, 0.6f);
            glVertex3f(0.5f, 0.03f, 0.8f);
            glEnd();

            if (t.triggered && t.animTimer > 0)
            {
                float spikeH = 1.5f * sinf(t.animTimer * PI);
                setColor(0.5f, 0.5f, 0.5f);
                for (int i = -1; i <= 1; i++)
                    for (int j = -1; j <= 1; j++)
                    {
                        drawBox(i * 0.4f, spikeH / 2, j * 0.4f, 0.08f, spikeH, 0.08f);
                    }
                // Blood on spikes
                if (spikeH > 0.5f)
                {
                    setColor(0.5f, 0, 0, 0.7f);
                    for (int i = -1; i <= 1; i++)
                        for (int j = -1; j <= 1; j++)
                            drawBox(i * 0.4f, spikeH * 0.7f, j * 0.4f, 0.1f, 0.05f, 0.1f);
                }
            }
            break;
        }
        case POISON_GAS:
        {
            // Vent on floor
            setColor(0.25f, 0.25f, 0.2f);
            drawBox(0, 0.01f, 0, 0.8f, 0.02f, 0.8f);
            setColor(0.15f, 0.15f, 0.1f);
            for (float s = -0.3f; s <= 0.3f; s += 0.15f)
            {
                glBegin(GL_LINES);
                glVertex3f(s, 0.02f, -0.3f);
                glVertex3f(s, 0.02f, 0.3f);
                glEnd();
            }

            if (t.triggered && t.animTimer > 0)
            {
                glEnable(GL_BLEND);
                glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
                float alpha = 0.3f * sinf(t.animTimer * PI * 0.5f);
                setColor(0.2f, 0.5f, 0.1f, alpha);
                for (float h = 0; h < 2.5f; h += 0.3f)
                {
                    float spread = 0.5f + h * 0.4f;
                    float wobble = sinf(time * 3 + h * 2) * 0.2f;
                    glutSolidSphere(spread, 6, 6);
                    glTranslatef(wobble * 0.1f, 0.3f, wobble * 0.1f);
                }
                glDisable(GL_BLEND);
            }
            break;
        }
        case FALLING_ROCKS:
        {
            // Cracked ceiling marker
            // (visual cue: slightly different ceiling color above)
            if (t.triggered && t.animTimer > 0)
            {
                int numRocks = 5;
                for (int i = 0; i < numRocks; i++)
                {
                    float fallProgress = t.animTimer;
                    float rockY = WALL_HEIGHT - fallProgress * WALL_HEIGHT;
                    if (rockY < 0.3f)
                        rockY = 0.3f;
                    float rx = sinf(i * 2.1f) * 0.8f;
                    float rz = cosf(i * 1.7f) * 0.8f;
                    setColor(0.4f, 0.35f, 0.25f);
                    drawBox(rx, rockY, rz, 0.3f + sinf(i) * 0.1f, 0.25f, 0.3f + cosf(i) * 0.1f);
                }
            }
            break;
        }
        }
        glPopMatrix();
    }
}

void drawLockedDoors()
{
    for (auto &d : lockedDoors)
    {
        if (d.isOpen)
            continue;

        float x = d.col * CELL_SIZE, z = d.row * CELL_SIZE;
        float dx = x + CELL_SIZE / 2 - player.pos.x, dz = z + CELL_SIZE / 2 - player.pos.z;
        if (dx * dx + dz * dz > 400)
            continue;

        // Door
        if (d.needsGoldKey)
            setColor(0.5f, 0.35f, 0.1f);
        else
            setColor(0.4f, 0.4f, 0.45f);

        drawBox(x + CELL_SIZE / 2, WALL_HEIGHT / 2, z + CELL_SIZE / 2, CELL_SIZE * 0.9f, WALL_HEIGHT * 0.95f, 0.3f);

        // Lock symbol
        float time = glutGet(GLUT_ELAPSED_TIME) / 1000.0f;
        float glow = 0.5f + 0.5f * sinf(time * 2);
        if (d.needsGoldKey)
            setColor(1.0f * glow, 0.8f * glow, 0.0f);
        else
            setColor(0.7f * glow, 0.7f * glow, 0.8f * glow);
        drawBox(x + CELL_SIZE / 2, WALL_HEIGHT * 0.45f, z + CELL_SIZE / 2 + 0.16f, 0.3f, 0.3f, 0.05f);

        // Keyhole
        setColor(0.05f, 0.02f, 0.0f);
        drawBox(x + CELL_SIZE / 2, WALL_HEIGHT * 0.42f, z + CELL_SIZE / 2 + 0.19f, 0.06f, 0.12f, 0.02f);
    }
}

void drawKeyItems()
{
    float time = glutGet(GLUT_ELAPSED_TIME) / 1000.0f;

    for (auto &k : keyItems)
    {
        if (k.collected)
            continue;

        float dx = k.pos.x - player.pos.x, dz = k.pos.z - player.pos.z;
        if (dx * dx + dz * dz > 400)
            continue;

        float bob = sinf(time * 2 + k.bobPhase) * 0.15f;
        float rot = time * 90;

        glPushMatrix();
        glTranslatef(k.pos.x, k.pos.y + bob, k.pos.z);
        glRotatef(rot, 0, 1, 0);

        // Key glow
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE);
        if (k.isGold)
            setColor(1.0f, 0.8f, 0.0f, 0.3f);
        else
            setColor(0.7f, 0.7f, 0.8f, 0.3f);
        glutSolidSphere(0.5f, 8, 8);
        glDisable(GL_BLEND);

        // Key body
        if (k.isGold)
            setColor(1.0f, 0.85f, 0.0f);
        else
            setColor(0.75f, 0.75f, 0.8f);
        drawBox(0, 0, 0, 0.3f, 0.1f, 0.05f);            // shaft
        drawBox(-0.2f, 0, 0, 0.1f, 0.2f, 0.05f);        // head
        drawBox(0.1f, -0.05f, 0, 0.05f, 0.08f, 0.05f);  // tooth1
        drawBox(0.15f, -0.05f, 0, 0.05f, 0.06f, 0.05f); // tooth2

        glPopMatrix();
    }
}

// ============================================================
// DRAW TORCHES
// ============================================================
void drawTorches()
{
    float time = glutGet(GLUT_ELAPSED_TIME) / 1000.0f;
    for (auto &t : torches)
    {
        float dx = t.pos.x - player.pos.x, dz = t.pos.z - player.pos.z;
        if (dx * dx + dz * dz > 1600)
            continue;

        glPushMatrix();
        glTranslatef(t.pos.x, t.pos.y - 0.5f, t.pos.z);

        setColorHex(0x5C3317);
        drawBox(0, -0.5f, 0, 0.15f, 1.0f, 0.15f);

        float fl = 0.8f + 0.2f * sinf(time * 8 + t.flickerPhase);
        float fl2 = 0.9f + 0.1f * cosf(time * 12 + t.flickerPhase * 1.5f);

        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE);
        setColor(1, 0.42f * fl, 0, 0.9f);
        drawBox(0, 0.3f, 0, 0.2f * fl2, 0.5f * fl, 0.2f * fl2);
        setColor(1, 0.84f, 0, 0.7f);
        drawBox(0, 0.6f * fl, 0, 0.12f * fl2, 0.3f * fl, 0.12f * fl2);
        setColor(1, 0.5f, 0.1f, 0.15f * fl);
        glutSolidSphere(2.0f, 8, 8);
        glDisable(GL_BLEND);

        // Spawn embers occasionally
        if (rand() % 60 == 0)
            spawnEmbers(Vec3(t.pos.x, t.pos.y + 0.3f, t.pos.z), 2);

        glPopMatrix();
    }
}

// ============================================================
// DRAW ENEMIES
// ============================================================
void drawSkeleton(Enemy &e)
{
    float flash = e.hitFlashTimer > 0 ? 1.0f : 0.0f;
    float spawnAlpha = e.isSpawning ? (1.0f - e.spawnAnimTimer / 1.5f) : 1.0f;

    glPushMatrix();
    glTranslatef(e.pos.x, 0, e.pos.z);

    if (e.isDying)
    {
        glRotatef(e.deathTimer * 90, 0, 0, 1);
        glTranslatef(0, -e.deathTimer * 1.5f, 0);
    }

    float walkAnim = sinf(e.animPhase) * 0.1f;

    if (flash > 0)
        setColor(1, 0.2f, 0.2f, spawnAlpha);
    else
        setColor(0.96f, 0.96f, 0.86f, spawnAlpha);
    drawBox(0, 1.0f + walkAnim, 0, 0.6f, 1.2f, 0.4f);

    if (flash > 0)
        setColor(1, 0.3f, 0.3f, spawnAlpha);
    else
        setColor(0.96f, 0.96f, 0.86f, spawnAlpha);
    drawBox(0, 1.9f + walkAnim, 0, 0.4f, 0.4f, 0.4f);

    setColor(0.1f, 0.05f, 0, spawnAlpha);
    drawBox(-0.1f, 1.95f + walkAnim, 0.21f, 0.1f, 0.08f, 0.02f);
    drawBox(0.1f, 1.95f + walkAnim, 0.21f, 0.1f, 0.08f, 0.02f);

    // Jaw that opens when chasing
    float jawOpen = e.isChasing ? 0.1f : 0.0f;
    setColor(0.9f, 0.88f, 0.8f, spawnAlpha);
    drawBox(0, 1.7f + walkAnim - jawOpen, 0.15f, 0.25f, 0.1f, 0.2f);

    if (flash > 0)
        setColor(1, 0.2f, 0.2f, spawnAlpha);
    else
        setColor(0.92f, 0.88f, 0.78f, spawnAlpha);
    float armSwing = sinf(e.animPhase) * 0.3f;
    drawBox(-0.5f, 0.9f + walkAnim, armSwing * 0.2f, 0.2f, 0.8f, 0.2f);
    drawBox(0.5f, 0.9f + walkAnim, -armSwing * 0.2f, 0.2f, 0.8f, 0.2f);
    drawBox(-0.15f, 0.3f, 0, 0.2f, 0.6f, 0.2f);
    drawBox(0.15f, 0.3f, 0, 0.2f, 0.6f, 0.2f);

    glPopMatrix();
}

void drawWraith(Enemy &e)
{
    float time = glutGet(GLUT_ELAPSED_TIME) / 1000.0f;
    float flash = e.hitFlashTimer > 0 ? 1.0f : 0.0f;
    float hover = sinf(time * 2) * 0.3f;
    float spawnAlpha = e.isSpawning ? (1.0f - e.spawnAnimTimer / 1.5f) * 0.65f : 0.65f;

    glPushMatrix();
    glTranslatef(e.pos.x, 0, e.pos.z);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    if (e.isDying)
    {
        spawnAlpha *= (1.0f - e.deathTimer);
        glTranslatef(0, e.deathTimer * 2, 0);
    }

    if (flash > 0)
        setColor(1, 0.1f, 0.1f, spawnAlpha);
    else
        setColor(0.18f, 0.04f, 0.31f, spawnAlpha);
    drawBox(0, 1.0f + hover, 0, 0.7f, 1.4f, 0.5f);

    if (flash > 0)
        setColor(1, 0.2f, 0.2f, spawnAlpha);
    else
        setColor(0.22f, 0.06f, 0.38f, spawnAlpha * 1.1f);
    drawBox(0, 2.0f + hover, 0, 0.45f, 0.45f, 0.45f);

    // Glowing eyes
    float eyeGlow = 0.5f + 0.5f * sinf(time * 4);
    setColor(0.8f * eyeGlow, 0, 1.0f * eyeGlow, 0.9f);
    drawBox(-0.12f, 2.05f + hover, 0.24f, 0.08f, 0.06f, 0.02f);
    drawBox(0.12f, 2.05f + hover, 0.24f, 0.08f, 0.06f, 0.02f);

    // Wispy trail
    setColor(0.15f, 0.03f, 0.25f, spawnAlpha * 0.4f);
    for (float h = 0; h > -1.0f; h -= 0.3f)
    {
        float spread = 0.3f - h * 0.2f;
        drawBox(sinf(time * 3 + h) * 0.1f, h + hover, cosf(time * 2 + h) * 0.1f, spread, 0.2f, spread);
    }

    glDisable(GL_BLEND);
    glPopMatrix();
}

void drawSpider(Enemy &e)
{
    float time = glutGet(GLUT_ELAPSED_TIME) / 1000.0f;
    float flash = e.hitFlashTimer > 0 ? 1.0f : 0.0f;

    glPushMatrix();
    glTranslatef(e.pos.x, 0.3f, e.pos.z);

    if (e.isDying)
    {
        glRotatef(180 * e.deathTimer, 1, 0, 0);
    }

    // Body
    if (flash > 0)
        setColor(1, 0.2f, 0.2f);
    else
        setColor(0.15f, 0.1f, 0.08f);
    drawBox(0, 0, 0, 0.4f, 0.25f, 0.5f);          // abdomen
    drawBox(0, 0.05f, 0.35f, 0.25f, 0.2f, 0.25f); // head

    // Eyes (multiple, red)
    setColor(0.8f, 0, 0);
    for (int i = -1; i <= 1; i += 2)
        for (int j = 0; j < 2; j++)
        {
            drawBox(i * 0.06f, 0.1f + j * 0.05f, 0.48f, 0.03f, 0.03f, 0.01f);
        }

    // Legs (8)
    if (flash > 0)
        setColor(1, 0.3f, 0.3f);
    else
        setColor(0.12f, 0.08f, 0.05f);
    for (int side = -1; side <= 1; side += 2)
    {
        for (int leg = 0; leg < 4; leg++)
        {
            float legAngle = sinf(time * 8 + leg * 1.5f + e.animPhase) * 15.0f;
            float zOff = -0.2f + leg * 0.15f;
            glPushMatrix();
            glTranslatef(side * 0.2f, 0, zOff);
            glRotatef(legAngle + side * 45, 0, 0, 1);
            drawBox(side * 0.25f, -0.05f, 0, 0.4f, 0.04f, 0.04f);
            // Lower leg
            glTranslatef(side * 0.45f, -0.1f, 0);
            glRotatef(30, 0, 0, side);
            drawBox(0, -0.1f, 0, 0.04f, 0.2f, 0.04f);
            glPopMatrix();
        }
    }

    glPopMatrix();
}

void drawGhost(Enemy &e)
{
    float time = glutGet(GLUT_ELAPSED_TIME) / 1000.0f;
    float flash = e.hitFlashTimer > 0 ? 1.0f : 0.0f;
    float hover = sinf(time * 1.5f) * 0.4f;
    float spawnAlpha = e.isSpawning ? (1.0f - e.spawnAnimTimer / 1.5f) * 0.5f : 0.5f;

    glPushMatrix();
    glTranslatef(e.pos.x, 0.5f + hover, e.pos.z);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    if (e.isDying)
    {
        spawnAlpha *= (1.0f - e.deathTimer);
        float expand = 1.0f + e.deathTimer * 2;
        glScalef(expand, expand, expand);
    }

    // Ghostly body
    if (flash > 0)
        setColor(1, 0.3f, 0.3f, spawnAlpha);
    else
        setColor(0.85f, 0.9f, 0.95f, spawnAlpha);

    // Head
    glutSolidSphere(0.5f, 10, 10);

    // Body flowing down
    for (float h = -0.3f; h > -1.8f; h -= 0.2f)
    {
        float width = 0.5f + sinf(h * 2 + time * 3) * 0.1f - (h + 0.3f) * 0.15f;
        float wobble = sinf(time * 4 + h * 3) * 0.1f;
        if (flash > 0)
            setColor(1, 0.3f, 0.3f, spawnAlpha * (1.0f + h / 2.0f));
        else
            setColor(0.85f, 0.9f, 0.95f, spawnAlpha * (1.0f + h / 2.0f));
        drawBox(wobble, h, 0, width, 0.15f, width * 0.7f);
    }

    // Face
    setColor(0.0f, 0.0f, 0.0f, spawnAlpha * 1.5f);
    // Eyes - hollow
    drawBox(-0.15f, 0.05f, 0.45f, 0.12f, 0.15f, 0.05f);
    drawBox(0.15f, 0.05f, 0.45f, 0.12f, 0.15f, 0.05f);
    // Mouth - open scream
    drawBox(0, -0.2f, 0.42f, 0.15f, 0.2f, 0.05f);

    glDisable(GL_BLEND);
    glPopMatrix();
}

void drawEnemies()
{
    for (auto &e : enemies)
    {
        if (!e.alive && !e.isDying)
            continue;
        switch (e.type)
        {
        case SKELETON:
            drawSkeleton(e);
            break;
        case WRAITH:
            drawWraith(e);
            break;
        case SPIDER:
            drawSpider(e);
            break;
        case GHOST:
            drawGhost(e);
            break;
        }
    }
}

// ============================================================
// DRAW MUMMY
// ============================================================
void drawMummy()
{
    float time = glutGet(GLUT_ELAPSED_TIME) / 1000.0f;
    glPushMatrix();
    glTranslatef(mummyPos.x, 0, mummyPos.z);
    glRotatef(mummyRotation, 0, 1, 0);

    // Dramatic sway
    float sway = sinf(time * 0.4f) * 1.5f;
    glRotatef(sway, 0, 0, 1);

    // === OUTER AURA (বড়, রঙিন) ===
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE);
    float aura1 = 0.3f + 0.2f * sinf(time * 1.5f);
    float aura2 = 0.2f + 0.15f * sinf(time * 2.3f + 1);
    setColor(1.0f, 0.6f, 0.0f, aura1 * 0.12f);
    glutSolidSphere(4.5f, 12, 12);
    setColor(0.8f, 0.2f, 0.0f, aura2 * 0.08f);
    glutSolidSphere(3.0f, 10, 10);
    glDisable(GL_BLEND);

    // === LEGS ===
    setColorHex(0xD4B483);
    drawBox(-0.2f, 0.5f, 0, 0.22f, 1.0f, 0.22f);
    drawBox(0.2f, 0.5f, 0, 0.22f, 1.0f, 0.22f);
    // Gold kilt stripes
    setColorHex(0xFFD700);
    for (float y = 0.15f; y < 0.9f; y += 0.15f)
    {
        glBegin(GL_LINES);
        glVertex3f(-0.38f, y, 0.12f);
        glVertex3f(0.38f, y, 0.12f);
        glEnd();
    }
    // Kilt (skirt)
    setColorHex(0xE8C870);
    drawBox(0, 0.55f, 0.05f, 0.75f, 0.85f, 0.08f);

    // === TORSO — Gold armor ===
    setColorHex(0xC8A84B);
    drawBox(0, 1.4f, 0, 0.78f, 1.1f, 0.5f);

    // Pectoral collar (wide gold band)
    setColorHex(0xFFD700);
    drawBox(0, 1.9f, 0.26f, 0.72f, 0.22f, 0.06f);
    // Collar detail lines
    setColorHex(0x1A3A8A); // lapis blue
    for (float cx2 = -0.3f; cx2 <= 0.3f; cx2 += 0.15f)
        drawBox(cx2, 1.9f, 0.3f, 0.04f, 0.2f, 0.02f);

    // Chest center scarab gem
    setColor(0.0f, 0.2f, 0.9f);
    drawBox(0, 1.55f, 0.26f, 0.18f, 0.14f, 0.04f);
    setColorHex(0xFFD700);
    drawBox(0, 1.55f, 0.29f, 0.08f, 0.06f, 0.02f);

    // === ARMS ===
    float armSwing = sinf(time * 0.8f) * 0.15f;
    setColorHex(0xC8A84B);
    // Left arm (holds crook - curved staff)
    drawBox(-0.62f, 1.3f, armSwing, 0.24f, 0.9f, 0.24f);
    // Right arm (holds flail)
    drawBox(0.62f, 1.3f, -armSwing, 0.24f, 0.9f, 0.24f);

    // Crook (left hand) — hooked top
    setColorHex(0xFFD700);
    drawBox(-0.62f, 0.72f, armSwing, 0.07f, 0.55f, 0.07f); // shaft
    drawBox(-0.74f, 0.97f, armSwing, 0.18f, 0.07f, 0.07f); // hook horizontal
    drawBox(-0.74f, 1.04f, armSwing, 0.07f, 0.14f, 0.07f); // hook top

    // Flail (right hand) — 3 hanging beads
    setColorHex(0xFFD700);
    drawBox(0.62f, 0.72f, -armSwing, 0.07f, 0.35f, 0.07f); // handle
    float flailSwing = sinf(time * 2.5f) * 0.15f;
    for (int b = 0; b < 3; b++)
    {
        float bOff = b * 0.12f;
        drawBox(0.62f + flailSwing * (b + 1) * 0.08f,
                0.45f - bOff, -armSwing, 0.07f, 0.07f, 0.07f);
    }

    // === HEAD ===
    setColorHex(0xD4B483);
    drawBox(0, 2.35f, 0, 0.5f, 0.52f, 0.46f);

    // Face mask — golden
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    setColor(1.0f, 0.82f, 0.1f, 0.85f);
    drawBox(0, 2.35f, 0.24f, 0.46f, 0.48f, 0.04f);
    glDisable(GL_BLEND);

    // Glowing eyes
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE);
    float glow = 0.7f + 0.3f * sinf(time * 3);
    setColor(1, 0.55f, 0, glow);
    drawBox(-0.13f, 2.4f, 0.29f, 0.11f, 0.07f, 0.02f);
    drawBox(0.13f, 2.4f, 0.29f, 0.11f, 0.07f, 0.02f);
    setColor(1, 0.3f, 0, glow * 0.35f);
    glPushMatrix();
    glTranslatef(0, 2.4f, 0.35f);
    glutSolidSphere(0.28f, 6, 6);
    glPopMatrix();
    glDisable(GL_BLEND);

    // Eye outline
    setColorHex(0x1A0A00);
    drawBox(-0.13f, 2.4f, 0.28f, 0.12f, 0.075f, 0.015f);
    drawBox(0.13f, 2.4f, 0.28f, 0.12f, 0.075f, 0.015f);

    // === NEMES HEADDRESS (striped cloth sides) ===
    // Left side cloth
    setColorHex(0x1A3A8A); // deep blue
    drawBox(-0.48f, 2.28f, 0.0f, 0.14f, 0.5f, 0.38f);
    setColorHex(0xFFD700);
    for (float hs = 2.1f; hs < 2.6f; hs += 0.1f)
    {
        glBegin(GL_LINES);
        glVertex3f(-0.42f, hs, -0.19f);
        glVertex3f(-0.42f, hs, 0.19f);
        glEnd();
    }
    // Right side cloth
    setColorHex(0x1A3A8A);
    drawBox(0.48f, 2.28f, 0.0f, 0.14f, 0.5f, 0.38f);
    setColorHex(0xFFD700);
    for (float hs = 2.1f; hs < 2.6f; hs += 0.1f)
    {
        glBegin(GL_LINES);
        glVertex3f(0.42f, hs, -0.19f);
        glVertex3f(0.42f, hs, 0.19f);
        glEnd();
    }
    // Back flap
    setColorHex(0x1A3A8A);
    drawBox(0, 2.0f, -0.28f, 0.5f, 0.7f, 0.12f);

    // Top crown band (gold)
    setColorHex(0xFFD700);
    drawBox(0, 2.62f, 0, 0.52f, 0.1f, 0.48f);

    // === DOUBLE CROWN (Pschent) ===
    // White crown base (Hedjet) — tall white cone shape
    setColor(0.95f, 0.93f, 0.88f);
    drawBox(0, 2.78f, 0, 0.32f, 0.18f, 0.3f);
    drawBox(0, 2.96f, 0, 0.22f, 0.18f, 0.22f);
    drawBox(0, 3.12f, 0, 0.14f, 0.28f, 0.14f);
    drawBox(0, 3.38f, 0, 0.08f, 0.2f, 0.08f);
    // Red crown front piece (Deshret)
    setColor(0.8f, 0.1f, 0.05f);
    drawBox(-0.18f, 2.75f, 0.16f, 0.14f, 0.32f, 0.06f);
    drawBox(-0.3f, 2.9f, 0.16f, 0.08f, 0.1f, 0.06f);

    // === URAEUS (cobra on forehead) ===
    setColor(0.1f, 0.7f, 0.15f);                   // cobra green
    drawBox(0, 2.65f, 0.26f, 0.06f, 0.12f, 0.05f); // body
    drawBox(0, 2.77f, 0.3f, 0.1f, 0.07f, 0.06f);   // hood
    // Cobra eyes
    setColor(0.9f, 0.1f, 0);
    drawBox(-0.025f, 2.78f, 0.34f, 0.02f, 0.02f, 0.01f);
    drawBox(0.025f, 2.78f, 0.34f, 0.02f, 0.02f, 0.01f);

    // === FALSE BEARD (blue/gold striped) ===
    setColorHex(0x1A3A8A);
    drawBox(0, 2.04f, 0.28f, 0.1f, 0.2f, 0.07f);
    setColorHex(0xFFD700);
    drawBox(0, 1.96f, 0.28f, 0.08f, 0.06f, 0.06f); // beard tip

    glPopMatrix();
}

// ============================================================
// DRAW GUN
// ============================================================
void drawGun()
{
    begin2D();
    float ro = gunRecoil * 20;
    float bx = WINDOW_W - 200, by = 50 - ro;

    setColorHex(0x2A2A2A);
    glBegin(GL_QUADS);
    glVertex2f(bx, by);
    glVertex2f(bx + 120, by);
    glVertex2f(bx + 140, by + 180);
    glVertex2f(bx + 20, by + 160);
    glEnd();

    setColor(0.2f, 0.2f, 0.22f);
    glBegin(GL_QUADS);
    glVertex2f(bx + 50, by + 160);
    glVertex2f(bx + 90, by + 160);
    glVertex2f(bx + 85, by + 280);
    glVertex2f(bx + 55, by + 280);
    glEnd();

    setColorHex(0x5C3317);
    glBegin(GL_QUADS);
    glVertex2f(bx + 20, by);
    glVertex2f(bx + 70, by);
    glVertex2f(bx + 50, by - 60);
    glVertex2f(bx, by - 40);
    glEnd();

    setColor(0.15f, 0.15f, 0.15f);
    glBegin(GL_LINE_LOOP);
    glVertex2f(bx + 40, by + 20);
    glVertex2f(bx + 65, by + 20);
    glVertex2f(bx + 60, by - 10);
    glVertex2f(bx + 35, by - 5);
    glEnd();

    if (muzzleFlashTimer > 0)
    {
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE);
        float a = muzzleFlashTimer / 0.1f;
        float fx = bx + 70, fy = by + 280;
        setColor(1, 1, 0.7f, a);
        glBegin(GL_TRIANGLES);
        glVertex2f(fx - 20, fy);
        glVertex2f(fx + 20, fy);
        glVertex2f(fx, fy + 40);
        glEnd();
        setColor(1, 0.8f, 0.3f, a * 0.5f);
        glBegin(GL_TRIANGLES);
        glVertex2f(fx - 30, fy);
        glVertex2f(fx + 30, fy);
        glVertex2f(fx, fy + 50);
        glEnd();
        glDisable(GL_BLEND);
    }
    end2D();
}

// ============================================================
// DRAW HUD
// ============================================================
void drawHUD()
{
    begin2D();
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    // Crosshair
    setColor(1, 1, 1, 0.8f);
    float cx = WINDOW_W / 2.0f, cy = WINDOW_H / 2.0f;
    glLineWidth(2);
    glBegin(GL_LINES);
    glVertex2f(cx - 12, cy);
    glVertex2f(cx - 4, cy);
    glVertex2f(cx + 4, cy);
    glVertex2f(cx + 12, cy);
    glVertex2f(cx, cy - 12);
    glVertex2f(cx, cy - 4);
    glVertex2f(cx, cy + 4);
    glVertex2f(cx, cy + 12);
    glEnd();
    glLineWidth(1);

    // Energy bar
    setColor(0.1f, 0.1f, 0.1f, 0.8f);
    glBegin(GL_QUADS);
    glVertex2f(20, WINDOW_H - 45);
    glVertex2f(280, WINDOW_H - 45);
    glVertex2f(280, WINDOW_H - 15);
    glVertex2f(20, WINDOW_H - 15);
    glEnd();

    float ep = (float)player.energy / MAX_ENERGY;
    float bw = 250 * ep;
    if (ep > 0.5f)
        setColor(0, 0.8f, 0.27f, 0.9f);
    else if (ep > 0.2f)
        setColor(1, 0.8f, 0, 0.9f);
    else
        setColor(1, 0.13f, 0, 0.9f);
    glBegin(GL_QUADS);
    glVertex2f(25, WINDOW_H - 42);
    glVertex2f(25 + bw, WINDOW_H - 42);
    glVertex2f(25 + bw, WINDOW_H - 18);
    glVertex2f(25, WINDOW_H - 18);
    glEnd();

    char buf[128];
    setColor(1, 1, 1);
    sprintf(buf, "Energy: %d/%d", player.energy, MAX_ENERGY);
    drawText(30, WINDOW_H - 37, buf);

    sprintf(buf, player.isReloading ? "RELOADING..." : "Ammo: %d/%d", player.ammo, MAX_AMMO);
    drawText(WINDOW_W - 180, 30, buf);

    sprintf(buf, "Score: %d", player.score);
    drawText(WINDOW_W - 180, WINDOW_H - 37, buf);

    float keyY = WINDOW_H - 70;

    if (player.hasGoldKey)
        setColor(1, 0.85f, 0);
    else
        setColor(0.4f, 0.35f, 0.1f, 0.5f);
    drawText(20, keyY, player.hasGoldKey ? "[Gold Key] v" : "[Gold Key]  ");

    if (player.hasSilverKey)
        setColor(0.85f, 0.85f, 0.95f);
    else
        setColor(0.35f, 0.35f, 0.4f, 0.5f);
    drawText(145, keyY, player.hasSilverKey ? "[Silver Key] v" : "[Silver Key]  ");

    int doorsLeft = 0;
    for (auto &d : lockedDoors)
        if (!d.isOpen)
            doorsLeft++;
    if (doorsLeft > 0)
    {
        setColor(1, 0.4f, 0.1f, 0.9f);
        char dbuf[32];
        sprintf(dbuf, "Doors locked: %d", doorsLeft);
        drawText(20, keyY - 28, dbuf);
    }
    // Potion count
    int potLeft = 0;
    for (auto &p : potions)
        if (!p.collected)
            potLeft++;
    setColor(0.2f, 0.9f, 0.4f, 0.8f);
    char pbuf[32];
    sprintf(pbuf, "Potions: %d", potLeft);
    drawText(20, keyY - 56, pbuf);

    // Warning messages
    if (player.energy <= 30)
    {
        float pulse = 0.5f + 0.5f * sinf(gameTime * 6);
        setColor(1, 0, 0, pulse);
        drawText(WINDOW_W / 2 - 60, WINDOW_H - 80, "!! LOW ENERGY !!");
    }

    // Blood overlay when hit
    if (player.bloodOverlay > 0)
    {
        setColor(0.5f, 0, 0, player.bloodOverlay * 0.5f);
        glBegin(GL_QUADS);
        glVertex2f(0, 0);
        glVertex2f(WINDOW_W, 0);
        glVertex2f(WINDOW_W, WINDOW_H);
        glVertex2f(0, WINDOW_H);
        glEnd();

        // Blood drips from top
        for (int i = 0; i < 8; i++)
        {
            float bx2 = (i * WINDOW_W / 8.0f) + sinf(i * 2.3f) * 50;
            float dripLen = player.bloodOverlay * 200 * (0.5f + sinf(i * 1.7f) * 0.5f);
            setColor(0.4f, 0, 0, player.bloodOverlay * 0.6f);
            glBegin(GL_QUADS);
            glVertex2f(bx2, WINDOW_H);
            glVertex2f(bx2 + 20 + sinf(i) * 10, WINDOW_H);
            glVertex2f(bx2 + 15, WINDOW_H - dripLen);
            glVertex2f(bx2 + 5, WINDOW_H - dripLen);
            glEnd();
        }
    }

    // Heartbeat vignette when low energy
    if (player.energy <= 40)
    {
        float beat = fabsf(sinf(player.heartbeatPhase));
        float vignetteAlpha = (1.0f - (float)player.energy / 40.0f) * 0.4f * beat;

        // Dark vignette edges
        setColor(0, 0, 0, vignetteAlpha);
        // Top
        glBegin(GL_QUADS);
        glVertex2f(0, WINDOW_H);
        glVertex2f(WINDOW_W, WINDOW_H);
        setColor(0, 0, 0, 0);
        glVertex2f(WINDOW_W, WINDOW_H * 0.7f);
        glVertex2f(0, WINDOW_H * 0.7f);
        glEnd();
        // Bottom
        setColor(0, 0, 0, vignetteAlpha);
        glBegin(GL_QUADS);
        glVertex2f(0, 0);
        glVertex2f(WINDOW_W, 0);
        setColor(0, 0, 0, 0);
        glVertex2f(WINDOW_W, WINDOW_H * 0.3f);
        glVertex2f(0, WINDOW_H * 0.3f);
        glEnd();
        // Left
        setColor(0, 0, 0, vignetteAlpha);
        glBegin(GL_QUADS);
        glVertex2f(0, 0);
        glVertex2f(0, WINDOW_H);
        setColor(0, 0, 0, 0);
        glVertex2f(WINDOW_W * 0.3f, WINDOW_H);
        glVertex2f(WINDOW_W * 0.3f, 0);
        glEnd();
        // Right
        setColor(0, 0, 0, vignetteAlpha);
        glBegin(GL_QUADS);
        glVertex2f(WINDOW_W, 0);
        glVertex2f(WINDOW_W, WINDOW_H);
        setColor(0, 0, 0, 0);
        glVertex2f(WINDOW_W * 0.7f, WINDOW_H);
        glVertex2f(WINDOW_W * 0.7f, 0);
        glEnd();
    }

    // Screen flicker (horror)
    if (screenFlicker)
    {
        setColor(0.05f, 0.02f, 0, 0.3f);
        glBegin(GL_QUADS);
        glVertex2f(0, 0);
        glVertex2f(WINDOW_W, 0);
        glVertex2f(WINDOW_W, WINDOW_H);
        glVertex2f(0, WINDOW_H);
        glEnd();
    }

    // Lightning flash
    if (lightningFlash > 0)
    {
        setColor(0.9f, 0.9f, 1.0f, lightningFlash * 0.4f);
        glBegin(GL_QUADS);
        glVertex2f(0, 0);
        glVertex2f(WINDOW_W, 0);
        glVertex2f(WINDOW_W, WINDOW_H);
        glVertex2f(0, WINDOW_H);
        glEnd();
    }

    // Minimap
    if (gameState == INSIDE)
    {
        float ms = 200.0f; // minimap size
        float mmx0 = WINDOW_W - ms - 15;
        float mmy0 = WINDOW_H - ms - 65;

        int visR = 9; // player center থেকে কতটুকু দেখাবে (9 cell radius)
        float cw = ms / (visR * 2 + 1);
        float ch = ms / (visR * 2 + 1);

        // Background
        setColor(0, 0, 0, 0.65f);
        glBegin(GL_QUADS);
        glVertex2f(mmx0, mmy0);
        glVertex2f(mmx0 + ms, mmy0);
        glVertex2f(mmx0 + ms, mmy0 + ms);
        glVertex2f(mmx0, mmy0 + ms);
        glEnd();

        int pr = (int)(player.pos.z / CELL_SIZE);
        int pc = (int)(player.pos.x / CELL_SIZE);

        // Player-centered wall drawing
        for (int dr = -visR; dr <= visR; dr++)
            for (int dc = -visR; dc <= visR; dc++)
            {
                int r = pr + dr, c = pc + dc;
                if (r < 0 || r >= MAZE_ROWS || c < 0 || c >= MAZE_COLS)
                    continue;

                // screen Y: dr<0 = north = উপরে, dr>0 = south = নিচে
                float sx = mmx0 + (dc + visR) * cw;
                float sy = mmy0 + (visR - dr) * ch;

                if (maze[r][c] == 1)
                    setColor(0.55f, 0.45f, 0.3f, 0.9f);
                else
                    setColor(0.08f, 0.07f, 0.05f, 0.5f);

                glBegin(GL_QUADS);
                glVertex2f(sx, sy);
                glVertex2f(sx + cw, sy);
                glVertex2f(sx + cw, sy + ch);
                glVertex2f(sx, sy + ch);
                glEnd();
            }

        // Player dot — সবসময় center-এ
        float pdx = mmx0 + ms * 0.5f;
        float pdy = mmy0 + ms * 0.5f;

        // Direction arrow (player যেদিকে তাকিয়ে)
        float yr = player.yaw * PI / 180.0f;
        float arrowLen = cw * 1.2f;
        float ax = pdx + sinf(yr) * arrowLen;
        float ay = pdy + cosf(yr) * arrowLen; // minimap-এ north=up তাই cos

        setColor(1, 1, 0);
        glLineWidth(2);
        glBegin(GL_LINES);
        glVertex2f(pdx, pdy);
        glVertex2f(ax, ay);
        glEnd();
        glLineWidth(1);

        setColor(0, 1, 0);
        glPointSize(6);
        glBegin(GL_POINTS);
        glVertex2f(pdx, pdy);
        glEnd();

        // Mummy (blinking)
        float blink = sinf(gameTime * 4);
        if (blink > 0)
        {
            int mr2 = (int)(mummyPos.z / CELL_SIZE);
            int mc2 = (int)(mummyPos.x / CELL_SIZE);
            float msx = mmx0 + (mc2 - pc + visR) * cw + cw * 0.5f;
            float msy = mmy0 + (visR - (mr2 - pr)) * ch + ch * 0.5f;
            if (msx >= mmx0 && msx <= mmx0 + ms && msy >= mmy0 && msy <= mmy0 + ms)
            {
                setColor(1, 0, 0);
                glPointSize(6);
                glBegin(GL_POINTS);
                glVertex2f(msx, msy);
                glEnd();
            }
        }

        // Nearby enemies
        for (auto &e : enemies)
        {
            if (!e.alive)
                continue;
            float edx = e.pos.x - player.pos.x, edz = e.pos.z - player.pos.z;
            if (edx * edx + edz * edz > 625)
                continue;
            int er = (int)(e.pos.z / CELL_SIZE);
            int ec = (int)(e.pos.x / CELL_SIZE);
            float esx = mmx0 + (ec - pc + visR) * cw + cw * 0.5f;
            float esy = mmy0 + (visR - (er - pr)) * ch + ch * 0.5f;
            if (esx >= mmx0 && esx <= mmx0 + ms && esy >= mmy0 && esy <= mmy0 + ms)
            {
                setColor(1, 0.5f, 0, 0.9f);
                glPointSize(4);
                glBegin(GL_POINTS);
                glVertex2f(esx, esy);
                glEnd();
            }
        }
    }

    glDisable(GL_BLEND);
    end2D();
}

// ============================================================
// DRAW MENU / WIN / GAME OVER
// ============================================================
void drawMenu()
{
    glClearColor(0.02f, 0.01f, 0.0f, 1);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    begin2D();
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    float time = glutGet(GLUT_ELAPSED_TIME) / 1000.0f;

    // Animated background
    glBegin(GL_QUADS);
    setColor(0.08f + sinf(time * 0.5f) * 0.03f, 0.03f, 0.0f);
    glVertex2f(0, 0);
    glVertex2f(WINDOW_W, 0);
    setColor(0.02f, 0.01f, 0.05f + sinf(time * 0.3f) * 0.02f);
    glVertex2f(WINDOW_W, WINDOW_H);
    glVertex2f(0, WINDOW_H);
    glEnd();

    // Floating dust particles in menu
    setColor(0.6f, 0.5f, 0.3f, 0.3f);
    glPointSize(2);
    glBegin(GL_POINTS);
    for (int i = 0; i < 50; i++)
    {
        float px = fmodf(sinf(i * 7.3f + time * 0.2f) * WINDOW_W + WINDOW_W, (float)WINDOW_W);
        float py = fmodf(cosf(i * 5.1f + time * 0.15f) * WINDOW_H + WINDOW_H, (float)WINDOW_H);
        glVertex2f(px, py);
    }
    glEnd();

    // Title with glow
    glBlendFunc(GL_SRC_ALPHA, GL_ONE);
    float titleGlow = 0.5f + 0.5f * sinf(time * 2);
    setColor(0.8f * titleGlow, 0.6f * titleGlow, 0.0f, 0.3f);
    drawTextLarge(WINDOW_W / 2 - 122, WINDOW_H - 148, "PYRAMID MYTH");
    setColorHex(0xFFD700);
    drawTextLarge(WINDOW_W / 2 - 120, WINDOW_H - 150, "PYRAMID MYTH");

    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    // Pyramid icon
    setColorHex(0xE8D5A3);
    glBegin(GL_TRIANGLES);
    glVertex2f(WINDOW_W / 2, WINDOW_H - 200);
    glVertex2f(WINDOW_W / 2 - 80, WINDOW_H - 350);
    glVertex2f(WINDOW_W / 2 + 80, WINDOW_H - 350);
    glEnd();
    // Eye of Horus on pyramid
    setColor(0.8f, 0.4f, 0, 0.8f);
    glBegin(GL_TRIANGLES);
    glVertex2f(WINDOW_W / 2, WINDOW_H - 260);
    glVertex2f(WINDOW_W / 2 - 15, WINDOW_H - 280);
    glVertex2f(WINDOW_W / 2 + 15, WINDOW_H - 280);
    glEnd();

    setColor(0.9f, 0.85f, 0.7f);
    drawText(WINDOW_W / 2 - 100, WINDOW_H / 2 - 50, "Press ENTER to Start");

    setColor(0.6f, 0.55f, 0.45f);
    drawText(WINDOW_W / 2 - 140, WINDOW_H / 2 - 100, "WASD - Move | Mouse - Look");
    drawText(WINDOW_W / 2 - 140, WINDOW_H / 2 - 130, "Shift - Run | Left Click - Fire");
    drawText(WINDOW_W / 2 - 140, WINDOW_H / 2 - 160, "R - Reload | ESC - Menu");

    setColor(0.8f, 0.2f, 0.1f);
    drawText(WINDOW_W / 2 - 140, WINDOW_H / 2 - 210, "Beware: Traps, Ghosts & Darkness");
    setColor(0.7f, 0.6f, 0.3f);
    drawText(WINDOW_W / 2 - 120, WINDOW_H / 2 - 240, "Find the Mummy to WIN!");

    glDisable(GL_BLEND);
    end2D();
}

void drawPauseScreen()
{
    begin2D();
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    setColor(0, 0, 0, 0.6f);
    glBegin(GL_QUADS);
    glVertex2f(0, 0);
    glVertex2f(WINDOW_W, 0);
    glVertex2f(WINDOW_W, WINDOW_H);
    glVertex2f(0, WINDOW_H);
    glEnd();
    setColorHex(0xFFD700);
    drawTextLarge(WINDOW_W / 2 - 60, WINDOW_H / 2 + 30, "PAUSED");
    setColor(0.8f, 0.8f, 0.8f);
    drawText(WINDOW_W / 2 - 100, WINDOW_H / 2 - 20, "Press ESC to Resume");
    drawText(WINDOW_W / 2 - 100, WINDOW_H / 2 - 55, "Press ENTER for New Game");
    glDisable(GL_BLEND);
    end2D();
}

void drawWinScreen()
{
    glClearColor(0, 0.03f, 0, 1);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    begin2D();
    setColorHex(0xFFD700);
    drawTextLarge(WINDOW_W / 2 - 80, WINDOW_H / 2 + 50, "YOU WIN!");
    char buf[64];
    setColor(0.9f, 0.9f, 0.9f);
    sprintf(buf, "Final Score: %d", player.score);
    drawText(WINDOW_W / 2 - 80, WINDOW_H / 2 - 20, buf);
    sprintf(buf, "Energy Remaining: %d", player.energy);
    drawText(WINDOW_W / 2 - 100, WINDOW_H / 2 - 60, buf);
    setColor(0.7f, 0.7f, 0.7f);
    drawText(WINDOW_W / 2 - 120, WINDOW_H / 2 - 120, "Press ENTER to Play Again");
    end2D();
}

void drawGameOverScreen()
{
    float time = glutGet(GLUT_ELAPSED_TIME) / 1000.0f;
    glClearColor(0.08f, 0, 0, 1);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    begin2D();
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    // Blood dripping background
    for (int i = 0; i < 20; i++)
    {
        float bx2 = i * WINDOW_W / 20.0f;
        float dripLen = WINDOW_H * (0.3f + 0.3f * sinf(i * 1.3f + time * 0.5f));
        setColor(0.3f, 0, 0, 0.4f);
        glBegin(GL_QUADS);
        glVertex2f(bx2, WINDOW_H);
        glVertex2f(bx2 + WINDOW_W / 20.0f, WINDOW_H);
        glVertex2f(bx2 + WINDOW_W / 20.0f, WINDOW_H - dripLen);
        glVertex2f(bx2, WINDOW_H - dripLen);
        glEnd();
    }

    float pulse = 0.5f + 0.5f * sinf(time * 3);
    setColor(1, 0.1f * pulse, 0);
    drawTextLarge(WINDOW_W / 2 - 100, WINDOW_H / 2 + 50, "GAME OVER");

    char buf[64];
    setColor(0.8f, 0.8f, 0.8f);
    sprintf(buf, "Score: %d", player.score);
    drawText(WINDOW_W / 2 - 50, WINDOW_H / 2 - 20, buf);
    setColor(0.6f, 0.6f, 0.6f);
    drawText(WINDOW_W / 2 - 120, WINDOW_H / 2 - 80, "Press ENTER to Try Again");

    glDisable(GL_BLEND);
    end2D();
}

// ============================================================
// RAYCASTING GUN
// ============================================================
void fireGun()
{
    if (player.ammo <= 0 || player.isReloading)
        return;
    player.ammo--;
    gunRecoil = 1.0f;
    muzzleFlashTimer = 0.1f;

    float yr = player.yaw * PI / 180, pr2 = player.pitch * PI / 180;
    Vec3 dir(sinf(yr) * cosf(pr2), sinf(pr2), -cosf(yr) * cosf(pr2));
    dir = dir.normalize();
    Vec3 rp = player.pos;
    rp.y = PLAYER_HEIGHT;

    float closest = GUN_RANGE;
    Enemy *hit = nullptr;

    for (auto &e : enemies)
    {
        if (!e.alive || e.isDying)
            continue;
        float enemyMidY = (e.type == SPIDER) ? 0.3f : 1.0f;
        Vec3 toE(e.pos.x - rp.x, (e.pos.y + enemyMidY) - rp.y, e.pos.z - rp.z);
        float proj = toE.x * dir.x + toE.y * dir.y + toE.z * dir.z;
        if (proj < 0)
            continue;
        float perpSq = toE.x * toE.x + toE.y * toE.y + toE.z * toE.z - proj * proj;
        float hr = (e.type == SPIDER) ? 0.6f : 1.0f;
        if (perpSq < hr * hr && proj < closest)
        {
            bool blocked = false;
            for (float t = 0; t < proj; t += 0.5f)
            {
                if (isWall(rp.x + dir.x * t, rp.z + dir.z * t))
                {
                    blocked = true;
                    break;
                }
            }
            if (!blocked)
            {
                closest = proj;
                hit = &e;
            }
        }
    }

    if (hit)
    {
        hit->hp--;
        hit->hitFlashTimer = 0.25f;
        spawnBloodBurst(hit->pos + Vec3(0, 1, 0), 15);

        if (hit->hp <= 0)
        {
            hit->isDying = true;
            hit->deathTimer = 0;
            hit->alive = false;
            player.score += hit->scoreValue;
            dropPotion(hit->pos);
        }
    }

    // Spark particles on wall hit
    if (!hit)
    {
        float t = 0;
        for (; t < GUN_RANGE; t += 0.3f)
        {
            float hx = rp.x + dir.x * t, hz = rp.z + dir.z * t;
            if (isWall(hx, hz))
            {
                Vec3 hitPos(hx, PLAYER_HEIGHT + dir.y * t, hz);
                for (int i = 0; i < 5; i++)
                {
                    Vec3 sv(((rand() % 100) - 50) / 100.0f, ((rand() % 100)) / 100.0f, ((rand() % 100) - 50) / 100.0f);
                    spawnParticle(hitPos, sv, 0.3f, 0.02f, 1, 0.8f, 0.3f, 1, SPARK);
                }
                break;
            }
        }
    }
}

// ============================================================
// UPDATE
// ============================================================
void updateGame()
{
    int ct = glutGet(GLUT_ELAPSED_TIME);
    deltaTime = (ct - lastTime) / 1000.0f;
    if (deltaTime > 0.05f)
        deltaTime = 0.05f;
    lastTime = ct;
    gameTime += deltaTime;

    if (gameState == MENU || gameState == WIN || gameState == GAME_OVER)
        return;

    if (gameState == PAUSE)
        return;

    // Player movement
    float speed = player.isRunning ? PLAYER_RUN_SPEED : PLAYER_SPEED;
    float yr = player.yaw * PI / 180;
    float fx = sinf(yr), fz = -cosf(yr), rx = cosf(yr), rz = sinf(yr);
    float mx = 0, mz = 0;

    if (player.keys['w'] || player.keys['W'])
    {
        mx += fx;
        mz += fz;
    }
    if (player.keys['s'] || player.keys['S'])
    {
        mx -= fx;
        mz -= fz;
    }
    if (player.keys['a'] || player.keys['A'])
    {
        mx -= rx;
        mz -= rz;
    }
    if (player.keys['d'] || player.keys['D'])
    {
        mx += rx;
        mz += rz;
    }

    float ml = sqrtf(mx * mx + mz * mz);
    if (ml > 0)
    {
        mx = (mx / ml) * speed * deltaTime * 60.0f;
        mz = (mz / ml) * speed * deltaTime * 60.0f;
    }

    // Spawn dust when walking
    if (ml > 0 && gameState == INSIDE && rand() % 10 == 0)
    {
        spawnDust(player.pos + Vec3(0, 0.1f, 0), 1);
    }

    if (gameState == INSIDE)
    {
        float nx = player.pos.x + mx, nz = player.pos.z + mz;
        if (canMoveTo(nx, player.pos.z))
            player.pos.x = nx;
        if (canMoveTo(player.pos.x, nz))
            player.pos.z = nz;

        // Mummy check
        float mDist = (Vec3(player.pos.x, 0, player.pos.z) - mummyPos).length();
        if (mDist < 3.0f)
        {
            gameState = WIN;
            player.score += 500;
        }

        // Key collection
        for (auto &k : keyItems)
        {
            if (k.collected)
                continue;
            float kd = (Vec3(player.pos.x, 0, player.pos.z) - Vec3(k.pos.x, 0, k.pos.z)).length();
            if (kd < 2.0f)
            {
                k.collected = true;
                if (k.isGold)
                    player.hasGoldKey = true;
                else
                    player.hasSilverKey = true;
                player.score += 50;
            }
        }

        // Door interaction
        for (auto &d : lockedDoors)
        {
            if (d.isOpen)
                continue;
            float dx2 = d.col * CELL_SIZE + CELL_SIZE / 2 - player.pos.x;
            float dz2 = d.row * CELL_SIZE + CELL_SIZE / 2 - player.pos.z;
            if (dx2 * dx2 + dz2 * dz2 < 6.0f)
            {
                if ((d.needsGoldKey && player.hasGoldKey) || (!d.needsGoldKey && player.hasSilverKey))
                {
                    d.isOpen = true;
                }
            }
        }

        // Damage cooldown
        if (player.damageCooldown > 0)
            player.damageCooldown -= deltaTime;

        // Update enemies
        for (auto &e : enemies)
        {
            if (e.isDying)
            {
                e.deathTimer += deltaTime;
                if (e.deathTimer > 1.5f)
                    e.isDying = false;
                continue;
            }
            if (!e.alive)
                continue;

            // Spawn animation
            if (e.isSpawning)
            {
                e.spawnAnimTimer -= deltaTime;
                if (e.spawnAnimTimer <= 0)
                    e.isSpawning = false;
                continue;
            }

            e.animPhase += deltaTime * 6;

            // Detection & chasing
            float distToPlayer = sqrtf((e.pos.x - player.pos.x) * (e.pos.x - player.pos.x) +
                                       (e.pos.z - player.pos.z) * (e.pos.z - player.pos.z));

            if (distToPlayer < e.detectionRange)
            {
                e.isChasing = true;
                // Move toward player
                Vec3 toPlayer = Vec3(player.pos.x - e.pos.x, 0, player.pos.z - e.pos.z).normalize();
                float chaseSpeed = e.speed * 1.5f;
                float newEx = e.pos.x + toPlayer.x * chaseSpeed * deltaTime * 60.0f;
                float newEz = e.pos.z + toPlayer.z * chaseSpeed * deltaTime * 60.0f;
                if (canMoveTo(newEx, e.pos.z, 0.3f))
                    e.pos.x = newEx;
                if (canMoveTo(e.pos.x, newEz, 0.3f))
                    e.pos.z = newEz;

                // Jump scare when enemy first detects player and is close
                if (distToPlayer < 5.0f && !e.isChasing)
                {
                    player.jumpScareTimer = 0.3f;
                }
            }
            else
            {
                e.isChasing = false;
                // Patrol
                float *pv = (e.patrolAxis == 0) ? &e.pos.x : &e.pos.z;
                float center = (e.patrolAxis == 0) ? e.spawnPos.x : e.spawnPos.z;
                if (e.movingForward)
                {
                    *pv += e.speed * deltaTime * 60.0f;
                    if (!canMoveTo(e.pos.x, e.pos.z, 0.3f) || *pv >= center + e.patrolRange)
                        e.movingForward = false;
                }
                else
                {
                    *pv -= e.speed * deltaTime * 60.0f;
                    if (!canMoveTo(e.pos.x, e.pos.z, 0.3f) || *pv <= center - e.patrolRange)
                        e.movingForward = true;
                }
            }

            // Damage player
            if (distToPlayer < ENEMY_TOUCH_RANGE && player.damageCooldown <= 0)
            {
                player.energy -= e.damageAmount;
                player.damageCooldown = DAMAGE_COOLDOWN;
                player.screenShake = 0.5f;
                player.bloodOverlay = 1.0f;

                Vec3 push = Vec3(player.pos.x - e.pos.x, 0, player.pos.z - e.pos.z).normalize();
                float npx = player.pos.x + push.x * 1.5f;
                float npz = player.pos.z + push.z * 1.5f;
                if (canMoveTo(npx, npz))
                {
                    player.pos.x = npx;
                    player.pos.z = npz;
                }

                if (player.energy <= 0)
                {
                    player.energy = 0;
                    gameState = GAME_OVER;
                }
            }

            if (e.hitFlashTimer > 0)
                e.hitFlashTimer -= deltaTime;
        }

        updatePotions();

        // Trap updates
        for (auto &t : traps)
        {
            if (!t.active)
                continue;
            float td = sqrtf((t.pos.x - player.pos.x) * (t.pos.x - player.pos.x) +
                             (t.pos.z - player.pos.z) * (t.pos.z - player.pos.z));

            if (td < 1.5f && t.cooldown <= 0)
            {
                t.triggered = true;
                t.animTimer = 1.5f;
                t.cooldown = 5.0f;

                if (player.damageCooldown <= 0)
                {
                    player.energy -= t.damage;
                    player.damageCooldown = 0.5f;
                    player.screenShake = 0.3f;
                    player.bloodOverlay = 0.5f;
                    if (player.energy <= 0)
                    {
                        player.energy = 0;
                        gameState = GAME_OVER;
                    }
                }
            }

            if (t.animTimer > 0)
                t.animTimer -= deltaTime;
            else
                t.triggered = false;
            if (t.cooldown > 0)
                t.cooldown -= deltaTime;
        }

        // Mummy rotation
        float mdx = player.pos.x - mummyPos.x, mdz = player.pos.z - mummyPos.z;
        mummyRotation = atan2f(mdx, -mdz) * 180 / PI;

        // Random enemy spawning
        enemySpawnTimer += deltaTime;
        if (enemySpawnTimer >= nextSpawnTime)
        {
            spawnRandomEnemy();
            enemySpawnTimer = 0;
            nextSpawnTime = 10.0f + (rand() % 20);
        }

        // Horror events
        horrorEventTimer += deltaTime;

        // Lightning flash (random)
        lightningTimer -= deltaTime;
        if (lightningTimer <= 0)
        {
            if (rand() % 100 < 3)
            {
                lightningFlash = 1.0f;
                lightningTimer = 0.1f + ((rand() % 30) / 100.0f);
            }
            else
            {
                lightningTimer = 0.5f;
            }
        }
        if (lightningFlash > 0)
            lightningFlash -= deltaTime * 4;

        // Screen flicker
        flickerTimer -= deltaTime;
        if (flickerTimer <= 0)
        {
            screenFlicker = (rand() % 100 < 2);
            flickerTimer = 0.05f;
        }

        // Wall eyes blink
        for (auto &we : wallEyes)
        {
            we.blinkTimer -= deltaTime;
            if (we.blinkTimer <= 0)
            {
                we.isOpen = !we.isOpen;
                we.blinkTimer = we.isOpen ? (2.0f + (rand() % 300) / 100.0f) : (0.15f + (rand() % 20) / 100.0f);
            }
        }

        // Dynamic fog - thicker deeper in maze
        int pr = (int)(player.pos.z / CELL_SIZE), pc = (int)(player.pos.x / CELL_SIZE);
        float distFromEntrance = sqrtf((float)(pr - 1) * (pr - 1) + (float)(pc - 1) * (pc - 1));
        globalFogDensity = 0.01f + distFromEntrance * 0.0008f;
    }
    else if (gameState == OUTSIDE)
    {
        float nx = player.pos.x + mx, nz = player.pos.z + mz;
        if (nx > -150 && nx < 150)
            player.pos.x = nx;
        if (nz > -150 && nz < 150)
            player.pos.z = nz;

        if (fabsf(player.pos.x) < 2 && player.pos.z > 38 && player.pos.z < 42)
        {
            gameState = INSIDE;
            player.pos = Vec3(1 * CELL_SIZE + CELL_SIZE / 2, 0, 1 * CELL_SIZE + CELL_SIZE / 2);
            player.yaw = 0;
        }

        for (auto &c : clouds)
        {
            c.x -= c.speed;
            if (c.x < -200)
                c.x = 200;
        }
        for (auto &b : birds)
        {
            b.x += b.speed;
            b.wingPhase += 0.1f;
            if (b.x > 200)
                b.x = -200;
        }
    }

    // Animations
    if (gunRecoil > 0)
        gunRecoil -= deltaTime * 10;
    if (gunRecoil < 0)
        gunRecoil = 0;
    if (muzzleFlashTimer > 0)
        muzzleFlashTimer -= deltaTime;
    if (player.screenShake > 0)
        player.screenShake -= deltaTime * 2;
    if (player.bloodOverlay > 0)
        player.bloodOverlay -= deltaTime * 0.8f;
    if (player.jumpScareTimer > 0)
        player.jumpScareTimer -= deltaTime;

    // Heartbeat
    float heartRate = 2.0f + (1.0f - (float)player.energy / MAX_ENERGY) * 6.0f;
    player.heartbeatPhase += deltaTime * heartRate;

    // Reload
    if (player.isReloading)
    {
        if (ct - player.reloadStart >= RELOAD_TIME)
        {
            player.ammo = MAX_AMMO;
            player.isReloading = false;
        }
    }
    updatePotions();
    updateParticles(deltaTime);
}

// ============================================================
// DISPLAY (continued)
// ============================================================
void display()
{
    updateGame();

    if (gameState == MENU)
    {
        drawMenu();
        glutSwapBuffers();
        return;
    }
    if (gameState == WIN)
    {
        drawWinScreen();
        glutSwapBuffers();
        return;
    }
    if (gameState == PAUSE)
    {
        drawPauseScreen();
        glutSwapBuffers();
        return;
    }
    if (gameState == GAME_OVER)
    {
        drawGameOverScreen();
        glutSwapBuffers();
        return;
    }

    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(70.0, (double)WINDOW_W / WINDOW_H, 0.1, 500.0);

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    // Screen shake
    float shakeX = 0, shakeY = 0;
    if (player.screenShake > 0)
    {
        shakeX = sinf(gameTime * 50) * player.screenShake * 3.0f;
        shakeY = cosf(gameTime * 63) * player.screenShake * 2.0f;
    }

    float yr = player.yaw * PI / 180, pr2 = player.pitch * PI / 180;
    float lx = player.pos.x + sinf(yr) * cosf(pr2) + shakeX * 0.01f;
    float ly = PLAYER_HEIGHT + sinf(pr2) + shakeY * 0.01f;
    float lz = player.pos.z - cosf(yr) * cosf(pr2);

    gluLookAt(player.pos.x, PLAYER_HEIGHT, player.pos.z, lx, ly, lz, 0, 1, 0);

    if (gameState == OUTSIDE)
    {
        glClearColor(0.53f, 0.81f, 0.92f, 1);
        glDisable(GL_FOG);
        drawSky();
        drawSun();
        drawClouds();
        drawBirds();
        drawDesertGround();
        drawPyramid();

        // Distant dunes
        for (int i = 0; i < 8; i++)
        {
            float angle = i * PI / 4;
            float dist = 120 + (i % 3) * 20;
            glPushMatrix();
            glTranslatef(cosf(angle) * dist, 0, sinf(angle) * dist);
            setColorHex(0xC2956C);
            glScalef(20, 5 + i % 3 * 2, 15);
            glutSolidSphere(1, 10, 10);
            glPopMatrix();
        }

        // Heat haze shimmer (subtle ground overlay)
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        float haze = sinf(gameTime * 2) * 0.02f;
        setColor(1, 0.95f, 0.8f, 0.05f + haze);
        glBegin(GL_QUADS);
        glVertex3f(-100, 0.5f, -100);
        glVertex3f(100, 0.5f, -100);
        glVertex3f(100, 0.5f + haze * 5, 100);
        glVertex3f(-100, 0.5f + haze * 5, 100);
        glEnd();
        glDisable(GL_BLEND);
    }
    else if (gameState == INSIDE)
    {
        glClearColor(0.03f, 0.02f, 0.01f, 1);

        // Dynamic fog
        glEnable(GL_FOG);
        glFogi(GL_FOG_MODE, GL_EXP2);
        float fogCol[] = {0.03f, 0.02f, 0.01f, 1};
        // Lightning changes fog color
        if (lightningFlash > 0)
        {
            fogCol[0] += lightningFlash * 0.1f;
            fogCol[1] += lightningFlash * 0.1f;
            fogCol[2] += lightningFlash * 0.12f;
        }
        glFogfv(GL_FOG_COLOR, fogCol);
        glFogf(GL_FOG_DENSITY, globalFogDensity);

        // Lighting
        glEnable(GL_LIGHTING);
        glEnable(GL_LIGHT0);

        float ambient[] = {0.18f, 0.12f, 0.08f, 1};
        if (lightningFlash > 0)
        {
            ambient[0] += lightningFlash * 0.3f;
            ambient[1] += lightningFlash * 0.3f;
            ambient[2] += lightningFlash * 0.35f;
        }
        glLightModelfv(GL_LIGHT_MODEL_AMBIENT, ambient);

        // Player headlamp
        float lPos[] = {player.pos.x, PLAYER_HEIGHT, player.pos.z, 1};
        float lDiff[] = {0.7f, 0.55f, 0.35f, 1};
        glLightfv(GL_LIGHT0, GL_POSITION, lPos);
        glLightfv(GL_LIGHT0, GL_DIFFUSE, lDiff);
        glLightf(GL_LIGHT0, GL_CONSTANT_ATTENUATION, 0.3f);
        glLightf(GL_LIGHT0, GL_LINEAR_ATTENUATION, 0.02f);
        glLightf(GL_LIGHT0, GL_QUADRATIC_ATTENUATION, 0.005f);

        // Torch lights (up to 7 nearest)
        struct TD
        {
            float d;
            int i;
        };
        std::vector<TD> tds;
        for (int i = 0; i < (int)torches.size(); i++)
        {
            float dx = torches[i].pos.x - player.pos.x, dz = torches[i].pos.z - player.pos.z;
            float d = dx * dx + dz * dz;
            if (d < 1200)
                tds.push_back({d, i});
        }
        std::sort(tds.begin(), tds.end(), [](const TD &a, const TD &b)
                  { return a.d < b.d; });

        int li = 1;
        for (int i = 0; i < (int)tds.size() && li <= 7; i++, li++)
        {
            Torch &t = torches[tds[i].i];
            glEnable(GL_LIGHT0 + li);
            float tp[] = {t.pos.x, t.pos.y, t.pos.z, 1};
            float fl = 0.8f + 0.2f * sinf(gameTime * 8 + t.flickerPhase);
            float td2[] = {0.9f * fl * t.intensity, 0.45f * fl * t.intensity, 0.1f * fl * t.intensity, 1};
            glLightfv(GL_LIGHT0 + li, GL_POSITION, tp);
            glLightfv(GL_LIGHT0 + li, GL_DIFFUSE, td2);
            glLightf(GL_LIGHT0 + li, GL_CONSTANT_ATTENUATION, 0.3f);
            glLightf(GL_LIGHT0 + li, GL_LINEAR_ATTENUATION, 0.05f);
            glLightf(GL_LIGHT0 + li, GL_QUADRATIC_ATTENUATION, 0.01f);
        }
        for (; li <= 7; li++)
            glDisable(GL_LIGHT0 + li);

        glEnable(GL_COLOR_MATERIAL);
        glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);

        drawMazeFloorCeiling();
        drawMazeWalls();
        drawTorches();
        drawSkulls();
        drawBloodSplatters();
        drawCobwebs();
        drawWallEyes();
        drawTraps();
        drawLockedDoors();
        glDisable(GL_LIGHTING);
        drawKeyItems();
        drawPotions();
        glEnable(GL_LIGHTING);
        drawEnemies();
        drawMummy();
        drawParticles();

        glDisable(GL_LIGHTING);
        glDisable(GL_COLOR_MATERIAL);
        glDisable(GL_FOG);
    }

    drawGun();
    drawHUD();

    glutSwapBuffers();
}

// ============================================================
// INPUT
// ============================================================
void keyboard(unsigned char key, int x, int y)
{
    if (key == 27)
    {
        if (gameState == OUTSIDE || gameState == INSIDE)
        {
            prevGameState = gameState;
            gameState = PAUSE;
            mouseCaptured = false;
            glutSetCursor(GLUT_CURSOR_INHERIT);
        }
        else if (gameState == PAUSE)
        {
            gameState = prevGameState;
            mouseCaptured = true;
            glutSetCursor(GLUT_CURSOR_NONE);
            glutWarpPointer(WINDOW_W / 2, WINDOW_H / 2);
            firstMouse = true;
        }
        return;
    }
    if (key == 13)
    {
        if (gameState == MENU || gameState == WIN || gameState == GAME_OVER)
        {
            // Reset
            player = Player();
            player.pos = Vec3(0, 0, 60);
            player.yaw = 180;
            generateMaze();
            setupEnemies();
            setupTorches();
            setupSkulls();
            setupBloodSplatters();
            setupCobwebs();
            setupWallEyes();
            setupTraps();
            setupLockedDoors();
            setupPotions();
            initParticles();
            gameState = OUTSIDE;
            mouseCaptured = true;
            glutSetCursor(GLUT_CURSOR_NONE);
            glutWarpPointer(WINDOW_W / 2, WINDOW_H / 2);
            firstMouse = true;
            enemySpawnTimer = 0;
            horrorEventTimer = 0;
            lightningFlash = 0;
            lightningTimer = 5.0f;
        }
        return;
    }
    if (key == 'r' || key == 'R')
    {
        if (!player.isReloading && player.ammo < MAX_AMMO)
        {
            player.isReloading = true;
            player.reloadStart = glutGet(GLUT_ELAPSED_TIME);
        }
    }
    player.keys[key] = true;
    int mods = glutGetModifiers();
    player.isRunning = (mods & GLUT_ACTIVE_SHIFT) != 0;
}

void keyboardUp(unsigned char key, int x, int y)
{
    player.keys[key] = false;
    int mods = glutGetModifiers();
    player.isRunning = (mods & GLUT_ACTIVE_SHIFT) != 0;
}

void specialKey(int key, int x, int y)
{
    int mods = glutGetModifiers();
    player.isRunning = (mods & GLUT_ACTIVE_SHIFT) != 0;
}

void specialKeyUp(int key, int x, int y)
{
    int mods = glutGetModifiers();
    player.isRunning = (mods & GLUT_ACTIVE_SHIFT) != 0;
}

void mouseClick(int button, int state, int x, int y)
{
    if (button == GLUT_LEFT_BUTTON && state == GLUT_DOWN)
    {
        if (gameState == OUTSIDE || gameState == INSIDE)
        {
            if (!mouseCaptured)
            {
                mouseCaptured = true;
                glutSetCursor(GLUT_CURSOR_NONE);
                glutWarpPointer(WINDOW_W / 2, WINDOW_H / 2);
                firstMouse = true;
                return;
            }
            fireGun();
        }
    }
}

void mouseMotion(int x, int y)
{
    if (!mouseCaptured)
        return;
    if (gameState != OUTSIDE && gameState != INSIDE)
        return;

    int cx = WINDOW_W / 2, cy = WINDOW_H / 2;
    if (x == cx && y == cy)
        return; // spurious warp event ignore

    if (firstMouse)
    {
        firstMouse = false;
        glutWarpPointer(cx, cy);
        return;
    }

    float dx = (float)(x - cx) * MOUSE_SENSITIVITY;
    float dy = (float)(y - cy) * MOUSE_SENSITIVITY;
    player.yaw += dx;
    player.pitch -= dy;
    if (player.pitch > 89)
        player.pitch = 89;
    if (player.pitch < -89)
        player.pitch = -89;
    if (player.yaw > 360)
        player.yaw -= 360;
    if (player.yaw < 0)
        player.yaw += 360;
    glutWarpPointer(cx, cy);
}

void passiveMotion(int x, int y) { mouseMotion(x, y); }

void timer(int v)
{
    glutPostRedisplay();
    glutTimerFunc(16, timer, 0);
}

void reshape(int w, int h) { glViewport(0, 0, w, h); }

// ============================================================
// MAIN
// ============================================================
int main(int argc, char **argv)
{
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH);
    glutInitWindowSize(WINDOW_W, WINDOW_H);
    glutCreateWindow("Pyramid Myth - Horror Edition");

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glShadeModel(GL_SMOOTH);
    glEnable(GL_NORMALIZE);

    srand((unsigned)time(NULL));

    generateMaze();
    setupEnemies();
    setupTorches();
    setupOutside();
    setupSkulls();
    setupBloodSplatters();
    setupCobwebs();
    setupWallEyes();
    setupTraps();
    setupLockedDoors();
    initParticles();

    player.pos = Vec3(0, 0, 60);
    player.yaw = 180;
    gameState = MENU;
    lastTime = glutGet(GLUT_ELAPSED_TIME);

    glutDisplayFunc(display);
    glutReshapeFunc(reshape);
    glutKeyboardFunc(keyboard);
    glutKeyboardUpFunc(keyboardUp);
    glutSpecialFunc(specialKey);
    glutSpecialUpFunc(specialKeyUp);
    glutMouseFunc(mouseClick);
    glutMotionFunc(mouseMotion);
    glutPassiveMotionFunc(passiveMotion);
    glutTimerFunc(16, timer, 0);

    glutMainLoop();
    return 0;
}
