#include "graphics.h"
#include <cmath>
#include <algorithm>
#include <sstream>

using namespace std;

// ==================== TEXT RENDERER ====================

void TextRenderer::drawString(float x, float y, const char* string, void* font) {
    glRasterPos2f(x, y);
    for (const char* c = string; *c != '\0'; c++) {
        glutBitmapCharacter(font, *c);
    }
}

void TextRenderer::drawStringCentered(float x, float y, const char* string, void* font) {
    int width = getStringWidth(string, font);
    drawString(x - width / 2, y, string, font);
}

int TextRenderer::getStringWidth(const char* string, void* font) {
    int width = 0;
    for (const char* c = string; *c != '\0'; c++) {
        width += glutBitmapWidth(font, *c);
    }
    return width;
}

int TextRenderer::getFontHeight(void* font) {
    if (font == GLUT_BITMAP_HELVETICA_10) return 12;
    if (font == GLUT_BITMAP_HELVETICA_12) return 14;
    if (font == GLUT_BITMAP_HELVETICA_18) return 20;
    if (font == GLUT_BITMAP_TIMES_ROMAN_24) return 28;
    return 14; // Mặc định
}

// ==================== COLOR UTILITIES ====================

Color ColorUtils::HSVtoRGB(float h, float s, float v, float a) {
    h = fmod(h, 360.0f);
    if (h < 0) h += 360.0f;
    s = max(0.0f, min(1.0f, s));
    v = max(0.0f, min(1.0f, v));
    
    float c = v * s;
    float x = c * (1.0f - fabs(fmod(h / 60.0f, 2.0f) - 1.0f));
    float m = v - c;
    
    float r, g, b;
    if (h < 60) {
        r = c; g = x; b = 0;
    } else if (h < 120) {
        r = x; g = c; b = 0;
    } else if (h < 180) {
        r = 0; g = c; b = x;
    } else if (h < 240) {
        r = 0; g = x; b = c;
    } else if (h < 300) {
        r = x; g = 0; b = c;
    } else {
        r = c; g = 0; b = x;
    }
    
    return Color(r + m, g + m, b + m, a);
}

Color ColorUtils::blend(const Color& c1, const Color& c2, float t) {
    t = max(0.0f, min(1.0f, t));
    return Color(
        c1.r * (1 - t) + c2.r * t,
        c1.g * (1 - t) + c2.g * t,
        c1.b * (1 - t) + c2.b * t,
        c1.a * (1 - t) + c2.a * t
    );
}

Color ColorUtils::darken(const Color& c, float factor) {
    factor = max(0.0f, min(1.0f, factor));
    return Color(c.r * (1 - factor), c.g * (1 - factor), c.b * (1 - factor), c.a);
}

Color ColorUtils::lighten(const Color& c, float factor) {
    factor = max(0.0f, min(1.0f, factor));
    return Color(
        c.r + (1 - c.r) * factor,
        c.g + (1 - c.g) * factor,
        c.b + (1 - c.b) * factor,
        c.a
    );
}

Color ColorUtils::getGradientColor(float t, const Color& start, const Color& end) {
    return blend(start, end, t);
}

// ==================== ANIMATION ====================

Animation::Animation() 
    : startValue(0), endValue(0), currentValue(0), 
      duration(0), elapsedTime(0), playing(false), loop(false) {}

void Animation::start(float from, float to, float dur, bool l) {
    startValue = from;
    endValue = to;
    currentValue = from;
    duration = dur;
    elapsedTime = 0;
    playing = true;
    loop = l;
}

void Animation::stop() {
    playing = false;
    elapsedTime = duration;
}

void Animation::update(float deltaTime) {
    if (!playing) return;
    
    elapsedTime += deltaTime;
    
    if (loop) {
        elapsedTime = fmod(elapsedTime, duration);
    } else if (elapsedTime > duration) {
        elapsedTime = duration;
        playing = false;
    }
    
    float t = elapsedTime / duration;
    t = easeInOutQuad(t); // Có thể thay đổi easing function
    
    currentValue = startValue + (endValue - startValue) * t;
}

// Easing functions
float Animation::linear(float t) { return t; }
float Animation::easeInQuad(float t) { return t * t; }
float Animation::easeOutQuad(float t) { return t * (2 - t); }
float Animation::easeInOutQuad(float t) { 
    return t < 0.5 ? 2 * t * t : -1 + (4 - 2 * t) * t; 
}
float Animation::easeInCubic(float t) { return t * t * t; }
float Animation::easeOutCubic(float t) { return (--t) * t * t + 1; }
float Animation::easeInOutCubic(float t) { 
    return t < 0.5 ? 4 * t * t * t : (t - 1) * (2 * t - 2) * (2 * t - 2) + 1; 
}

