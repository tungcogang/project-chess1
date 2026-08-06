#include "ai_engine.h"
#include <iostream>
#include <algorithm>
#include <random>
#include <chrono>
#include <cmath>
#include <cstring>

using namespace std;
using namespace std::chrono;

// ==================== PIECE-SQUARE TABLES ====================

// Bảng điểm vị trí cho Tốt
int AIEngine::pawnTable[64] = {
     0,  0,  0,  0,  0,  0,  0,  0,
    50, 50, 50, 50, 50, 50, 50, 50,
    10, 10, 20, 30, 30, 20, 10, 10,
     5,  5, 10, 25, 25, 10,  5,  5,
     0,  0,  0, 20, 20,  0,  0,  0,
     5, -5,-10,  0,  0,-10, -5,  5,
     5, 10, 10,-20,-20, 10, 10,  5,
     0,  0,  0,  0,  0,  0,  0,  0
};

// Bảng điểm vị trí cho Mã
int AIEngine::knightTable[64] = {
    -50,-40,-30,-30,-30,-30,-40,-50,
    -40,-20,  0,  0,  0,  0,-20,-40,
    -30,  0, 10, 15, 15, 10,  0,-30,
    -30,  5, 15, 20, 20, 15,  5,-30,
    -30,  0, 15, 20, 20, 15,  0,-30,
    -30,  5, 10, 15, 15, 10,  5,-30,
    -40,-20,  0,  5,  5,  0,-20,-40,
    -50,-40,-30,-30,-30,-30,-40,-50
};

// Bảng điểm vị trí cho Tượng
int AIEngine::bishopTable[64] = {
    -20,-10,-10,-10,-10,-10,-10,-20,
    -10,  0,  0,  0,  0,  0,  0,-10,
    -10,  0,  5, 10, 10,  5,  0,-10,
    -10,  5,  5, 10, 10,  5,  5,-10,
    -10,  0, 10, 10, 10, 10,  0,-10,
    -10, 10, 10, 10, 10, 10, 10,-10,
    -10,  5,  0,  0,  0,  0,  5,-10,
    -20,-10,-10,-10,-10,-10,-10,-20
};

// Bảng điểm vị trí cho Xe
int AIEngine::rookTable[64] = {
     0,  0,  0,  0,  0,  0,  0,  0,
     5, 10, 10, 10, 10, 10, 10,  5,
    -5,  0,  0,  0,  0,  0,  0, -5,
    -5,  0,  0,  0,  0,  0,  0, -5,
    -5,  0,  0,  0,  0,  0,  0, -5,
    -5,  0,  0,  0,  0,  0,  0, -5,
    -5,  0,  0,  0,  0,  0,  0, -5,
     0,  0,  0,  5,  5,  0,  0,  0
};

// Bảng điểm vị trí cho Hậu
int AIEngine::queenTable[64] = {
    -20,-10,-10, -5, -5,-10,-10,-20,
    -10,  0,  0,  0,  0,  0,  0,-10,
    -10,  0,  5,  5,  5,  5,  0,-10,
     -5,  0,  5,  5,  5,  5,  0, -5,
      0,  0,  5,  5,  5,  5,  0, -5,
    -10,  5,  5,  5,  5,  5,  0,-10,
    -10,  0,  5,  0,  0,  0,  0,-10,
    -20,-10,-10, -5, -5,-10,-10,-20
};

// Bảng điểm vị trí cho Vua (giữa game)
int AIEngine::kingTableMiddle[64] = {
    -30,-40,-40,-50,-50,-40,-40,-30,
    -30,-40,-40,-50,-50,-40,-40,-30,
    -30,-40,-40,-50,-50,-40,-40,-30,
    -30,-40,-40,-50,-50,-40,-40,-30,
    -20,-30,-30,-40,-40,-30,-30,-20,
    -10,-20,-20,-20,-20,-20,-20,-10,
     20, 20,  0,  0,  0,  0, 20, 20,
     20, 30, 10,  0,  0, 10, 30, 20
};

// Bảng điểm vị trí cho Vua (endgame)
int AIEngine::kingTableEnd[64] = {
    -50,-40,-30,-20,-20,-30,-40,-50,
    -30,-20,-10,  0,  0,-10,-20,-30,
    -30,-10, 20, 30, 30, 20,-10,-30,
    -30,-10, 30, 40, 40, 30,-10,-30,
    -30,-10, 30, 40, 40, 30,-10,-30,
    -30,-10, 20, 30, 30, 20,-10,-30,
    -30,-30,  0,  0,  0,  0,-30,-30,
    -50,-30,-30,-30,-30,-30,-30,-50
};

// ==================== AI ENGINE IMPLEMENTATION ====================

AIEngine::AIEngine(AIDifficulty diff) 
    : difficulty(diff), 
      nodesEvaluated(0), 
      cutoffs(0), 
      transpositionHits(0),
      quiescenceNodes(0),
      timeLimitExceeded(false) {
    
    // Cấu hình theo độ khó
    switch(difficulty) {
        case AI_EASY:
            maxDepth = 2;
            maxTimeMs = 1000;
            quiescenceDepth = 1;
            break;
        case AI_MEDIUM:
            maxDepth = 4;
            maxTimeMs = 3000;
            quiescenceDepth = 2;
            break;
        case AI_HARD:
            maxDepth = 6;
            maxTimeMs = 5000;
            quiescenceDepth = 3;
            break;
    }
    
    // Khởi tạo transposition table
    transpositionTable.resize(TT_SIZE);
    
    // Khởi tạo history heuristic (64x64 board)
    historyHeuristic.resize(64 * 64, 0);
    
    // Khởi tạo killer moves
    killerMoves.resize(maxDepth + 10);
    
    // Khởi tạo Zobrist keys
    initZobristKeys();
}

