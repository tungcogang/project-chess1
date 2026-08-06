#include "board.h"
#include <iostream>
#include <algorithm>
#include <sstream>
#include <cstring>

using namespace std;

// ==================== BOARD IMPLEMENTATION ====================

// Constructor
Board::Board() {
    initializeStandardBoard();
}

// Khởi tạo bàn cờ tiêu chuẩn
void Board::initializeStandardBoard() {
    clear();
    
    // Đặt quân TRẮNG (hàng 0,1 - a1, a2...)
    // Hàng 1: Tốt
    for (int col = 0; col < 8; col++) {
        board[1][col] = ChessPiece(PAWN, WHITE);
    }
    
    // Hàng 0: Các quân khác
    board[0][0] = ChessPiece(ROOK, WHITE);
    board[0][1] = ChessPiece(KNIGHT, WHITE);
    board[0][2] = ChessPiece(BISHOP, WHITE);
    board[0][3] = ChessPiece(QUEEN, WHITE);
    board[0][4] = ChessPiece(KING, WHITE);
    board[0][5] = ChessPiece(BISHOP, WHITE);
    board[0][6] = ChessPiece(KNIGHT, WHITE);
    board[0][7] = ChessPiece(ROOK, WHITE);
    
    // Đặt quân ĐEN (hàng 6,7 - a7, a8...)
    // Hàng 6: Tốt
    for (int col = 0; col < 8; col++) {
        board[6][col] = ChessPiece(PAWN, BLACK);
    }
    
    // Hàng 7: Các quân khác
    board[7][0] = ChessPiece(ROOK, BLACK);
    board[7][1] = ChessPiece(KNIGHT, BLACK);
    board[7][2] = ChessPiece(BISHOP, BLACK);
    board[7][3] = ChessPiece(QUEEN, BLACK);
    board[7][4] = ChessPiece(KING, BLACK);
    board[7][5] = ChessPiece(BISHOP, BLACK);
    board[7][6] = ChessPiece(KNIGHT, BLACK);
    board[7][7] = ChessPiece(ROOK, BLACK);
    
    // Khởi tạo các biến trạng thái
    currentTurn = WHITE;
    enPassantTarget = Position(-1, -1);
    halfMoveClock = 0;
    fullMoveNumber = 1;
    
    whiteCanCastleKingside = true;
    whiteCanCastleQueenside = true;
    blackCanCastleKingside = true;
    blackCanCastleQueenside = true;
    
    moveHistory.clear();
}

// Khởi tạo bàn cờ trống
void Board::initializeEmptyBoard() {
    clear();
    
    for (int row = 0; row < 8; row++) {
        for (int col = 0; col < 8; col++) {
            board[row][col] = ChessPiece();
        }
    }
    
    currentTurn = WHITE;
    enPassantTarget = Position(-1, -1);
    halfMoveClock = 0;
    fullMoveNumber = 1;
    
    whiteCanCastleKingside = false;
    whiteCanCastleQueenside = false;
    blackCanCastleKingside = false;
    blackCanCastleQueenside = false;
    
    moveHistory.clear();
}

// Reset về bàn cờ tiêu chuẩn
void Board::reset() {
    initializeStandardBoard();
}

// Xóa bàn cờ
void Board::clear() {
    for (int row = 0; row < 8; row++) {
        for (int col = 0; col < 8; col++) {
            board[row][col] = ChessPiece();
        }
    }
    
    currentTurn = WHITE;
    enPassantTarget = Position(-1, -1);
    halfMoveClock = 0;
    fullMoveNumber = 1;
    
    whiteCanCastleKingside = false;
    whiteCanCastleQueenside = false;
    blackCanCastleKingside = false;
    blackCanCastleQueenside = false;
    
    moveHistory.clear();
}

// Lấy quân cờ tại vị trí
ChessPiece Board::getPiece(const Position& pos) const {
    if (!pos.isValid()) return ChessPiece();
    return board[pos.row][pos.col];
}

