#include <GL/glut.h>
#include <stdlib.h>
#include <stdio.h>
#include <time.h>
#include <math.h>
#include <windows.h>
#include <mmsystem.h>

// -------------------- Global Variables --------------------
int basketX = 0, basketY = -200;
int basketWidth = 60;
int chickenX1 = -80, chickenX2 = 80, chickenDir1 = 1, chickenDir2 = -1;
int score = 0, timeLeft = 100, highScore = 0;
bool gameOver = false, paused = false, gameStarted = false;
bool eggFalling1 = false, eggFalling2 = false;

// For controlling fall speed (affected by perks)
int fallSpeed = 5;

// For perk durations (milliseconds)
int slowEndTime = 0;
int bigEndTime = 0;
int bigOriginalWidth = 60;

// For glowing animation
float glowPhase = 0.0f;

// -------------------- Egg --------------------
struct Egg {
    int x, y;
    int type; // 0 = normal(1pt), 1 = blue(5pt), 2 = golden(10pt), 3 = poop(-10pt), 4 = slowPerk, 5 = bigPerk, 6 = timePerk
};
Egg egg1, egg2;

// -------------------- Game States --------------------
enum State { MENU, PLAYING, PAUSED, GAMEOVER, HIGHSCORE, HELP };
State gameState = MENU;

// -------------------- Sound Functions --------------------
void playEggLaySound() {
    PlaySound(TEXT("SystemExclamation"), NULL, SND_ALIAS | SND_ASYNC);
}

void playEggCatchSound() {
    PlaySound(TEXT("SystemAsterisk"), NULL, SND_ALIAS | SND_ASYNC);
}

void playPoopSound() {
    PlaySound(TEXT("SystemHand"), NULL, SND_ALIAS | SND_ASYNC);
}

void playPerkSound() {
    PlaySound(TEXT("SystemQuestion"), NULL, SND_ALIAS | SND_ASYNC);
}

void playGameOverSound() {
    PlaySound(TEXT("SystemExit"), NULL, SND_ALIAS | SND_ASYNC);
}

void playGameStartSound() {
    PlaySound(TEXT("SystemStart"), NULL, SND_ALIAS | SND_ASYNC);
}

// -------------------- Utility --------------------
void drawText(const char* text, int x, int y) {
    glColor3f(1, 1, 1);
    glRasterPos2f(x, y);
    while (*text)
        glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18, *text++);
}

void drawEllipse(float x, float y, float rx, float ry) {
    glBegin(GL_POLYGON);
    for (int i = 0; i < 360; i++) {
        float t = i * 3.14159f / 180.0f;
        glVertex2f(x + rx * cosf(t), y + ry * sinf(t));
    }
    glEnd();
}

// -------------------- High Score --------------------
void saveHighScore() {
    FILE* f = fopen("highscore.txt", "w");
    if (f) { fprintf(f, "%d", highScore); fclose(f); }
}
void loadHighScore() {
    FILE* f = fopen("highscore.txt", "r");
    if (f) { fscanf(f, "%d", &highScore); fclose(f); } else highScore = 0;
}

// -------------------- Cloud --------------------
void drawCloud(float x, float y, float s) {
    glColor3f(1, 1, 1);
    drawEllipse(x, y, 25 * s, 15 * s);
    drawEllipse(x + 15 * s, y + 5 * s, 20 * s, 12 * s);
    drawEllipse(x - 15 * s, y + 5 * s, 20 * s, 12 * s);
}

// -------------------- Grass --------------------
void drawGrass() {
    // Ground base
    glColor3f(0.0f, 0.8f, 0.0f);  // bright green
    glBegin(GL_QUADS);
        glVertex2f(-300, -300);
        glVertex2f(300, -300);
        glVertex2f(300, -230);
        glVertex2f(-300, -230);
    glEnd();

    // Darker edge for depth
    glColor3f(0.0f, 0.6f, 0.0f);
    glBegin(GL_QUADS);
        glVertex2f(-300, -230);
        glVertex2f(300, -230);
        glVertex2f(300, -220);
        glVertex2f(-300, -220);
    glEnd();

    // Simple grass blades
    glColor3f(0.1f, 0.5f, 0.1f);
    for (int i = -280; i < 280; i += 20) {
        glBegin(GL_TRIANGLES);
            glVertex2f(i, -230);
            glVertex2f(i + 5, -215);
            glVertex2f(i + 10, -230);
        glEnd();
    }
}