AIEngine::~AIEngine() {
    // Không cần giải phóng đặc biệt
}

// Khởi tạo Zobrist keys cho hash
void AIEngine::initZobristKeys() {
    random_device rd;
    mt19937_64 gen(rd());
    uniform_int_distribution<unsigned long long> dis;
    
    // Khởi tạo keys cho mỗi ô, mỗi loại quân
    for (int row = 0; row < 8; row++) {
        for (int col = 0; col < 8; col++) {
            for (int piece = 0; piece < 12; piece++) {
                zobristKeys[row][col][piece] = dis(gen);
            }
        }
    }
    
    // Key cho lượt đi
    turnKey = dis(gen);
    
    // Keys cho nhập thành
    for (int i = 0; i < 4; i++) {
        castleKeys[i] = dis(gen);
    }
    
    // Keys cho en passant
    for (int i = 0; i < 8; i++) {
        epKeys[i] = dis(gen);
    }
}

// Tính hash cho bàn cờ
unsigned long long AIEngine::computeHash(const Board& board) {
    unsigned long long hash = 0;
    
    // Thêm các quân cờ
    for (int row = 0; row < 8; row++) {
        for (int col = 0; col < 8; col++) {
            ChessPiece piece = board.getPiece(row, col);
            if (!piece.isEmpty()) {
                int pieceIndex = (piece.type - 1) * 2 + (piece.color == WHITE ? 0 : 1);
                hash ^= zobristKeys[row][col][pieceIndex];
            }
        }
    }
    
    // Thêm lượt đi
    if (board.getCurrentTurn() == WHITE) {
        hash ^= turnKey;
    }
    
    // Thêm nhập thành (giản lược) hết cứu 
    // Thêm en passant (giản lược) hêt cứu
    
    return hash;
}

// Tra cứu transposition table
int AIEngine::probeTT(unsigned long long hash, int depth, int alpha, int beta, Move& bestMove) {
    TranspositionEntry& entry = transpositionTable[hash % TT_SIZE];
    
    if (entry.hash == hash && entry.depth >=   depth) {
        transpositionHits++;
        
        if (entry.nodeType == EXACT) {
            return entry.score;
        }
        if (entry.nodeType == LOWER_BOUND && entry.score >= beta) {
            return beta;
        }
        if (entry.nodeType == UPPER_BOUND && entry.score <= alpha) {
            return alpha;
        }
        
        bestMove = entry.bestMove;
    }
    
    return INT_MIN; // Không tìm thấy
}

// Lưu vào transposition table
void AIEngine::storeTT(unsigned long long hash, int depth, int score, int nodeType, const Move& bestMove) {
    TranspositionEntry& entry = transpositionTable[hash % TT_SIZE];
    
    // Replacement strategy: luôn thay thế entry cũ hơn hoặc cùng depth
    if (entry.depth <= depth) {
        entry.hash = hash;
        entry.depth = depth;
        entry.score = score;
        entry.nodeType = nodeType;
        entry.bestMove = bestMove;
        entry.age++;
    }
}

// Đánh giá bàn cờ
int AIEngine::evaluateBoard(const Board& board) {
    nodesEvaluated++;
    
    // Kiểm tra chiếu hết
    if (board.isCheckmate(WHITE)) return -100000;
    if (board.isCheckmate(BLACK)) return 100000;
    
    // Kiểm tra hòa
    if (board.isStalemate(board.getCurrentTurn()) || board.isDraw()) {
        return 0;
    }
    
    int score = 0;
    
    // 1. Điểm vật chất
    score += evaluateMaterial(board);
    
    // 2. Điểm vị trí
    score += evaluatePosition(board);
    
    // 3. Cấu trúc tốt
    score += evaluatePawnStructure(board);
    
    // 4. An toàn vua
    score += evaluateKingSafety(board);
    
    // 5. Di động
    score += evaluateMobility(board);
    
    // 6. Kiểm soát trung tâm
    score += evaluateCenterControl(board);
    
    // 7. Triển khai quân
    score += evaluateDevelopment(board);
    
    return (board.getCurrentTurn() == WHITE) ? score : -score;
}

// Đánh giá vật chất
int AIEngine::evaluateMaterial(const Board& board) {
    int score = 0;
    
    for (int row = 0; row < 8; row++) {
        for (int col = 0; col < 8; col++) {
            ChessPiece piece = board.getPiece(row, col);
            if (!piece.isEmpty()) {
                int value = piece.getValue();
                score += (piece.color == WHITE) ? value : -value;
            }
        }
    }
    
    return score;
}

