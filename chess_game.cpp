#include "chess_game.h"
#include "ai_engine.h"
#include "graphics.h"
#include <iostream>
#include <algorithm>
#include <cmath>
#include <sstream>

using namespace std;

// ==================== CHESS GAME IMPLEMENTATION ====================

// Constructor
ChessGame::ChessGame() {
    gameMode = HUMAN_VS_AI;
    gameState = PLAYING;
    currentTurn = WHITE;
    
    // Khởi tạo các thành phần mới
    board = new Board();
    renderer = new ChessRenderer();
    aiEngine = new AIEngine(AI_MEDIUM);
    renderer->initialize(800, 600);
    
    selectedPiece = Position(-1, -1);
    isPieceSelected = false;
    isDragging = false;
    dragX = dragY = 0;
    
    aiThinking = false;
    aiMovePending = false;
    pendingAIMove = Move();
}

// Destructor
ChessGame::~ChessGame() {
    delete board;
    delete renderer;
    delete aiEngine;
}

// Khởi tạo bàn cờ
void ChessGame::initializeBoard() {
    board->reset();
    moveHistory.clear();
    gameState = PLAYING;
    currentTurn = WHITE;
    selectedPiece = Position(-1, -1);
    isPieceSelected = false;
    isDragging = false;
    aiThinking = false;
    aiMovePending = false;
}

// Reset game
void ChessGame::resetGame() {
    initializeBoard();
}

// New game
void ChessGame::newGame() {
    initializeBoard();
}

// Chuyển lượt
void ChessGame::switchTurn() {
    currentTurn = (currentTurn == WHITE) ? BLACK : WHITE;
    board->setCurrentTurn(currentTurn);
}

// Cập nhật trạng thái game
void ChessGame::updateGameState() {
    if (board->isCheckmate(WHITE) || board->isCheckmate(BLACK)) {
        gameState = CHECKMATE;
    }
    else if (board->isStalemate(currentTurn) || board->isDraw()) {
        gameState = STALEMATE;
    }
    else if (board->isInCheck(currentTurn)) {
        gameState = CHECK;
    }
    else {
        gameState = PLAYING;
    }
}

// Xử lý click chuột
bool ChessGame::handleClick(int x, int y, int windowWidth, int windowHeight) {
    if (isGameOver() || aiThinking) return false;
    
    Position boardPos = renderer->screenToBoard(x, y);
    
    if (!boardPos.isValid()) {
        isPieceSelected = false;
        selectedPiece = Position(-1, -1);
        return false;
    }
    
    // Nếu đang kéo quân
    if (isDragging) {
        isDragging = false;
        
        if (isPieceSelected && selectedPiece.isValid()) {
            Move move(selectedPiece, boardPos);
            if (makeMove(move)) {
                isPieceSelected = false;
                selectedPiece = Position(-1, -1);
                
                // Nếu chế độ Human vs AI và đến lượt AI
                if (gameMode == HUMAN_VS_AI && currentTurn == BLACK && !isGameOver()) {
                    startAIMove();
                }
                
                return true;
            }
        }
        return false;
    }
    
    // Chọn quân cờ
    ChessPiece piece = board->getPiece(boardPos);
    
    // Nếu chưa chọn quân nào và click vào quân của mình
    if (!isPieceSelected && !piece.isEmpty() && piece.color == currentTurn) {
        // Chỉ cho phép chọn nếu đến lượt đúng người chơi
        if ((gameMode == HUMAN_VS_HUMAN) ||
            (gameMode == HUMAN_VS_AI && currentTurn == WHITE)) {
            isPieceSelected = true;
            selectedPiece = boardPos;
            dragX = x;
            dragY = y;
            
            // Lấy danh sách nước đi hợp lệ để highlight
            std::vector<Move> validMoves = board->getValidMovesFrom(selectedPiece);
            std::vector<Position> validPositions;
            for (const Move& move : validMoves) {
                validPositions.push_back(move.to);
            }
            renderer->setValidMoves(validPositions);
            
            return false;
        }
    }
    // Nếu đã chọn quân và click vào ô khác
    else if (isPieceSelected && selectedPiece.isValid()) {
        // Di chuyển quân
        Move move(selectedPiece, boardPos);
        if (makeMove(move)) {
            isPieceSelected = false;
            selectedPiece = Position(-1, -1);
            renderer->setValidMoves(std::vector<Position>());
            
            // Nếu chế độ Human vs AI và đến lượt AI
            if (gameMode == HUMAN_VS_AI && currentTurn == BLACK && !isGameOver()) {
                startAIMove();
            }
            
            return true;
        }
        // Nếu click vào quân khác cùng màu, chọn quân đó
        else if (!piece.isEmpty() && piece.color == currentTurn) {
            selectedPiece = boardPos;
            dragX = x;
            dragY = y;
            
            // Cập nhật valid moves cho quân mới
            std::vector<Move> validMoves = board->getValidMovesFrom(selectedPiece);
            std::vector<Position> validPositions;
            for (const Move& move : validMoves) {
                validPositions.push_back(move.to);
            }
            renderer->setValidMoves(validPositions);
            
            return false;
        }
        // Nếu click vào ô trống hoặc quân đối phương nhưng không hợp lệ
        else {
            isPieceSelected = false;
            selectedPiece = Position(-1, -1);
            renderer->setValidMoves(std::vector<Position>());
            return false;
        }
    }
    
    return false;
}