// -------------------- Chicken --------------------
void drawChicken(int x, int y) {
    // Body
    glColor3f(1.0f, 0.8f, 0.75f);
    drawEllipse(x, y, 35, 25);

    // Wing
    glColor3f(1.0f, 0.9f, 0.5f);
    drawEllipse(x + 5, y + 5, 18, 12);

    // Head
    glColor3f(1.0f, 0.8f, 0.75f);
    drawEllipse(x + 40, y + 10, 13, 13);

    // Comb
    glColor3f(0.9f, 0.1f, 0.1f);
    glBegin(GL_TRIANGLES);
        glVertex2f(x + 42, y + 22);
        glVertex2f(x + 52, y + 32);
        glVertex2f(x + 46, y + 35);
    glEnd();

    // Beak
    glColor3f(1.0f, 0.6f, 0.0f);
    glBegin(GL_TRIANGLES);
        glVertex2f(x + 55, y + 10);
        glVertex2f(x + 68, y + 14);
        glVertex2f(x + 55, y + 18);
    glEnd();

    // Eye
    glColor3f(0, 0, 0);
    drawEllipse(x + 48, y + 13, 2, 2);

    // Legs — shortened so feet sit *on* the bamboo
    glColor3f(1.0f, 0.8f, 0.0f);
    glLineWidth(2);
    glBegin(GL_LINES);
        // Legs
        glVertex2f(x - 10, y - 25);
        glVertex2f(x - 10, y - 35);
        glVertex2f(x + 10, y - 25);
        glVertex2f(x + 10, y - 35);
        // Feet on bamboo top
        glVertex2f(x - 15, y - 35);
        glVertex2f(x - 5, y - 35);
        glVertex2f(x + 5, y - 35);
        glVertex2f(x + 15, y - 35);
    glEnd();
}

// -------------------- Stick --------------------
void drawStick() {
    // Main shiny green bamboo stick (raised slightly)
    glColor3f(0.0f, 0.8f, 0.2f);
    glBegin(GL_QUADS);
        glVertex2f(-250, 180);
        glVertex2f(250, 180);
        glVertex2f(250, 165);
        glVertex2f(-250, 165);
    glEnd();

    // Light reflection for shiny look
    glColor3f(0.6f, 1.0f, 0.6f);
    glBegin(GL_QUADS);
        glVertex2f(-250, 177);
        glVertex2f(250, 177);
        glVertex2f(250, 176);
        glVertex2f(-250, 176);
    glEnd();

    // Bamboo joints
    glColor3f(0.0f, 0.5f, 0.0f);
    for (int i = -250; i <= 250; i += 50) {
        glBegin(GL_QUADS);
            glVertex2f(i - 2, 180);
            glVertex2f(i + 2, 180);
            glVertex2f(i + 2, 165);
            glVertex2f(i - 2, 165);
        glEnd();
    }
}

// -------------------- Basket --------------------
void drawBasket() {
    // Basket boundary check - FIXED: Prevent basket from going beyond screen edges
    if (basketX - basketWidth < -300) basketX = -300 + basketWidth;
    if (basketX + basketWidth > 300) basketX = 300 - basketWidth;

    glColor3f(0.9f, 0.6f, 0.2f);
    glBegin(GL_POLYGON);
    for (int i = 180; i <= 360; i++) {
        float t = i * 3.14159f / 180.0f;
        glVertex2f(basketX + basketWidth * cosf(t), basketY + 40 * sinf(t));
    }
    glEnd();
    glColor3f(0.4f, 0.2f, 0.1f);
    glBegin(GL_LINE_STRIP);
    for (int i = 180; i <= 360; i++) {
        float t = i * 3.14159f / 180.0f;
        glVertex2f(basketX + basketWidth * cosf(t), basketY + 40 * sinf(t));
    }
    glEnd();
}

