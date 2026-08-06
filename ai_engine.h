#ifndef AI_ENGINE_H
#define AI_ENGINE_H

#include "board.h"
#include <vector>
#include <chrono>
#include <unordered_map>
#include <functional>

// ==================== DEFINES ====================

// Độ khó AI
enum AIDifficulty {
    AI_EASY = 1,     // Độ sâu 2, random nhiều
    AI_MEDIUM = 2,   // Độ sâu 4, minimax cơ bản
    AI_HARD = 3      // Độ sâu 6, alpha-beta, move ordering
};

// Kết quả đánh giá
struct EvaluationResult {
    int score;           // Điểm số (+ tốt cho trắng, - tốt cho đen)
    Move bestMove;       // Nước đi tốt nhất
    int nodesEvaluated;  // Số node đã đánh giá
    int depthReached;    // Độ sâu đạt được
    double timeSpent;    // Thời gian tính (giây)
    
    EvaluationResult() : score(0), nodesEvaluated(0), depthReached(0), timeSpent(0) {}
};

// Node cho move ordering
struct OrderedMove {
    Move move;
    int score;  // Ước lượng điểm số
    
    OrderedMove(const Move& m, int s) : move(m), score(s) {}
    bool operator<(const OrderedMove& other) const { return score > other.score; } // Giảm dần
};

// Transposition table entry (bảng hash)
struct TranspositionEntry {
    unsigned long long hash;     // Hash của bàn cờ
    int depth;                   // Độ sâu tính toán
    int score;                   // Điểm số
    int nodeType;                // Loại node (EXACT, LOWER_BOUND, UPPER_BOUND)
    Move bestMove;               // Nước đi tốt nhất
    int age;                     // Tuổi của entry (cho replacement)
    
    TranspositionEntry() : hash(0), depth(-1), score(0), nodeType(0), age(0) {}
};

// Các hằng số cho transposition table
const int TT_SIZE = 1 << 20; // 1 triệu entry
const int EXACT = 0;
const int LOWER_BOUND = 1;
const int UPPER_BOUND = 2;

// ==================== AI ENGINE CLASS ====================

class AIEngine {
private:
    // Cấu hình AI
    AIDifficulty difficulty;
    int maxDepth;           // Độ sâu tối đa
    int maxTimeMs;          // Thời gian tối đa (ms)
    int quiescenceDepth;    // Độ sâu quiescence search
    
    // Thống kê
    int nodesEvaluated;
    int cutoffs;
    int transpositionHits;
    int quiescenceNodes;
    
    // Transposition table
    std::vector<TranspositionEntry> transpositionTable;
    unsigned long long zobristKeys[8][8][12]; // 8x8 board, 12 loại quân (6x2 màu)
    unsigned long long turnKey;               // Key cho lượt đi
    unsigned long long castleKeys[4];         // Key cho nhập thành (4 quyền)
    unsigned long long epKeys[8];             // Key cho en passant (8 cột)
    
    // Move ordering
    std::vector<int> historyHeuristic; // History heuristic [from][to]
    
    // Killer moves (2 nước đi tốt ở mỗi độ sâu)
    std::vector<std::array<Move, 2>> killerMoves;
    
    // Giới hạn thời gian
    std::chrono::time_point<std::chrono::high_resolution_clock> searchStartTime;
    bool timeLimitExceeded;
    
    // Hàm private
    int evaluateBoard(const Board& board);
    int quiescenceSearch(Board& board, int alpha, int beta, int depth);
    int alphaBeta(Board& board, int depth, int alpha, int beta, bool maximizingPlayer);
    void orderMoves(Board& board, std::vector<Move>& moves, int ply);
    int evaluateMove(const Board& board, const Move& move);
    
    // Transposition table
    void initZobristKeys();
    unsigned long long computeHash(const Board& board);
    int probeTT(unsigned long long hash, int depth, int alpha, int beta, Move& bestMove);
    void storeTT(unsigned long long hash, int depth, int score, int nodeType, const Move& bestMove);
    
    // Heuristic evaluation
    int evaluateMaterial(const Board& board);
    int evaluatePosition(const Board& board);
    int evaluatePawnStructure(const Board& board);
    int evaluateKingSafety(const Board& board);
    int evaluateMobility(const Board& board);
    int evaluateCenterControl(const Board& board);
    int evaluateDevelopment(const Board& board);
    
    // Piece-square tables (bảng điểm vị trí)
    static int pawnTable[64];
    static int knightTable[64];
    static int bishopTable[64];
    static int rookTable[64];
    static int queenTable[64];
    static int kingTableMiddle[64];
    static int kingTableEnd[64];
    
public:
    // Constructor/Destructor
    AIEngine(AIDifficulty diff = AI_MEDIUM);
    ~AIEngine();
    