ChessPiece Board::getPiece(int row, int col) const {
    if (row < 0 || row >= 8 || col < 0 || col >= 8) return ChessPiece();
    return board[row][col];
}

// Đặt quân cờ tại vị trí
void Board::setPiece(const Position& pos, const ChessPiece& piece) {
    if (pos.isValid()) {
        board[pos.row][pos.col] = piece;
    }
}

void Board::setPiece(int row, int col, const ChessPiece& piece) {
    if (row >= 0 && row < 8 && col >= 0 && col < 8) {
        board[row][col] = piece;
    }
}

// Kiểm tra ô có bị tấn công bởi màu nào đó không
bool Board::isSquareAttacked(const Position& pos, PieceColor attackerColor) const {
    if (!pos.isValid()) return false;
    
    // Kiểm tra tất cả các quân của màu tấn công
    for (int row = 0; row < 8; row++) {
        for (int col = 0; col < 8; col++) {
            ChessPiece piece = board[row][col];
            if (!piece.isEmpty() && piece.color == attackerColor) {
                Position attackerPos(row, col);
                
                // Kiểm tra nước đi của quân này đến ô đích
                Move testMove(attackerPos, pos);
                if (isValidMove(testMove)) {
                    return true;
                }
            }
        }
    }
    
    return false;
}

// Kiểm tra đường đi có bị chặn không
bool Board::isPathClear(const Position& from, const Position& to) const {
    if (!from.isValid() || !to.isValid()) return false;
    
    int rowDiff = to.row - from.row;
    int colDiff = to.col - from.col;
    int rowStep = (rowDiff == 0) ? 0 : (rowDiff > 0 ? 1 : -1);
    int colStep = (colDiff == 0) ? 0 : (colDiff > 0 ? 1 : -1);
    
    int currentRow = from.row + rowStep;
    int currentCol = from.col + colStep;
    
    while (currentRow != to.row || currentCol != to.col) {
        if (!board[currentRow][currentCol].isEmpty()) {
            return false;
        }
        currentRow += rowStep;
        currentCol += colStep;
    }
    
    return true;
}

// Tìm vua của màu nào đó
Position Board::findKing(PieceColor color) const {
    for (int row = 0; row < 8; row++) {
        for (int col = 0; col < 8; col++) {
            if (board[row][col].type == KING && board[row][col].color == color) {
                return Position(row, col);
            }
        }
    }
    return Position(-1, -1); // Không tìm thấy (không nên xảy ra)
}

// Kiểm tra vua có đang bị chiếu không
bool Board::isInCheck(PieceColor color) const {
    Position kingPos = findKing(color);
    if (!kingPos.isValid()) return false;
    
    PieceColor opponent = (color == WHITE) ? BLACK : WHITE;
    return isSquareAttacked(kingPos, opponent);
}

// Kiểm tra chiếu hết
bool Board::isCheckmate(PieceColor color) const {
    if (!isInCheck(color)) return false;
    
    // Kiểm tra xem có nước đi hợp lệ nào không
    vector<Move> allMoves = getAllValidMoves(color);
    return allMoves.empty();
}

// Kiểm tra hòa (hết nước đi)
bool Board::isStalemate(PieceColor color) const {
    if (isInCheck(color)) return false;
    
    // Kiểm tra xem có nước đi hợp lệ nào không
    vector<Move> allMoves = getAllValidMoves(color);
    return allMoves.empty();
}

// Kiểm tra hòa theo luật
bool Board::isDraw() const {
    // 1. Hết nước đi (stalemate)
    if (isStalemate(currentTurn)) return true;
    
    // 2. Luật 50 nước
    if (halfMoveClock >= 100) { // 50 nước đầy đủ = 100 half-moves
        return true;
    }
    
    // 3. Không đủ lực lượng chiếu hết
    // (Có thể thêm kiểm tra nếu muốn)
    
    return false;
}

