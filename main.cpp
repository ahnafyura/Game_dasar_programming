#define _WIN32_WINNT 0x0501
#include <windows.h>
#include <winuser.h>
#include <graphics.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <math.h>
#include <vector>
#include <algorithm>
#include <string>
#include "SpriteLoader.h"

#pragma comment(lib, "winmm.lib")
#pragma comment(lib, "User32.lib")

int layarW;
int layarH;
int bufferVisual = 0;
int bufferAktif = 1;
int score = 0;

SpriteLoader siLoader;

const float GRAVITASI = 0.9f;
const float PLAYER_SPEED_JALAN = 20.0f;
const float PLAYER_SPEED_LARI = 40.0f;
const float PLAYER_SPEED_LOMPAT = -15.0f;
const float WAKTU_AKSELERASI_LARI = 0.3f;
const float JEDA_COMBO = 0.5f;
const float ATK_DELAY_BUFF   = 0.0008f;
const float ATK_DELAY_NORMAL = 0.03f;
const float DURASI_IMMUNE = 3.0f;
const float DURASI_SPEED  = 5.0f;

enum StatusGame {
    LAGI_DI_MENU,
    LAGI_DI_MAP_LEVEL,
    LAGI_MAEN,
    LAGI_STORY,
    LAGI_CREDIT,
    LAGI_VICTORY
};

enum SerigalaState {
    S_IDLE,
    S_CHASE,
    S_ATTACK,
    S_HURT,
    S_DEAD,
    S_SPAWNING
};

enum ItemType {
    ITEM_HEALTH,
    ITEM_DEFENCE,
    ITEM_ATK_SPEED
};

StatusGame statusGameSekarang = LAGI_DI_MENU;

struct Animasi {
    std::vector<void*> frames;
    std::vector<void*> masks;
    int totalFrames = 0;
    int frameKe = 0;
    float timerFrame = 0.0f;
    float delayFrame = 0.08f;
    int lebar = 0, tinggi = 0;
};

struct ObjekUI {
    std::vector<void*> img_vec;
    std::vector<void*> mask_vec;
    int x = 0, y = 0, w = 0, h = 0;
};

struct Item {
    float x, y;
    ItemType type;
    bool active;
    ObjekUI sprite;
    float lifetime;
};

struct Player {
    float x = 0, y = 0;
    float vx = 0, vy = 0;

    bool hadapKanan = true;
    bool diTanah = false;
    bool lagiLari = false;
    bool lagiNyerang = false;
    bool sfxSlashPlayed = false;

    float timerLari = 0.0f;
    float timerCombo = 0.0f;

    int comboStep = 0;
    int anchorLebar = 0;
    int anchorTinggi = 0;

    bool isImmune = false;
    float immuneTimer = 0.0f;

    bool isSpeedBuff = false;
    float speedTimer = 0.0f;

    Animasi animNganggur, animNganggur_balik;
    Animasi animJalanKaki, animJalanKaki_balik;
    Animasi animLari, animLari_balik;
    Animasi animLompat, animLompat_balik;
    Animasi animNyerang1, animNyerang1_balik;
    Animasi animNyerang2, animNyerang2_balik;
    Animasi animNyerang3, animNyerang3_balik;

    Animasi* animSekarang = nullptr;
    float timerRandomNyerang = 0.0f;
    float delayNyerang = 3.0f;
    int hp = 100;
    int hpMax = 100;
};

struct Dragon {
    float x = 0.0f;
    float y = 0.0f;
    float speed = 30.0f;
    bool arahKanan = true;

    float dropTimer = 0.0f;
    float dropInterval = 3.0f;

    Animasi animKanan;
    Animasi animKiri;
    Animasi* animSekarang = nullptr;
    float animSpeedMultiplier = 5.0f;
};

struct Serigala {
    float x = 0.0f;
    float y = 0.0f;
    float speed = 12.0f;
    bool arahKanan = true;
    int hp = 100;
    int hpMax = 100;

    SerigalaState state = S_SPAWNING;

    float spawnTimer = 0.0f;
    float attackTimer = 0.0f;
    bool damageDealt = false;

    Animasi animIdle, animIdle_balik;
    Animasi animRun, animRun_balik;
    Animasi animAttack, animAttack_balik;
    Animasi animHurt, animHurt_balik;
    Animasi animDead, animDead_balik;

    Animasi* animSekarang = nullptr;
};

struct StoryData {
    std::string speaker;
    std::string text;
};

ObjekUI storySlides[5];
ObjekUI tombolSkip;
StoryData listCerita[5];

int currentStoryIndex = 0;
int currentCharIndex = 0;
float storyTimer = 0.0f;
const float TYPE_SPEED = 0.03f;

Player siPlayer;
Dragon naga;
Serigala serigala;
std::vector<Item> activeItems;

ObjekUI bgLayer1, bgLayer2, bgLayer4, altar, tombolPlay, tombolCredit, tombolTutorial;
ObjekUI bgGame, jembatanGame;
ObjekUI sprHealth, sprDefence, sprAtkSpeed;

ObjekUI victoryScene;
ObjekUI tombolContinue;
ObjekUI creditScene;
ObjekUI uiProfile;

float cameraX = 0.0f;
int hpBarX = 240;
int hpBarY = 200;
int hpBarWidth = 120;
int hpBarHeight = 10;

void initGraphics();
void initGame();
void loadAllAssets();
void updateGame();
void renderGame();
void freeResources();

void initStory();
void updateStory();
void renderStory();

void initCredit();
void updateCredit();
void renderCredit();

void initVictory();
void updateVictory();
void renderVictory();

void initMenu();
void updateMenu();
void renderMenu();

void initMaen();
void updateMaen();
void renderMaen();

void updateDragon(float deltaTime);
void renderDragon();

void updateSerigala(float deltaTime);
void renderSerigala();
void spawnSerigala();

void updateItems(float deltaTime);
void renderItems();
void spawnItem(float x, float y);

void renderUI();

void loadAnimasi(Animasi &anim, const char* imgPath, const char* maskPath, int frames);
void loadObjekUI(ObjekUI &ui, const char* imgPath, const char* maskPath);
void drawSprite(int x, int y, ObjekUI& ui);
void drawSprite(int x, int y, Animasi* anim, bool flip, int anchorX, int anchorY);

int main() {
    loadAllAssets();
    initGraphics();

    initGame();

    while (true) {
        if (GetAsyncKeyState(VK_ESCAPE)) break;
        updateGame();
        setactivepage(bufferAktif);
        cleardevice();
        renderGame();
        setvisualpage(bufferAktif);
        std::swap(bufferVisual, bufferAktif);

        delay(16);
    }

    freeResources();
    closegraph();
    return 0;
}

