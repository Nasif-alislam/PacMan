// ============================================================
//  PAC-MAN - Full Featured with 3 Levels, Power Pellets,
//  Ghost House, Death Animation, and More!
//
//  Build Linux/Mac:
//    g++ pacman.cpp -o pacman -lGL -lGLU -lglut -lm
//
//  Build Windows (MinGW):
//    g++ pacman.cpp -o pacman.exe -lfreeglut -lopengl32 -lglu32 -lm
//
//  Controls:
//    Arrow Keys = Move
//    P          = Pause / Resume
//    R          = Restart Game
//    ESC        = Quit
// ============================================================

#ifdef _WIN32
  #include <windows.h>
  #include <GL/glut.h>
#else
  #include <GL/glut.h>
#endif

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <vector>
#include <string>
#include <algorithm>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

// ─── Tile & Window ────────────────────────────────────────────
const int TILE  = 20;
const int COLS  = 28;
const int ROWS  = 31;
const int WIN_W = COLS * TILE;
const int WIN_H = ROWS * TILE + 60;

// ─── Three Levels ─────────────────────────────────────────────
const char* MAPS[3][ROWS] = {
// Level 1 - Classic
{
    "############################",
    "#............##............#",
    "#.####.#####.##.#####.####.#",
    "#o####.#####.##.#####.####o#",
    "#.####.#####.##.#####.####.#",
    "#..........................#",
    "#.####.##.########.##.####.#",
    "#.####.##.########.##.####.#",
    "#......##....##....##......#",
    "######.##### ## #####.######",
    "######.##### ## #####.######",
    "######.##          ##.######",
    "######.## ###--### ##.######",
    "######.## #      # ##.######",
    "      .   #      #   .      ",
    "######.## #      # ##.######",
    "######.## ######## ##.######",
    "######.##          ##.######",
    "######.## ######## ##.######",
    "######.## ######## ##.######",
    "#............##............#",
    "#.####.#####.##.#####.####.#",
    "#.####.#####.##.#####.####.#",
    "#o..##................##..o#",
    "###.##.##.########.##.##.###",
    "###.##.##.########.##.##.###",
    "#......##....##....##......#",
    "#.##########.##.##########.#",
    "#.##########.##.##########.#",
    "#..........................#",
    "############################"
},
// Level 2 - Open Center
{
    "############################",
    "#............##............#",
    "#.####.#####.##.#####.####.#",
    "#o..##.#####.##.#####.##..o#",
    "#.####.#####.##.#####.####.#",
    "#..........................#",
    "#.##.##.##.######.##.##.##.#",
    "#.##.##.##.######.##.##.##.#",
    "#......##....##....##......#",
    "######.##### ## #####.######",
    "######.##### ## #####.######",
    "######.##          ##.######",
    "######.## ###--### ##.######",
    "######.## #      # ##.######",
    "      .   #      #   .      ",
    "######.## #      # ##.######",
    "######.## ######## ##.######",
    "######.##          ##.######",
    "######.## ######## ##.######",
    "######.## ######## ##.######",
    "#............##............#",
    "#.##.##.#####.##.#####.##.##",
    "#.##.##.#####.##.#####.##.##",
    "#o..##................##..o#",
    "###....##.########.##....###",
    "###.##.##.########.##.##.###",
    "#......##....##....##......#",
    "#.##########.##.##########.#",
    "#.##########.##.##########.#",
    "#..........................#",
    "############################"
},
// Level 3 - Harder
{
    "############################",
    "#............##............#",
    "#.####.#####.##.#####.####.#",
    "#o####.#####.##.#####.####o#",
    "#.####.#####.##.#####.####.#",
    "#..........................#",
    "#.######.##.####.##.######.#",
    "#.######.##.####.##.######.#",
    "#........##....##.........#",
    "######.##### ## #####.######",
    "######.##### ## #####.######",
    "######.##          ##.######",
    "######.## ###--### ##.######",
    "######.## #      # ##.######",
    "      .   #      #   .      ",
    "######.## #      # ##.######",
    "######.## ######## ##.######",
    "######.##          ##.######",
    "######.## ######## ##.######",
    "######.## ######## ##.######",
    "#............##............#",
    "#.####.#####.##.#####.####.#",
    "#.####.#####.##.#####.####.#",
    "#o..##................##..o#",
    "###.##.##.########.##.##.###",
    "###.##.##.########.##.##.###",
    "#......####..##..####......#",
    "#.########.#.##.#.########.#",
    "#.########.#.##.#.########.#",
    "#..........................#",
    "############################"
}
};

// ─── Game State ───────────────────────────────────────────────
enum GameState { PLAYING, WIN, GAMEOVER, PAUSED, LEVEL_CLEAR, DEATH_ANIM };
GameState gameState = PLAYING;

int score      = 0;
int lives      = 3;
int currentLevel = 0; // 0,1,2

// ─── Pellets ──────────────────────────────────────────────────
struct Pellet {
    int c, r;
    bool isPower;
    bool active;
};
std::vector<Pellet> pellets;