// Kiểm tra nước đi có hợp lệ không
bool Board::isValidMove(const Move& move) const {
    if (!move.from.isValid() || !move.to.isValid()) {
        return false;
    }
    
    ChessPiece piece = board[move.from.row][move.from.col];
    ChessPiece target = board[move.to.row][move.to.col];
    
    if (piece.isEmpty()) return false;
    if (piece.color != currentTurn) return false;
    
    // Không thể ăn quân cùng màu
    if (!target.isEmpty() && piece.color == target.color) {
        return false;
    }
    
    int rowDiff = move.to.row - move.from.row;
    int colDiff = move.to.col - move.from.col;
    int absRowDiff = abs(rowDiff);
    int absColDiff = abs(colDiff);
    
    // Di chuyển theo loại quân
    switch(piece.type) {
        case PAWN: {
            int direction = (piece.color == WHITE) ? 1 : -1;
            int startRow = (piece.color == WHITE) ? 1 : 6;
            
            // Di chuyển thẳng
            if (colDiff == 0 && target.isEmpty()) {
                // 1 ô về phía trước
                if (rowDiff == direction) return true;
                
                // 2 ô từ vị trí ban đầu
                if (move.from.row == startRow && rowDiff == 2 * direction) {
                    // Kiểm tra ô giữa có trống không
                    int midRow = move.from.row + direction;
                    if (board[midRow][move.from.col].isEmpty()) {
                        return true;
                    }
                }
            }
            
            // Ăn chéo
            if (absColDiff == 1 && rowDiff == direction) {
                // Ăn quân đối phương
                if (!target.isEmpty() && target.color != piece.color) {
                    return true;
                }
                
                // Bắt tốt qua đường
                if (move.to == enPassantTarget) {
                    int capturedPawnRow = move.from.row;
                    int capturedPawnCol = move.to.col;
                    if (capturedPawnRow >= 0 && capturedPawnRow < 8 && 
                        capturedPawnCol >= 0 && capturedPawnCol < 8) {
                        ChessPiece enPassantPawn = board[capturedPawnRow][capturedPawnCol];
                        if (enPassantPawn.type == PAWN && enPassantPawn.color != piece.color) {
                            return true;
                        }
                    }
                }
            }
            
            return false;
        }
        
        case ROOK:
            // Xe di chuyển thẳng
            if (rowDiff == 0 || colDiff == 0) {
                return isPathClear(move.from, move.to);
            }
            return false;
            
        case KNIGHT:
            // Mã di chuyển hình chữ L
            return (absRowDiff == 2 && absColDiff == 1) || 
                   (absRowDiff == 1 && absColDiff == 2);
            
        case BISHOP:
            // Tượng di chuyển chéo
            if (absRowDiff == absColDiff) {
                return isPathClear(move.from, move.to);
            }
            return false;
            
        case QUEEN:
            // Hậu di chuyển như xe + tượng
            if (rowDiff == 0 || colDiff == 0 || absRowDiff == absColDiff) {
                return isPathClear(move.from, move.to);
            }
            return false;
            
        case KING:
            // Vua di chuyển 1 ô
            if (absRowDiff <= 1 && absColDiff <= 1) {
                return true;
            }
            
            // Nhập thành
            if (!piece.hasMoved && absColDiff == 2 && rowDiff == 0) {
                if (isInCheck(piece.color)) return false;
                
                // Nhập thành cánh vua
                if (colDiff > 0) {
                    if (!canCastleKingside(piece.color)) return false;
                    
                    // Kiểm tra các ô giữa
                    if (!board[move.from.row][5].isEmpty() || 
                        !board[move.from.row][6].isEmpty()) {
                        return false;
                    }
                    
                    // Kiểm tra vua không đi qua ô bị chiếu
                    Position pos1(move.from.row, 5);
                    Position pos2(move.from.row, 6);
                    if (isSquareAttacked(pos1, (piece.color == WHITE) ? BLACK : WHITE) ||
                        isSquareAttacked(pos2, (piece.color == WHITE) ? BLACK : WHITE)) {
                        return false;
                    }
                    
                    return true;
                }
                // Nhập thành cánh hậu
                else if (colDiff < 0) {
                    if (!canCastleQueenside(piece.color)) return false;
                    
                    // Kiểm tra các ô giữa
                    if (!board[move.from.row][1].isEmpty() || 
                        !board[move.from.row][2].isEmpty() || 
                        !board[move.from.row][3].isEmpty()) {
                        return false;
                    }
                    
                    // Kiểm tra vua không đi qua ô bị chiếu
                    Position pos1(move.from.row, 2);
                    Position pos2(move.from.row, 3);
                    if (isSquareAttacked(pos1, (piece.color == WHITE) ? BLACK : WHITE) ||
                        isSquareAttacked(pos2, (piece.color == WHITE) ? BLACK : WHITE)) {
                        return false;
                    }
                    
                    return true;
                }
            }
            return false;
            
        default:
            return false;
    }
}