void initGraphics() {
    layarW = GetSystemMetrics(SM_CXSCREEN);
    layarH = GetSystemMetrics(SM_CYSCREEN);
    initwindow(layarW, layarH, "Ahnaf Al Ghiffarri Ahtasyafi_5024251020", 50, 50, true, true);
    setvisualpage(0);
    setactivepage(1);
    bufferVisual = 0;
    bufferAktif = 1;
}

void loadAllAssets() {
    // ramuan
    loadObjekUI(sprHealth,      "ramuan/converted_bmp/health.bmp",    "ramuan/processed/health_mask.bmp"    );
    loadObjekUI(sprDefence,     "ramuan/converted_bmp/defence.bmp",   "ramuan/processed/defence_mask.bmp"   );
    loadObjekUI(sprAtkSpeed,    "ramuan/converted_bmp/atk_speed.bmp", "ramuan/processed/atk_speed_mask.bmp" );
    //story
    loadObjekUI(storySlides[0], "aset/converted_bmp/s1.bmp", "aset/processed/s1_mask.bmp");
    loadObjekUI(storySlides[1], "aset/converted_bmp/s2.bmp", "aset/processed/s2_mask.bmp");
    loadObjekUI(storySlides[2], "aset/converted_bmp/s3.bmp", "aset/processed/s3_mask.bmp");
    loadObjekUI(storySlides[3], "aset/converted_bmp/s4.bmp", "aset/processed/s4_mask.bmp");
    loadObjekUI(storySlides[4], "aset/converted_bmp/s5.bmp", "aset/processed/s5_mask.bmp");
    // ui victory abis user menang 10k poin
    loadObjekUI(victoryScene,   "aset/converted_bmp/VICTORY.bmp",   "aset/processed/VICTORY_SCENE_mask.bmp"   );
    // ui menu utama
    loadObjekUI(tombolContinue, "aset/converted_bmp/CONTINUE.bmp", "aset/processed/CONTINUE_mask.bmp"   );
    loadObjekUI(tombolSkip,     "aset/converted_bmp/SKIP.bmp",      "aset/processed/SKIP_mask.bmp"      );
    loadObjekUI(uiProfile,      "aset/converted_bmp/PROFILE.bmp",   "aset/processed/PROFILE_mask.bmp"   );
    loadObjekUI(bgLayer1,       "aset/converted_bmp/LAYER1.bmp",    "aset/processed/LAYER1_mask.bmp"    );
    loadObjekUI(bgLayer2,       "aset/converted_bmp/LAYER2.bmp",    "aset/processed/LAYER2_mask.bmp"    );
    loadObjekUI(bgLayer4,       "aset/converted_bmp/LAYER4.bmp",    "aset/processed/LAYER4_mask.bmp"    );
    loadObjekUI(altar,          "aset/converted_bmp/ALTAR.bmp",     "aset/processed/ALTAR_mask.bmp"     );
    loadObjekUI(tombolPlay,     "aset/converted_bmp/PLAY.bmp",      "aset/processed/PLAY_mask.bmp"      );
    loadObjekUI(tombolCredit,   "aset/converted_bmp/CREDIT.bmp",    "aset/processed/CREDIT_mask.bmp"    );
    loadObjekUI(tombolTutorial, "aset/converted_bmp/TUTORIAL.bmp",  "aset/processed/TUTORIAL_mask.bmp"  );
    //sredit
    loadObjekUI(creditScene, "aset/converted_bmp/CREDIT_SCENE.bmp", "aset/processed/CREDIT_SCENE_mask.bmp");
    //player
    loadAnimasi(siPlayer.animNganggur,  "Samurai_Archer/converted_bmp/Idle.bmp",        "Samurai_Archer/processed/Idle_mask.bmp",       9);
    loadAnimasi(siPlayer.animNyerang1,  "Samurai_Archer/converted_bmp/Attack_1.bmp",    "Samurai_Archer/processed/Attack_1_mask.bmp",   5);
    loadAnimasi(siPlayer.animNyerang2,  "Samurai_Archer/converted_bmp/Attack_2.bmp",    "Samurai_Archer/processed/Attack_2_mask.bmp",   5);
    loadAnimasi(siPlayer.animNyerang3,  "Samurai_Archer/converted_bmp/Attack_3.bmp",    "Samurai_Archer/processed/Attack_3_mask.bmp",   5);
    loadAnimasi(siPlayer.animJalanKaki, "Samurai_Archer/converted_bmp/Walk.bmp",        "Samurai_Archer/processed/Walk_mask.bmp",       5);
    loadAnimasi(siPlayer.animLari,      "Samurai_Archer/converted_bmp/Run.bmp",         "Samurai_Archer/processed/Run_mask.bmp",        5);
    loadAnimasi(siPlayer.animLompat,    "Samurai_Archer/converted_bmp/Jump.bmp", "Samurai_Archer/processed/Jump_mask.bmp",              7);

    // Player Balik
    loadAnimasi(siPlayer.animNganggur_balik,    "Samurai_Archer/converted_bmp/Idle_balik.bmp",  "Samurai_Archer/processed/Idle_balik_mask.bmp",         5);
    loadAnimasi(siPlayer.animJalanKaki_balik,   "Samurai_Archer/converted_bmp/Walk_balik.bmp",  "Samurai_Archer/processed/Walk_balik_mask.bmp",         5);
    loadAnimasi(siPlayer.animLari_balik,        "Samurai_Archer/converted_bmp/Run_balik.bmp",   "Samurai_Archer/processed/Run_balik_mask.bmp",          5);
    loadAnimasi(siPlayer.animLompat_balik,      "Samurai_Archer/converted_bmp/Jump_balik.bmp",  "Samurai_Archer/processed/Jump_balik_mask.bmp",         5);
    loadAnimasi(siPlayer.animNyerang1_balik,    "Samurai_Archer/converted_bmp/Attack_1_balik.bmp", "Samurai_Archer/processed/Attack_1_balik_mask.bmp",  5);
    loadAnimasi(siPlayer.animNyerang2_balik,    "Samurai_Archer/converted_bmp/Attack_2_balik.bmp", "Samurai_Archer/processed/Attack_2_balik_mask.bmp",  5);
    loadAnimasi(siPlayer.animNyerang3_balik,    "Samurai_Archer/converted_bmp/Attack_3_balik.bmp", "Samurai_Archer/processed/Attack_3_balik_mask.bmp",  5);

    // Level
    loadObjekUI(bgGame, "aset/converted_bmp/bg.bmp", "aset/processed/bg_mask.bmp"                   );
    loadObjekUI(jembatanGame, "aset/converted_bmp/jembatan.bmp", "aset/processed/jembatan_mask.bmp" );

    // Naga
    loadAnimasi(naga.animKanan, "Dragon/converted_bmp/Dragon.bmp", "Dragon/processed/Dragon_mask.bmp",              10);
    loadAnimasi(naga.animKiri,  "Dragon/converted_bmp/Dragon_balik.bmp", "Dragon/processed/Dragon_balik_mask.bmp",  10);

    // Serigala
    loadAnimasi(serigala.animIdle,          "Serigala/converted_bmp/Idle.bmp",          "Serigala/processed/Idle_mask.bmp",         8);
    loadAnimasi(serigala.animIdle_balik,    "Serigala/converted_bmp/Idle_balik.bmp",    "Serigala/processed/Idle_balik_mask.bmp",   8);
    loadAnimasi(serigala.animRun,           "Serigala/converted_bmp/Run.bmp",           "Serigala/processed/Run_mask.bmp",          9);
    loadAnimasi(serigala.animRun_balik,     "Serigala/converted_bmp/Run_balik.bmp",     "Serigala/processed/Run_balik_mask.bmp",    9);
    loadAnimasi(serigala.animAttack,        "Serigala/converted_bmp/Attack_1.bmp",      "Serigala/processed/Attack_1_mask.bmp",     6);
    loadAnimasi(serigala.animAttack_balik,  "Serigala/converted_bmp/Attack_1_balik.bmp","Serigala/processed/Attack_1_balik_mask.bmp",6);
    loadAnimasi(serigala.animHurt,          "Serigala/converted_bmp/Hurt.bmp",          "Serigala/processed/Hurt_mask.bmp",         2);
    loadAnimasi(serigala.animHurt_balik,    "Serigala/converted_bmp/Hurt_balik.bmp",    "Serigala/processed/Hurt_balik_mask.bmp",   2);
    loadAnimasi(serigala.animDead,          "Serigala/converted_bmp/Dead.bmp",          "Serigala/processed/Dead_mask.bmp",         2);
    loadAnimasi(serigala.animDead_balik,    "Serigala/converted_bmp/Dead_balik.bmp",    "Serigala/processed/Dead_balik_mask.bmp",   2);

    naga.animKanan.delayFrame = 0.008f;
    naga.animKiri.delayFrame = 0.008f;

    siPlayer.animJalanKaki.delayFrame = 0.06f;
    siPlayer.animJalanKaki_balik.delayFrame = 0.06f;
    siPlayer.animLari_balik.delayFrame = 0.008f;
    siPlayer.animLari.delayFrame = 0.008f;
    siPlayer.animNyerang1.delayFrame = ATK_DELAY_NORMAL;
    siPlayer.animNyerang2.delayFrame = ATK_DELAY_NORMAL;
    siPlayer.animNyerang3.delayFrame = ATK_DELAY_NORMAL;
    siPlayer.animNyerang3_balik.delayFrame = ATK_DELAY_NORMAL;
    siPlayer.animNyerang1_balik.delayFrame = ATK_DELAY_NORMAL;
    siPlayer.animNyerang2_balik.delayFrame = ATK_DELAY_NORMAL;

    serigala.animAttack.delayFrame = 0.05f;
    serigala.animAttack_balik.delayFrame = 0.05f;
    serigala.animRun.delayFrame = 0.004f;
    serigala.animRun_balik.delayFrame = 0.004f;

    naga.animSekarang = &naga.animKanan;
    siPlayer.animSekarang = &siPlayer.animNganggur;
    serigala.animSekarang = &serigala.animIdle;
}