// ==================== CHESS RENDERER ====================

ChessRenderer::ChessRenderer() 
    : windowWidth(800), windowHeight(600),
      cellSize(0), lightSquareColor(Color::LightSquare()),
      darkSquareColor(Color::DarkSquare()),
      selectedSquare(-1, -1), draggingSquare(-1, -1),
      showCoordinates(true), showValidMoves(true),
      showLastMove(true), animateMoves(true),
      animationProgress(0), useTextures(false),
      smallFont(GLUT_BITMAP_HELVETICA_10),
      mediumFont(GLUT_BITMAP_HELVETICA_12),
      largeFont(GLUT_BITMAP_HELVETICA_18) {
    
    // Khởi tạo texture
    memset(pieceTextures, 0, sizeof(pieceTextures));
}

ChessRenderer::~ChessRenderer() {
    releaseTextures();
}

// Khởi tạo renderer
void ChessRenderer::initialize(int width, int height) {
    windowWidth = width;
    windowHeight = height;
    resize(width, height);
}

// Xử lý thay đổi kích thước cửa sổ
void ChessRenderer::resize(int width, int height) {
    windowWidth = width;
    windowHeight = height;
    
    // Tính kích thước bàn cờ (chiếm 80% chiều nhỏ nhất)
    int boardSize = min(width, height) * 0.8f;
    cellSize = boardSize / 8;
    
    // Căn giữa bàn cờ
    int boardX = (width - boardSize) / 2;
    int boardY = (height - boardSize) / 2;
    
    boardRect = Rect(boardX, boardY, boardSize, boardSize);
}

// Load texture (placeholder - có thể implement sau)
void ChessRenderer::loadTextures() {
    // Thực tế cần load ảnh từ file
    useTextures = false; // Tạm thời tắt texture
}

void ChessRenderer::releaseTextures() {
    if (!useTextures) return;
    
    for (int color = 0; color < 2; color++) {
        for (int piece = 0; piece < 6; piece++) {
            if (pieceTextures[color][piece].id != 0) {
                glDeleteTextures(1, &pieceTextures[color][piece].id);
                pieceTextures[color][piece].id = 0;
            }
        }
    }
}

// Vẽ hình tròn
void ChessRenderer::drawCircle(float cx, float cy, float radius, int segments) {
    glBegin(GL_TRIANGLE_FAN);
    glVertex2f(cx, cy);
    for (int i = 0; i <= segments; i++) {
        float angle = 2.0f * 3.14159f * i / segments;
        float x = cx + cos(angle) * radius;
        float y = cy + sin(angle) * radius;
        glVertex2f(x, y);
    }
    glEnd();
}

// Vẽ hình chữ nhật bo góc
void ChessRenderer::drawRoundedRect(float x, float y, float width, float height, float radius, int segments) {
    // Vẽ 4 góc tròn + 4 hình chữ nhật
    glBegin(GL_TRIANGLE_FAN);
    
    // Góc trên trái
    for (int i = 0; i <= segments; i++) {
        float angle = 3.14159f + i * 3.14159f / (2 * segments);
        float px = x + radius + cos(angle) * radius;
        float py = y + height - radius + sin(angle) * radius;
        glVertex2f(px, py);
    }
    
    // Góc trên phải
    for (int i = 0; i <= segments; i++) {
        float angle = 3.14159f * 1.5f + i * 3.14159f / (2 * segments);
        float px = x + width - radius + cos(angle) * radius;
        float py = y + height - radius + sin(angle) * radius;
        glVertex2f(px, py);
    }
    
    // Góc dưới phải
    for (int i = 0; i <= segments; i++) {
        float angle = i * 3.14159f / (2 * segments);
        float px = x + width - radius + cos(angle) * radius;
        float py = y + radius + sin(angle) * radius;
        glVertex2f(px, py);
    }
    
    // Góc dưới trái
    for (int i = 0; i <= segments; i++) {
        float angle = 3.14159f / 2 + i * 3.14159f / (2 * segments);
        float px = x + radius + cos(angle) * radius;
        float py = y + radius + sin(angle) * radius;
        glVertex2f(px, py);
    }
    
    glEnd();
    
    // Vẽ phần trung tâm
    glBegin(GL_QUADS);
    glVertex2f(x + radius, y);
    glVertex2f(x + width - radius, y);
    glVertex2f(x + width - radius, y + height);
    glVertex2f(x + radius, y + height);
    
    glVertex2f(x, y + radius);
    glVertex2f(x + radius, y + radius);
    glVertex2f(x + radius, y + height - radius);
    glVertex2f(x, y + height - radius);
    
    glVertex2f(x + width - radius, y + radius);
    glVertex2f(x + width, y + radius);
    glVertex2f(x + width, y + height - radius);
    glVertex2f(x + width - radius, y + height - radius);
    glEnd();
}