// Đánh giá vị trí
int AIEngine::evaluatePosition(const Board& board) {
    int score = 0;
    bool isEndgameState = isEndgame(board);  // SỬA: Đổi biến thành isEndgameState
    
    for (int row = 0; row < 8; row++) {
        for (int col = 0; col < 8; col++) {
            ChessPiece piece = board.getPiece(row, col);
            if (piece.isEmpty()) continue;
            
            int index = row * 8 + col;
            int pieceScore = 0;
            
            // Áp dụng piece-square table
            switch(piece.type) {
                case PAWN:
                    pieceScore = pawnTable[(piece.color == WHITE) ? index : 63 - index];
                    break;
                case KNIGHT:
                    pieceScore = knightTable[(piece.color == WHITE) ? index : 63 - index];
                    break;
                case BISHOP:
                    pieceScore = bishopTable[(piece.color == WHITE) ? index : 63 - index];
                    break;
                case ROOK:
                    pieceScore = rookTable[(piece.color == WHITE) ? index : 63 - index];
                    break;
                case QUEEN:
                    pieceScore = queenTable[(piece.color == WHITE) ? index : 63 - index];
                    break;
                case KING:
                    if (isEndgameState) {
                        pieceScore = kingTableEnd[(piece.color == WHITE) ? index : 63 - index];
                    } else {
                        pieceScore = kingTableMiddle[(piece.color == WHITE) ? index : 63 - index];
                    }
                    break;
            }
            
            score += (piece.color == WHITE) ? pieceScore : -pieceScore;
        }
    }
    
    return score;
}

// Đánh giá cấu trúc tốt
int AIEngine::evaluatePawnStructure(const Board& board) {
    int score = 0;
    
    // Đếm tốt cô lập, tốt thông, tốt chồng
    for (int col = 0; col < 8; col++) {
        bool whitePawnOnFile = false;
        bool blackPawnOnFile = false;
        
        for (int row = 0; row < 8; row++) {
            ChessPiece piece = board.getPiece(row, col);
            if (piece.type == PAWN) {
                if (piece.color == WHITE) whitePawnOnFile = true;
                else blackPawnOnFile = true;
            }
        }
        
        // Tốt cô lập (không có tốt cùng màu trên cột kề)
        if (whitePawnOnFile) {
            bool hasNeighbor = false;
            if (col > 0) {
                for (int r = 0; r < 8; r++) {
                    ChessPiece p = board.getPiece(r, col - 1);
                    if (p.type == PAWN && p.color == WHITE) hasNeighbor = true;
                }
            }
            if (col < 7) {
                for (int r = 0; r < 8; r++) {
                    ChessPiece p = board.getPiece(r, col + 1);
                    if (p.type == PAWN && p.color == WHITE) hasNeighbor = true;
                }
            }
            if (!hasNeighbor) score -= 10; // Tốt cô lập bị trừ điểm
        }
        
        if (blackPawnOnFile) {
            bool hasNeighbor = false;
            if (col > 0) {
                for (int r = 0; r < 8; r++) {
                    ChessPiece p = board.getPiece(r, col - 1);
                    if (p.type == PAWN && p.color == BLACK) hasNeighbor = true;
                }
            }
            if (col < 7) {
                for (int r = 0; r < 8; r++) {
                    ChessPiece p = board.getPiece(r, col + 1);
                    if (p.type == PAWN && p.color == BLACK) hasNeighbor = true;
                }
            }
            if (!hasNeighbor) score += 10;
        }
    }
    
    return score;
}

// Đánh giá an toàn vua
int AIEngine::evaluateKingSafety(const Board& board) {
    int score = 0;
    
    // Tìm vua trắng và đen
    Position whiteKing = board.findKing(WHITE);
    Position blackKing = board.findKing(BLACK);
    
    if (whiteKing.isValid()) {
        // Trừ điểm nếu vua ở giữa bàn cờ trong opening/middle game
        if (!isEndgame(board)) {  // SỬA: Gọi hàm đúng tên
            int centerDist = abs(whiteKing.row - 3.5) + abs(whiteKing.col - 3.5);
            score -= centerDist * 5; // Càng xa trung tâm càng an toàn
        }
        
        // Kiểm tra pawn shield (tốt bảo vệ vua)
        int pawnShield = 0;
        for (int dr = -1; dr <= 1; dr++) {
            for (int dc = -1; dc <= 1; dc++) {
                if (dr == 0 && dc == 0) continue;
                int r = whiteKing.row + dr;
                int c = whiteKing.col + dc;
                if (r >= 0 && r < 8 && c >= 0 && c < 8) {
                    ChessPiece p = board.getPiece(r, c);
                    if (p.type == PAWN && p.color == WHITE) {
                        pawnShield++;
                    }
                }
            }
        }
        score += pawnShield * 15;
    }
    
    if (blackKing.isValid()) {
        if (!isEndgame(board)) {  // SỬA: Gọi hàm đúng tên
            int centerDist = abs(blackKing.row - 3.5) + abs(blackKing.col - 3.5);
            score += centerDist * 5;
        }
        
        int pawnShield = 0;
        for (int dr = -1; dr <= 1; dr++) {
            for (int dc = -1; dc <= 1; dc++) {
                if (dr == 0 && dc == 0) continue;
                int r = blackKing.row + dr;
                int c = blackKing.col + dc;
                if (r >= 0 && r < 8 && c >= 0 && c < 8) {
                    ChessPiece p = board.getPiece(r, c);
                    if (p.type == PAWN && p.color == BLACK) {
                        pawnShield++;
                    }
                }
            }
        }
        score -= pawnShield * 15;
    }
    
    return score;
}