void initGame() {
    srand(time(NULL));
    score = 0;
    activeItems.clear();

    naga.x = 250.0f;
    naga.y = 360.0f;
    naga.speed = 7.0f;
    naga.arahKanan = true;
    naga.animSekarang = &naga.animKanan;
    naga.dropTimer = naga.dropInterval;

    siPlayer.hp = 100;
    siPlayer.hpMax = 100;
    siPlayer.x = 270;
    siPlayer.y = 650;
    siPlayer.anchorLebar = siPlayer.animNganggur.lebar;
    siPlayer.anchorTinggi = siPlayer.animNganggur.tinggi;

    siPlayer.isImmune = false;
    siPlayer.isSpeedBuff = false;
    siPlayer.immuneTimer = 0;
    siPlayer.speedTimer = 0;

    uiProfile.x = 20;
    uiProfile.y = 30;

    spawnSerigala();

    bgLayer1.x = (layarW - bgLayer1.w) / 2;
    bgLayer1.y = (layarH - bgLayer1.h) / 2;
    bgLayer2.x = (layarW - bgLayer2.w) / 2;
    bgLayer2.y = (layarH - bgLayer2.h) / 2;
    bgLayer4.x = 0;
    bgLayer4.y = layarH - bgLayer4.h;

    altar.x = layarW / 3 - altar.w / 2;
    altar.y = layarH - altar.h - 50;

    tombolPlay.x = (layarW / 2) + 370;
    tombolPlay.y = layarH / 2 - 50;
    tombolCredit.x = tombolPlay.x;
    tombolCredit.y = tombolPlay.y + tombolPlay.h - 10;
    tombolTutorial.x = tombolPlay.x;
    tombolTutorial.y = tombolCredit.y + tombolCredit.h - 10;

    bgGame.x = 0; bgGame.y = 0;
    jembatanGame.x = 0;
    jembatanGame.y = layarH - jembatanGame.h - 50;

    initMenu();

    listCerita[0] = { "SAMURAI", "... Di mana aku? Ini bukan medan perang... bukan tempat manusia hidup. Udara ini... terasa seperti mimpi." };
    listCerita[1] = { "SERIGALA", "Aku tidak akan membiarkan alam ini lenyap begitu saja. Jika tidak ada dewa yang tersisa... maka aku akan mengambil alih. Aku akan menguasai Arght Sanural!" };
    listCerita[2] = { "SAMURAI", "Aku tidak tahu siapa aku sebelumnya. Tapi satu hal yang kurasakan sekarang... aku tidak akan membiarkanmu menguasai alam ini dengan nafsu dan keputusasaan." };
    listCerita[3] = { "SERIGALA", "Kau pikir kau bisa menghentikanku? Dengan pedang dan keberanian manusia?" };
    listCerita[4] = { "SAMURAI", "Bukan hanya pedang. Tapi dengan keyakinan bahwa alam dewa seharusnya... tetap bebas. Bukan milikmu, bukan milikku. Bukan milik siapapun." };

    tombolSkip.x = layarW - 500;
    tombolSkip.y = layarH - 180;

    tombolContinue.x = (layarW - tombolContinue.w) / 2;
    tombolContinue.y = layarH - 350;
}

void initCredit() {
    statusGameSekarang = LAGI_CREDIT;
    // PlaySound(NULL, 0, 0);
}