// Vẽ tam giác
void ChessRenderer::drawTriangle(float x1, float y1, float x2, float y2, float x3, float y3) {
    glBegin(GL_TRIANGLES);
    glVertex2f(x1, y1);
    glVertex2f(x2, y2);
    glVertex2f(x3, y3);
    glEnd();
}

// Vẽ hình lục giác
void ChessRenderer::drawHexagon(float cx, float cy, float radius) {
    glBegin(GL_TRIANGLE_FAN);
    glVertex2f(cx, cy);
    for (int i = 0; i <= 6; i++) {
        float angle = 2.0f * 3.14159f * i / 6;
        float x = cx + cos(angle) * radius;
        float y = cy + sin(angle) * radius;
        glVertex2f(x, y);
    }
    glEnd();
}

// Vẽ quân Tốt
void ChessRenderer::drawPawn(float x, float y, float size, const Color& color) {
    float baseRadius = size * 0.35f;
    float middleRadius = size * 0.25f;
    float topRadius = size * 0.15f;
    float height = size * 0.4f;
    
    glColor4f(color.r, color.g, color.b, color.a);
    
    // Đế
    drawCircle(x, y - height * 0.3f, baseRadius);
    
    // Thân
    glBegin(GL_QUADS);
    glVertex2f(x - middleRadius, y - height * 0.3f);
    glVertex2f(x + middleRadius, y - height * 0.3f);
    glVertex2f(x + topRadius, y + height * 0.3f);
    glVertex2f(x - topRadius, y + height * 0.3f);
    glEnd();
    
    // Đầu
    drawCircle(x, y + height * 0.5f, topRadius);
}

// Vẽ quân Xe
void ChessRenderer::drawRook(float x, float y, float size, const Color& color) {
    float halfSize = size * 0.4f;
    float quarterSize = size * 0.2f;
    
    glColor4f(color.r, color.g, color.b, color.a);
    
    // Thân
    glBegin(GL_QUADS);
    glVertex2f(x - halfSize, y - halfSize);
    glVertex2f(x + halfSize, y - halfSize);
    glVertex2f(x + halfSize, y + halfSize);
    glVertex2f(x - halfSize, y + halfSize);
    glEnd();
    
    // Cổ
    glBegin(GL_QUADS);
    glVertex2f(x - quarterSize, y + halfSize);
    glVertex2f(x + quarterSize, y + halfSize);
    glVertex2f(x + quarterSize, y + halfSize + quarterSize);
    glVertex2f(x - quarterSize, y + halfSize + quarterSize);
    glEnd();
    
    // Mái
    glBegin(GL_QUADS);
    glVertex2f(x - halfSize, y + halfSize + quarterSize);
    glVertex2f(x + halfSize, y + halfSize + quarterSize);
    glVertex2f(x + quarterSize, y + halfSize + quarterSize * 2);
    glVertex2f(x - quarterSize, y + halfSize + quarterSize * 2);
    glEnd();
}

// Vẽ quân Mã
void ChessRenderer::drawKnight(float x, float y, float size, const Color& color) {
    float halfSize = size * 0.4f;
    
    glColor4f(color.r, color.g, color.b, color.a);
    
    // Thân (hình chữ nhật nghiêng)
    glBegin(GL_QUADS);
    glVertex2f(x - halfSize, y - halfSize);
    glVertex2f(x + halfSize, y - halfSize * 0.5f);
    glVertex2f(x + halfSize * 0.5f, y + halfSize);
    glVertex2f(x - halfSize * 0.5f, y + halfSize * 0.5f);
    glEnd();
    
    // Cổ
    glBegin(GL_TRIANGLES);
    glVertex2f(x + halfSize * 0.2f, y + halfSize * 0.3f);
    glVertex2f(x + halfSize * 0.6f, y);
    glVertex2f(x + halfSize * 0.8f, y + halfSize * 0.4f);
    glEnd();
    
    // Tai
    drawTriangle(
        x + halfSize * 0.5f, y + halfSize * 0.7f,
        x + halfSize * 0.7f, y + halfSize * 0.6f,
        x + halfSize * 0.6f, y + halfSize * 0.9f
    );
}