// Xử lý kéo chuột
bool ChessGame::handleMouseMotion(int x, int y, int windowWidth, int windowHeight) {
    if (isPieceSelected && selectedPiece.isValid() && !aiThinking) {
        ChessPiece piece = board->getPiece(selectedPiece);
        
        // Chỉ cho kéo nếu đến lượt
        if (!piece.isEmpty() && piece.color == currentTurn) {
            // Chỉ cho kéo trong chế độ Human vs Human
            // hoặc Human vs AI khi đến lượt người chơi
            if ((gameMode == HUMAN_VS_HUMAN) ||
                (gameMode == HUMAN_VS_AI && currentTurn == WHITE)) {
                isDragging = true;
                dragX = x;
                dragY = y;
                
                // Đặt vị trí kéo cho renderer
                Position screenPos(x, y);
                renderer->setDraggingSquare(screenPos);
                
                return true;
            }
        }
    }
    
    isDragging = false;
    renderer->setDraggingSquare(Position(-1, -1));
    return false;
}

// Thực hiện nước đi
bool ChessGame::makeMove(const Move& move) {
    if (!move.from.isValid() || !move.to.isValid()) {
        return false;
    }
    
    // Kiểm tra nước đi hợp lệ
    if (!board->isValidMove(move)) {
        return false;
    }
    
    // Sao lưu board để rollback nếu cần
    Board backupBoard;
    board->copyTo(backupBoard);
    
    // Thực hiện nước đi
    if (board->makeMove(move)) {
        // Cập nhật last move cho renderer
        renderer->setLastMove(move.from, move.to);
        
        // Cập nhật trạng thái
        switchTurn();
        updateGameState();
        
        // Thêm vào lịch sử
        moveHistory.push_back(move);
        
        // Cập nhật check position nếu có
        if (board->isInCheck(currentTurn)) {
            Position kingPos = board->findKing(currentTurn);
            renderer->setCheckPosition(kingPos);
        } else {
            renderer->setCheckPosition(Position(-1, -1));
        }
        
        return true;
    }
    
    return false;
}

// AI di chuyển
bool ChessGame::makeAIMove() {
    if (gameMode != HUMAN_VS_AI || currentTurn != BLACK || isGameOver() || aiThinking) {
        return false;
    }
    
    // Nếu có pending move, thực hiện nó
    if (aiMovePending && pendingAIMove.isValid()) {
        if (makeMove(pendingAIMove)) {
            aiMovePending = false;
            pendingAIMove = Move();
            return true;
        }
    }
    
    return false;
}

// Bắt đầu tính toán AI
void ChessGame::startAIMove() {
    if (gameMode != HUMAN_VS_AI || currentTurn != BLACK || isGameOver()) {
        return;
    }
    
    aiThinking = true;
    
    // Tạo thread để AI tính toán (giản lược, thực tế cần thread)
    // Ở đây tính toán trực tiếp nhưng blocking
    EvaluationResult result = aiEngine->findBestMove(*board, 3000);
    
    if (result.bestMove.isValid()) {
        pendingAIMove = result.bestMove;
        aiMovePending = true;
    }
    
    aiThinking = false;
}