void updateCredit() {
    if (GetAsyncKeyState('Z') & 0x8000) {
        initMenu();
        delay(200);
    }
}

void renderCredit() {
    if (!creditScene.img_vec.empty()) {
        putimage(0, 0, creditScene.img_vec[0], COPY_PUT);
    } else {
        setfillstyle(SOLID_FILL, BLACK);
        bar(0, 0, layarW, layarH);

        setcolor(WHITE);
        settextstyle(BOLD_FONT, HORIZ_DIR, 4);
        outtextxy(100, 100, "CREDIT SCENE");
        settextstyle(SANS_SERIF_FONT, HORIZ_DIR, 2);
        outtextxy(100, 150, "(Gambar CREDIT_SCENE.bmp tidak ditemukan)");
    }

    setcolor(WHITE);
    settextstyle(SANS_SERIF_FONT, HORIZ_DIR, 2);
    outtextxy(20, layarH - 40, "Tekan 'Z' Untuk Kembali");
}

void updateGame() {
    switch (statusGameSekarang) {
        case LAGI_DI_MENU: updateMenu(); break;
        case LAGI_STORY: updateStory(); break;
        case LAGI_CREDIT: updateCredit(); break;
        case LAGI_VICTORY: updateVictory(); break;
        case LAGI_DI_MAP_LEVEL:
        case LAGI_MAEN: updateMaen(); break;
    }
}

void renderGame() {
    switch (statusGameSekarang) {
        case LAGI_DI_MENU: renderMenu(); break;
        case LAGI_STORY: renderStory(); break;
        case LAGI_CREDIT: renderCredit(); break;
        case LAGI_VICTORY: renderVictory(); break;
        case LAGI_DI_MAP_LEVEL:
        case LAGI_MAEN: renderMaen(); break;
    }
}

void initMenu() {
    statusGameSekarang = LAGI_DI_MENU;
    PlaySound(NULL, 0, 0);
    PlaySound(TEXT("menuPlay.wav"), NULL, SND_ASYNC | SND_LOOP | SND_FILENAME);
}

void updateMenu() {
    float deltaTime = 0.016f;

    siPlayer.timerRandomNyerang += deltaTime;
    if (siPlayer.timerRandomNyerang >= siPlayer.delayNyerang) {
        siPlayer.timerRandomNyerang = 0;
        int r = rand() % 3;
        if(r==0) siPlayer.animSekarang = &siPlayer.animNyerang1;
        else if(r==1) siPlayer.animSekarang = &siPlayer.animNyerang2;
        else siPlayer.animSekarang = &siPlayer.animNyerang3;
        siPlayer.animSekarang->frameKe = 0;
    }

    if (siPlayer.animSekarang) {
        siPlayer.animSekarang->timerFrame += deltaTime;
        if (siPlayer.animSekarang->timerFrame >= siPlayer.animSekarang->delayFrame) {
            siPlayer.animSekarang->timerFrame = 0;
            siPlayer.animSekarang->frameKe++;

            if (siPlayer.animSekarang->frameKe >= siPlayer.animSekarang->totalFrames) {
                 siPlayer.animSekarang->frameKe = 0;
                 if (siPlayer.animSekarang != &siPlayer.animNganggur) {
                     siPlayer.animSekarang = &siPlayer.animNganggur;
                 }
            }
        }
    }

    if (ismouseclick(WM_LBUTTONDOWN)) {
        int mx = mousex();
        int my = mousey();
        if (mx >= tombolPlay.x && mx <= tombolPlay.x + tombolPlay.w &&
            my >= tombolPlay.y && my <= tombolPlay.y + tombolPlay.h)
        {
            initMaen();
        }
        else if (mx >= tombolTutorial.x && mx <= tombolTutorial.x + tombolTutorial.w &&
            my >= tombolTutorial.y && my <= tombolTutorial.y + tombolTutorial.h)
        {
            initStory();
        }
        else if (mx >= tombolCredit.x && mx <= tombolCredit.x + tombolCredit.w &&
                 my >= tombolCredit.y && my <= tombolCredit.y + tombolCredit.h)
        {
            initCredit();
        }
        clearmouseclick(WM_LBUTTONDOWN);
    }
}

void renderMenu() {
    drawSprite(bgLayer1.x, bgLayer1.y, bgLayer1);
    drawSprite(altar.x, altar.y, altar);
    drawSprite((int)siPlayer.x, (int)siPlayer.y, siPlayer.animSekarang, siPlayer.hadapKanan, siPlayer.anchorLebar / 2, siPlayer.anchorTinggi);    drawSprite(bgLayer2.x, bgLayer2.y, bgLayer2);
    drawSprite(bgLayer4.x, bgLayer4.y, bgLayer4);
    drawSprite(tombolPlay.x, tombolPlay.y, tombolPlay);
    drawSprite(tombolCredit.x, tombolCredit.y, tombolCredit);
    drawSprite(tombolTutorial.x, tombolTutorial.y, tombolTutorial);
}

void initStory() {
    statusGameSekarang = LAGI_STORY;
    currentStoryIndex = 0;
    currentCharIndex = 0;
    storyTimer = 0.0f;
    // PlaySound(NULL, 0, 0);
}

void updateStory() {
    float dt = 0.016f;
    int len = listCerita[currentStoryIndex].text.length();

    if (currentCharIndex < len) {
        storyTimer += dt;
        if (storyTimer >= TYPE_SPEED) {
            storyTimer = 0;
            currentCharIndex++;
            PlaySound(TEXT("type.wav"), NULL, SND_ASYNC);
        }
    }
    if (ismouseclick(WM_LBUTTONDOWN)) {
        int mx = mousex();
        int my = mousey();

        if (mx >= tombolSkip.x && mx <= tombolSkip.x + tombolSkip.w &&
            my >= tombolSkip.y && my <= tombolSkip.y + tombolSkip.h)
        {
            if (currentCharIndex < len) {
                currentCharIndex = len;
            }
            else {
                currentStoryIndex++;
                currentCharIndex = 0;
                if (currentStoryIndex > 4) {
                    initMaen();
                }
            }
        }
        clearmouseclick(WM_LBUTTONDOWN);
    }
}