// -------------------- Egg Drawing --------------------
void drawEgg(Egg e) {
    // Colors and visuals per type
    if (e.type == 0) { // normal (1 pt) - changed to light pink
        glColor3f(1.0f, 1.0f, 1.0f); // white color
        drawEllipse(e.x, e.y, 10, 15);
    }
    else if (e.type == 1) { // blue (5 pt)
        glColor3f(0.2f, 0.4f, 1.0f);
        drawEllipse(e.x, e.y, 10, 15);
        glColor3f(1.0f, 1.0f, 1.0f);
        drawEllipse(e.x + 4, e.y + 6, 3, 5);
    }
    else if (e.type == 2) { // golden (10 pt)
        float glow = 0.7f + 0.3f * fabsf(sinf(glowPhase));
        glColor3f(glow, glow * 0.85f, 0.1f);
        drawEllipse(e.x, e.y, 12, 16);
        glColor3f(1.0f, 1.0f, 0.6f);
        drawEllipse(e.x + 5, e.y + 7, 4, 6);
    }
    else if (e.type == 3) { // poop (-10)
        glColor3f(0.25f, 0.15f, 0.05f);
        drawEllipse(e.x, e.y, 12, 10);
        // small darker dots
        glColor3f(0.1f, 0.05f, 0.0f);
        drawEllipse(e.x - 4, e.y + 2, 2, 2);
        drawEllipse(e.x + 3, e.y - 1, 2, 2);
    }
    else if (e.type == 4) { // slow perk (ice block)
        glColor3f(0.6f, 0.9f, 1.0f);
        glBegin(GL_QUADS);
            glVertex2f(e.x - 10, e.y - 10);
            glVertex2f(e.x + 10, e.y - 10);
            glVertex2f(e.x + 10, e.y + 10);
            glVertex2f(e.x - 10, e.y + 10);
        glEnd();
        glColor3f(0.0f, 0.0f, 0.0f);
        drawText("S", e.x - 3, e.y - 3);
    }
    else if (e.type == 5) { // big basket perk (green block)
        glColor3f(0.6f, 1.0f, 0.6f);
        glBegin(GL_QUADS);
            glVertex2f(e.x - 10, e.y - 10);
            glVertex2f(e.x + 10, e.y - 10);
            glVertex2f(e.x + 10, e.y + 10);
            glVertex2f(e.x - 10, e.y + 10);
        glEnd();
        glColor3f(0.0f, 0.0f, 0.0f);
        drawText("B", e.x - 3, e.y - 3);
    }
    else if (e.type == 6) { // extra time perk (clock)
        glColor3f(1.0f, 0.9f, 0.5f);
        glBegin(GL_QUADS);
            glVertex2f(e.x - 10, e.y - 10);
            glVertex2f(e.x + 10, e.y - 10);
            glVertex2f(e.x + 10, e.y + 10);
            glVertex2f(e.x - 10, e.y + 10);
        glEnd();
        glColor3f(0.0f, 0.0f, 0.0f);
        drawText("C", e.x - 3, e.y - 3);
    }
}

// -------------------- Egg Logic --------------------
void layNewEgg1(int v = 0) {
    if (gameState != PLAYING || paused) return;
    egg1.x = chickenX1;
    egg1.y = 160;
    // rand types weighted a bit: normal more likely
    int r = rand() % 100;
    if (r < 45) egg1.type = 0;         // normal
    else if (r < 65) egg1.type = 1;    // blue
    else if (r < 80) egg1.type = 2;    // golden
    else if (r < 90) egg1.type = 3;    // poop
    else if (r < 94) egg1.type = 4;    // slow perk
    else if (r < 98) egg1.type = 5;    // big perk
    else egg1.type = 6;                // time perk
    eggFalling1 = true;
    playEggLaySound();
}

void layNewEgg2(int v = 0) {
    if (gameState != PLAYING || paused) return;
    egg2.x = chickenX2;
    egg2.y = 160;
    // rand types weighted a bit: normal more likely
    int r = rand() % 100;
    if (r < 45) egg2.type = 0;         // normal
    else if (r < 65) egg2.type = 1;    // blue
    else if (r < 80) egg2.type = 2;    // golden
    else if (r < 90) egg2.type = 3;    // poop
    else if (r < 94) egg2.type = 4;    // slow perk
    else if (r < 98) egg2.type = 5;    // big perk
    else egg2.type = 6;                // time perk
    eggFalling2 = true;
    playEggLaySound();
}

void randomEggTimer1() {
    if (gameState != PLAYING || paused) return;
    int delay = 500 + rand() % 1200; // spawn between 0.5s and 1.7s
    glutTimerFunc(delay, layNewEgg1, 0);
}

void randomEggTimer2() {
    if (gameState != PLAYING || paused) return;
    int delay = 500 + rand() % 1200; // spawn between 0.5s and 1.7s
    glutTimerFunc(delay, layNewEgg2, 0);
}

void resetEgg1() {
    eggFalling1 = false;
    randomEggTimer1();
}