// Vẽ quân Tượng
void ChessRenderer::drawBishop(float x, float y, float size, const Color& color) {
    float baseRadius = size * 0.35f;
    float middleRadius = size * 0.25f;
    float topRadius = size * 0.1f;
    
    glColor4f(color.r, color.g, color.b, color.a);
    
    // Đế
    drawCircle(x, y - size * 0.3f, baseRadius);
    
    // Thân (hình nón)
    glBegin(GL_TRIANGLE_FAN);
    glVertex2f(x, y + size * 0.3f);
    for (int i = 0; i <= 32; i++) {
        float angle = 2.0f * 3.14159f * i / 32;
        float radius = middleRadius - (middleRadius - topRadius) * (i / 32.0f);
        float px = x + cos(angle) * radius;
        float py = y - size * 0.3f + (size * 0.6f) * (i / 32.0f);
        glVertex2f(px, py);
    }
    glEnd();
    
    // Chỏm
    drawCircle(x, y + size * 0.35f, topRadius * 1.5f);
}

// Vẽ quân Hậu
void ChessRenderer::drawQueen(float x, float y, float size, const Color& color) {
    float baseRadius = size * 0.35f;
    float middleRadius = size * 0.25f;
    
    glColor4f(color.r, color.g, color.b, color.a);
    
    // Đế
    drawCircle(x, y - size * 0.25f, baseRadius);
    
    // Thân
    glBegin(GL_TRIANGLE_FAN);
    glVertex2f(x, y + size * 0.3f);
    for (int i = 0; i <= 8; i++) {
        float angle = 2.0f * 3.14159f * i / 8;
        float px = x + cos(angle) * middleRadius;
        float py = y - size * 0.25f + (size * 0.55f) * (i / 8.0f);
        glVertex2f(px, py);
    }
    glEnd();
    
    // Vương miện (3 chỏm)
    float crownY = y + size * 0.35f;
    drawCircle(x - size * 0.15f, crownY, size * 0.08f);
    drawCircle(x, crownY + size * 0.05f, size * 0.1f);
    drawCircle(x + size * 0.15f, crownY, size * 0.08f);
}

// Vẽ quân Vua
void ChessRenderer::drawKing(float x, float y, float size, const Color& color) {
    float baseRadius = size * 0.35f;
    float middleRadius = size * 0.25f;
    
    glColor4f(color.r, color.g, color.b, color.a);
    
    // Đế
    drawCircle(x, y - size * 0.25f, baseRadius);
    
    // Thân
    glBegin(GL_TRIANGLE_FAN);
    glVertex2f(x, y + size * 0.3f);
    for (int i = 0; i <= 8; i++) {
        float angle = 2.0f * 3.14159f * i / 8;
        float px = x + cos(angle) * middleRadius;
        float py = y - size * 0.25f + (size * 0.55f) * (i / 8.0f);
        glVertex2f(px, py);
    }
    glEnd();
    
    // Thập tự trên đỉnh
    float crossY = y + size * 0.4f;
    float crossSize = size * 0.12f;
    
    // Dọc
    glBegin(GL_QUADS);
    glVertex2f(x - crossSize * 0.2f, crossY - crossSize);
    glVertex2f(x + crossSize * 0.2f, crossY - crossSize);
    glVertex2f(x + crossSize * 0.2f, crossY + crossSize);
    glVertex2f(x - crossSize * 0.2f, crossY + crossSize);
    glEnd();
    
    // Ngang
    glBegin(GL_QUADS);
    glVertex2f(x - crossSize, crossY - crossSize * 0.2f);
    glVertex2f(x + crossSize, crossY - crossSize * 0.2f);
    glVertex2f(x + crossSize, crossY + crossSize * 0.2f);
    glVertex2f(x - crossSize, crossY + crossSize * 0.2f);
    glEnd();
}

// Vẽ quân cờ bằng texture (placeholder)
void ChessRenderer::drawPieceWithTexture(float x, float y, float size, PieceType type, PieceColor color) {
    // Tạm thời dùng vẽ primitive
    switch(type) {
        case PAWN:   drawPawn(x, y, size, (color == WHITE) ? Color::White() : Color::Black()); break;
        case ROOK:   drawRook(x, y, size, (color == WHITE) ? Color::White() : Color::Black()); break;
        case KNIGHT: drawKnight(x, y, size, (color == WHITE) ? Color::White() : Color::Black()); break;
        case BISHOP: drawBishop(x, y, size, (color == WHITE) ? Color::White() : Color::Black()); break;
        case QUEEN:  drawQueen(x, y, size, (color == WHITE) ? Color::White() : Color::Black()); break;
        case KING:   drawKing(x, y, size, (color == WHITE) ? Color::White() : Color::Black()); break;
        default: break;
    }
}