// ─── Power Mode ───────────────────────────────────────────────
int powerTimer   = 0;
const int POWER_DURATION = 300; // frames (~5 sec at 60fps)

// ─── Death Animation ──────────────────────────────────────────
float deathAngle  = 0.0f; // shrinking mouth open angle
int   deathTimer  = 0;
const int DEATH_DURATION = 90;

// ─── Level Clear Anim ─────────────────────────────────────────
int levelClearTimer = 0;
bool mapFlash = false;

// ─── Map Utility ──────────────────────────────────────────────
const char* curMap(int r) { return MAPS[currentLevel][r]; }

bool isWall(int c, int r, bool isGhost) {
    if (c < 0 || c >= COLS) return false;
    if (r < 0 || r >= ROWS) return true;
    char cell = curMap(r)[c];
    if (cell == '#') return true;
    if (cell == '-' && !isGhost) return true;
    return false;
}

// ─── Ghost AI Modes ───────────────────────────────────────────
enum GhostMode { GHOST_HOUSE, EXITING, SCATTER, CHASE, FRIGHTENED };

struct Ghost {
    float x, y;
    float startX, startY;
    float dx, dy;
    float speed;
    int   colorID;
    GhostMode mode;
    int   houseTimer;     // countdown before exiting
    bool  eaten;          // flash/eaten state
    int   frightenedFlash;

    void init(int startC, int startR, int cid, int houseDelay) {
        startX = startC * TILE;
        startY = startR * TILE;
        x = startX; y = startY;
        dx = 0; dy = 0;
        speed = 2.0f;
        colorID = cid;
        mode = (houseDelay == 0) ? SCATTER : GHOST_HOUSE;
        houseTimer = houseDelay;
        eaten = false;
        frightenedFlash = 0;
    }

    void reset() {
        x = startX; y = startY;
        dx = 0; dy = 0;
        mode = (houseTimer > 0) ? GHOST_HOUSE : SCATTER;
        eaten = false;
    }

    void chooseNewDirection(float targetX, float targetY) {
        int c = (int)(x / TILE);
        int r = (int)(y / TILE);

        int dirs[4][2] = {{0,-1},{0,1},{-1,0},{1,0}};
        float bestDist = 1e9f;
        int bestDx = 0, bestDy = 0;
        bool found = false;

        // frightened: random
        if (mode == FRIGHTENED) {
            std::vector<std::pair<int,int>> valid;
            for (int i = 0; i < 4; i++) {
                int nx = dirs[i][0], ny = dirs[i][1];
                if (nx == -(int)dx && ny == -(int)dy && (dx!=0||dy!=0)) continue;
                if (!isWall(c+nx, r+ny, true)) valid.push_back({nx,ny});
            }
            if (!valid.empty()) {
                auto pick = valid[rand()%valid.size()];
                dx = pick.first; dy = pick.second;
            }
            return;
        }

        for (int i = 0; i < 4; i++) {
            int nx = dirs[i][0], ny = dirs[i][1];
            // no reversing
            if (nx == -(int)dx && ny == -(int)dy && (dx!=0||dy!=0)) continue;
            if (!isWall(c+nx, r+ny, true)) {
                float ddx = (c+nx)*TILE - targetX;
                float ddy = (r+ny)*TILE - targetY;
                float dist = ddx*ddx + ddy*ddy;
                if (!found || dist < bestDist) {
                    bestDist = dist;
                    bestDx = nx; bestDy = ny;
                    found = true;
                }
            }
        }
        if (found) { dx = bestDx; dy = bestDy; }
    }

    void update(float pacX, float pacY, float pacDx, float pacDy) {
        // House logic
        if (mode == GHOST_HOUSE) {
            houseTimer--;
            if (houseTimer <= 0) mode = EXITING;
            // Bounce inside house
            y += dy * speed;
            if (y <= 12*TILE) { y = 12*TILE; dy = 1; }
            if (y >= 15*TILE) { y = 15*TILE; dy = -1; }
            if (dy == 0) dy = -1;
            return;
        }

        if (mode == EXITING) {
            // Move toward exit tile (col 13-14, row 11)
            float exitX = 13.5f * TILE;
            float exitY = 11.0f * TILE;
            if (fabs(x - exitX) < speed) x = exitX;
            else x += (x < exitX ? speed : -speed);
            if (fabs(y - exitY) < speed+1) { y = exitY; mode = SCATTER; dx = -1; dy = 0; return; }
            y -= speed;
            return;
        }

        // Tile-aligned turning
        int ix = (int)x, iy = (int)y;
        if (ix % TILE == 0 && iy % TILE == 0) {
            // Scatter targets (corners)
            float tx=0, ty=0;
            if (mode == SCATTER) {
                if (colorID==1) { tx=25*TILE; ty=0; }
                else if (colorID==2) { tx=2*TILE; ty=0; }
                else if (colorID==3) { tx=27*TILE; ty=29*TILE; }
                else { tx=0; ty=29*TILE; }
            } else {
                // Chase: different personalities
                if (colorID==1) { tx=pacX; ty=pacY; }
                else if (colorID==2) { tx=pacX+4*pacDx*TILE; ty=pacY+4*pacDy*TILE; }
                else if (colorID==3) { tx=pacX; ty=pacY; } // simplified
                else { tx=pacX; ty=pacY; }
            }
            chooseNewDirection(tx, ty);
        }

        x += dx * speed;
        y += dy * speed;

        // Tunnel wrap
        if (x < -TILE) x += COLS*TILE;
        if (x >= COLS*TILE) x -= COLS*TILE;
    }
};