void renderStory() {
    ObjekUI bg = storySlides[currentStoryIndex];
    if (!bg.img_vec.empty()) {
        putimage(0, 0, bg.img_vec[0], COPY_PUT);
    } else {
        setfillstyle(SOLID_FILL, BLACK);
        bar(0, 0, layarW, layarH);
    }

    int boxHeight = 250;   // Tinggi kotak teks
    int marginBottom = 80;       // Jarak dari bawah layar
    int marginLeftRight = 80;       // Jarak dari kiri dan kanan layar

    int x1 = marginLeftRight;  // Kiri
    int x2 = layarW - marginLeftRight;  // Kanan
    int y2 = layarH - marginBottom; // Bawah
    int y1 = y2 - boxHeight; // Atas

    setfillstyle(SOLID_FILL, BLACK);
    bar(x1, y1, x2, y2);

    setcolor(WHITE);
    rectangle(x1, y1, x2, y2);

    settextstyle(BOLD_FONT, HORIZ_DIR, 5);
    setcolor(YELLOW);
    outtextxy(x1 + 20, y1 + 10, (char*)listCerita[currentStoryIndex].speaker.c_str());

    settextstyle(SANS_SERIF_FONT, HORIZ_DIR, 4);
    setcolor(WHITE);

    std::string fullText = listCerita[currentStoryIndex].text;
    std::string currentText = fullText.substr(0, currentCharIndex);

    int startX = x1 + 20;
    int startY = y1 + 60;
    int maxWidth = (x2 - x1) - 40;

    int cursorX = startX;
    int cursorY = startY;

    char buffer[2]; buffer[1] = '\0';

    for (int i = 0; i < currentText.length(); i++) {
        buffer[0] = currentText[i];
        int charW = textwidth(buffer);

        if (cursorX + charW > startX + maxWidth) {
            cursorX = startX;
            cursorY += textheight("A") + 10;
        }
        outtextxy(cursorX, cursorY, buffer);
        cursorX += charW;
    }

    drawSprite(tombolSkip.x, tombolSkip.y, tombolSkip);
}

void initMaen() {
    statusGameSekarang = LAGI_MAEN;
    cameraX = 0;

    siPlayer.x = 150;
    siPlayer.y = (float)(jembatanGame.y + jembatanGame.h);
    siPlayer.animSekarang = &siPlayer.animNganggur;

    spawnSerigala();

    PlaySound(NULL, 0, 0);
    //PlaySound(TEXT("soundPlays.wav"), NULL, SND_ASYNC | SND_LOOP | SND_FILENAME);
}

void updateMaen() {
    float dt = 0.016f;
    bool keyA = GetAsyncKeyState('A') & 0x8000;
    bool keyD = GetAsyncKeyState('D') & 0x8000;
    bool keyW = GetAsyncKeyState('W') & 0x8000;
    bool keyF = GetAsyncKeyState('F') & 0x8000;
    bool click = GetAsyncKeyState(VK_LBUTTON) & 0x8000;

    if (GetAsyncKeyState('B') & 0x8000) {
        initMenu();
        return;
    }
    //buff ke player
    if (siPlayer.isImmune) {
        siPlayer.immuneTimer -= dt;
        if (siPlayer.immuneTimer <= 0) {
            siPlayer.isImmune = false;
        }
    }
    if (siPlayer.isSpeedBuff) {
        siPlayer.speedTimer -= dt;
        if (siPlayer.speedTimer <= 0) {
            siPlayer.isSpeedBuff = false;
            siPlayer.animNyerang1.delayFrame = ATK_DELAY_NORMAL;
            siPlayer.animNyerang2.delayFrame = ATK_DELAY_NORMAL;
            siPlayer.animNyerang3.delayFrame = ATK_DELAY_NORMAL;
            siPlayer.animNyerang1_balik.delayFrame = ATK_DELAY_NORMAL;
            siPlayer.animNyerang2_balik.delayFrame = ATK_DELAY_NORMAL;
            siPlayer.animNyerang3_balik.delayFrame = ATK_DELAY_NORMAL;
        }
    }

    siPlayer.vx = 0;
    if (!siPlayer.lagiNyerang) {
        float spd = keyF ? PLAYER_SPEED_LARI : PLAYER_SPEED_JALAN;
        if (keyD) { siPlayer.vx = spd; siPlayer.hadapKanan = true; }
        if (keyA) { siPlayer.vx = -spd; siPlayer.hadapKanan = false; }
    }

    if (keyW && siPlayer.diTanah && !siPlayer.lagiNyerang) {
        siPlayer.vy = PLAYER_SPEED_LOMPAT;
        siPlayer.diTanah = false;
    }

    static bool prevClick = false;
    if (click && !prevClick && siPlayer.diTanah && !siPlayer.lagiNyerang) {
        PlaySound(TEXT("slass.wav"), NULL, SND_ASYNC | SND_FILENAME);
        siPlayer.lagiNyerang = true;
        siPlayer.comboStep = (siPlayer.comboStep + 1) % 3;

        if(siPlayer.comboStep == 0) siPlayer.animSekarang = siPlayer.hadapKanan ? &siPlayer.animNyerang1 : &siPlayer.animNyerang1_balik;
        else if(siPlayer.comboStep == 1) siPlayer.animSekarang = siPlayer.hadapKanan ? &siPlayer.animNyerang2 : &siPlayer.animNyerang2_balik;
        else siPlayer.animSekarang = siPlayer.hadapKanan ? &siPlayer.animNyerang3 : &siPlayer.animNyerang3_balik;

        siPlayer.animSekarang->frameKe = 0;
        siPlayer.sfxSlashPlayed = false;
    }
    prevClick = click;

    siPlayer.vy += GRAVITASI;
    siPlayer.x += siPlayer.vx;
    siPlayer.y += siPlayer.vy;

    float groundY = (float)(jembatanGame.y + jembatanGame.h - 100);
    if (siPlayer.y > groundY) {
        siPlayer.y = groundY;
        siPlayer.vy = 0;
        siPlayer.diTanah = true;
    } else {
        siPlayer.diTanah = false;
    }

    if (!siPlayer.lagiNyerang) {
        if (!siPlayer.diTanah) siPlayer.animSekarang = siPlayer.hadapKanan ? &siPlayer.animLompat : &siPlayer.animLompat_balik;
        else if (abs(siPlayer.vx) > 1.0f) {
            siPlayer.animSekarang = (abs(siPlayer.vx) > PLAYER_SPEED_JALAN + 5) ?
                (siPlayer.hadapKanan ? &siPlayer.animLari : &siPlayer.animLari_balik) :
                (siPlayer.hadapKanan ? &siPlayer.animJalanKaki : &siPlayer.animJalanKaki_balik);
        } else {
            siPlayer.animSekarang = siPlayer.hadapKanan ? &siPlayer.animNganggur : &siPlayer.animNganggur_balik;
        }
    }

    if (siPlayer.animSekarang) {
        siPlayer.animSekarang->timerFrame += dt;
        if (siPlayer.animSekarang->timerFrame >= siPlayer.animSekarang->delayFrame) {
            siPlayer.animSekarang->timerFrame = 0;
            siPlayer.animSekarang->frameKe++;
            if (siPlayer.animSekarang->frameKe >= siPlayer.animSekarang->totalFrames) {
                siPlayer.animSekarang->frameKe = 0;
                if (siPlayer.lagiNyerang) siPlayer.lagiNyerang = false;
            }
        }
    }

    updateDragon(dt);
    updateSerigala(dt);
    updateItems(dt);

    if (siPlayer.x - cameraX > layarW - 400) cameraX = siPlayer.x - (layarW - 400);
    if (siPlayer.x - cameraX < 100) cameraX = siPlayer.x - 100;
    if (cameraX < 0) cameraX = 0;

    if (score >= 6000) {
        initVictory();
    }
}