// Render chính
void ChessRenderer::render(const Board& board) {
    // Lưu ma trận hiện tại
    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    gluOrtho2D(0, windowWidth, 0, windowHeight);
    
    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();
    
    // Vẽ các thành phần
    renderBoard();
    renderSpecialEffects(board);
    renderPieces(board);
    renderUI(board);
    
    // Khôi phục ma trận
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);
    glPopMatrix();
}

// Vẽ bàn cờ
void ChessRenderer::renderBoard() {
    // Vẽ nền bàn cờ
    glColor4f(0.2f, 0.2f, 0.3f, 1.0f);
    glBegin(GL_QUADS);
    glVertex2i(boardRect.x - 10, boardRect.y - 10);
    glVertex2i(boardRect.x + boardRect.width + 10, boardRect.y - 10);
    glVertex2i(boardRect.x + boardRect.width + 10, boardRect.y + boardRect.height + 10);
    glVertex2i(boardRect.x - 10, boardRect.y + boardRect.height + 10);
    glEnd();
    
    // Vẽ các ô cờ
    for (int row = 0; row < 8; row++) {
        for (int col = 0; col < 8; col++) {
            int x = boardRect.x + col * cellSize;
            int y = boardRect.y + (7 - row) * cellSize; // Đảo ngược row để hàng 0 ở dưới
            
            // Chọn màu ô
            if ((row + col) % 2 == 0) {
                glColor4f(lightSquareColor.r, lightSquareColor.g, lightSquareColor.b, lightSquareColor.a);
            } else {
                glColor4f(darkSquareColor.r, darkSquareColor.g, darkSquareColor.b, darkSquareColor.a);
            }
            
            // Vẽ ô
            glBegin(GL_QUADS);
            glVertex2i(x, y);
            glVertex2i(x + cellSize, y);
            glVertex2i(x + cellSize, y + cellSize);
            glVertex2i(x, y + cellSize);
            glEnd();
        }
    }
    
    // Vẽ tọa độ nếu bật
    if (showCoordinates) {
        glColor3f(0.9f, 0.9f, 0.9f);
        
        // Vẽ chữ cái (a-h) dưới các cột
        for (int col = 0; col < 8; col++) {
            int x = boardRect.x + col * cellSize + cellSize / 2;
            int y = boardRect.y - 15;
            char file = 'a' + col;
            string fileStr(1, file);
            drawCenteredText(x, y, fileStr, Color::White(), FONT_SMALL);
        }
        
        // Vẽ số (1-8) bên trái các hàng
        for (int row = 0; row < 8; row++) {
            int x = boardRect.x - 15;
            int y = boardRect.y + (7 - row) * cellSize + cellSize / 2;
            string rankStr = to_string(row + 1);
            drawCenteredText(x, y, rankStr, Color::White(), FONT_SMALL);
        }
    }
}

