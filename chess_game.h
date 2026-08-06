#ifndef CHESS_GAME_H
#define CHESS_GAME_H

#include "board.h"  // QUAN TRỌNG: Include board.h để dùng các enum/struct từ đó
#include <vector>
#include <string>

// Forward declarations
class ChessRenderer;
class AIEngine;
struct Color;

// ==================== ENUMS & STRUCTS (CHỈ GIỮ NHỮNG THỨ KHÔNG CÓ TRONG BOARD.H) ====================

// Chế độ chơi (KHÔNG CÓ trong board.h)
enum GameMode {
    HUMAN_VS_HUMAN,  // Người vs Người
    HUMAN_VS_AI      // Người vs AI (AI luôn là ĐEN)
};

// Trạng thái game (KHÔNG CÓ trong board.h)
enum GameState {
    PLAYING,          // Đang chơi
    CHECK,           // Chiếu
    CHECKMATE,       // Chiếu hết
    STALEMATE,       // Hòa (hết nước đi)
    DRAW             // Hòa (theo luật)
};

// ==================== CHESS GAME CLASS ====================

class ChessGame {
private:
    // Các thành phần mới
    Board* board;
    ChessRenderer* renderer;
    AIEngine* aiEngine;
    
    // Biến game
    GameMode gameMode;
    GameState gameState;
    PieceColor currentTurn;  // Lấy từ board.h
    
    // Tương tác
    Position selectedPiece;  // Lấy từ board.h
    Position draggingSquare; // Lấy từ board.h
    std::vector<Position> validMoves; // Position từ board.h
    bool isPieceSelected;
    bool isDragging;
    int dragX, dragY;
    
    // AI
    bool aiThinking;
    bool aiMovePending;
    Move pendingAIMove;  // Lấy từ board.h
    
    // Lịch sử
    std::vector<Move> moveHistory;  // Move từ board.h
    
    // Hàm private
    void switchTurn();
    void updateGameState();
    bool makeMove(const Move& move);
    void startAIMove();
    
public:
    // Constructor/Destructor
    ChessGame();
    ~ChessGame();
    
    // Khởi tạo
    void initializeBoard();
    void resetGame();
    void newGame();
    
    // Game control
    bool handleClick(int x, int y, int windowWidth, int windowHeight);
    bool handleMouseMotion(int x, int y, int windowWidth, int windowHeight);
    bool makeAIMove();
    void update(int windowWidth, int windowHeight);
    
    // Vẽ
    void render(int windowWidth, int windowHeight);
    
    // Getters
    GameMode getGameMode() const { return gameMode; }
    GameState getGameState() const { return gameState; }
    bool isWhiteTurn() const { return currentTurn == WHITE; }  // WHITE từ board.h
    bool isGameOver() const;
    std::string getGameStateText() const;
    
    // Các hàm delegate đến Board object
    Position getEnPassantTarget() const { return board->getEnPassantTarget(); }
    int getMaterialScore(PieceColor color) const { return board->getMaterialScore(color); }
    std::vector<Move> getAllValidMoves(PieceColor color) const { return board->getAllValidMoves(color); }
    Position findKing(PieceColor color) const { return board->findKing(color); }
    ChessPiece getPiece(const Position& pos) const { return board->getPiece(pos); }
    ChessPiece getPiece(int row, int col) const { return board->getPiece(row, col); }
    std::string getFEN() const { return board->getFEN(); }
    bool isInCheck(PieceColor color) const { return board->isInCheck(color); }
    bool isCheckmate(PieceColor color) const { return board->isCheckmate(color); }
    bool isStalemate(PieceColor color) const { return board->isStalemate(color); }
    bool isDraw() const { return board->isDraw(); }
    int evaluate() const { return board->evaluate(); }
    
    // Setters
    void setGameMode(GameMode mode);
    void setAIDifficulty(int difficulty);
    void setSelectedSquare(const Position& pos) { selectedPiece = pos; }
    void setValidMoves(const std::vector<Position>& moves) { validMoves = moves; }
    void setLastMove(const Position& from, const Position& to);
    
    // Debug/Test
    void printBoard() const;
    void printDebugInfo() const;
    
    // Helper
    Position screenToBoard(int x, int y, int windowWidth, int windowHeight) const;
    void boardToScreen(const Position& boardPos, int windowWidth, int windowHeight, 
                       int& screenX, int& screenY) const;
};

#endif // CHESS_GAME_H