// Update game
void ChessGame::update(int windowWidth, int windowHeight) {
    // Xử lý AI move nếu có
    if (aiMovePending) {
        makeAIMove();
    }
    
    // Cập nhật animation progress nếu có
    // (giản lược, thực tế cần timer)
}

// Vẽ game
void ChessGame::render(int windowWidth, int windowHeight) {
    // Cập nhật kích thước renderer
    renderer->resize(windowWidth, windowHeight);
    
    // Cập nhật selected square
    if (isPieceSelected) {
        renderer->setSelectedSquare(selectedPiece);
    } else {
        renderer->setSelectedSquare(Position(-1, -1));
    }
    
    // Render
    renderer->render(*board);
    
    // Vẽ thông báo AI đang suy nghĩ
    if (aiThinking) {
        renderer->drawCenteredText(windowWidth / 2, windowHeight - 40, 
                                  "AI đang suy nghĩ...", Color::Yellow(), FONT_MEDIUM);
    }
}

// Lấy trạng thái game dưới dạng text
std::string ChessGame::getGameStateText() const {
    if (board->isCheckmate(WHITE)) return "CHIẾU HẾT! ĐEN THẮNG!";
    if (board->isCheckmate(BLACK)) return "CHIẾU HẾT! TRẮNG THẮNG!";
    if (board->isStalemate(currentTurn)) return "HÒA (hết nước đi)";
    if (board->isDraw()) return "HÒA";
    if (board->isInCheck(currentTurn)) return "CHIẾU!";
    return "Đang chơi";
}

// In bàn cờ ra console (debug)
void ChessGame::printBoard() const {
    board->printBoard();
    cout << "\nChế độ: " << (gameMode == HUMAN_VS_HUMAN ? "Người vs Người" : "Người vs AI") << endl;
    cout << "Trạng thái: " << getGameStateText() << endl;
}

// Chuyển tọa độ màn hình sang tọa độ bàn cờ
Position ChessGame::screenToBoard(int x, int y, int windowWidth, int windowHeight) const {
    return renderer->screenToBoard(x, y);
}

// Chuyển tọa độ bàn cờ sang tọa độ màn hình
void ChessGame::boardToScreen(const Position& boardPos, int windowWidth, int windowHeight, 
                            int& screenX, int& screenY) const {
    renderer->boardToScreen(boardPos, screenX, screenY);
}

// Setters (các hàm không inline)
void ChessGame::setGameMode(GameMode mode) { 
    gameMode = mode; 
    if (mode == HUMAN_VS_HUMAN) {
        aiEngine->setDifficulty(AI_EASY);
    }
}

void ChessGame::setAIDifficulty(int difficulty) {
    AIDifficulty diff = static_cast<AIDifficulty>(difficulty);
    aiEngine->setDifficulty(diff);
}

void ChessGame::setLastMove(const Position& from, const Position& to) {
    renderer->setLastMove(from, to);
}

// Kiểm tra game over
bool ChessGame::isGameOver() const { 
    return gameState == CHECKMATE || gameState == STALEMATE || board->isDraw(); 
}

// Debug/Test
void ChessGame::printDebugInfo() const {
    cout << "\n=== Chess Game Debug ===" << endl;
    cout << "Game Mode: " << gameMode << endl;
    cout << "Game State: " << gameState << endl;
    cout << "Current Turn: " << (currentTurn == WHITE ? "WHITE" : "BLACK") << endl;
    cout << "Selected Piece: " << selectedPiece.toAlgebraic() << endl;  // SỬA: toAlgebraic() thay vì toString()
    cout << "Is Piece Selected: " << isPieceSelected << endl;
    cout << "Is Dragging: " << isDragging << endl;
    cout << "AI Thinking: " << aiThinking << endl;
    cout << "AI Move Pending: " << aiMovePending << endl;
    cout << "Move History Size: " << moveHistory.size() << endl;
}