// Vẽ quân cờ
void ChessRenderer::renderPieces(const Board& board) {
    for (int row = 0; row < 8; row++) {
        for (int col = 0; col < 8; col++) {
            ChessPiece piece = board.getPiece(row, col);
            if (piece.isEmpty()) continue;
            
            // Tính vị trí màn hình
            int screenX, screenY;
            Position boardPos(row, col);
            boardToScreen(boardPos, screenX, screenY);
            
            // Nếu đang kéo quân này, bỏ qua (sẽ vẽ ở vị trí chuột)
            if (draggingSquare.isValid() && draggingSquare == boardPos) {
                continue;
            }
            
            // Chọn màu
            Color pieceColor = (piece.color == WHITE) ? Color::White() : Color(0.2f, 0.2f, 0.2f);
            
            // Nếu quân đang được chọn, làm sáng lên
            if (selectedSquare.isValid() && selectedSquare == boardPos) {
                pieceColor = ColorUtils::lighten(pieceColor, 0.3f);
            }
            
            // Vẽ quân cờ
            if (useTextures && pieceTextures[piece.color][piece.type - 1].id != 0) {
                drawPieceWithTexture(screenX, screenY, cellSize * 0.8f, piece.type, piece.color);
            } else {
                // Dùng primitive
                switch(piece.type) {
                    case PAWN:   drawPawn(screenX, screenY, cellSize * 0.8f, pieceColor); break;
                    case ROOK:   drawRook(screenX, screenY, cellSize * 0.8f, pieceColor); break;
                    case KNIGHT: drawKnight(screenX, screenY, cellSize * 0.8f, pieceColor); break;
                    case BISHOP: drawBishop(screenX, screenY, cellSize * 0.8f, pieceColor); break;
                    case QUEEN:  drawQueen(screenX, screenY, cellSize * 0.8f, pieceColor); break;
                    case KING:   drawKing(screenX, screenY, cellSize * 0.8f, pieceColor); break;
                    default: break;
                }
            }
            
            // Vẽ ký hiệu chữ (đơn giản)
            glColor3f(1 - pieceColor.r, 1 - pieceColor.g, 1 - pieceColor.b); // Màu đối lập
            char symbol = piece.getSymbol();
            string symbolStr(1, symbol);
            drawCenteredText(screenX, screenY - 3, symbolStr, 
                            (piece.color == WHITE) ? Color::Black() : Color::White(), 
                            FONT_MEDIUM);
        }
    }
    
    // Vẽ quân cờ đang được kéo
    if (draggingSquare.isValid()) {
        ChessPiece piece = board.getPiece(draggingSquare.row, draggingSquare.col);
        if (!piece.isEmpty()) {
            // Lấy vị trí chuột (giả sử có biến global)
            // Ở đây dùng vị trí giữa ô
            int screenX, screenY;
            boardToScreen(draggingSquare, screenX, screenY);
            
            Color pieceColor = (piece.color == WHITE) ? Color::White() : Color(0.2f, 0.2f, 0.2f);
            pieceColor.a = 0.7f; // Trong suốt
            
            // Vẽ với độ trong suốt
            glEnable(GL_BLEND);
            glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
            
            switch(piece.type) {
                case PAWN:   drawPawn(screenX, screenY, cellSize * 0.8f, pieceColor); break;
                case ROOK:   drawRook(screenX, screenY, cellSize * 0.8f, pieceColor); break;
                case KNIGHT: drawKnight(screenX, screenY, cellSize * 0.8f, pieceColor); break;
                case BISHOP: drawBishop(screenX, screenY, cellSize * 0.8f, pieceColor); break;
                case QUEEN:  drawQueen(screenX, screenY, cellSize * 0.8f, pieceColor); break;
                case KING:   drawKing(screenX, screenY, cellSize * 0.8f, pieceColor); break;
                default: break;
            }
            
            glDisable(GL_BLEND);
        }
    }
}

// Vẽ hiệu ứng đặc biệt
void ChessRenderer::renderSpecialEffects(const Board& board) {
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    
    // Vẽ ô được chọn
    if (selectedSquare.isValid()) {
        drawSelectionEffect(selectedSquare);
    }
    
    // Vẽ các nước đi hợp lệ
    if (showValidMoves && !validMoves.empty()) {
        for (const Position& pos : validMoves) {
            drawValidMoveEffect(pos);
        }
    }
    
    // Vẽ nước đi cuối
    if (showLastMove && lastMoveFrom.isValid() && lastMoveTo.isValid()) {
        drawLastMoveEffect(lastMoveFrom, lastMoveTo);
    }
    
    // Vẽ hiệu ứng chiếu
    if (board.isInCheck(board.getCurrentTurn())) {
        Position kingPos = board.findKing(board.getCurrentTurn());
        if (kingPos.isValid()) {
            drawCheckEffect(kingPos);
        }
    }
    
    // Vẽ animation di chuyển
    if (animateMoves && animationProgress > 0 && animationProgress < 1) {
        if (lastMoveFrom.isValid() && lastMoveTo.isValid()) {
            drawAnimation(lastMoveFrom, lastMoveTo, animationProgress);
        }
    }
    
    glDisable(GL_BLEND);
}

// Vẽ UI
void ChessRenderer::renderUI(const Board& board) {
    // Vẽ thông tin game
    int infoX = boardRect.x + boardRect.width + 20;
    int infoY = windowHeight - 50;
    
    // Lượt hiện tại
    string turnText = "Lượt: " + string((board.getCurrentTurn() == WHITE) ? "TRẮNG" : "ĐEN");
    drawText(infoX, infoY, turnText, 
             (board.getCurrentTurn() == WHITE) ? Color::White() : Color::Black(), 
             FONT_MEDIUM);
    
    // Trạng thái game
    infoY -= 30;
    string stateText = "Trạng thái: ";
    if (board.isCheckmate(board.getCurrentTurn())) {
        stateText += "CHIẾU HẾT!";
        drawText(infoX, infoY, stateText, Color::Red(), FONT_MEDIUM);
    } else if (board.isInCheck(board.getCurrentTurn())) {
        stateText += "CHIẾU";
        drawText(infoX, infoY, stateText, Color(1, 0.5f, 0), FONT_MEDIUM);
    } else if (board.isStalemate(board.getCurrentTurn())) {
        stateText += "HÒA";
        drawText(infoX, infoY, stateText, Color::Yellow(), FONT_MEDIUM);
    } else {
        stateText += "ĐANG CHƠI";
        drawText(infoX, infoY, stateText, Color::Green(), FONT_MEDIUM);
    }
    
    // Điểm số (cho AI)
    infoY -= 30;
    int whiteScore = board.getMaterialScore(WHITE);
    int blackScore = board.getMaterialScore(BLACK);
    string scoreText = "Điểm: Trắng " + to_string(whiteScore) + " - Đen " + to_string(blackScore);
    drawText(infoX, infoY, scoreText, Color::Cyan(), FONT_SMALL);
    
    // Hướng dẫn
    infoY = boardRect.y - 40;
    string helpText = "Click chọn quân • Kéo để di chuyển • R: Reset • N: Mới • A: AI move";
    drawText(boardRect.x, infoY, helpText, Color::Gray(0.8f), FONT_SMALL);
}