// ─── Pac-Man ──────────────────────────────────────────────────
struct Pacman {
    float x, y;
    float startX, startY;
    float dx, dy;
    float nextDx, nextDy;
    float speed;
    float mouthAngle; // 0..1
    float mouthDir;

    void init(int startC, int startR) {
        startX = startC*TILE; startY = startR*TILE;
        x=startX; y=startY;
        dx=0; dy=0; nextDx=0; nextDy=0;
        speed = 2.0f;
        mouthAngle = 0.5f; mouthDir = 0.05f;
    }

    void reset() {
        x=startX; y=startY;
        dx=0; dy=0; nextDx=0; nextDy=0;
    }

    void update() {
        mouthAngle += mouthDir;
        if (mouthAngle > 1.0f || mouthAngle < 0.0f) mouthDir = -mouthDir;

        int ix=(int)x, iy=(int)y;
        if (ix%TILE==0 && iy%TILE==0) {
            int c=ix/TILE, r=iy/TILE;
            if ((nextDx!=0||nextDy!=0) && !isWall(c+(int)nextDx, r+(int)nextDy, false)) {
                dx=nextDx; dy=nextDy;
            }
            if (dx!=0||dy!=0) {
                if (isWall(c+(int)dx, r+(int)dy, false)) { dx=0; dy=0; }
            }
        }

        x += dx*speed;
        y += dy*speed;

        if (x < -TILE) x += COLS*TILE;
        if (x >= COLS*TILE) x -= COLS*TILE;
    }
} pacman;

Ghost ghosts[4];

// ─── Scatter/Chase cycle ──────────────────────────────────────
int scatterChaseTimer = 0;
bool inScatter = true;
// pattern: scatter 7s, chase 20s, scatter 7s, chase 20s...
const int SCATTER_TIME = 420;
const int CHASE_TIME   = 1200;

// ─── Init ─────────────────────────────────────────────────────
void initLevel() {
    gameState = PLAYING;
    powerTimer = 0;
    scatterChaseTimer = 0;
    inScatter = true;
    levelClearTimer = 0;
    deathTimer = 0;

    pellets.clear();
    for (int r=0; r<ROWS; r++)
        for (int c=0; c<COLS; c++) {
            char ch = MAPS[currentLevel][r][c];
            if (ch=='.') pellets.push_back({c,r,false,true});
            if (ch=='o') pellets.push_back({c,r,true,true});
        }

    pacman.init(13, 23);

    // Red ghost starts outside immediately
    ghosts[0].init(13, 11, 1, 0);       // Red - outside immediately
    ghosts[1].init(13, 14, 2, 180);     // Pink - exits after 3s
    ghosts[2].init(11, 14, 3, 360);     // Cyan - exits after 6s
    ghosts[3].init(15, 14, 4, 540);     // Orange - exits after 9s
}

void initGame() {
    score = 0;
    lives = 3;
    currentLevel = 0;
    initLevel();
}

void resetAfterDeath() {
    pacman.reset();
    for (int i=0; i<4; i++) ghosts[i].reset();
    powerTimer = 0;
    deathTimer = 0;
    gameState = PLAYING;
}

// ─── Drawing Helpers ──────────────────────────────────────────
void setCol(float r,float g,float b) { glColor3f(r,g,b); }
void setCol4(float r,float g,float b,float a) { glColor4f(r,g,b,a); }

void fillCircle(float cx,float cy,float rad,float sa=0,float ea=2*M_PI,int segs=32) {
    glBegin(GL_TRIANGLE_FAN);
    glVertex2f(cx,cy);
    for (int i=0;i<=segs;i++) {
        float a=sa+(ea-sa)*i/segs;
        glVertex2f(cx+rad*cos(a), cy+rad*sin(a));
    }
    glEnd();
}

void fillRect(float x,float y,float w,float h) {
    glBegin(GL_QUADS);
    glVertex2f(x,y); glVertex2f(x+w,y);
    glVertex2f(x+w,y+h); glVertex2f(x,y+h);
    glEnd();
}