void renderMaen() {
    int bgX = (int)(bgGame.x - cameraX * 0.5f);
    drawSprite(bgX, bgGame.y, bgGame);
    drawSprite(bgX + bgGame.w, bgGame.y, bgGame);

    renderDragon();
    renderSerigala();
    renderItems();

    int jembatanX = (int)(jembatanGame.x - cameraX);
    drawSprite(jembatanX, jembatanGame.y, jembatanGame);
    drawSprite(jembatanX + jembatanGame.w, jembatanGame.y, jembatanGame);

    int playerX = (int)(siPlayer.x - cameraX);
    drawSprite(playerX, (int)siPlayer.y, siPlayer.animSekarang, siPlayer.hadapKanan, siPlayer.anchorLebar / 2, siPlayer.anchorTinggi);

    renderUI();
}

// logic di item
void spawnItem(float x, float y) {
    Item newItem;
    newItem.x = x;
    newItem.y = y;
    newItem.active = true;
    newItem.lifetime = 0.0f;

    int r = rand() % 3;
    if (r == 0) { newItem.type = ITEM_HEALTH; newItem.sprite = sprHealth; }
    else if (r == 1) { newItem.type = ITEM_DEFENCE; newItem.sprite = sprDefence; }
    else { newItem.type = ITEM_ATK_SPEED; newItem.sprite = sprAtkSpeed; }

    activeItems.push_back(newItem);
}

void updateItems(float dt) {
    float groundY = (float)(jembatanGame.y + jembatanGame.h - 100);

    for (size_t i = 0; i < activeItems.size(); i++) {
        if (!activeItems[i].active) continue;

        activeItems[i].lifetime += dt;
        if (activeItems[i].lifetime >= 2.0f) {
            activeItems[i].active = false;
            continue;
        }

        activeItems[i].y += 5.0f;
        if (activeItems[i].y > groundY) activeItems[i].y = groundY;
        float distX = abs(siPlayer.x - activeItems[i].x);
        float distY = abs((siPlayer.y - 40) - activeItems[i].y);

        if (distX < 50 && distY < 50) {
            if (activeItems[i].type == ITEM_HEALTH) {
                siPlayer.hp = siPlayer.hpMax;
            }
            else if (activeItems[i].type == ITEM_DEFENCE) {
                siPlayer.isImmune = true;
                siPlayer.immuneTimer = DURASI_IMMUNE;
            }
            else if (activeItems[i].type == ITEM_ATK_SPEED) {
                siPlayer.isSpeedBuff = true;
                siPlayer.speedTimer = DURASI_SPEED;
                siPlayer.animNyerang1.delayFrame = ATK_DELAY_BUFF;
                siPlayer.animNyerang2.delayFrame = ATK_DELAY_BUFF;
                siPlayer.animNyerang3.delayFrame = ATK_DELAY_BUFF;
                siPlayer.animNyerang1_balik.delayFrame = ATK_DELAY_BUFF;
                siPlayer.animNyerang2_balik.delayFrame = ATK_DELAY_BUFF;
                siPlayer.animNyerang3_balik.delayFrame = ATK_DELAY_BUFF;
            }
            activeItems[i].active = false;
        }
    }
}

void renderItems() {
    for (const auto& item : activeItems) {
        if (item.active) {
            int dx = (int)(item.x - cameraX);
            int dy = (int)item.y - 20;
            if (!item.sprite.img_vec.empty()) {
                ObjekUI temp = item.sprite;
                drawSprite(dx, dy, temp);
            }
        }
    }
}
// logic serigala
void spawnSerigala() {
    serigala.state = S_SPAWNING;
    serigala.spawnTimer = 0.5f;
    serigala.hp = serigala.hpMax;
    serigala.animSekarang = &serigala.animIdle;
}

void updateSerigala(float dt) {
    if (serigala.state == S_SPAWNING) {
        serigala.spawnTimer -= dt;
        if (serigala.spawnTimer <= 0) {
            serigala.x = siPlayer.x + 600 + (rand() % 300);
            serigala.y = (float)(jembatanGame.y + jembatanGame.h - 100);
            serigala.state = S_CHASE;
            serigala.animSekarang = &serigala.animIdle;
        }
        return;
    }

    if (serigala.state == S_DEAD) {
        if (serigala.animSekarang->frameKe >= serigala.animSekarang->totalFrames - 1) {
            spawnSerigala();
        }
    }
    else {
        float distToPlayer = abs(siPlayer.x - serigala.x);

        if (siPlayer.lagiNyerang && siPlayer.animSekarang->frameKe == 2 && distToPlayer < 200 && serigala.state != S_HURT) {
            if ((siPlayer.hadapKanan && serigala.x > siPlayer.x) || (!siPlayer.hadapKanan && serigala.x < siPlayer.x)) {
                serigala.hp -= 10;
                serigala.state = S_HURT;
                serigala.animSekarang = serigala.arahKanan ? &serigala.animHurt : &serigala.animHurt_balik;
                serigala.animSekarang->frameKe = 0;

                if (serigala.hp <= 0) {
                    serigala.state = S_DEAD;
                    serigala.animSekarang = serigala.arahKanan ? &serigala.animDead : &serigala.animDead_balik;
                    serigala.animSekarang->frameKe = 0;
                    score += 1000;
                }
                if (score >= 10000) {
                    //ntar aku tambgahin
                }
            }
        }

        if (serigala.state != S_HURT && serigala.state != S_DEAD) {
            if (distToPlayer > 150) {
                serigala.state = S_CHASE;
                if (serigala.x > siPlayer.x) {
                    serigala.x -= serigala.speed;
                    serigala.arahKanan = false;
                } else {
                    serigala.x += serigala.speed;
                    serigala.arahKanan = true;
                }
                serigala.animSekarang = serigala.arahKanan ? &serigala.animRun : &serigala.animRun_balik;
            } else {
                if (serigala.state != S_ATTACK) {
                    serigala.state = S_ATTACK;
                    serigala.animSekarang = serigala.arahKanan ? &serigala.animAttack : &serigala.animAttack_balik;
                    serigala.animSekarang->frameKe = 0;
                    serigala.damageDealt = false;
                }
            }
        }

        if (serigala.state == S_ATTACK) {
            if (serigala.animSekarang->frameKe == 3 && !serigala.damageDealt) {
                if (distToPlayer < 150) {
                    siPlayer.hp -= 10;
                    if (siPlayer.hp < 0) siPlayer.hp = 0;
                    serigala.damageDealt = true;
                }
            }
            if (serigala.animSekarang->frameKe >= serigala.animSekarang->totalFrames - 1) {
                serigala.state = S_IDLE;
            }
        }

        if (serigala.state == S_HURT) {
             if (serigala.animSekarang->frameKe >= serigala.animSekarang->totalFrames - 1) {
                 serigala.state = S_IDLE;
             }
        }
    }

    if (serigala.animSekarang && serigala.state != S_SPAWNING) {
        serigala.animSekarang->timerFrame += dt;
        if (serigala.animSekarang->timerFrame >= serigala.animSekarang->delayFrame) {
            serigala.animSekarang->timerFrame = 0;
            if (serigala.state == S_DEAD && serigala.animSekarang->frameKe == serigala.animSekarang->totalFrames - 1) {
            } else {
                serigala.animSekarang->frameKe = (serigala.animSekarang->frameKe + 1) % serigala.animSekarang->totalFrames;
            }
        }
    }
}