// Chuyển tọa độ màn hình sang bàn cờ
Position ChessRenderer::screenToBoard(int screenX, int screenY) const {
    // Kiểm tra có trong bàn cờ không
    if (!boardRect.contains(screenX, screenY)) {
        return Position(-1, -1);
    }
    
    // Tính tọa độ tương đối
    int relX = screenX - boardRect.x;
    int relY = screenY - boardRect.y;
    
    // Chuyển đổi sang row, col
    int col = relX / cellSize;
    int row = 7 - (relY / cellSize); // Đảo ngược row
    
    if (col >= 0 && col < 8 && row >= 0 && row < 8) {
        return Position(row, col);
    }
    
    return Position(-1, -1);
}

// Chuyển tọa độ bàn cờ sang màn hình
void ChessRenderer::boardToScreen(const Position& boardPos, int& screenX, int& screenY) const {
    if (!boardPos.isValid()) {
        screenX = screenY = 0;
        return;
    }
    
    screenX = boardRect.x + boardPos.col * cellSize + cellSize / 2;
    screenY = boardRect.y + (7 - boardPos.row) * cellSize + cellSize / 2;
}

// Vẽ text
void ChessRenderer::drawText(int x, int y, const string& text, const Color& color, FontSize size) {
    void* font;
    switch(size) {
        case FONT_SMALL: font = smallFont; break;
        case FONT_LARGE: font = largeFont; break;
        default: font = mediumFont; break;
    }
    
    glColor4f(color.r, color.g, color.b, color.a);
    TextRenderer::drawString(x, y, text.c_str(), font);
}

void ChessRenderer::drawCenteredText(int x, int y, const string& text, const Color& color, FontSize size) {
    void* font;
    switch(size) {
        case FONT_SMALL: font = smallFont; break;
        case FONT_LARGE: font = largeFont; break;
        default: font = mediumFont; break;
    }
    
    glColor4f(color.r, color.g, color.b, color.a);
    TextRenderer::drawStringCentered(x, y, text.c_str(), font);
}

// Vẽ nút
void ChessRenderer::drawButton(const Rect& rect, const string& text, bool hovered, bool pressed) {
    Color baseColor = Color(0.3f, 0.3f, 0.5f);
    Color textColor = Color::White();
    
    if (pressed) {
        baseColor = ColorUtils::darken(baseColor, 0.3f);
    } else if (hovered) {
        baseColor = ColorUtils::lighten(baseColor, 0.2f);
    }
    
    // Vẽ nền
    glColor4f(baseColor.r, baseColor.g, baseColor.b, baseColor.a);
    drawRoundedRect(rect.x, rect.y, rect.width, rect.height, 5.0f);
    
    // Vẽ viền
    glColor4f(0.9f, 0.9f, 0.9f, 1.0f);
    glLineWidth(1.0f);
    glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
    drawRoundedRect(rect.x, rect.y, rect.width, rect.height, 5.0f);
    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    
    // Vẽ text
    drawCenteredText(rect.x + rect.width / 2, rect.y + rect.height / 2 - 4, 
                     text, textColor, FONT_MEDIUM);
}

// Vẽ panel
void ChessRenderer::drawPanel(const Rect& rect, const Color& bgColor, float borderWidth) {
    // Vẽ nền
    glColor4f(bgColor.r, bgColor.g, bgColor.b, bgColor.a);
    glBegin(GL_QUADS);
    glVertex2i(rect.x, rect.y);
    glVertex2i(rect.x + rect.width, rect.y);
    glVertex2i(rect.x + rect.width, rect.y + rect.height);
    glVertex2i(rect.x, rect.y + rect.height);
    glEnd();
    
    // Vẽ viền
    if (borderWidth > 0) {
        glColor4f(bgColor.r * 0.7f, bgColor.g * 0.7f, bgColor.b * 0.7f, bgColor.a);
        glLineWidth(borderWidth);
        glBegin(GL_LINE_LOOP);
        glVertex2i(rect.x, rect.y);
        glVertex2i(rect.x + rect.width, rect.y);
        glVertex2i(rect.x + rect.width, rect.y + rect.height);
        glVertex2i(rect.x, rect.y + rect.height);
        glEnd();
    }
}