// Đánh giá di động (mobility)
int AIEngine::evaluateMobility(const Board& board) {
    int score = 0;
    
    // Đếm số nước đi hợp lệ cho mỗi bên
    vector<Move> whiteMoves = board.getAllValidMoves(WHITE);
    vector<Move> blackMoves = board.getAllValidMoves(BLACK);
    
    score += (whiteMoves.size() - blackMoves.size()) * 2;
    
    return score;
}

// Đánh giá kiểm soát trung tâm
int AIEngine::evaluateCenterControl(const Board& board) {
    int score = 0;
    
    // Ô trung tâm: d3,d4,e3,e4 (row 2-3, col 3-4 trong 0-based)
    int centerSquares[4][2] = {{2,3}, {2,4}, {3,3}, {3,4}};
    
    for (auto& sq : centerSquares) {
        int row = sq[0];
        int col = sq[1];
        
        // Kiểm tra quân nào kiểm soát ô này
        for (int r = 0; r < 8; r++) {
            for (int c = 0; c < 8; c++) {
                ChessPiece piece = board.getPiece(r, c);
                if (!piece.isEmpty()) {
                    Position from(r, c);
                    Position to(row, col);
                    Move testMove(from, to);
                    
                    // Nếu quân này có thể đến ô trung tâm
                    if (board.isValidMove(testMove)) {
                        score += (piece.color == WHITE) ? 3 : -3;
                    }
                }
            }
        }
    }
    
    return score;
}

// Đánh giá triển khai quân
int AIEngine::evaluateDevelopment(const Board& board) {
    int score = 0;
    
    // Tượng và mã chưa di chuyển bị trừ điểm (trong opening)
    if (!isEndgame(board)) {  // SỬA: Gọi hàm đúng tên
        // Kiểm tra quân trắng
        for (int row = 0; row < 2; row++) {
            for (int col = 0; col < 8; col++) {
                ChessPiece piece = board.getPiece(row, col);
                if (piece.type == BISHOP || piece.type == KNIGHT) {
                    if (piece.color == WHITE) {
                        score -= 10; // Chưa phát triển
                    }
                }
            }
        }
        
        // Kiểm tra quân đen
        for (int row = 6; row < 8; row++) {
            for (int col = 0; col < 8; col++) {
                ChessPiece piece = board.getPiece(row, col);
                if (piece.type == BISHOP || piece.type == KNIGHT) {
                    if (piece.color == BLACK) {
                        score += 10;
                    }
                }
            }
        }
    }
    
    return score;
}

// Kiểm tra có phải endgame không - SỬA TÊN HÀM NÀY
bool AIEngine::isEndgame(const Board& board) {
    int totalMaterial = abs(board.getMaterialScore(WHITE)) + abs(board.getMaterialScore(BLACK));
    
    // Endgame nếu tổng vật chất thấp (không có hậu, ít quân)
    return totalMaterial < 2000; // Giá trị heuristic
}

// Quiescence search (tìm kiếm tĩnh)
int AIEngine::quiescenceSearch(Board& board, int alpha, int beta, int depth) {
    quiescenceNodes++;
    
    // Đánh giá tĩnh
    int standPat = evaluateBoard(board);
    
    if (standPat >= beta) return beta;
    if (alpha < standPat) alpha = standPat;
    
    // Chỉ xem xét các nước đi chiến thuật (ăn quân)
    vector<Move> moves = board.getAllValidMoves(board.getCurrentTurn());
    vector<Move> tacticalMoves;
    
    for (const Move& move : moves) {
        if (isMoveTactical(board, move)) {
            tacticalMoves.push_back(move);
        }
    }
    
    // Sắp xếp theo SEE
    sort(tacticalMoves.begin(), tacticalMoves.end(),
        [this, &board](const Move& a, const Move& b) {
            return see(board, a) > see(board, b);
        });
    
    for (const Move& move : tacticalMoves) {
        // Giới hạn độ sâu quiescence
        if (depth <= 0) break;
        
        Board newBoard = board;
        if (newBoard.makeMove(move)) {
            int score = -quiescenceSearch(newBoard, -beta, -alpha, depth - 1);
            
            if (score >= beta) return beta;
            if (score > alpha) alpha = score;
        }
    }
    
    return alpha;
}