void resetEgg2() {
    eggFalling2 = false;
    randomEggTimer2();
}

// -------------------- Timer --------------------
void timer(int value) {
    if (gameState == PLAYING && !paused) {
        timeLeft--;
        if (timeLeft <= 0) {
            gameState = GAMEOVER;
            if (score > highScore) { highScore = score; saveHighScore(); }
            playGameOverSound();
        }
    }
    glutTimerFunc(1000, timer, 0);
}

// -------------------- Displays --------------------
void displayMenu() {
    glClearColor(0.25f, 0.88f, 0.82f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    drawCloud(-180, 180, 1.2f);
    drawCloud(0, 200, 1.0f);
    drawCloud(150, 180, 0.9f);
    drawText("   Catch The Eggs ", -100, 150);
    drawText("1. Start Game", -80, 80);
    drawText("2. Resume Game", -80, 40);
    drawText("3. High Score", -80, 0);
    drawText("4. Exit", -80, -40);
    drawText("5. Help", -80, -80);
    glutSwapBuffers();
}

void displayHighScore() {
    glClearColor(0.25f, 0.88f, 0.82f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    drawCloud(-180, 180, 1.2f);
    drawCloud(0, 200, 1.0f);
    drawCloud(150, 180, 0.9f);
    char buf[50];
    sprintf(buf, "High Score: %d", highScore);
    drawText(" HIGH SCORE ", -100, 100);
    drawText(buf, -60, 60);
    drawText("Press M to return to Menu", -120, -40);
    glutSwapBuffers();
}

void displayGame() {
    glClearColor(0.4f, 0.7f, 1.0f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    drawGrass();
    drawCloud(-180, 230, 1.2f);
    drawCloud(0, 250, 1.0f);
    drawCloud(160, 230, 0.9f);
    drawStick();
    drawChicken(chickenX1, 200);
    drawChicken(chickenX2, 200);
    drawBasket();
    if (eggFalling1) drawEgg(egg1);
    if (eggFalling2) drawEgg(egg2);
    char buf[80];
    sprintf(buf, "Score: %d", score);
    drawText(buf, -280, 260);
    sprintf(buf, "Time: %d", timeLeft);
    drawText(buf, 200, 260);

    // Show active perks and time remaining
    int now = glutGet(GLUT_ELAPSED_TIME);
    if (slowEndTime > now) {
        int secs = (slowEndTime - now) / 1000;
        sprintf(buf, "SlowFall: %ds", secs);
        drawText(buf, -50, 260);
    }
    if (bigEndTime > now) {
        int secs = (bigEndTime - now) / 1000;
        sprintf(buf, "BigBasket: %ds", secs);
        drawText(buf, 80, 260);
    }

    glutSwapBuffers();
}

void displayPaused() {
    glClear(GL_COLOR_BUFFER_BIT);
    drawText("== Game Paused ==", -80, 50);
    drawText("Press R to Resume", -80, 0);
    drawText("Press M for Menu", -80, -40);
    glutSwapBuffers();
}

void displayGameOver() {
    glClear(GL_COLOR_BUFFER_BIT);
    drawText("=== GAME OVER ===", -100, 50);
    char buf[50];
    sprintf(buf, "Your Score: %d", score);
    drawText(buf, -80, 10);
    sprintf(buf, "High Score: %d", highScore);
    drawText(buf, -80, -30);
    drawText("Press M for Menu", -80, -70);
    glutSwapBuffers();
}

void displayHelp() {
    glClearColor(0.25f, 0.88f, 0.82f, 1.0f); // Turquoise background
    glClear(GL_COLOR_BUFFER_BIT);

    // Clouds
    drawCloud(-150, 220, 1.1f);
    drawCloud(100, 200, 0.9f);

    drawText("=== HELP MENU ===", -90, 200);
    drawText("Controls:", -260, 150);
    drawText("← →   : Move basket left/right", -260, 120);
    drawText("Mouse : Move basket (passive)", -260, 90);
    drawText("P     : Pause the game", -260, 60);
    drawText("R     : Resume the game", -260, 30);
    drawText("M     : Return to menu", -260, 0);
    drawText("ESC   : Exit the game", -260, -30);

    drawText("Egg Types:", -260, -70);
    drawText("White Egg          → +1 point", -260, -100);
    drawText("Blue Egg          → +5 points", -260, -130);
    drawText("Golden Egg        → +10 points", -260, -160);
    drawText("Poop (brown)      → -10 points  (Don't catch)", -260, -190);

    drawText("Perks (blocks):", 20, -70);
    drawText("S (Light blue) -> Slow falling (temporary)", 20, -100);
    drawText("B (Green)      -> Bigger basket (temporary)", 20, -130);
    drawText("C (Yellow)     -> +10 extra seconds", 20, -160);

    drawText("Press M to return to Menu", -100, -220);
    glutSwapBuffers();
}

void display() {
    if (gameState == MENU) displayMenu();
    else if (gameState == PLAYING) displayGame();
    else if (gameState == PAUSED) displayPaused();
    else if (gameState == GAMEOVER) displayGameOver();
    else if (gameState == HIGHSCORE) displayHighScore();
    else if (gameState == HELP) displayHelp();
}

// -------------------- Update --------------------
void update(int value) {
    glowPhase += 0.05f; // for glowing effect

    // expire perks if needed
    int now = glutGet(GLUT_ELAPSED_TIME);
    if (bigEndTime > 0 && now >= bigEndTime) {
        basketWidth = bigOriginalWidth;
        bigEndTime = 0;
    }
    if (slowEndTime > 0 && now >= slowEndTime) {
        fallSpeed = 5;
        slowEndTime = 0;
    }

    if (gameState == PLAYING && !paused) {
        // chicken moves
        chickenX1 += chickenDir1 * 3;
        if (chickenX1 > 220 || chickenX1 < -220) chickenDir1 *= -1;

        chickenX2 += chickenDir2 * 3;
        if (chickenX2 > 220 || chickenX2 < -220) chickenDir2 *= -1;

        // Handle egg1 falling
        if (eggFalling1) {
            egg1.y -= fallSpeed;
            if (egg1.y < -300) resetEgg1();

            float eggBottom = egg1.y - 15;
            float basketTop = basketY + 5;
            if (eggBottom <= basketTop && eggBottom >= basketTop - 10) {
                if (egg1.x > basketX - basketWidth && egg1.x < basketX + basketWidth) {
                    // Caught - handle by type
                    if (egg1.type == 0) { score += 1; playEggCatchSound(); }
                    else if (egg1.type == 1) { score += 5; playEggCatchSound(); }
                    else if (egg1.type == 2) { score += 10; playEggCatchSound(); }
                    else if (egg1.type == 3) { score -= 10; if (score < 0) score = 0; playPoopSound(); }
                    else if (egg1.type == 4) { // slow perk
                        slowEndTime = glutGet(GLUT_ELAPSED_TIME) + 7000; // 7 seconds
                        fallSpeed = 2;
                        playPerkSound();
                    }
                    else if (egg1.type == 5) { // big basket
                        bigOriginalWidth = basketWidth;
                        basketWidth += 30;
                        if (basketWidth > 200) basketWidth = 200;
                        bigEndTime = glutGet(GLUT_ELAPSED_TIME) + 7000; // 7 seconds
                        playPerkSound();
                    }
                    else if (egg1.type == 6) { // extra time
                        timeLeft += 10;
                        playPerkSound();
                    }

                    // ensure basket bounds
                    if (basketWidth < 40) basketWidth = 40;
                    if (basketWidth > 200) basketWidth = 200;

                    resetEgg1();
                }
            }
        }

        // Handle egg2 falling
        if (eggFalling2) {
            egg2.y -= fallSpeed;
            if (egg2.y < -300) resetEgg2();

            float eggBottom = egg2.y - 15;
            float basketTop = basketY + 5;
            if (eggBottom <= basketTop && eggBottom >= basketTop - 10) {
                if (egg2.x > basketX - basketWidth && egg2.x < basketX + basketWidth) {
                    // Caught - handle by type
                    if (egg2.type == 0) { score += 1; playEggCatchSound(); }
                    else if (egg2.type == 1) { score += 5; playEggCatchSound(); }
                    else if (egg2.type == 2) { score += 10; playEggCatchSound(); }
                    else if (egg2.type == 3) { score -= 10; if (score < 0) score = 0; playPoopSound(); }
                    else if (egg2.type == 4) { // slow perk
                        slowEndTime = glutGet(GLUT_ELAPSED_TIME) + 7000; // 7 seconds
                        fallSpeed = 2;
                        playPerkSound();
                    }
                    else if (egg2.type == 5) { // big basket
                        bigOriginalWidth = basketWidth;
                        basketWidth += 30;
                        if (basketWidth > 200) basketWidth = 200;
                        bigEndTime = glutGet(GLUT_ELAPSED_TIME) + 7000; // 7 seconds
                        playPerkSound();
                    }
                    else if (egg2.type == 6) { // extra time
                        timeLeft += 10;
                        playPerkSound();
                    }

                    // ensure basket bounds
                    if (basketWidth < 40) basketWidth = 40;
                    if (basketWidth > 200) basketWidth = 200;

                    resetEgg2();
                }
            }
        }
    }
    glutPostRedisplay();
    glutTimerFunc(50, update, 0);
}

// -------------------- Controls --------------------
void keyboard(unsigned char key, int x, int y) {
    if (gameState == MENU) {
        if (key == '1') {
            score = 0; timeLeft = 100; paused = false;
            basketWidth = 60; bigOriginalWidth = 60;
            fallSpeed = 5;
            chickenX1 = -80; chickenX2 = 80;
            chickenDir1 = 1; chickenDir2 = -1;
            gameState = PLAYING; gameStarted = true;
            eggFalling1 = false; eggFalling2 = false;
            randomEggTimer1(); randomEggTimer2();
            playGameStartSound(); // Play sound when game starts
        }
        else if (key == '2') {
            if (gameStarted) {
                paused = false;
                gameState = PLAYING;
                playGameStartSound(); // Play sound when resuming
            }
        }
        else if (key == '3') { gameState = HIGHSCORE; glutPostRedisplay(); }
        else if (key == '4') exit(0);
        else if (key == '5') { gameState = HELP; glutPostRedisplay(); }
    }
    else if (gameState == PLAYING) {
        if (key == 'p' || key == 'P') { paused = true; gameState = PAUSED; }
        if (key == 27 || key == '4') exit(0);
    }
    else if (gameState == PAUSED) {
        if (key == 'r' || key == 'R') { paused = false; gameState = PLAYING; }
        if (key == 'm' || key == 'M') gameState = MENU;
    }
    else if (gameState == GAMEOVER) {
        if (key == 'm' || key == 'M') gameState = MENU;
    }
    else if (gameState == HIGHSCORE) {
        if (key == 'm' || key == 'M') { gameState = MENU; glutPostRedisplay(); }
    }
    else if (gameState == HELP) {
        if (key == 'm' || key == 'M') {
           gameState = MENU;
           glutPostRedisplay();
        }
    }
}

void specialKeys(int key, int x, int y) {
    if (gameState == PLAYING) {
        if (key == GLUT_KEY_LEFT) basketX -= 20;
        if (key == GLUT_KEY_RIGHT) basketX += 20;
        // FIXED: Proper boundary checking based on basket width
        if (basketX - basketWidth < -300) basketX = -300 + basketWidth;
        if (basketX + basketWidth > 300) basketX = 300 - basketWidth;
    }
}

// Mouse passive movement control (move basket with mouse)
void passiveMouseMovement(int mx, int my) {
    // Convert window coordinates to world coordinates
    int w = glutGet(GLUT_WINDOW_WIDTH);
    int h = glutGet(GLUT_WINDOW_HEIGHT);
    // map mx [0..w] to worldX [-300..300]
    float worldX = ((float)mx / (float)w) * 600.0f - 300.0f;
    basketX = (int)worldX;
    // FIXED: Proper boundary checking based on basket width
    if (basketX - basketWidth < -300) basketX = -300 + basketWidth;
    if (basketX + basketWidth > 300) basketX = 300 - basketWidth;
    glutPostRedisplay();
}

// -------------------- Init --------------------
void init() {
    glClearColor(0.4f, 0.7f, 1.0f, 1.0f);
    glMatrixMode(GL_PROJECTION);
    gluOrtho2D(-300, 300, -300, 300);
    srand((unsigned int)time(0));
    loadHighScore();
    glutTimerFunc(1000, timer, 0);
}

// -------------------- Main --------------------
int main(int argc, char** argv) {
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB);
    glutInitWindowSize(600, 600);
    glutCreateWindow("Catch The Eggs");
    init();
    glutDisplayFunc(display);
    glutKeyboardFunc(keyboard);
    glutSpecialFunc(specialKeys);
    glutPassiveMotionFunc(passiveMouseMovement); // mouse control
    glutTimerFunc(50, update, 0);
    glutMainLoop();
    return 0;
}