void drawRoundedWall(float x,float y,float w,float h,float r2) {
    // Simple: just draw the quad slightly inset with rounded corners
    glBegin(GL_QUADS);
    glVertex2f(x+r2,y); glVertex2f(x+w-r2,y);
    glVertex2f(x+w-r2,y+h); glVertex2f(x+r2,y+h);
    glEnd();
    glBegin(GL_QUADS);
    glVertex2f(x,y+r2); glVertex2f(x+w,y+r2);
    glVertex2f(x+w,y+h-r2); glVertex2f(x,y+h-r2);
    glEnd();
    fillCircle(x+r2,y+r2,r2);
    fillCircle(x+w-r2,y+r2,r2);
    fillCircle(x+r2,y+h-r2,r2);
    fillCircle(x+w-r2,y+h-r2,r2);
}

// ─── Map Drawing ──────────────────────────────────────────────
void drawMap() {
    // Level colors
    float wallR,wallG,wallB;
    if (currentLevel==0) { wallR=0.1f; wallG=0.2f; wallB=0.9f; }
    else if (currentLevel==1) { wallR=0.8f; wallG=0.2f; wallB=0.1f; }
    else { wallR=0.1f; wallG=0.7f; wallB=0.4f; }

    // Flash on level clear
    if (gameState==LEVEL_CLEAR && mapFlash) { wallR=1; wallG=1; wallB=1; }

    for (int r=0;r<ROWS;r++) {
        for (int c=0;c<COLS;c++) {
            char ch = MAPS[currentLevel][r][c];
            if (ch=='#') {
                setCol(wallR,wallG,wallB);
                float px=c*TILE+1, py=r*TILE+1, ps=TILE-2;
                drawRoundedWall(px,py,ps,ps,3);

                // Neon border glow effect
                setCol(wallR*0.5f+0.3f, wallG*0.5f+0.3f, wallB*0.5f+0.5f);
                glLineWidth(1.0f);
                glBegin(GL_LINE_LOOP);
                glVertex2f(px,py); glVertex2f(px+ps,py);
                glVertex2f(px+ps,py+ps); glVertex2f(px,py+ps);
                glEnd();
            } else if (ch=='-') {
                setCol(1.0f,0.6f,0.8f);
                fillRect(c*TILE, r*TILE+8, TILE, 4);
            }
        }
    }

    // Tunnel indicators
    setCol(0.5f,0.5f,0.5f);
    glBegin(GL_LINES);
    glVertex2f(0,14.5f*TILE); glVertex2f(4*TILE,14.5f*TILE);
    glVertex2f(WIN_W,14.5f*TILE); glVertex2f(WIN_W-4*TILE,14.5f*TILE);
    glEnd();
}

// ─── Pellet Drawing ───────────────────────────────────────────
void drawPellets() {
    for (const auto& p : pellets) {
        if (!p.active) continue;
        float cx = p.c*TILE + TILE/2.0f;
        float cy = p.r*TILE + TILE/2.0f;
        if (p.isPower) {
            // Pulsing power pellet
            float pulse = 0.7f + 0.3f*sin((float)glutGet(GLUT_ELAPSED_TIME)*0.01f);
            setCol(1.0f,0.9f,0.0f);
            fillCircle(cx, cy, 7.0f*pulse);
            setCol(1.0f,1.0f,0.6f);
            fillCircle(cx, cy, 4.0f*pulse);
        } else {
            setCol(1.0f,0.9f,0.7f);
            fillCircle(cx, cy, 2.5f);
        }
    }
}

// ─── Ghost Drawing ────────────────────────────────────────────
void drawGhost(float cx, float cy, int colorID, GhostMode mode, int flash) {
    float r2,g2,b2;
    if (mode==FRIGHTENED) {
        // Blue with flashing
        bool showWhite = (flash>0 && (flash/8)%2==0);
        if (showWhite) { r2=1;g2=1;b2=1; }
        else { r2=0.1f;g2=0.1f;b2=0.9f; }
    } else {
        switch(colorID) {
            case 1: r2=1;g2=0;b2=0; break;
            case 2: r2=1;g2=0.7f;b2=0.8f; break;
            case 3: r2=0;g2=1;b2=1; break;
            default:r2=1;g2=0.6f;b2=0; break;
        }
    }

    setCol(r2,g2,b2);

    // Body (half circle top + wavy bottom)
    glBegin(GL_POLYGON);
    int segs=20;
    for (int i=0;i<=segs;i++) {
        float a=i*M_PI/segs;
        glVertex2f(cx+9.0f*cos(a), cy-2.0f-9.0f*sin(a));
    }
    // Wavy bottom
    for (int i=0;i<=6;i++) {
        float t=(float)i/6.0f;
        float wx=cx-9+18*t;
        float wy=cy+9.0f - 5.0f*sin(t*M_PI*3);
        glVertex2f(wx,wy);
    }
    glEnd();

    if (mode!=FRIGHTENED) {
        // Eyes
        setCol(1,1,1);
        fillCircle(cx-3.5f, cy-4.0f, 3.0f);
        fillCircle(cx+3.5f, cy-4.0f, 3.0f);
        setCol(0,0.4f,1);
        fillCircle(cx-3.5f, cy-4.5f, 1.5f);
        fillCircle(cx+3.5f, cy-4.5f, 1.5f);
    } else {
        // Scared eyes
        setCol(1,0.5f,0);
        glLineWidth(2);
        glBegin(GL_LINES);
        glVertex2f(cx-5,cy-5); glVertex2f(cx-3,cy-3);
        glVertex2f(cx-3,cy-5); glVertex2f(cx-5,cy-3);
        glVertex2f(cx+3,cy-5); glVertex2f(cx+5,cy-3);
        glVertex2f(cx+5,cy-5); glVertex2f(cx+3,cy-3);
        glEnd();
        glLineWidth(1);
        // Scared mouth
        glBegin(GL_LINE_STRIP);
        for (int i=0;i<=6;i++) {
            float t=(float)i/6;
            glVertex2f(cx-5+10*t, cy+2+2*((i%2)*2-1));
        }
        glEnd();
    }
}

