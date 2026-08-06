#ifndef GRAPHICS_H
#define GRAPHICS_H

#include "board.h"
#include <GL/freeglut.h>
#include <string>
#include <vector>

// ==================== CONSTANTS ====================

// Màu sắc
struct Color {
    float r, g, b, a;
    
    Color() : r(0), g(0), b(0), a(1) {}
    Color(float red, float green, float blue, float alpha = 1.0f) 
        : r(red), g(green), b(blue), a(alpha) {}
    
    // Màu định nghĩa sẵn
    static Color White() { return Color(1.0f, 1.0f, 1.0f); }
    static Color Black() { return Color(0.0f, 0.0f, 0.0f); }
    static Color Red() { return Color(1.0f, 0.0f, 0.0f); }
    static Color Green() { return Color(0.0f, 1.0f, 0.0f); }
    static Color Blue() { return Color(0.0f, 0.0f, 1.0f); }
    static Color Yellow() { return Color(1.0f, 1.0f, 0.0f); }
    static Color Cyan() { return Color(0.0f, 1.0f, 1.0f); }
    static Color Magenta() { return Color(1.0f, 0.0f, 1.0f); }
    static Color Gray(float brightness = 0.5f) { return Color(brightness, brightness, brightness); }
    
    // Màu bàn cờ
    static Color LightSquare() { return Color(0.93f, 0.82f, 0.65f); } // Màu be
    static Color DarkSquare() { return Color(0.54f, 0.27f, 0.07f); }  // Màu nâu
    static Color SelectedSquare() { return Color(0.0f, 1.0f, 0.0f, 0.3f); } // Xanh lá trong suốt
    static Color ValidMoveSquare() { return Color(0.0f, 0.5f, 1.0f, 0.3f); } // Xanh dương trong suốt
    static Color LastMoveSquare() { return Color(1.0f, 1.0f, 0.0f, 0.3f); } // Vàng trong suốt
    static Color CheckSquare() { return Color(1.0f, 0.0f, 0.0f, 0.3f); } // Đỏ trong suốt
};

// Vị trí và kích thước
struct Rect {
    int x, y, width, height;
    
    Rect() : x(0), y(0), width(0), height(0) {}
    Rect(int x_, int y_, int w_, int h_) : x(x_), y(y_), width(w_), height(h_) {}
    
    bool contains(int px, int py) const {
        return px >= x && px <= x + width && py >= y && py <= y + height;
    }
};

// Texture (nếu dùng texture cho quân cờ)
struct Texture {
    GLuint id;
    int width, height;
    
    Texture() : id(0), width(0), height(0) {}
};

// Phông chữ
enum FontSize {
    FONT_SMALL,
    FONT_MEDIUM,
    FONT_LARGE
};

// ==================== GRAPHICS RENDERER CLASS ====================

class ChessRenderer {
private:
    // Kích thước và vị trí
    int windowWidth, windowHeight;
    Rect boardRect;        // Hình chữ nhật chứa bàn cờ
    int cellSize;          // Kích thước 1 ô cờ
    
    // Màu sắc
    Color lightSquareColor;
    Color darkSquareColor;
    
    // Trạng thái vẽ
    Position selectedSquare;
    Position draggingSquare;
    std::vector<Position> validMoves;
    Position lastMoveFrom, lastMoveTo;
    Position checkPosition;
    
    // Hiệu ứng
    bool showCoordinates;
    bool showValidMoves;
    bool showLastMove;
    bool animateMoves;
    float animationProgress; // 0.0 - 1.0
    
    // Texture (nếu dùng)
    Texture pieceTextures[2][6]; // [color][piece type]
    bool useTextures;
    
    // Phông chữ
    void* smallFont;
    void* mediumFont;
    void* largeFont;
    
    // Hàm helper vẽ hình học
    void drawCircle(float cx, float cy, float radius, int segments = 32);
    void drawRoundedRect(float x, float y, float width, float height, float radius, int segments = 8);
    void drawTriangle(float x1, float y1, float x2, float y2, float x3, float y3);
    void drawHexagon(float cx, float cy, float radius);
    
    // Hàm vẽ quân cờ bằng primitive
    void drawPawn(float x, float y, float size, const Color& color);
    void drawRook(float x, float y, float size, const Color& color);
    void drawKnight(float x, float y, float size, const Color& color);
    void drawBishop(float x, float y, float size, const Color& color);
    void drawQueen(float x, float y, float size, const Color& color);
    void drawKing(float x, float y, float size, const Color& color);
    
    // Hàm vẽ bằng texture
    void drawPieceWithTexture(float x, float y, float size, PieceType type, PieceColor color);
    
public:
    // Constructor/Destructor
    ChessRenderer();
    ~ChessRenderer();
    