// Alpha-Beta với move ordering
int AIEngine::alphaBeta(Board& board, int depth, int alpha, int beta, bool maximizingPlayer) {
    nodesEvaluated++;
    
    // Kiểm tra thời gian
    if (shouldStopSearch()) {
        timeLimitExceeded = true;
        return 0;
    }
    
    // Kiểm tra chiếu hết/hòa ở node lá
    if (board.isCheckmate(WHITE)) return -100000 + (maxDepth - depth); // Chiếu hết sớm tốt hơn
    if (board.isCheckmate(BLACK)) return 100000 - (maxDepth - depth);
    if (board.isStalemate(board.getCurrentTurn()) || board.isDraw()) {
        return 0;
    }
    
    // Ở độ sâu 0, dùng quiescence search
    if (depth == 0) {
        return quiescenceSearch(board, alpha, beta, quiescenceDepth);
    }
    
    // Tra cứu transposition table
    unsigned long long hash = computeHash(board);
    Move ttMove;
    int ttScore = probeTT(hash, depth, alpha, beta, ttMove);
    if (ttScore != INT_MIN) {
        return ttScore;
    }
    
    // Lấy tất cả nước đi hợp lệ
    vector<Move> moves = board.getAllValidMoves(board.getCurrentTurn());
    
    // Nếu không có nước đi nào (không nên xảy ra vì đã kiểm tra chiếu hết/hòa)
    if (moves.empty()) {
        return evaluateBoard(board);
    }
    
    // Sắp xếp nước đi
    orderMoves(board, moves, maxDepth - depth);
    
    int bestScore = maximizingPlayer ? INT_MIN : INT_MAX;
    Move bestMove;
    int nodeType = UPPER_BOUND;
    
    for (const Move& move : moves) {
        Board newBoard = board;
        if (!newBoard.makeMove(move)) continue;
        
        int score = alphaBeta(newBoard, depth - 1, alpha, beta, !maximizingPlayer);
        
        if (maximizingPlayer) {
            if (score > bestScore) {
                bestScore = score;
                bestMove = move;
                if (score > alpha) {
                    alpha = score;
                    nodeType = EXACT;
                }
                if (alpha >= beta) {
                    // Beta cutoff
                    cutoffs++;
                    
                    // Cập nhật history heuristic
                    int fromIdx = move.from.row * 8 + move.from.col;
                    int toIdx = move.to.row * 8 + move.to.col;
                    historyHeuristic[fromIdx * 64 + toIdx] += depth * depth;
                    
                    // Cập nhật killer move
                    int ply = maxDepth - depth;
                    if (!(move == killerMoves[ply][0])) {
                        killerMoves[ply][1] = killerMoves[ply][0];
                        killerMoves[ply][0] = move;
                    }
                    
                    nodeType = LOWER_BOUND;
                    break;
                }
            }
        } else {
            if (score < bestScore) {
                bestScore = score;
                bestMove = move;
                if (score < beta) {
                    beta = score;
                    nodeType = EXACT;
                }
                if (alpha >= beta) {
                    cutoffs++;
                    
                    int fromIdx = move.from.row * 8 + move.from.col;
                    int toIdx = move.to.row * 8 + move.to.col;
                    historyHeuristic[fromIdx * 64 + toIdx] += depth * depth;
                    
                    int ply = maxDepth - depth;
                    if (!(move == killerMoves[ply][0])) {
                        killerMoves[ply][1] = killerMoves[ply][0];
                        killerMoves[ply][0] = move;
                    }
                    
                    nodeType = LOWER_BOUND;
                    break;
                }
            }
        }
    }
    
    // Lưu vào transposition table
    if (!timeLimitExceeded) {
        storeTT(hash, depth, bestScore, nodeType, bestMove);
    }
    
    return bestScore;
}

// Sắp xếp nước đi
void AIEngine::orderMoves(Board& board, vector<Move>& moves, int ply) {
    vector<OrderedMove> ordered;
    
    for (Move& move : moves) {
        int score = 0;
        
        // 1. Nước đi từ transposition table
        // (ttMove đã được xử lý riêng)
        
        // 2. Nước đi ăn quân (theo MVV-LVA: Most Valuable Victim - Least Valuable Aggressor)
        ChessPiece target = board.getPiece(move.to);
        if (!target.isEmpty()) {
            score = target.getValue() * 10 - board.getPiece(move.from).getValue();
        }
        
        // 3. Killer moves
        if (ply < (int)killerMoves.size()) {
            if (move == killerMoves[ply][0]) score += 9000;
            else if (move == killerMoves[ply][1]) score += 8000;
        }
        
        // 4. History heuristic
        int fromIdx = move.from.row * 8 + move.from.col;
        int toIdx = move.to.row * 8 + move.to.col;
        score += historyHeuristic[fromIdx * 64 + toIdx] / 100;
        
        // 5. Nước đi gây chiếu
        Board testBoard = board;
        if (testBoard.makeMove(move)) {
            if (testBoard.isInCheck(testBoard.getCurrentTurn())) {
                score += 50;
            }
        }
        
        // 6. Nước đi phong cấp
        ChessPiece mover = board.getPiece(move.from);
        if (mover.type == PAWN && (move.to.row == 0 || move.to.row == 7)) {
            score += 500; // Khuyến khích phong cấp
        }
        
        // 7. Nước đi phát triển quân (trong opening)
        if (!isEndgame(board)) {  // SỬA: Gọi hàm đúng tên
            if (mover.type == KNIGHT || mover.type == BISHOP) {
                if (!mover.hasMoved) {
                    score += 30;
                }
            }
        }
        
        ordered.push_back(OrderedMove(move, score));
    }
    
    // Sắp xếp giảm dần theo score
    sort(ordered.begin(), ordered.end());
    
    // Copy lại vào moves
    moves.clear();
    for (auto& om : ordered) {
        moves.push_back(om.move);
    }
}

// Đánh giá nước đi (cho move ordering)
int AIEngine::evaluateMove(const Board& board, const Move& move) {
    int score = 0;
    
    ChessPiece piece = board.getPiece(move.from);
    ChessPiece target = board.getPiece(move.to);
    
    // MVV-LVA
    if (!target.isEmpty()) {
        score = target.getValue() * 10 - piece.getValue();
    }
    
    // Phong cấp
    if (piece.type == PAWN && (move.to.row == 0 || move.to.row == 7)) {
        score += 900; // Hậu
    }
    
    // Nhập thành
    if (piece.type == KING && abs(move.to.col - move.from.col) == 2) {
        score += 50;
    }
    
    return score;
}