// ─── Pac-Man Drawing ──────────────────────────────────────────
void drawPacman(float cx,float cy,float fdx,float fdy,float openFrac,float deathFrac=1.0f) {
    // openFrac: 0=closed, 1=fully open (full circle=no mouth)
    setCol(1,1,0);
    float baseAngle=0;
    if      (fdx>0)  baseAngle=0;
    else if (fdy<0)  baseAngle=M_PI/2;
    else if (fdx<0)  baseAngle=M_PI;
    else if (fdy>0)  baseAngle=-M_PI/2;

    float mouthOpen = openFrac * 0.6f;
    float startA = baseAngle + mouthOpen;
    float endA   = baseAngle + 2*M_PI - mouthOpen;

    // Death: shrink the arc from both sides
    if (deathFrac < 1.0f) {
        float collapse = (1.0f-deathFrac);
        startA = baseAngle + mouthOpen + collapse * (M_PI - mouthOpen);
        endA   = baseAngle + 2*M_PI - mouthOpen - collapse*(M_PI - mouthOpen);
        if (startA >= endA) return;
    }

    fillCircle(cx, cy, 9.0f, startA, endA);

    // Eye
    if (deathFrac==1.0f) {
        setCol(0,0,0);
        float eyeAngle = baseAngle + M_PI/2;
        fillCircle(cx+5*cos(eyeAngle), cy-5*sin(eyeAngle), 1.5f);
    }
}

void drawEntities() {
    // Draw ghosts
    for (int i=0;i<4;i++) {
        if (ghosts[i].mode==GHOST_HOUSE || ghosts[i].mode==EXITING || true) {
            float cx=ghosts[i].x+TILE/2.0f;
            float cy=ghosts[i].y+TILE/2.0f;
            drawGhost(cx,cy,ghosts[i].colorID, ghosts[i].mode, ghosts[i].frightenedFlash);
            // Tunnel mirror
            if (ghosts[i].x < 0) drawGhost(cx+WIN_W,cy,ghosts[i].colorID,ghosts[i].mode,ghosts[i].frightenedFlash);
            if (ghosts[i].x > WIN_W-TILE) drawGhost(cx-WIN_W,cy,ghosts[i].colorID,ghosts[i].mode,ghosts[i].frightenedFlash);
        }
    }

    // Draw pacman
    float pcx=pacman.x+TILE/2.0f;
    float pcy=pacman.y+TILE/2.0f;

    if (gameState==DEATH_ANIM) {
        float frac = 1.0f - (float)deathTimer/DEATH_DURATION;
        drawPacman(pcx, pcy, pacman.dx, pacman.dy, 1.0f, frac);
    } else {
        drawPacman(pcx, pcy, pacman.dx, pacman.dy, pacman.mouthAngle);
        if (pacman.x<0) drawPacman(pcx+WIN_W, pcy, pacman.dx, pacman.dy, pacman.mouthAngle);
        if (pacman.x>WIN_W-TILE) drawPacman(pcx-WIN_W, pcy, pacman.dx, pacman.dy, pacman.mouthAngle);
    }
}

// ─── HUD & UI ────────────────────────────────────────────────
void drawText(int x, int y, const char* str, void* font=GLUT_BITMAP_HELVETICA_18) {
    glRasterPos2i(x,y);
    while(*str) { glutBitmapCharacter(font,*str); str++; }
}