void renderSerigala() {
    if (serigala.state == S_SPAWNING) return;

    int sx = (int)(serigala.x - cameraX);
    int sy = (int)serigala.y;

    if (serigala.animSekarang) {
        drawSprite(sx, sy, serigala.animSekarang, serigala.arahKanan, serigala.animSekarang->lebar/2, serigala.animSekarang->tinggi);
    }

    if (serigala.state != S_DEAD) {
        int barW = 100;
        int barH = 30;
        int barX = sx - barW/2;
        int barY = sy - serigala.animSekarang->tinggi - 15;

        setcolor(RED);
        rectangle(barX, barY, barX + barW, barY + barH);
        setfillstyle(SOLID_FILL, RED);
        float hpPct = (float)serigala.hp / serigala.hpMax;
        if (hpPct < 0) hpPct = 0;
        bar(barX, barY, barX + (int)(barW * hpPct), barY + barH);
    }
}
// logic naga
void updateDragon(float dt) {
    float left = cameraX - 100;
    float right = cameraX + layarW + 100;

    if (naga.arahKanan) {
        naga.x += naga.speed;
        if (naga.x > right) { naga.arahKanan = false; naga.animSekarang = &naga.animKiri; }
    } else {
        naga.x -= naga.speed;
        if (naga.x < left) { naga.arahKanan = true; naga.animSekarang = &naga.animKanan; }
    }

    naga.dropTimer -= dt;
    if (naga.dropTimer <= 0) {
        spawnItem(naga.x, naga.y + 50);
        naga.dropTimer = naga.dropInterval;
    }

    if (naga.animSekarang) {
        naga.animSekarang->timerFrame += dt * naga.animSpeedMultiplier;
        if (naga.animSekarang->timerFrame >= naga.animSekarang->delayFrame) {
            naga.animSekarang->timerFrame = 0;
            naga.animSekarang->frameKe = (naga.animSekarang->frameKe + 1) % naga.animSekarang->totalFrames;
        }
    }
}

void renderDragon() {
    if (naga.animSekarang) {
        int dx = (int)(naga.x - cameraX);
        drawSprite(dx, (int)naga.y, naga.animSekarang, naga.arahKanan, naga.animSekarang->lebar / 2, naga.animSekarang->tinggi);
    }
}
// logic victory
void initVictory() {
    statusGameSekarang = LAGI_VICTORY;
    PlaySound(NULL, 0, 0);
    PlaySound("victory.wav", NULL, SND_ASYNC);
}

void updateVictory() {
    // Klik Tombol Continue
    if (ismouseclick(WM_LBUTTONDOWN)) {
        int mx = mousex();
        int my = mousey();

        if (mx >= tombolContinue.x && mx <= tombolContinue.x + tombolContinue.w &&
            my >= tombolContinue.y && my <= tombolContinue.y + tombolContinue.h)
        {
            initMenu(); // Kembali ke Menu Utama
        }
        clearmouseclick(WM_LBUTTONDOWN);
    }
}

void renderVictory() {
    if (!victoryScene.img_vec.empty()) {
        putimage(0, 0, victoryScene.img_vec[0], COPY_PUT);
    } else {
        setfillstyle(SOLID_FILL, BLACK);
        bar(0, 0, layarW, layarH);
        setcolor(YELLOW);
        settextstyle(BOLD_FONT, HORIZ_DIR, 5);
    }
    drawSprite(tombolContinue.x, tombolContinue.y, tombolContinue);

    char scoreText[32];
    sprintf(scoreText, "FINAL SCORE: %d", score);
    settextstyle(BOLD_FONT, HORIZ_DIR, 4);
    setcolor(WHITE);
    outtextxy((layarW - textwidth(scoreText))/2, tombolContinue.y - 100, scoreText);
}

//logic render ui nya profile
void renderUI() {
    drawSprite(uiProfile.x, uiProfile.y, uiProfile);

    setcolor(WHITE);
    rectangle(hpBarX, hpBarY, hpBarX + hpBarWidth, hpBarY + hpBarHeight);

    if (siPlayer.isImmune) setfillstyle(SOLID_FILL, BLUE); // Biru kalau kebal
    else setfillstyle(SOLID_FILL, GREEN); // ijo kalau nembah darah

    int w = (int)(hpBarWidth * ((float)siPlayer.hp / siPlayer.hpMax));
    bar(hpBarX + 1, hpBarY + 1, hpBarX + w, hpBarY + hpBarHeight - 1);

    char scoreText[32];
    sprintf(scoreText, "SCORE: %d", score);
    settextstyle(DEFAULT_FONT, HORIZ_DIR, 2);
    setcolor(YELLOW);
    outtextxy(hpBarX, hpBarY + 50, scoreText);

    int txtY = hpBarY + 80;
    if (siPlayer.isSpeedBuff) {
        setcolor(RED);
        outtextxy(hpBarX, txtY, "SPEED UP!");
        txtY += 20;
    }
    if (siPlayer.isImmune) {
        setcolor(BLUE);
        outtextxy(hpBarX, txtY, "SHIELD ON!");
    }
}

void loadAnimasi(Animasi &anim, const char* imgPath, const char* maskPath, int frames) {
    anim.frames = siLoader.LoadStrip(imgPath, frames);
    anim.masks = siLoader.LoadStrip(maskPath, frames);
    anim.totalFrames = frames;
    if (!anim.frames.empty()) {
        anim.lebar = siLoader.GetFrameW();
        anim.tinggi = siLoader.GetFrameH();
    }
}

