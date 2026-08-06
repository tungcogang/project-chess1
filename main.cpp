// Chess Game with AI - Main File using FreeGLUT
// Compile with: -lfreeglut -lopengl32 -lglu32

#include <GL/freeglut.h>
#include <cstdlib>
#include <ctime>
#include <iostream>
#include "chess_game.h"

using namespace std;

// Biến toàn cục
ChessGame* chessGame = nullptr;
int windowWidth = 800;
int windowHeight = 600;
bool gameRunning = true;

// Khai báo nguyên mẫu hàm
void initializeGame();
void cleanup();
void display();
void reshape(int w, int h);
void keyboard(unsigned char key, int x, int y);
void specialKeys(int key, int x, int y);
void mouse(int button, int state, int x, int y);
void mouseMotion(int x, int y);
void timer(int value);
void drawText(float x, float y, const char* text);
void showMenu();

// Khởi tạo các thành phần trò chơi
void initializeGame() {
    srand(static_cast<unsigned>(time(0)));
    
    chessGame = new ChessGame();
    chessGame->initializeBoard();
    
    cout << "Chess Game Initialized!" << endl;
    cout << "Controls:" << endl;
    cout << "Left Click - Select/Move pieces" << endl;
    cout << "R - Reset game" << endl;
    cout << "N - New game" << endl;
    cout << "A - AI Move (if enabled)" << endl;
    cout << "ESC - Exit" << endl;
}

// Dọn dẹp tài nguyên
void cleanup() {
    if (chessGame) {
        delete chessGame;
        chessGame = nullptr;
    }
}

// Hàm callback hiển thị
void display() {
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glLoadIdentity();
    
    // Thiết lập phép chiếu orthographic
    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    gluOrtho2D(0, windowWidth, 0, windowHeight);
    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();
    
    // DEBUG: Vẽ hình vuông đỏ để test OpenGL
    glColor3f(1.0f, 0.0f, 0.0f);
    glBegin(GL_QUADS);
    glVertex2f(100, 100);
    glVertex2f(200, 100);
    glVertex2f(200, 200);
    glVertex2f(100, 200);
    glEnd();
    
    // Vẽ bàn cờ và quân cờ
    if (chessGame) {
        chessGame->render(windowWidth, windowHeight);
    }
    
    // Vẽ trạng thái trò chơi
    glColor3f(1.0f, 1.0f, 1.0f);
    drawText(10, windowHeight - 20, chessGame->getGameStateText().c_str());
    
    // Vẽ lượt hiện tại
    string turnText = chessGame->isWhiteTurn() ? "White's Turn" : "Black's Turn";
    glColor3f(1.0f, 1.0f, 0.0f);
    drawText(windowWidth - 150, windowHeight - 20, turnText.c_str());
    
    // Vẽ hướng dẫn
    glColor3f(0.7f, 0.7f, 0.7f);
    drawText(10, 20, "R:Reset N:New A:AI Move ESC:Exit");
    
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);
    glPopMatrix();
    
    glutSwapBuffers();
}

// Hàm callback thay đổi kích thước cửa sổ 
void reshape(int w, int h) {
    windowWidth = w;
    windowHeight = h;
    
    glViewport(0, 0, w, h);
    
    // KHÔNG DÙNG gluPerspective/gluLookAt - chỉ cần set viewport
    glutPostRedisplay();
}

// Hàm callback bàn phím
void keyboard(unsigned char key, int x, int y) {
    switch (key) {
        case 27:  // ESC
            cleanup();
            exit(0);
            break;
            
        case 'r':
        case 'R':
            if (chessGame) {
                chessGame->resetGame();
                cout << "Game Reset!" << endl;
            }
            break;
            
        case 'n':
        case 'N':
            if (chessGame) {
                chessGame->newGame();
                cout << "New Game Started!" << endl;
            }
            break;
            
        case 'a':
        case 'A':
            if (chessGame) {
                if (chessGame->makeAIMove()) {
                    cout << "AI made a move!" << endl;
                } else {
                    cout << "AI cannot move now!" << endl;
                }
            }
            break;
            
        case '1':
            if (chessGame) {
                chessGame->setGameMode(HUMAN_VS_HUMAN);
                cout << "Mode: Human vs Human" << endl;
            }
            break;
            
        case '2':
            if (chessGame) {
                chessGame->setGameMode(HUMAN_VS_AI);
                cout << "Mode: Human vs AI" << endl;
            }
            break;
    }
    
    glutPostRedisplay();
}

// Hàm callback phím đặc biệt
void specialKeys(int key, int x, int y) {
    switch (key) {
        case GLUT_KEY_F1:
            showMenu();
            break;
    }
    glutPostRedisplay();
}

// Hàm callback chuột
void mouse(int button, int state, int x, int y) {
    if (!chessGame) return;
    
    int glY = windowHeight - y;
    
    if (button == GLUT_LEFT_BUTTON && state == GLUT_DOWN) {
        if (chessGame->handleClick(x, glY, windowWidth, windowHeight)) {
            if (chessGame->getGameMode() == HUMAN_VS_AI && 
                !chessGame->isWhiteTurn() && 
                !chessGame->isGameOver()) {
                chessGame->makeAIMove();
            }
        }
    }
    glutPostRedisplay();
}

// Hàm callback di chuyển chuột
void mouseMotion(int x, int y) {
    if (!chessGame) return;
    
    int glY = windowHeight - y;
    chessGame->handleMouseMotion(x, glY, windowWidth, windowHeight);
    glutPostRedisplay();
}

// Timer
void timer(int value) {
    if (chessGame && gameRunning) {
        glutPostRedisplay();
        glutTimerFunc(100, timer, 0);
    }
}

// Vẽ text
void drawText(float x, float y, const char* text) {
    glRasterPos2f(x, y);
    for (const char* c = text; *c != '\0'; c++) {
        glutBitmapCharacter(GLUT_BITMAP_HELVETICA_12, *c);
    }
}

// Menu
void showMenu() {
    cout << "\n=== CHESS GAME MENU ===" << endl;
    cout << "1. Human vs Human" << endl;
    cout << "2. Human vs AI" << endl;
    cout << "R. Reset Game" << endl;
    cout << "N. New Game" << endl;
    cout << "A. AI Move (if applicable)" << endl;
    cout << "ESC. Exit" << endl;
    cout << "Left Click: Select and move pieces" << endl;
    cout << "=====================\n" << endl;
}

// Main
int main(int argc, char** argv) {
    // Khởi tạo GLUT
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH);
    glutInitWindowSize(windowWidth, windowHeight);
    glutInitWindowPosition(100, 100);
    glutCreateWindow("Chess Game with AI - FreeGLUT");
    
    // Khởi tạo OpenGL - ĐƠN GIẢN HÓA
    glClearColor(0.1f, 0.1f, 0.2f, 1.0f);
    glDisable(GL_DEPTH_TEST);    // Tắt depth test cho 2D
    glDisable(GL_LIGHTING);      // Tắt lighting
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    
    // Khởi tạo game
    initializeGame();
    
    // Đăng ký callback
    glutDisplayFunc(display);
    glutReshapeFunc(reshape);
    glutKeyboardFunc(keyboard);
    glutSpecialFunc(specialKeys);
    glutMouseFunc(mouse);
    glutMotionFunc(mouseMotion);
    glutTimerFunc(100, timer, 0);
    
    showMenu();
    
    glutMainLoop();
    
    cleanup();
    return 0;
}