void drawHUD() {
    // ── HUD background (dark panel at bottom) ──
    setCol(0.04f,0.04f,0.08f);
    fillRect(0, WIN_H-60, WIN_W, 60);

    // Thin separator line at top of HUD
    setCol(0.25f,0.25f,0.6f);
    glLineWidth(2);
    glBegin(GL_LINES);
    glVertex2f(0, WIN_H-60); glVertex2f(WIN_W, WIN_H-60);
    glEnd();
    glLineWidth(1);

    // ── LEFT SIDE: SCORE ──
    char buf[64];
    setCol(0.5f,0.5f,0.5f);
    drawText(12, WIN_H-42, "SCORE", GLUT_BITMAP_HELVETICA_12);
    sprintf(buf,"%d", score);
    setCol(1,1,0);
    drawText(12, WIN_H-18, buf, GLUT_BITMAP_HELVETICA_18);

    // ── CENTER-LEFT: Lives label + Pac-Man icons ──
    int livesStartX = 100;
    setCol(0.5f,0.5f,0.5f);
    drawText(livesStartX, WIN_H-42, "LIVES", GLUT_BITMAP_HELVETICA_12);
    for (int i=0;i<lives;i++) {
        float lx = livesStartX + i*24, ly = WIN_H-20;
        setCol(1,1,0);
        // Mini Pac-Man icon (pie slice facing right)
        fillCircle(lx, ly, 8, 0.4f, 2*M_PI-0.4f);
    }

    // ── CENTER: Power bar (if active) ──
    if (powerTimer>0) {
        float frac=(float)powerTimer/POWER_DURATION;
        int barX = WIN_W/2 - 60, barY = WIN_H-52;
        setCol(0.5f,0.5f,0.5f);
        drawText(barX, barY+10, "POWER", GLUT_BITMAP_HELVETICA_12);
        setCol(0.15f,0.15f,0.4f);
        fillRect(barX, barY+14, 120, 8);
        // Flashing near end
        bool flashOn = (powerTimer>60) || ((powerTimer/6)%2==0);
        if (flashOn) {
            setCol(0.3f,0.5f,1.0f);
            fillRect(barX, barY+14, 120*frac, 8);
        }
    }

    // ── RIGHT SIDE: Level display ──
    // Level label
    setCol(0.5f,0.5f,0.5f);
    drawText(WIN_W-115, WIN_H-42, "LEVEL", GLUT_BITMAP_HELVETICA_12);

    // Level number text (big)
    char lvlbuf[16];
    sprintf(lvlbuf, "%d / 3", currentLevel+1);
    setCol(0.3f,1.0f,0.8f);
    drawText(WIN_W-110, WIN_H-18, lvlbuf, GLUT_BITMAP_HELVETICA_18);

    // Level dots indicator
    for (int i=0;i<3;i++) {
        float dotX = WIN_W-45 + i*14;
        float dotY = WIN_H-10;
        if (i < currentLevel)      setCol(0.3f,1.0f,0.8f);   // completed
        else if (i == currentLevel) setCol(1.0f,1.0f,0.2f);  // current
        else                        setCol(0.25f,0.25f,0.25f); // upcoming
        fillCircle(dotX, dotY, 4);
    }

    // ── Pause / Resume buttons (right side, vertically centered) ──
    // Pause button
    setCol(0.15f,0.15f,0.5f);
    fillRect(WIN_W-178, WIN_H-55, 78, 24);
    setCol(0.3f,0.3f,1.0f);
    glLineWidth(1);
    glBegin(GL_LINE_LOOP);
    glVertex2f(WIN_W-178,WIN_H-55); glVertex2f(WIN_W-100,WIN_H-55);
    glVertex2f(WIN_W-100,WIN_H-31); glVertex2f(WIN_W-178,WIN_H-31);
    glEnd();
    setCol(0.8f,0.8f,1.0f);
    drawText(WIN_W-166, WIN_H-39, "II PAUSE", GLUT_BITMAP_HELVETICA_12);

    // Resume button
    setCol(0.1f,0.4f,0.15f);
    fillRect(WIN_W-92, WIN_H-55, 88, 24);
    setCol(0.2f,0.8f,0.3f);
    glBegin(GL_LINE_LOOP);
    glVertex2f(WIN_W-92,WIN_H-55); glVertex2f(WIN_W-4,WIN_H-55);
    glVertex2f(WIN_W-4,WIN_H-31); glVertex2f(WIN_W-92,WIN_H-31);
    glEnd();
    setCol(0.6f,1.0f,0.65f);
    drawText(WIN_W-84, WIN_H-39, "> RESUME", GLUT_BITMAP_HELVETICA_12);
}

// ─── Draw a fancy bordered box ────────────────────────────────
void drawFancyBox(float x,float y,float w,float h,
                  float br,float bg,float bb,       // border color
                  float fr,float fg,float fb) {     // fill color
    // Shadow
    setCol(0,0,0);
    fillRect(x+6, y+6, w, h);
    // Fill
    setCol(fr,fg,fb);
    fillRect(x,y,w,h);
    // Border (double line effect)
    glLineWidth(3);
    setCol(br,bg,bb);
    glBegin(GL_LINE_LOOP);
    glVertex2f(x,y); glVertex2f(x+w,y);
    glVertex2f(x+w,y+h); glVertex2f(x,y+h);
    glEnd();
    glLineWidth(1);
    setCol(br*0.5f+0.1f,bg*0.5f+0.1f,bb*0.5f+0.1f);
    glBegin(GL_LINE_LOOP);
    glVertex2f(x+4,y+4); glVertex2f(x+w-4,y+4);
    glVertex2f(x+w-4,y+h-4); glVertex2f(x+4,y+h-4);
    glEnd();
}

