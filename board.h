#ifndef BOARD_H
#define BOARD_H

#include <vector>
#include <string>

// ==================== ENUMS & STRUCTS ====================

// Màu quân cờ
enum PieceColor {
    WHITE,
    BLACK,
    NO_COLOR
};

// Loại quân cờ
enum PieceType {
    NONE,
    PAWN,      // Tốt
    ROOK,      // Xe
    KNIGHT,    // Mã
    BISHOP,    // Tượng
    QUEEN,     // Hậu
    KING       // Vua
};

// Trạng thái đặc biệt
enum SpecialMove {
    NONE_MOVE,
    CASTLING_KINGSIDE,    // Nhập thành cánh vua
    CASTLING_QUEENSIDE,   // Nhập thành cánh hậu
    EN_PASSANT,          // Bắt tốt qua đường
    PROMOTION            // Phong cấp
};

// Vị trí trên bàn cờ
struct Position {
    int row;    // Hàng (0-7, 0 là dưới cùng - a1)
    int col;    // Cột (0-7, 0 là a)
    
    Position() : row(-1), col(-1) {}
    Position(int r, int c) : row(r), col(c) {}
    
    bool operator==(const Position& other) const {
        return row == other.row && col == other.col;
    }
    
    bool operator!=(const Position& other) const {
        return !(*this == other);
    }
    
    bool isValid() const {
        return row >= 0 && row < 8 && col >= 0 && col < 8;
    }
    
    // Chuyển sang ký hiệu đại số (ví dụ: a1, e4)
    std::string toAlgebraic() const {
        if (!isValid()) return "??";
        char file = 'a' + col;
        int rank = row + 1;
        return std::string(1, file) + std::to_string(rank);
    }
    
    // Từ ký hiệu đại số sang Position
    static Position fromAlgebraic(const std::string& alg) {
        if (alg.length() < 2) return Position(-1, -1);
        char file = tolower(alg[0]);
        char rank = alg[1];
        
        if (file < 'a' || file > 'h' || rank < '1' || rank > '8')
            return Position(-1, -1);
        
        int col = file - 'a';
        int row = rank - '1';
        return Position(row, col);
    }
};

// Quân cờ
struct ChessPiece {
    PieceType type;
    PieceColor color;
    bool hasMoved;  // Đã di chuyển (cho nhập thành, tốt 2 ô)
    
    ChessPiece() : type(NONE), color(NO_COLOR), hasMoved(false) {}
    ChessPiece(PieceType t, PieceColor c, bool moved = false) 
        : type(t), color(c), hasMoved(moved) {}
    
    bool isEmpty() const { return type == NONE; }
    bool isWhite() const { return color == WHITE; }
    bool isBlack() const { return color == BLACK; }
    bool isPawn() const { return type == PAWN; }
    bool isRook() const { return type == ROOK; }
    bool isKnight() const { return type == KNIGHT; }
    bool isBishop() const { return type == BISHOP; }
    bool isQueen() const { return type == QUEEN; }
    bool isKing() const { return type == KING; }
    
    // Giá trị quân cờ (cho AI)
    int getValue() const {
        if (isEmpty()) return 0;
        
        switch(type) {
            case PAWN:   return 100;
            case KNIGHT: return 320;
            case BISHOP: return 330;
            case ROOK:   return 500;
            case QUEEN:  return 900;
            case KING:   return 20000;
            default:     return 0;
        }
    }
    
    // Ký hiệu đại số
    char getSymbol() const {
        if (isEmpty()) return '.';
        
        char symbol;
        switch(type) {
            case PAWN:   symbol = 'P'; break;
            case ROOK:   symbol = 'R'; break;
            case KNIGHT: symbol = 'N'; break;
            case BISHOP: symbol = 'B'; break;
            case QUEEN:  symbol = 'Q'; break;
            case KING:   symbol = 'K'; break;
            default:     symbol = '.';
        }
        
        // Quân đen viết thường
        return (color == WHITE) ? symbol : tolower(symbol);
    }
    
    // Tên quân cờ (Tiếng Việt)
    std::string getName() const {
        if (isEmpty()) return "Trống";
        
        std::string name;
        switch(type) {
            case PAWN:   name = "Tốt"; break;
            case ROOK:   name = "Xe"; break;
            case KNIGHT: name = "Mã"; break;
            case BISHOP: name = "Tượng"; break;
            case QUEEN:  name = "Hậu"; break;
            case KING:   name = "Vua"; break;
            default:     name = "Không xác định";
        }
        
        name += " " + std::string((color == WHITE) ? "Trắng" : "Đen");
        return name;
    }
};

// Nước đi đầy đủ
struct Move {
    Position from;
    Position to;
    PieceType promotion;      // Phong cấp thành quân gì
    SpecialMove special;      // Nước đi đặc biệt
    ChessPiece capturedPiece; // Quân bị bắt
    bool givesCheck;          // Gây chiếu
    bool givesCheckmate;      // Gây chiếu hết
    
    Move() : from(Position()), to(Position()), promotion(NONE), 
             special(NONE_MOVE), capturedPiece(), givesCheck(false), givesCheckmate(false) {}
    
    Move(Position f, Position t, PieceType prom = NONE, SpecialMove spec = NONE_MOVE)
        : from(f), to(t), promotion(prom), special(spec), 
          capturedPiece(), givesCheck(false), givesCheckmate(false) {}
    