    // Khởi tạo
    void initialize(int width, int height);
    void resize(int width, int height);
    void loadTextures();  // Load texture nếu dùng
    void releaseTextures();
    
    // Vẽ
    void render(const Board& board);
    void renderBoard();
    void renderPieces(const Board& board);
    void renderSpecialEffects(const Board& board);
    void renderUI(const Board& board);
    
    // Cập nhật trạng thái
    void setSelectedSquare(const Position& pos) { selectedSquare = pos; }
    void setDraggingSquare(const Position& pos) { draggingSquare = pos; }
    void setValidMoves(const std::vector<Position>& moves) { validMoves = moves; }
    void setLastMove(const Position& from, const Position& to) { lastMoveFrom = from; lastMoveTo = to; }
    void setCheckPosition(const Position& pos) { checkPosition = pos; }
    void setAnimationProgress(float progress) { animationProgress = progress; }
    
    // Cài đặt màu sắc
    void setLightSquareColor(const Color& color) { lightSquareColor = color; }
    void setDarkSquareColor(const Color& color) { darkSquareColor = color; }
    
    // Toggle options
    void toggleCoordinates(bool show) { showCoordinates = show; }
    void toggleValidMoves(bool show) { showValidMoves = show; }
    void toggleLastMove(bool show) { showLastMove = show; }
    void toggleAnimation(bool animate) { animateMoves = animate; }
    void toggleTextures(bool use) { useTextures = use; }
    
    // Chuyển đổi tọa độ
    Position screenToBoard(int screenX, int screenY) const;
    void boardToScreen(const Position& boardPos, int& screenX, int& screenY) const;
    Rect getBoardRect() const { return boardRect; }
    int getCellSize() const { return cellSize; }
    
    // Vẽ text
    void drawText(int x, int y, const std::string& text, const Color& color, FontSize size = FONT_MEDIUM);
    void drawCenteredText(int x, int y, const std::string& text, const Color& color, FontSize size = FONT_MEDIUM);
    
    // Vẽ nút và UI elements
    void drawButton(const Rect& rect, const std::string& text, bool hovered = false, bool pressed = false);
    void drawPanel(const Rect& rect, const Color& bgColor, float borderWidth = 1.0f);
    
    // Hiệu ứng
    void drawSelectionEffect(const Position& pos);
    void drawValidMoveEffect(const Position& pos);
    void drawLastMoveEffect(const Position& from, const Position& to);
    void drawCheckEffect(const Position& pos);
    void drawAnimation(const Position& from, const Position& to, float progress);
    
    // Debug
    void drawDebugInfo(const Board& board);
};

// ==================== TEXT RENDERER (GLUT) ====================

class TextRenderer {
public:
    static void drawString(float x, float y, const char* string, void* font = GLUT_BITMAP_HELVETICA_12);
    static void drawStringCentered(float x, float y, const char* string, void* font = GLUT_BITMAP_HELVETICA_12);
    static int getStringWidth(const char* string, void* font = GLUT_BITMAP_HELVETICA_12);
    static int getFontHeight(void* font = GLUT_BITMAP_HELVETICA_12);
    
    // Fonts
    static void* getSmallFont() { return GLUT_BITMAP_HELVETICA_10; }
    static void* getMediumFont() { return GLUT_BITMAP_HELVETICA_12; }
    static void* getLargeFont() { return GLUT_BITMAP_HELVETICA_18; }
    static void* getBoldFont() { return GLUT_BITMAP_TIMES_ROMAN_24; }
};

// ==================== COLOR UTILITIES ====================

class ColorUtils {
public:
    // Chuyển đổi HSV sang RGB
    static Color HSVtoRGB(float h, float s, float v, float a = 1.0f);
    
    // Pha trộn màu
    static Color blend(const Color& c1, const Color& c2, float t);
    
    // Làm tối/sáng màu
    static Color darken(const Color& c, float factor);
    static Color lighten(const Color& c, float factor);
    
    // Tạo màu gradient
    static Color getGradientColor(float t, const Color& start, const Color& end);
};

// ==================== ANIMATION SYSTEM ====================

class Animation {
private:
    float startValue;
    float endValue;
    float currentValue;
    float duration;  // Thời gian (giây)
    float elapsedTime;
    bool playing;
    bool loop;
    
public:
    Animation();
    
    void start(float from, float to, float dur, bool loop = false);
    void stop();
    void update(float deltaTime);
    float getValue() const { return currentValue; }
    bool isPlaying() const { return playing; }
    bool isFinished() const { return elapsedTime >= duration && !loop; }
    
    // Easing functions
    static float linear(float t);
    static float easeInQuad(float t);
    static float easeOutQuad(float t);
    static float easeInOutQuad(float t);
    static float easeInCubic(float t);
    static float easeOutCubic(float t);
    static float easeInOutCubic(float t);
};

#endif // GRAPHICS_H