// ─── Pause Overlay ────────────────────────────────────────────
void drawPauseOverlay() {
    float bx=WIN_W/2-130, by=WIN_H/2-80, bw=260, bh=160;
    drawFancyBox(bx,by,bw,bh, 0.3f,0.3f,1.0f, 0.04f,0.04f,0.15f);

    // "|| PAUSED" title
    setCol(1,1,0.2f);
    drawText(WIN_W/2-48, by+36, "|| PAUSED", GLUT_BITMAP_HELVETICA_18);

    // Divider line
    setCol(0.3f,0.3f,0.6f);
    glLineWidth(1);
    glBegin(GL_LINES);
    glVertex2f(bx+20, by+50); glVertex2f(bx+bw-20, by+50);
    glEnd();

    // Tips
    setCol(0.7f,0.7f,0.9f);
    drawText(WIN_W/2-95, by+72, "Arrow Keys  :  Move", GLUT_BITMAP_HELVETICA_12);
    drawText(WIN_W/2-95, by+90, "P Key       :  Pause / Resume", GLUT_BITMAP_HELVETICA_12);
    drawText(WIN_W/2-95, by+108,"R Key       :  Restart Game", GLUT_BITMAP_HELVETICA_12);

    // Resume hint at bottom
    setCol(0.3f,1.0f,0.5f);
    drawText(WIN_W/2-80, by+138, "Press P to Continue...", GLUT_BITMAP_HELVETICA_12);
}

// ─── Generic Message Overlay ─────────────────────────────────
void drawMessageOverlay(const char* title, const char* sub,
                         float br,float bg,float bb) {
    float bx=WIN_W/2-130, by=WIN_H/2-60, bw=260, bh=110;
    drawFancyBox(bx,by,bw,bh, br,bg,bb, 0.04f,0.03f,0.06f);
    setCol(br,bg,bb);
    // Center title
    drawText(WIN_W/2-70, by+38, title, GLUT_BITMAP_HELVETICA_18);
    // Divider
    setCol(br*0.4f,bg*0.4f,bb*0.4f);
    glBegin(GL_LINES);
    glVertex2f(bx+20,by+50); glVertex2f(bx+bw-20,by+50);
    glEnd();
    setCol(0.7f,0.7f,0.7f);
    drawText(WIN_W/2-85, by+80, sub, GLUT_BITMAP_HELVETICA_12);
}

// ─── Display ──────────────────────────────────────────────────
void display() {
    glClear(GL_COLOR_BUFFER_BIT);

    drawMap();
    drawPellets();
    drawEntities();
    drawHUD();

    if (gameState==WIN) {
        drawMessageOverlay("YOU WIN ! ! !", "Press 'R' to Restart", 0.2f,1,0.3f);
    } else if (gameState==GAMEOVER) {
        drawMessageOverlay("GAME  OVER", "Press 'R' to Restart", 1,0.15f,0.15f);
    } else if (gameState==PAUSED) {
        drawPauseOverlay();
    } else if (gameState==LEVEL_CLEAR) {
        char msg[32]; sprintf(msg,"Level %d Clear!", currentLevel+1);
        drawMessageOverlay(msg, "Get ready for next level...", 0.3f,1,0.8f);
    }

    glutSwapBuffers();
}