    // Cấu hình
    void setDifficulty(AIDifficulty diff);
    void setMaxDepth(int depth) { maxDepth = depth; }
    void setMaxTime(int milliseconds) { maxTimeMs = milliseconds; }
    AIDifficulty getDifficulty() const { return difficulty; }
    
    // Tìm nước đi tốt nhất
    EvaluationResult findBestMove(Board& board, int maxTimeMs = 5000);
    Move getRandomMove(const Board& board);  // AI dễ - chọn ngẫu nhiên
    Move getSimpleMove(const Board& board);  // AI trung bình - heuristic đơn giản
    Move getBestMove(Board& board);          // AI khó - minimax
    
    // Utility functions
    bool isMoveSafe(const Board& board, const Move& move);
    bool isMoveTactical(const Board& board, const Move& move);
    int see(const Board& board, const Move& move); // Static Exchange Evaluation
    
    // Thống kê
    void resetStatistics();
    void printStatistics() const;
    int getNodesEvaluated() const { return nodesEvaluated; }
    int getCutoffs() const { return cutoffs; }
    int getTranspositionHits() const { return transpositionHits; }
    
    // Opening book (có thể thêm sau)
    Move getBookMove(const Board& board);
    
    // Endgame knowledge - SỬA TÊN HÀM NÀY
    bool isEndgame(const Board& board);
    int evaluateEndgame(const Board& board);
    
    // Debug
    void debugPrintEvaluation(const Board& board);
    void debugPrintMoveScores(const Board& board, const std::vector<Move>& moves);
    
    // Time management
    bool shouldStopSearch();
    int getTimeUsed() const;
    
    // Test
    void runPerftTest(Board& board, int depth); // Performance test
    unsigned long long perft(Board& board, int depth);
};

// ==================== OPENING BOOK ====================

class OpeningBook {
private:
    struct BookEntry {
        std::string fen;
        std::vector<Move> moves;
        std::vector<int> weights; // Xác suất chọn move
        
        BookEntry() {}
        BookEntry(const std::string& f, const std::vector<Move>& m, const std::vector<int>& w)
            : fen(f), moves(m), weights(w) {}
    };
    
    std::vector<BookEntry> entries;
    std::unordered_map<std::string, int> fenIndex; // Hash map để tìm nhanh
    
public:
    OpeningBook();
    ~OpeningBook();
    
    bool loadBook(const std::string& filename);
    bool saveBook(const std::string& filename);
    
    void addPosition(const std::string& fen, const Move& move, int weight = 1);
    Move getMove(const std::string& fen);
    
    bool isInBook(const std::string& fen) const;
    int getBookSize() const { return entries.size(); }
    
    // Tạo book tự động từ PGN
    void generateFromPGN(const std::string& pgnFile);
};

// ==================== ENDGAME TABLEBASE ====================

class EndgameTablebase {
private:
    // Giản lược, thực tế cần database lớn
    struct EndgameKey {
        unsigned long long hash;
        int result; // +1 trắng thắng, 0 hòa, -1 đen thắng
        int dtm;    // Distance to mate (số nước đến chiếu hết)
    };
    
    std::unordered_map<unsigned long long, int> tablebase;
    int maxPieces; // Số quân cờ tối đa trong tablebase
    
public:
    EndgameTablebase(int maxPieces = 5);
    ~EndgameTablebase();
    
    bool probe(const Board& board, int& result, int& dtm);
    void generateAllEndgames(int pieces);
    
    // Endgame knowledge
    static bool isKPKWinning(const Board& board); // King+Pawn vs King
    static bool isKBNKWin(const Board& board);    // King+Bishop+Knight vs King
    static bool isKRKWin(const Board& board);     // King+Rook vs King
    static bool isKQKWin(const Board& board);     // King+Queen vs King
};

// ==================== TIME MANAGEMENT ====================

class TimeManager {
private:
    int totalTime;        // Tổng thời gian (ms)
    int increment;        // Thời gian tăng sau mỗi nước
    int movesToGo;        // Số nước còn lại đến time control
    int optimalTime;      // Thời gian tối ưu cho nước này
    int maxTime;          // Thời gian tối đa cho nước này
    
    std::chrono::time_point<std::chrono::high_resolution_clock> startTime;
    
public:
    TimeManager(int totalTimeMs, int incrementMs = 0, int movesToGo = 40);
    
    void startMove();
    bool shouldStop(int nodesSearched, int depthReached);
    int getTimeForMove(bool isCritical = false);
    int getTimeUsed() const;
    int getTimeLeft() const;
    
    void adjustForPosition(float complexity); // Điều chỉnh theo độ phức tạp thế cờ
    void panicMode(); // Chế độ panic khi sắp hết giờ
};

#endif // AI_ENGINE_H