// Hiệu ứng chọn ô
void ChessRenderer::drawSelectionEffect(const Position& pos) {
    int x, y;
    boardToScreen(pos, x, y);
    float radius = cellSize * 0.45f;
    
    glColor4f(0.0f, 1.0f, 0.0f, 0.3f);
    drawCircle(x, y, radius);
    
    // Viền xung quanh
    glColor4f(0.0f, 1.0f, 0.0f, 0.6f);
    glLineWidth(2.0f);
    glBegin(GL_LINE_LOOP);
    for (int i = 0; i < 32; i++) {
        float angle = 2.0f * 3.14159f * i / 32;
        float px = x + cos(angle) * radius;
        float py = y + sin(angle) * radius;
        glVertex2f(px, py);
    }
    glEnd();
}

// Hiệu ứng nước đi hợp lệ
void ChessRenderer::drawValidMoveEffect(const Position& pos) {
    int x, y;
    boardToScreen(pos, x, y);
    float radius = cellSize * 0.2f;
    
    glColor4f(0.0f, 0.5f, 1.0f, 0.5f);
    drawCircle(x, y, radius);
}

// Hiệu ứng nước đi cuối
void ChessRenderer::drawLastMoveEffect(const Position& from, const Position& to) {
    int x1, y1, x2, y2;
    boardToScreen(from, x1, y1);
    boardToScreen(to, x2, y2);
    
    // Vẽ ô đi từ
    glColor4f(1.0f, 1.0f, 0.0f, 0.2f);
    float radius = cellSize * 0.45f;
    drawCircle(x1, y1, radius);
    
    // Vẽ ô đi đến
    drawCircle(x2, y2, radius);
    
    // Vẽ đường đi
    glColor4f(1.0f, 1.0f, 0.0f, 0.4f);
    glLineWidth(2.0f);
    glBegin(GL_LINES);
    glVertex2f(x1, y1);
    glVertex2f(x2, y2);
    glEnd();
}

// Hiệu ứng chiếu
void ChessRenderer::drawCheckEffect(const Position& pos) {
    int x, y;
    boardToScreen(pos, x, y);
    float radius = cellSize * 0.5f;
    
    // Vòng tròn nhấp nháy
    float pulse = 0.5f + 0.5f * sin(animationProgress * 10);
    
    glColor4f(1.0f, 0.0f, 0.0f, 0.3f * pulse);
    drawCircle(x, y, radius);
    
    // Viền đỏ
    glColor4f(1.0f, 0.0f, 0.0f, 0.7f);
    glLineWidth(3.0f);
    glBegin(GL_LINE_LOOP);
    for (int i = 0; i < 32; i++) {
        float angle = 2.0f * 3.14159f * i / 32;
        float px = x + cos(angle) * radius * 0.9f;
        float py = y + sin(angle) * radius * 0.9f;
        glVertex2f(px, py);
    }
    glEnd();
}

// Animation di chuyển
void ChessRenderer::drawAnimation(const Position& from, const Position& to, float progress) {
    int x1, y1, x2, y2;
    boardToScreen(from, x1, y1);
    boardToScreen(to, x2, y2);
    
    // Vị trí hiện tại của quân cờ đang di chuyển
    float currentX = x1 + (x2 - x1) * progress;
    float currentY = y1 + (y2 - y1) * progress;
    
    // Vẽ quân cờ ở vị trí trung gian
    glColor4f(0.0f, 1.0f, 1.0f, 0.7f);
    drawCircle(currentX, currentY, cellSize * 0.3f);
}

// Debug info
void ChessRenderer::drawDebugInfo(const Board& board) {
    int x = 10;
    int y = windowHeight - 100;
    
    drawText(x, y, "DEBUG INFO:", Color::Yellow(), FONT_SMALL);
    y -= 15;
    
    string fen = board.getFEN();
    drawText(x, y, "FEN: " + fen.substr(0, 40) + "...", Color::White(), FONT_SMALL);
    y -= 15;
    
    string moves = "Số nước đi: " + to_string(board.getMoveHistory().size());
    drawText(x, y, moves, Color::White(), FONT_SMALL);
    y -= 15;
    
    string eval = "Đánh giá: " + to_string(board.evaluate());
    drawText(x, y, eval, Color::White(), FONT_SMALL);
}