// ─── Update ──────────────────────────────────────────────────
void update(int) {
    glutTimerFunc(16, update, 0);

    if (gameState==PAUSED || gameState==WIN || gameState==GAMEOVER) {
        glutPostRedisplay(); return;
    }

    if (gameState==DEATH_ANIM) {
        deathTimer++;
        if (deathTimer>=DEATH_DURATION) {
            lives--;
            if (lives<=0) gameState=GAMEOVER;
            else resetAfterDeath();
        }
        glutPostRedisplay(); return;
    }

    if (gameState==LEVEL_CLEAR) {
        levelClearTimer++;
        mapFlash = (levelClearTimer/15)%2==0;
        if (levelClearTimer>120) {
            currentLevel++;
            if (currentLevel>=3) { gameState=WIN; return; }
            initLevel();
        }
        glutPostRedisplay(); return;
    }

    // Scatter/Chase cycle
    scatterChaseTimer++;
    int cycleLen = inScatter ? SCATTER_TIME : CHASE_TIME;
    if (scatterChaseTimer >= cycleLen) {
        scatterChaseTimer = 0;
        inScatter = !inScatter;
        for (int i=0;i<4;i++) {
            if (ghosts[i].mode==SCATTER||ghosts[i].mode==CHASE)
                ghosts[i].mode = inScatter?SCATTER:CHASE;
        }
    }

    // Power timer
    if (powerTimer>0) {
        powerTimer--;
        for (int i=0;i<4;i++) {
            if (ghosts[i].mode==FRIGHTENED) {
                ghosts[i].frightenedFlash--;
                if (ghosts[i].frightenedFlash<0) ghosts[i].frightenedFlash=0;
            }
        }
        if (powerTimer==0) {
            for (int i=0;i<4;i++)
                if (ghosts[i].mode==FRIGHTENED)
                    ghosts[i].mode = inScatter?SCATTER:CHASE;
        }
    }

    // Update pacman
    pacman.update();

    // Update ghosts
    for (int i=0;i<4;i++) {
        ghosts[i].update(pacman.x, pacman.y, pacman.dx, pacman.dy);
    }

    // Pellet collision
    float pcx=pacman.x+TILE/2.0f;
    float pcy=pacman.y+TILE/2.0f;
    bool allEaten=true;

    for (auto& p : pellets) {
        if (!p.active) continue;
        allEaten=false;
        float px=p.c*TILE+TILE/2.0f;
        float py=p.r*TILE+TILE/2.0f;
        if (fabs(pcx-px)<10 && fabs(pcy-py)<10) {
            p.active=false;
            if (p.isPower) {
                score+=50;
                powerTimer=POWER_DURATION;
                for (int i=0;i<4;i++) {
                    if (ghosts[i].mode!=GHOST_HOUSE && ghosts[i].mode!=EXITING) {
                        ghosts[i].mode=FRIGHTENED;
                        ghosts[i].frightenedFlash=POWER_DURATION;
                        // Reverse direction
                        ghosts[i].dx=-ghosts[i].dx;
                        ghosts[i].dy=-ghosts[i].dy;
                    }
                }
            } else {
                score+=10;
            }
        }
    }

    if (allEaten) {
        gameState=LEVEL_CLEAR;
        levelClearTimer=0;
        glutPostRedisplay(); return;
    }

    // Ghost collision
    int ghostEatScore=200;
    for (int i=0;i<4;i++) {
        float gcx=ghosts[i].x+TILE/2.0f;
        float gcy=ghosts[i].y+TILE/2.0f;
        if (fabs(pcx-gcx)<12 && fabs(pcy-gcy)<12) {
            if (ghosts[i].mode==FRIGHTENED) {
                // Eat ghost
                score+=ghostEatScore;
                ghostEatScore*=2;
                ghosts[i].mode=EXITING;
                ghosts[i].x=13*TILE; ghosts[i].y=14*TILE;
                ghosts[i].dx=0; ghosts[i].dy=-1;
            } else if (ghosts[i].mode!=GHOST_HOUSE && ghosts[i].mode!=EXITING) {
                // Pac-man dies
                gameState=DEATH_ANIM;
                deathTimer=0;
                break;
            }
        }
    }

    glutPostRedisplay();
}

// ─── Input ────────────────────────────────────────────────────
void keySpecial(int key, int, int) {
    if (gameState!=PLAYING) return;
    if (key==GLUT_KEY_UP)    { pacman.nextDx=0; pacman.nextDy=-1; }
    if (key==GLUT_KEY_DOWN)  { pacman.nextDx=0; pacman.nextDy=1; }
    if (key==GLUT_KEY_LEFT)  { pacman.nextDx=-1;pacman.nextDy=0; }
    if (key==GLUT_KEY_RIGHT) { pacman.nextDx=1; pacman.nextDy=0; }
}

void keyboard(unsigned char key,int,int) {
    if (key==27) exit(0);
    if (key=='p'||key=='P') {
        if (gameState==PLAYING) gameState=PAUSED;
        else if (gameState==PAUSED) gameState=PLAYING;
    }
    if ((key=='r'||key=='R') && gameState!=PLAYING && gameState!=DEATH_ANIM && gameState!=LEVEL_CLEAR)
        initGame();
}

void mouse(int btn, int state, int x, int y) {
    if (btn==GLUT_LEFT_BUTTON && state==GLUT_DOWN) {
        // Pause button: x: WIN_W-178 to WIN_W-100, y: WIN_H-55 to WIN_H-31
        if (x>=WIN_W-178&&x<=WIN_W-100&&y>=WIN_H-55&&y<=WIN_H-31)
            if (gameState==PLAYING) gameState=PAUSED;
        // Resume button: x: WIN_W-92 to WIN_W-4, y: WIN_H-55 to WIN_H-31
        if (x>=WIN_W-92&&x<=WIN_W-4&&y>=WIN_H-55&&y<=WIN_H-31)
            if (gameState==PAUSED) gameState=PLAYING;
    }
}

// ─── Main ─────────────────────────────────────────────────────
int main(int argc,char** argv) {
    srand((unsigned)time(0));
    glutInit(&argc,argv);
    glutInitDisplayMode(GLUT_DOUBLE|GLUT_RGB);
    glutInitWindowSize(WIN_W,WIN_H);
    glutCreateWindow("PAC-MAN | 3 Levels | Full Featured");

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluOrtho2D(0,WIN_W,WIN_H,0);
    glMatrixMode(GL_MODELVIEW);
    glClearColor(0,0,0,1);

    initGame();

    glutDisplayFunc(display);
    glutSpecialFunc(keySpecial);
    glutKeyboardFunc(keyboard);
    glutMouseFunc(mouse);
    glutTimerFunc(16,update,0);
    glutMainLoop();
    return 0;
}