// Static Exchange Evaluation
int AIEngine::see(const Board& board, const Move& move) {
    // Giản lược: trả về giá trị quân bị ăn
    ChessPiece target = board.getPiece(move.to);
    if (!target.isEmpty()) {
        return target.getValue();
    }
    
    // Bắt tốt qua đường
    if (move.to == board.getEnPassantTarget()) {
        return 100; // Giá trị tốt
    }
    
    return 0;
}

// Kiểm tra nước đi có an toàn không
bool AIEngine::isMoveSafe(const Board& board, const Move& move) {
    Board testBoard = board;
    if (!testBoard.makeMove(move)) return false;
    
    // Nước đi không để vua bị chiếu
    return !testBoard.isInCheck(testBoard.getCurrentTurn());
}

// Kiểm tra nước đi có chiến thuật không (ăn quân, chiếu)
bool AIEngine::isMoveTactical(const Board& board, const Move& move) {
    ChessPiece target = board.getPiece(move.to);
    if (!target.isEmpty()) return true;
    
    // Bắt tốt qua đường
    if (move.to == board.getEnPassantTarget()) return true;
    
    // Chiếu
    Board testBoard = board;
    if (testBoard.makeMove(move)) {
        return testBoard.isInCheck(testBoard.getCurrentTurn());
    }
    
    return false;
}

// Tìm nước đi tốt nhất
EvaluationResult AIEngine::findBestMove(Board& board, int maxTime) {
    EvaluationResult result;
    auto startTime = high_resolution_clock::now();
    
    resetStatistics();
    timeLimitExceeded = false;
    maxTimeMs = maxTime;
    searchStartTime = startTime;
    
    // Lấy tất cả nước đi hợp lệ
    vector<Move> moves = board.getAllValidMoves(board.getCurrentTurn());
    
    if (moves.empty()) {
        result.score = (board.isInCheck(board.getCurrentTurn())) ? -100000 : 0;
        return result;
    }
    
    // Theo độ khó
    switch(difficulty) {
        case AI_EASY:
            result.bestMove = getRandomMove(board);
            break;
            
        case AI_MEDIUM:
            result.bestMove = getSimpleMove(board);
            break;
            
        case AI_HARD:
            result.bestMove = getBestMove(board);
            break;
    }
    
    auto endTime = high_resolution_clock::now();
    result.timeSpent = duration_cast<milliseconds>(endTime - startTime).count() / 1000.0;
    result.nodesEvaluated = nodesEvaluated;
    result.depthReached = (difficulty == AI_HARD) ? maxDepth : 0;
    
    // Tính điểm cho move tìm được
    Board testBoard = board;
    if (testBoard.makeMove(result.bestMove)) {
        result.score = evaluateBoard(testBoard);
    }
    
    return result;
}

// AI dễ: chọn ngẫu nhiên
Move AIEngine::getRandomMove(const Board& board) {
    vector<Move> moves = board.getAllValidMoves(board.getCurrentTurn());
    
    if (moves.empty()) return Move();
    
    random_device rd;
    mt19937 gen(rd());
    uniform_int_distribution<> dis(0, moves.size() - 1);
    
    return moves[dis(gen)];
}

// AI trung bình: heuristic đơn giản
Move AIEngine::getSimpleMove(const Board& board) {
    vector<Move> moves = board.getAllValidMoves(board.getCurrentTurn());
    
    if (moves.empty()) return Move();
    
    // Sắp xếp theo heuristic đơn giản
    vector<pair<int, Move>> scoredMoves;
    
    for (const Move& move : moves) {
        int score = 0;
        
        // Ưu tiên ăn quân
        ChessPiece target = board.getPiece(move.to);
        if (!target.isEmpty()) {
            score += target.getValue();
        }
        
        // Ưu tiên phong cấp
        ChessPiece piece = board.getPiece(move.from);
        if (piece.type == PAWN && (move.to.row == 0 || move.to.row == 7)) {
            score += 900;
        }
        
        // Ưu tiên chiếu
        Board testBoard = board;
        if (testBoard.makeMove(move)) {
            if (testBoard.isInCheck(testBoard.getCurrentTurn())) {
                score += 50;
            }
        }
        
        // Tránh để quân bị ăn
        if (!isMoveSafe(board, move)) {
            score -= piece.getValue();
        }
        
        scoredMoves.push_back({score, move});
    }
    
    // Sắp xếp giảm dần
    sort(scoredMoves.begin(), scoredMoves.end(),
        [](const pair<int, Move>& a, const pair<int, Move>& b) {
            return a.first > b.first;
        });
    
    // Chọn nước đi tốt nhất (có thể thêm randomness)
    return scoredMoves[0].second;
}