// Thực hiện nước đi
bool Board::makeMove(const Move& move) {
    if (!isValidMove(move)) {
        return false;
    }
    
    // Sao lưu trạng thái hiện tại
    Move moveCopy = move;
    moveCopy.capturedPiece = board[move.to.row][move.to.col];
    
    ChessPiece& piece = board[move.from.row][move.from.col];
    
    // Đánh dấu quân đã di chuyển
    bool wasMoved = piece.hasMoved;
    piece.hasMoved = true;
    
    // Di chuyển quân
    board[move.to.row][move.to.col] = piece;
    board[move.from.row][move.from.col] = ChessPiece();
    
    // Xử lý nhập thành
    if (piece.type == KING && abs(move.to.col - move.from.col) == 2) {
        // Nhập thành cánh vua
        if (move.to.col == 6) {
            // Di chuyển xe
            ChessPiece& rook = board[move.from.row][7];
            board[move.from.row][5] = rook;
            board[move.from.row][7] = ChessPiece();
            rook.hasMoved = true;
            moveCopy.special = CASTLING_KINGSIDE;
        }
        // Nhập thành cánh hậu
        else if (move.to.col == 2) {
            // Di chuyển xe
            ChessPiece& rook = board[move.from.row][0];
            board[move.from.row][3] = rook;
            board[move.from.row][0] = ChessPiece();
            rook.hasMoved = true;
            moveCopy.special = CASTLING_QUEENSIDE;
        }
    }
    
    // Xử lý bắt tốt qua đường
    if (piece.type == PAWN && move.to == enPassantTarget) {
        int capturedPawnRow = move.from.row;
        int capturedPawnCol = move.to.col;
        moveCopy.capturedPiece = board[capturedPawnRow][capturedPawnCol];
        board[capturedPawnRow][capturedPawnCol] = ChessPiece();
        moveCopy.special = EN_PASSANT;
    }
    
    // Xử lý phong cấp
    if (piece.type == PAWN && (move.to.row == 0 || move.to.row == 7)) {
        if (move.promotion == NONE) {
            // Mặc định phong cấp thành hậu
            piece.type = QUEEN;
            moveCopy.promotion = QUEEN;
        } else {
            piece.type = move.promotion;
            moveCopy.promotion = move.promotion;
        }
        moveCopy.special = PROMOTION;
    }
    
    // Cập nhật vị trí bắt tốt qua đường
    enPassantTarget = Position(-1, -1);
    if (piece.type == PAWN && abs(move.to.row - move.from.row) == 2) {
        int enPassantRow = (piece.color == WHITE) ? move.from.row + 1 : move.from.row - 1;
        enPassantTarget = Position(enPassantRow, move.from.col);
    }
    
    // Cập nhật quyền nhập thành
    updateCastlingRights(moveCopy);
    
    // Cập nhật đồng hồ nước đi
    if (piece.type == PAWN || !moveCopy.capturedPiece.isEmpty()) {
        halfMoveClock = 0;
    } else {
        halfMoveClock++;
    }
    
    // Chuyển lượt
    currentTurn = (currentTurn == WHITE) ? BLACK : WHITE;
    
    // Cập nhật số nước đầy đủ (sau khi đen đi)
    if (currentTurn == WHITE) {
        fullMoveNumber++;
    }
    
    // Kiểm tra chiếu
    moveCopy.givesCheck = isInCheck(currentTurn);
    if (moveCopy.givesCheck && isCheckmate(currentTurn)) {
        moveCopy.givesCheckmate = true;
    }
    
    // Thêm vào lịch sử
    moveHistory.push_back(moveCopy);
    
    return true;
}