void loadObjekUI(ObjekUI &ui, const char* imgPath, const char* maskPath) {
    ui.img_vec = siLoader.LoadStrip(imgPath, 1);
    ui.mask_vec = siLoader.LoadStrip(maskPath, 1);
    if (!ui.img_vec.empty()) {
        ui.w = siLoader.GetFrameW();
        ui.h = siLoader.GetFrameH();
    }
}

void drawSprite(int x, int y, ObjekUI& ui) {
    if (ui.img_vec.empty()) return;
    if (!ui.mask_vec.empty()) putimage(x, y, ui.mask_vec[0], AND_PUT);
    putimage(x, y, ui.img_vec[0], OR_PUT);
}

void drawSprite(int x, int y, Animasi* anim, bool flip, int anchorX, int anchorY) {
    if (!anim || anim->frames.empty()) return;
    int idx = anim->frameKe;
    if (idx < 0) idx = 0;
    if (idx >= (int)anim->frames.size()) idx = 0;
    int dx = x - anchorX;
    int dy = y - anchorY;
    if (!anim->masks.empty() && idx < (int)anim->masks.size()) {
        putimage(dx, dy, anim->masks[idx], AND_PUT);
        putimage(dx, dy, anim->frames[idx], OR_PUT);
    } else {
        putimage(dx, dy, anim->frames[idx], COPY_PUT);
    }
}

void freeResources() {
    PlaySound(NULL, 0, 0);

    siLoader.Free(siPlayer.animNganggur.frames);
    siLoader.Free(siPlayer.animNganggur.masks);
    siLoader.Free(siPlayer.animNyerang1.frames);
    siLoader.Free(siPlayer.animNyerang1.masks);
    siLoader.Free(siPlayer.animNyerang2.frames);
    siLoader.Free(siPlayer.animNyerang2.masks);
    siLoader.Free(siPlayer.animNyerang3.frames);
    siLoader.Free(siPlayer.animNyerang3.masks);
    siLoader.Free(siPlayer.animJalanKaki.frames);
    siLoader.Free(siPlayer.animJalanKaki.masks);
    siLoader.Free(siPlayer.animLari.frames);
    siLoader.Free(siPlayer.animLari.masks);
    siLoader.Free(siPlayer.animLompat.frames);
    siLoader.Free(siPlayer.animLompat.masks);

    siLoader.Free(siPlayer.animNganggur_balik.frames);
    siLoader.Free(siPlayer.animNganggur_balik.masks);
    siLoader.Free(siPlayer.animJalanKaki_balik.frames);
    siLoader.Free(siPlayer.animJalanKaki_balik.masks);
    siLoader.Free(siPlayer.animLari_balik.frames);
    siLoader.Free(siPlayer.animLari_balik.masks);
    siLoader.Free(siPlayer.animLompat_balik.frames);
    siLoader.Free(siPlayer.animLompat_balik.masks);
    siLoader.Free(siPlayer.animNyerang1_balik.frames);
    siLoader.Free(siPlayer.animNyerang1_balik.masks);
    siLoader.Free(siPlayer.animNyerang2_balik.frames);
    siLoader.Free(siPlayer.animNyerang2_balik.masks);
    siLoader.Free(siPlayer.animNyerang3_balik.frames);
    siLoader.Free(siPlayer.animNyerang3_balik.masks);

    siLoader.Free(bgLayer1.img_vec); siLoader.Free(bgLayer1.mask_vec);
    siLoader.Free(bgLayer2.img_vec); siLoader.Free(bgLayer2.mask_vec);
    siLoader.Free(bgLayer4.img_vec); siLoader.Free(bgLayer4.mask_vec);
    siLoader.Free(altar.img_vec); siLoader.Free(altar.mask_vec);
    siLoader.Free(tombolPlay.img_vec); siLoader.Free(tombolPlay.mask_vec);
    siLoader.Free(tombolCredit.img_vec); siLoader.Free(tombolCredit.mask_vec);
    siLoader.Free(tombolTutorial.img_vec); siLoader.Free(tombolTutorial.mask_vec);
    siLoader.Free(bgGame.img_vec); siLoader.Free(bgGame.mask_vec);
    siLoader.Free(jembatanGame.img_vec); siLoader.Free(jembatanGame.mask_vec);

    siLoader.Free(naga.animKanan.frames);
    siLoader.Free(naga.animKanan.masks);
    siLoader.Free(naga.animKiri.frames);
    siLoader.Free(naga.animKiri.masks);

    siLoader.Free(serigala.animIdle.frames);
    siLoader.Free(serigala.animIdle.masks);
    siLoader.Free(serigala.animIdle_balik.frames);
    siLoader.Free(serigala.animIdle_balik.masks);
    siLoader.Free(serigala.animRun.frames);
    siLoader.Free(serigala.animRun.masks);
    siLoader.Free(serigala.animRun_balik.frames);
    siLoader.Free(serigala.animRun_balik.masks);
    siLoader.Free(serigala.animAttack.frames);
    siLoader.Free(serigala.animAttack.masks);
    siLoader.Free(serigala.animAttack_balik.frames);
    siLoader.Free(serigala.animAttack_balik.masks);
    siLoader.Free(serigala.animHurt.frames);
    siLoader.Free(serigala.animHurt.masks);
    siLoader.Free(serigala.animHurt_balik.frames);
    siLoader.Free(serigala.animHurt_balik.masks);
    siLoader.Free(serigala.animDead.frames);
    siLoader.Free(serigala.animDead.masks);
    siLoader.Free(serigala.animDead_balik.frames);
    siLoader.Free(serigala.animDead_balik.masks);

    siLoader.Free(sprHealth.img_vec); siLoader.Free(sprHealth.mask_vec);
    siLoader.Free(sprDefence.img_vec); siLoader.Free(sprDefence.mask_vec);
    siLoader.Free(sprAtkSpeed.img_vec); siLoader.Free(sprAtkSpeed.mask_vec);

    for(int i=0; i<5; i++) {
        siLoader.Free(storySlides[i].img_vec);
        siLoader.Free(storySlides[i].mask_vec);
    }
    siLoader.Free(tombolSkip.img_vec); siLoader.Free(tombolSkip.mask_vec);
    siLoader.Free(uiProfile.img_vec); siLoader.Free(uiProfile.mask_vec);
    siLoader.Free(creditScene.img_vec);
    siLoader.Free(creditScene.mask_vec);
    siLoader.Free(creditScene.img_vec);
    siLoader.Free(creditScene.mask_vec);
    siLoader.Free(victoryScene.img_vec);
    siLoader.Free(victoryScene.mask_vec);
    siLoader.Free(tombolContinue.img_vec);
    siLoader.Free(tombolContinue.mask_vec);
}