// AI khó: minimax/alpha-beta
Move AIEngine::getBestMove(Board& board) {
    vector<Move> moves = board.getAllValidMoves(board.getCurrentTurn());
    
    if (moves.empty()) return Move();
    
    int bestScore = INT_MIN;
    Move bestMove;
    bool maximizingPlayer = (board.getCurrentTurn() == WHITE);
    
    // Tìm kiếm theo độ sâu tăng dần (iterative deepening)
    for (int depth = 1; depth <= maxDepth && !timeLimitExceeded; depth++) {
        int currentBestScore = maximizingPlayer ? INT_MIN : INT_MAX;
        Move currentBestMove;
        
        // Sắp xếp moves từ kết quả độ sâu trước
        if (depth > 1) {
            orderMoves(board, moves, 0);
        }
        
        for (const Move& move : moves) {
            Board newBoard = board;
            if (!newBoard.makeMove(move)) continue;
            
            int score = alphaBeta(newBoard, depth - 1, INT_MIN, INT_MAX, !maximizingPlayer);
            
            if (timeLimitExceeded) break;
            
            if (maximizingPlayer) {
                if (score > currentBestScore) {
                    currentBestScore = score;
                    currentBestMove = move;
                }
            } else {
                if (score < currentBestScore) {
                    currentBestScore = score;
                    currentBestMove = move;
                }
            }
        }
        
        if (!timeLimitExceeded && currentBestMove.isValid()) {
            bestScore = currentBestScore;
            bestMove = currentBestMove;
        }
    }
    
    // Nếu không tìm được move (hết thời gian), dùng move đầu tiên
    if (!bestMove.isValid() && !moves.empty()) {
        bestMove = moves[0];
    }
    
    return bestMove;
}

// Cài đặt độ khó 
void AIEngine::setDifficulty(AIDifficulty diff) {
    difficulty = diff;
    
    switch(difficulty) {
        case AI_EASY:
            maxDepth = 2;
            maxTimeMs = 1000;
            quiescenceDepth = 1;
            break;
        case AI_MEDIUM:
            maxDepth = 4;
            maxTimeMs = 3000;
            quiescenceDepth = 2;
            break;
        case AI_HARD:
            maxDepth = 6;
            maxTimeMs = 5000;
            quiescenceDepth = 3;
            break;
    }
    
    // Điều chỉnh killer moves size
    killerMoves.resize(maxDepth + 10);
}

// Reset thống kê
void AIEngine::resetStatistics() {
    nodesEvaluated = 0;
    cutoffs = 0;
    transpositionHits = 0;
    quiescenceNodes = 0;
}

// In thống kê
void AIEngine::printStatistics() const {
    cout << "\n=== AI Statistics ===" << endl;
    cout << "Nodes evaluated: " << nodesEvaluated << endl;
    cout << "Cutoffs: " << cutoffs << endl;
    cout << "Transposition hits: " << transpositionHits << endl;
    cout << "Quiescence nodes: " << quiescenceNodes << endl;
    // Sửa lỗi dòng 1062: thêm ép kiểu
    cout << "Cutoff rate: " << (cutoffs * 100.0 / max(1, nodesEvaluated)) << "%" << endl;
}

// Kiểm tra có nên dừng tìm kiếm không
bool AIEngine::shouldStopSearch() {
    auto currentTime = high_resolution_clock::now();
    auto elapsed = duration_cast<milliseconds>(currentTime - searchStartTime).count();
    
    return elapsed > maxTimeMs;
}

// Lấy thời gian đã dùng
int AIEngine::getTimeUsed() const {
    auto currentTime = high_resolution_clock::now();
    return duration_cast<milliseconds>(currentTime - searchStartTime).count();
}

// Performance test
void AIEngine::runPerftTest(Board& board, int depth) {
    auto start = high_resolution_clock::now();
    unsigned long long nodes = perft(board, depth);
    auto end = high_resolution_clock::now();
    
    auto duration = duration_cast<milliseconds>(end - start);
    
    cout << "\nPerft results depth " << depth << ":" << endl;
    cout << "Nodes: " << nodes << endl;
    cout << "Time: " << duration.count() << " ms" << endl;
    // Sửa lỗi: ép kiểu đúng
    cout << "Nodes/sec: " << (nodes * 1000.0 / max(1LL, (long long)duration.count())) << endl;
}

unsigned long long AIEngine::perft(Board& board, int depth) {
    if (depth == 0) return 1;
    
    vector<Move> moves = board.getAllValidMoves(board.getCurrentTurn());
    unsigned long long nodes = 0;
    
    for (const Move& move : moves) {
        Board newBoard = board;
        if (newBoard.makeMove(move)) {
            nodes += perft(newBoard, depth - 1);
        }
    }
    
    return nodes;
}

// Evaluate endgame (cần thêm định nghĩa vì khai báo trong header)
int AIEngine::evaluateEndgame(const Board& board) {
    // Giản lược: dùng evaluateBoard thông thường
    return evaluateBoard(board);
}

// Get book move (cần thêm định nghĩa)
Move AIEngine::getBookMove(const Board& board) {
    return Move(); // Giản lược ( ko có book move) 
}

// Debug
void AIEngine::debugPrintEvaluation(const Board& board) {
    int material = evaluateMaterial(board);
    int position = evaluatePosition(board);
    int pawns = evaluatePawnStructure(board);
    int king = evaluateKingSafety(board);
    int mobility = evaluateMobility(board);
    int center = evaluateCenterControl(board);
    int development = evaluateDevelopment(board);
    int total = evaluateBoard(board);
    
    cout << "\n=== Evaluation Breakdown ===" << endl;
    cout << "Material: " << material << endl;
    cout << "Position: " << position << endl;
    cout << "Pawn structure: " << pawns << endl;
    cout << "King safety: " << king << endl;
    cout << "Mobility: " << mobility << endl;
    cout << "Center control: " << center << endl;
    cout << "Development: " << development << endl;
    cout << "Total: " << total << endl;
}