// Hoàn tác nước đi cuối
bool Board::undoLastMove() {
    if (moveHistory.empty()) {
        return false;
    }
    
    Move lastMove = moveHistory.back();
    moveHistory.pop_back();
    
    // Khôi phục lượt đi
    currentTurn = (board[lastMove.to.row][lastMove.to.col].color == WHITE) ? WHITE : BLACK;
    
    // Khôi phục quân cờ
    board[lastMove.from.row][lastMove.from.col] = board[lastMove.to.row][lastMove.to.col];
    board[lastMove.to.row][lastMove.to.col] = lastMove.capturedPiece;
    
    // Khôi phục trạng thái đã di chuyển
    board[lastMove.from.row][lastMove.from.col].hasMoved = 
        (lastMove.from.row == 0 || lastMove.from.row == 7) ? false : true;
    
    // Xử lý hoàn tác nhập thành
    if (lastMove.special == CASTLING_KINGSIDE) {
        // Hoàn tác di chuyển xe
        ChessPiece& rook = board[lastMove.from.row][5];
        board[lastMove.from.row][7] = rook;
        board[lastMove.from.row][5] = ChessPiece();
        rook.hasMoved = false;
    }
    else if (lastMove.special == CASTLING_QUEENSIDE) {
        // Hoàn tác di chuyển xe
        ChessPiece& rook = board[lastMove.from.row][3];
        board[lastMove.from.row][0] = rook;
        board[lastMove.from.row][3] = ChessPiece();
        rook.hasMoved = false;
    }
    
    // Xử lý hoàn tác bắt tốt qua đường
    if (lastMove.special == EN_PASSANT) {
        int capturedPawnRow = lastMove.from.row;
        int capturedPawnCol = lastMove.to.col;
        board[capturedPawnRow][capturedPawnCol] = lastMove.capturedPiece;
    }
    
    // Xử lý hoàn tác phong cấp
    if (lastMove.special == PROMOTION) {
        board[lastMove.from.row][lastMove.from.col].type = PAWN;
    }
    
    // Khôi phục các biến trạng thái (cần lưu trong Move để hoàn tác chính xác)
    // Ở đây giản lược, trong thực tế cần lưu thêm thông tin
    
    return true;
}

// Cập nhật quyền nhập thành
void Board::updateCastlingRights(const Move& move) {
    ChessPiece piece = board[move.to.row][move.to.col];
    
    if (piece.type == KING) {
        if (piece.color == WHITE) {
            whiteCanCastleKingside = false;
            whiteCanCastleQueenside = false;
        } else {
            blackCanCastleKingside = false;
            blackCanCastleQueenside = false;
        }
    }
    else if (piece.type == ROOK) {
        if (move.from.row == 0 && move.from.col == 0) whiteCanCastleQueenside = false;
        if (move.from.row == 0 && move.from.col == 7) whiteCanCastleKingside = false;
        if (move.from.row == 7 && move.from.col == 0) blackCanCastleQueenside = false;
        if (move.from.row == 7 && move.from.col == 7) blackCanCastleKingside = false;
    }
}