    // THÊM 2 HÀM NÀY VÀO ĐÂY:
    bool operator==(const Move& other) const {
        return from == other.from && to == other.to && 
               promotion == other.promotion && special == other.special;
    }
    
    bool operator!=(const Move& other) const {
        return !(*this == other);
    }
    
    // Chuyển sang ký hiệu đại số đơn giản
    std::string toString() const {
        return from.toAlgebraic() + "-" + to.toAlgebraic();
    }
    
    // Chuyển sang ký hiệu đại số với quân cờ
    std::string toAlgebraic(const ChessPiece& movingPiece) const {
        std::string result;
        
        // Thêm ký hiệu quân cờ (trừ tốt)
        if (movingPiece.type != PAWN) {
            result += movingPiece.getSymbol();
        }
        
        // Thêm vị trí đi
        result += from.toAlgebraic();
        
        // Nếu ăn quân
        if (!capturedPiece.isEmpty()) {
            result += 'x';
        } else {
            result += '-';
        }
        
        // Thêm vị trí đến
        result += to.toAlgebraic();
        
        // Phong cấp
        if (promotion != NONE) {
            result += '=';
            switch(promotion) {
                case QUEEN:  result += 'Q'; break;
                case ROOK:   result += 'R'; break;
                case BISHOP: result += 'B'; break;
                case KNIGHT: result += 'N'; break;
                default: break;
            }
        }
        
        // Chiếu/Chiếu hết
        if (givesCheckmate) {
            result += '#';
        } else if (givesCheck) {
            result += '+';
        }
        
        return result;
    }
    
    bool isValid() const { return from.isValid() && to.isValid(); }
};

// ==================== BOARD CLASS ====================

class Board {
private:
    // Bàn cờ 8x8
    ChessPiece board[8][8];
    
    // Trạng thái game
    PieceColor currentTurn;
    Position enPassantTarget;
    int halfMoveClock;   // Số nước không ăn quân/không di chuyển tốt (cho luật 50 nước)
    int fullMoveNumber;  // Số nước đầy đủ (tăng sau mỗi lượt đen)
    
    // Quyền nhập thành
    bool whiteCanCastleKingside;
    bool whiteCanCastleQueenside;
    bool blackCanCastleKingside;
    bool blackCanCastleQueenside;
    
    // Lịch sử nước đi
    std::vector<Move> moveHistory;
    
    // Hàm helper
    bool isSquareAttacked(const Position& pos, PieceColor attackerColor) const;
    bool isPathClear(const Position& from, const Position& to) const;
    void updateCastlingRights(const Move& move);
    void updateEnPassant(const Move& move);
    
public:
    // Constructor/Destructor
    Board();
    
    // Khởi tạo
    void initializeStandardBoard();
    void initializeEmptyBoard();
    void reset();
    void clear();
    
    // Truy cập quân cờ
    ChessPiece getPiece(const Position& pos) const;
    ChessPiece getPiece(int row, int col) const;
    void setPiece(const Position& pos, const ChessPiece& piece);
    void setPiece(int row, int col, const ChessPiece& piece);
    
    // Tìm vua - THÊM HÀM NÀY
    Position findKing(PieceColor color) const;
    
    // Kiểm tra trạng thái
    bool isInCheck(PieceColor color) const;
    bool isCheckmate(PieceColor color) const;
    bool isStalemate(PieceColor color) const;
    bool isDraw() const;  // Hòa theo luật
    
    // Di chuyển
    bool isValidMove(const Move& move) const;
    bool makeMove(const Move& move);
    bool undoLastMove();
    
    // Lấy danh sách nước đi hợp lệ
    std::vector<Move> getAllValidMoves(PieceColor color) const;
    std::vector<Move> getValidMovesFrom(const Position& from) const;
    std::vector<Position> getAttackSquares(PieceColor color) const;
    
    // Thông tin bàn cờ
    PieceColor getCurrentTurn() const { return currentTurn; }
    void setCurrentTurn(PieceColor turn) { currentTurn = turn; }
    Position getEnPassantTarget() const { return enPassantTarget; }
    int getHalfMoveClock() const { return halfMoveClock; }
    int getFullMoveNumber() const { return fullMoveNumber; }
    
    // Quyền nhập thành
    bool canCastleKingside(PieceColor color) const;
    bool canCastleQueenside(PieceColor color) const;
    void setCastlingRight(PieceColor color, bool kingside, bool queenside);
    
    // Đánh giá bàn cờ (cho AI)
    int evaluate() const;  // Điểm số (dương nếu trắng tốt, âm nếu đen tốt)
    int getMaterialScore(PieceColor color) const;
    
    // Lịch sử
    const std::vector<Move>& getMoveHistory() const { return moveHistory; }
    Move getLastMove() const;
    
    // Hiển thị
    void printBoard() const;
    std::string getFEN() const;  // Ký hiệu Forsyth-Edwards
    void loadFEN(const std::string& fen);
    
    // Helper functions
    static bool isPositionValid(const Position& pos);
    static bool isPositionValid(int row, int col);
    static char pieceToChar(const ChessPiece& piece);
    static ChessPiece charToPiece(char c);
    
    // Sao chép bàn cờ
    void copyTo(Board& dest) const;
    
    // Debug
    void debugPrint() const;
};

#endif // BOARD_H