void AIEngine::debugPrintMoveScores(const Board& board, const vector<Move>& moves) {
    cout << "\n=== Move Scores ===" << endl;
    vector<pair<int, Move>> scored;
    
    for (const Move& move : moves) {
        int score = evaluateMove(board, move);
        scored.push_back({score, move});
    }
    
    sort(scored.begin(), scored.end(),
        [](const pair<int, Move>& a, const pair<int, Move>& b) {
            return a.first > b.first;
        });
    
    for (const auto& p : scored) {
        cout << p.second.toString() << ": " << p.first << endl;
    }
}

// ==================== OPENING BOOK ====================

OpeningBook::OpeningBook() {}

OpeningBook::~OpeningBook() {}

bool OpeningBook::loadBook(const std::string& filename) {
    // Giản lược - thực tế cần đọc file ( ko có tài liệu )
    return false;
}

bool OpeningBook::saveBook(const std::string& filename) {
    return false;
}

void OpeningBook::addPosition(const std::string& fen, const Move& move, int weight) {
    auto it = fenIndex.find(fen);
    if (it != fenIndex.end()) {
        int idx = it->second;
        entries[idx].moves.push_back(move);
        entries[idx].weights.push_back(weight);
    } else {
        vector<Move> moves = {move};
        vector<int> weights = {weight};
        entries.push_back(BookEntry(fen, moves, weights));
        fenIndex[fen] = entries.size() - 1;
    }
}

Move OpeningBook::getMove(const std::string& fen) {
    auto it = fenIndex.find(fen);
    if (it != fenIndex.end()) {
        const BookEntry& entry = entries[it->second];
        
        // Tính tổng weights
        int totalWeight = 0;
        for (int w : entry.weights) {
            totalWeight += w;
        }
        
        // Chọn random theo weight
        random_device rd;
        mt19937 gen(rd());
        uniform_int_distribution<> dis(0, totalWeight - 1);
        int r = dis(gen);
        
        int cumulative = 0;
        for (size_t i = 0; i < entry.moves.size(); i++) {
            cumulative += entry.weights[i];
            if (r < cumulative) {
                return entry.moves[i];
            }
        }
        
        return entry.moves[0];
    }
    
    return Move(); // Không có trong book
}

bool OpeningBook::isInBook(const std::string& fen) const {
    return fenIndex.find(fen) != fenIndex.end();
}

void OpeningBook::generateFromPGN(const std::string& pgnFile) {
    // Giản lược
}

// ==================== ENDGAME TABLEBASE ====================

EndgameTablebase::EndgameTablebase(int maxPieces) : maxPieces(maxPieces) {}

EndgameTablebase::~EndgameTablebase() {}

bool EndgameTablebase::probe(const Board& board, int& result, int& dtm) {
    // Giản lược
    return false;
}

void EndgameTablebase::generateAllEndgames(int pieces) {
    // Giản lược - cần thuật toán retrograde analysis
}

bool EndgameTablebase::isKPKWinning(const Board& board) {
    // Giản lược
    return false;
}

bool EndgameTablebase::isKBNKWin(const Board& board) {
    return true; // Luôn thắng về lý thuyết
}

bool EndgameTablebase::isKRKWin(const Board& board) {
    return true; // Luôn thắng
}

bool EndgameTablebase::isKQKWin(const Board& board) {
    return true; // Luôn thắng
}

// ==================== TIME MANAGER ====================

TimeManager::TimeManager(int totalTimeMs, int incrementMs, int movesToGo)
    : totalTime(totalTimeMs), increment(incrementMs), movesToGo(movesToGo) {
    
    // Tính thời gian tối ưu cho nước đi này
    if (movesToGo > 0) {
        optimalTime = totalTime / movesToGo;
    } else {
        optimalTime = totalTime / 40; // Mặc định 40 nước
    }
    
    maxTime = min(totalTime * 3 / 4, optimalTime * 3);
}

void TimeManager::startMove() {
    startTime = high_resolution_clock::now();
}

bool TimeManager::shouldStop(int nodesSearched, int depthReached) {
    auto current = high_resolution_clock::now();
    auto elapsed = duration_cast<milliseconds>(current - startTime).count();
    
    // Dừng nếu đã dùng quá optimalTime
    return elapsed > optimalTime;
}

int TimeManager::getTimeForMove(bool isCritical) {
    if (isCritical) {
        return min(optimalTime * 2, maxTime);
    }
    return optimalTime;
}

int TimeManager::getTimeUsed() const {
    auto current = high_resolution_clock::now();
    return duration_cast<milliseconds>(current - startTime).count();
}

int TimeManager::getTimeLeft() const {
    return totalTime - getTimeUsed();
}

void TimeManager::adjustForPosition(float complexity) {
    // Điều chỉnh thời gian theo độ phức tạp
    optimalTime = (int)(optimalTime * complexity);
    maxTime = (int)(maxTime * complexity);
}

void TimeManager::panicMode() {
    // Chế độ panic: dùng ít thời gian hơn
    optimalTime /= 2;
    maxTime /= 2;
}