// Lấy tất cả nước đi hợp lệ cho một màu
vector<Move> Board::getAllValidMoves(PieceColor color) const {
    vector<Move> allMoves;
    
    for (int row = 0; row < 8; row++) {
        for (int col = 0; col < 8; col++) {
            if (board[row][col].color == color) {
                Position from(row, col);
                vector<Move> moves = getValidMovesFrom(from);
                allMoves.insert(allMoves.end(), moves.begin(), moves.end());
            }
        }
    }
    
    return allMoves;
}

// Lấy tất cả nước đi hợp lệ từ một vị trí
vector<Move> Board::getValidMovesFrom(const Position& from) const {
    vector<Move> moves;
    
    if (!from.isValid()) return moves;
    
    ChessPiece piece = board[from.row][from.col];
    if (piece.isEmpty() || piece.color != currentTurn) {
        return moves;
    }
    
    // Kiểm tra tất cả các ô trên bàn cờ
    for (int row = 0; row < 8; row++) {
        for (int col = 0; col < 8; col++) {
            Position to(row, col);
            Move move(from, to);
            
            if (isValidMove(move)) {
                // Kiểm tra xem nước đi này có để vua bị chiếu không
                Board testBoard(*this);
                if (testBoard.makeMove(move)) {
                    // Nếu vua không bị chiếu sau nước đi
                    if (!testBoard.isInCheck(piece.color)) {
                        moves.push_back(move);
                    }
                }
            }
        }
    }
    
    return moves;
}

// Lấy các ô bị tấn công bởi một màu
vector<Position> Board::getAttackSquares(PieceColor color) const {
    vector<Position> attacks;
    
    for (int row = 0; row < 8; row++) {
        for (int col = 0; col < 8; col++) {
            Position target(row, col);
            if (isSquareAttacked(target, color)) {
                attacks.push_back(target);
            }
        }
    }
    
    return attacks;
}

// Kiểm tra quyền nhập thành
bool Board::canCastleKingside(PieceColor color) const {
    return (color == WHITE) ? whiteCanCastleKingside : blackCanCastleKingside;
}

bool Board::canCastleQueenside(PieceColor color) const {
    return (color == WHITE) ? whiteCanCastleQueenside : blackCanCastleQueenside;
}

// Đặt quyền nhập thành
void Board::setCastlingRight(PieceColor color, bool kingside, bool queenside) {
    if (color == WHITE) {
        whiteCanCastleKingside = kingside;
        whiteCanCastleQueenside = queenside;
    } else {
        blackCanCastleKingside = kingside;
        blackCanCastleQueenside = queenside;
    }
}

// Đánh giá bàn cờ
int Board::evaluate() const {
    int score = 0;
    
    // Điểm vật chất
    score += getMaterialScore(WHITE);
    score -= getMaterialScore(BLACK);
    
    // Điểm vị trí (đơn giản)
    for (int row = 0; row < 8; row++) {
        for (int col = 0; col < 8; col++) {
            ChessPiece piece = board[row][col];
            if (!piece.isEmpty()) {
                int positionScore = 0;
                
                // Tốt được thưởng khi tiến về phía trước
                if (piece.type == PAWN) {
                    if (piece.color == WHITE) {
                        positionScore = row * 5; // Càng lên cao càng tốt
                    } else {
                        positionScore = (7 - row) * 5;
                    }
                }
                // Các quân khác thích ở trung tâm
                else if (piece.type == KNIGHT || piece.type == BISHOP) {
                    int centerDist = abs(row - 3.5) + abs(col - 3.5);
                    positionScore = (14 - centerDist) * 3; // Càng gần trung tâm càng tốt
                }
                
                if (piece.color == WHITE) {
                    score += positionScore;
                } else {
                    score -= positionScore;
                }
            }
        }
    }
    
    // Thưởng cho nhập thành
    if (!whiteCanCastleKingside && !whiteCanCastleQueenside) score += 30;
    if (!blackCanCastleKingside && !blackCanCastleQueenside) score -= 30;
    
    return score;
}

// Tính điểm vật chất
int Board::getMaterialScore(PieceColor color) const {
    int score = 0;
    
    for (int row = 0; row < 8; row++) {
        for (int col = 0; col < 8; col++) {
            ChessPiece piece = board[row][col];
            if (!piece.isEmpty() && piece.color == color) {
                score += piece.getValue();
            }
        }
    }
    
    return score;
}

// Lấy nước đi cuối cùng
Move Board::getLastMove() const {
    if (moveHistory.empty()) {
        return Move();
    }
    return moveHistory.back();
}

// In bàn cờ ra console
void Board::printBoard() const {
    cout << "\n  Bàn cờ hiện tại:" << endl;
    cout << "  +-----------------+" << endl;
    
    for (int row = 7; row >= 0; row--) {
        cout << row + 1 << " | ";
        for (int col = 0; col < 8; col++) {
            cout << board[row][col].getSymbol() << " ";
        }
        cout << "|" << endl;
    }
    
    cout << "  +-----------------+" << endl;
    cout << "    a b c d e f g h" << endl;
    
    cout << "\nLượt: " << (currentTurn == WHITE ? "Trắng" : "Đen") << endl;
    cout << "En passant: " << (enPassantTarget.isValid() ? enPassantTarget.toAlgebraic() : "Không") << endl;
    cout << "Nhập thành: ";
    if (whiteCanCastleKingside) cout << "K";
    if (whiteCanCastleQueenside) cout << "Q";
    if (blackCanCastleKingside) cout << "k";
    if (blackCanCastleQueenside) cout << "q";
    if (!whiteCanCastleKingside && !whiteCanCastleQueenside && 
        !blackCanCastleKingside && !blackCanCastleQueenside) {
        cout << "-";
    }
    cout << endl;
}

// Lấy FEN (Forsyth-Edwards Notation)
string Board::getFEN() const {
    stringstream fen;
    
    // 1. Vị trí quân cờ
    for (int row = 7; row >= 0; row--) {
        int emptyCount = 0;
        
        for (int col = 0; col < 8; col++) {
            ChessPiece piece = board[row][col];
            if (piece.isEmpty()) {
                emptyCount++;
            } else {
                if (emptyCount > 0) {
                    fen << emptyCount;
                    emptyCount = 0;
                }
                fen << piece.getSymbol();
            }
        }
        
        if (emptyCount > 0) {
            fen << emptyCount;
        }
        
        if (row > 0) {
            fen << "/";
        }
    }
    
    // 2. Lượt đi
    fen << " " << (currentTurn == WHITE ? "w" : "b");
    
    // 3. Quyền nhập thành
    fen << " ";
    bool anyCastle = false;
    if (whiteCanCastleKingside) { fen << "K"; anyCastle = true; }
    if (whiteCanCastleQueenside) { fen << "Q"; anyCastle = true; }
    if (blackCanCastleKingside) { fen << "k"; anyCastle = true; }
    if (blackCanCastleQueenside) { fen << "q"; anyCastle = true; }
    if (!anyCastle) fen << "-";
    
    // 4. En passant
    fen << " ";
    if (enPassantTarget.isValid()) {
        fen << enPassantTarget.toAlgebraic();
    } else {
        fen << "-";
    }
    
    // 5. Halfmove clock
    fen << " " << halfMoveClock;
    
    // 6. Fullmove number
    fen << " " << fullMoveNumber;
    
    return fen.str();
}

// Tải FEN
void Board::loadFEN(const string& fen) {
    clear();
    
    stringstream ss(fen);
    string piecePlacement;
    string turn;
    string castling;
    string enPassant;
    int halfMove, fullMove;
    
    ss >> piecePlacement >> turn >> castling >> enPassant >> halfMove >> fullMove;
    
    // 1. Vị trí quân cờ
    int row = 7, col = 0;
    for (char c : piecePlacement) {
        if (c == '/') {
            row--;
            col = 0;
        } else if (isdigit(c)) {
            col += (c - '0');
        } else {
            PieceColor color = isupper(c) ? WHITE : BLACK;
            PieceType type;
            char upperC = toupper(c);
            
            switch(upperC) {
                case 'P': type = PAWN; break;
                case 'R': type = ROOK; break;
                case 'N': type = KNIGHT; break;
                case 'B': type = BISHOP; break;
                case 'Q': type = QUEEN; break;
                case 'K': type = KING; break;
                default: type = NONE;
            }
            
            if (type != NONE) {
                board[row][col] = ChessPiece(type, color);
            }
            col++;
        }
    }
    
    // 2. Lượt đi
    currentTurn = (turn == "w") ? WHITE : BLACK;
    
    // 3. Quyền nhập thành
    whiteCanCastleKingside = (castling.find('K') != string::npos);
    whiteCanCastleQueenside = (castling.find('Q') != string::npos);
    blackCanCastleKingside = (castling.find('k') != string::npos);
    blackCanCastleQueenside = (castling.find('q') != string::npos);
    
    // 4. En passant
    if (enPassant != "-") {
        enPassantTarget = Position::fromAlgebraic(enPassant);
    }
    
    // 5. Clocks
    halfMoveClock = halfMove;
    fullMoveNumber = fullMove;
    
    // 6. Đánh dấu quân đã di chuyển (cần xử lý thêm)
    moveHistory.clear();
}

// Helper functions
bool Board::isPositionValid(const Position& pos) {
    return pos.row >= 0 && pos.row < 8 && pos.col >= 0 && pos.col < 8;
}

bool Board::isPositionValid(int row, int col) {
    return row >= 0 && row < 8 && col >= 0 && col < 8;
}

char Board::pieceToChar(const ChessPiece& piece) {
    return piece.getSymbol();
}

ChessPiece Board::charToPiece(char c) {
    if (c == '.') return ChessPiece();
    
    PieceColor color = isupper(c) ? WHITE : BLACK;
    PieceType type;
    char upperC = toupper(c);
    
    switch(upperC) {
        case 'P': type = PAWN; break;
        case 'R': type = ROOK; break;
        case 'N': type = KNIGHT; break;
        case 'B': type = BISHOP; break;
        case 'Q': type = QUEEN; break;
        case 'K': type = KING; break;
        default: type = NONE;
    }
    
    return ChessPiece(type, color);
}

// Sao chép bàn cờ
void Board::copyTo(Board& dest) const {
    memcpy(dest.board, board, sizeof(board));
    dest.currentTurn = currentTurn;
    dest.enPassantTarget = enPassantTarget;
    dest.halfMoveClock = halfMoveClock;
    dest.fullMoveNumber = fullMoveNumber;
    dest.whiteCanCastleKingside = whiteCanCastleKingside;
    dest.whiteCanCastleQueenside = whiteCanCastleQueenside;
    dest.blackCanCastleKingside = blackCanCastleKingside;
    dest.blackCanCastleQueenside = blackCanCastleQueenside;
    dest.moveHistory = moveHistory;
}

// Debug
void Board::debugPrint() const {
    printBoard();
    cout << "FEN: " << getFEN() << endl;
    cout << "Đánh giá: " << evaluate() << endl;
    cout << "Vật chất Trắng: " << getMaterialScore(WHITE) << endl;
    cout << "Vật chất Đen: " << getMaterialScore(BLACK) << endl;
    cout << "Số nước đi hợp lệ: " << getAllValidMoves(currentTurn).size() << endl;
}