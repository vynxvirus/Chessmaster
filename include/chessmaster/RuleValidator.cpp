#include "RuleValidator.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdlib>

namespace {

bool isWhite(char p) { return p >= 'A' && p <= 'Z'; }
bool isBlack(char p) { return p >= 'a' && p <= 'z'; }
char upper(char p) { return static_cast<char>(std::toupper(static_cast<unsigned char>(p))); }

void pseudo(const BoardState& s, int r, int c, std::vector<Move>& out) {
    const char p = s.sq[r][c];
    if (p == '.') return;
    const bool white = isWhite(p);
    const char kind = upper(p);

    auto add = [&](int tr, int tc) {
        if (tr < 0 || tr >= 8 || tc < 0 || tc >= 8) return;
        char target = s.sq[tr][tc];
        if (target == '.' || (white ? isBlack(target) : isWhite(target)))
            out.push_back({r, c, tr, tc, 0});
    };
    auto ray = [&](int dr, int dc) {
        int tr = r + dr, tc = c + dc;
        while (tr >= 0 && tr < 8 && tc >= 0 && tc < 8) {
            char target = s.sq[tr][tc];
            if (target == '.') out.push_back({r,c,tr,tc,0});
            else {
                if (white ? isBlack(target) : isWhite(target))
                    out.push_back({r,c,tr,tc,0});
                break;
            }
            tr += dr; tc += dc;
        }
    };

    if (kind == 'P') {
        int dr = white ? -1 : 1;
        int start = white ? 6 : 1;
        if (r + dr >= 0 && r + dr < 8 && s.sq[r+dr][c] == '.') {
            out.push_back({r,c,r+dr,c,0});
            if (r == start && s.sq[r+2*dr][c] == '.')
                out.push_back({r,c,r+2*dr,c,0});
        }
        for (int dc : {-1,1}) {
            int tr = r + dr, tc = c + dc;
            if (tr < 0 || tr >= 8 || tc < 0 || tc >= 8) continue;
            char target = s.sq[tr][tc];
            if (target != '.' && (white ? isBlack(target) : isWhite(target)))
                out.push_back({r,c,tr,tc,0});
            if (tr == s.epRow && tc == s.epCol)
                out.push_back({r,c,tr,tc,0});
        }
    } else if (kind == 'N') {
        for (int dr : {-2,-1,1,2})
            for (int dc : {-2,-1,1,2})
                if (std::abs(dr) + std::abs(dc) == 3) add(r+dr,c+dc);
    } else if (kind == 'K') {
        for (int dr=-1; dr<=1; ++dr)
            for (int dc=-1; dc<=1; ++dc)
                if (dr || dc) add(r+dr,c+dc);
    } else if (kind == 'B' || kind == 'R' || kind == 'Q') {
        if (kind == 'B' || kind == 'Q') {
            ray(-1,-1); ray(-1,1); ray(1,-1); ray(1,1);
        }
        if (kind == 'R' || kind == 'Q') {
            ray(-1,0); ray(1,0); ray(0,-1); ray(0,1);
        }
    }
}

bool sameMove(const Move& a, const Move& b) {
    return a.fromRow == b.fromRow && a.fromCol == b.fromCol &&
           a.toRow == b.toRow && a.toCol == b.toCol;
}

}

BoardState BoardState::empty() {
    BoardState s;
    for (auto& row : s.sq)
        for (char& c : row) c = '.';
    s.whiteToMove = true;
    s.wCastleK = s.wCastleQ = s.bCastleK = s.bCastleQ = false;
    s.epRow = s.epCol = -1;
    return s;
}

BoardState BoardState::initial() {
    BoardState s = empty();
    s.whiteToMove = true;
    s.wCastleK = s.wCastleQ = s.bCastleK = s.bCastleQ = true;
    const char backBlack[] = {'r','n','b','q','k','b','n','r'};
    const char backWhite[] = {'R','N','B','Q','K','B','N','R'};
    for (int c=0;c<8;++c) {
        s.sq[0][c] = backBlack[c];
        s.sq[1][c] = 'p';
        s.sq[6][c] = 'P';
        s.sq[7][c] = backWhite[c];
    }
    return s;
}

bool RuleValidator::isSquareAttacked(const BoardState& s, int row, int col, bool byWhite) {
    for (int r=0;r<8;++r) for (int c=0;c<8;++c) {
        char p=s.sq[r][c];
        if (p == '.' || isWhite(p) != byWhite) continue;
        char k=upper(p);
        if (k=='P') {
            int dr=byWhite?-1:1;
            if (r+dr==row && (c-1==col || c+1==col)) return true;
        } else if (k=='N') {
            if (std::abs(r-row)+std::abs(c-col)==3 &&
                std::abs(r-row)<=2 && std::abs(c-col)<=2) return true;
        } else if (k=='K') {
            if (std::abs(r-row)<=1 && std::abs(c-col)<=1) return true;
        } else {
            bool aligned=false, clear=true;
            int dr=row-r, dc=col-c;
            if (k=='B') aligned=std::abs(dr)==std::abs(dc) && dr!=0;
            if (k=='R') aligned=(dr==0)!=(dc==0);
            if (k=='Q') aligned=((dr==0)!=(dc==0)) || (std::abs(dr)==std::abs(dc)&&dr!=0);
            if (!aligned) continue;
            int sr=(dr==0?0:(dr>0?1:-1)), sc=(dc==0?0:(dc>0?1:-1));
            int rr=r+sr, cc=c+sc;
            while (rr!=row || cc!=col) {
                if (s.sq[rr][cc]!='.') { clear=false; break; }
                rr+=sr; cc+=sc;
            }
            if (clear) return true;
        }
    }
    return false;
}

bool RuleValidator::isInCheck(const BoardState& s, bool white) {
    for (int r=0;r<8;++r) for (int c=0;c<8;++c)
        if (s.sq[r][c] == (white?'K':'k'))
            return isSquareAttacked(s,r,c,!white);
    return false;
}

bool RuleValidator::isValidMove(const BoardState& s, const Move& m) {
    auto moves=legalMovesFrom(s,m.fromRow,m.fromCol);
    for (const Move& candidate:moves)
        if (sameMove(candidate,m)) return true;
    return false;
}

std::vector<Move> RuleValidator::legalMovesFrom(const BoardState& s, int row, int col) {
    std::vector<Move> out;
    if (!inBounds(row, col)) return out;
    char p=s.sq[row][col];
    if (p=='.' || (s.whiteToMove ? !isWhite(p) : !isBlack(p))) return out;
    pseudo(s,row,col,out);

    bool white=s.whiteToMove;
    if (upper(p)=='K') {
        int home=white?7:0;
        if (row==home && col==4 && !isInCheck(s,white)) {
            if ((white?s.wCastleK:s.bCastleK) &&
                s.sq[home][5]=='.' && s.sq[home][6]=='.' &&
                s.sq[home][7]==(white?'R':'r') &&
                !isSquareAttacked(s,home,5,!white) &&
                !isSquareAttacked(s,home,6,!white))
                out.push_back({row,col,home,6,0});
            if ((white?s.wCastleQ:s.bCastleQ) &&
                s.sq[home][1]=='.' && s.sq[home][2]=='.' && s.sq[home][3]=='.' &&
                s.sq[home][0]==(white?'R':'r') &&
                !isSquareAttacked(s,home,3,!white) &&
                !isSquareAttacked(s,home,2,!white))
                out.push_back({row,col,home,2,0});
        }
    }

    std::vector<Move> legal;
    for (const Move& m:out) {
        BoardState next=applyMove(s,m);
        if (!isInCheck(next,white)) legal.push_back(m);
    }
    return legal;
}

std::vector<Move> RuleValidator::allLegalMoves(const BoardState& s) {
    std::vector<Move> out;
    for (int r=0;r<8;++r) for (int c=0;c<8;++c)
        if (s.sq[r][c]!='.' && (s.whiteToMove?isWhite(s.sq[r][c]):isBlack(s.sq[r][c]))) {
            auto moves=legalMovesFrom(s,r,c);
            out.insert(out.end(),moves.begin(),moves.end());
        }
    return out;
}

BoardState RuleValidator::applyMove(const BoardState& s, const Move& m) {
    BoardState n=s;
    char piece=n.sq[m.fromRow][m.fromCol];
    char captured=n.sq[m.toRow][m.toCol];
    n.sq[m.fromRow][m.fromCol]='.';

    if (upper(piece)=='P' && m.fromCol!=m.toCol && captured=='.' &&
        m.toRow==s.epRow && m.toCol==s.epCol)
        n.sq[m.fromRow][m.toCol]='.';

    if (upper(piece)=='K' && std::abs(m.toCol-m.fromCol)==2) {
        int row=m.fromRow;
        if (m.toCol==6) {
            n.sq[row][5]=n.sq[row][7]; n.sq[row][7]='.';
        } else {
            n.sq[row][3]=n.sq[row][0]; n.sq[row][0]='.';
        }
    }

    char placed=piece;
    if (upper(piece)=='P' && (m.toRow==0 || m.toRow==7)) {
        char promo=std::toupper(static_cast<unsigned char>(m.promotion ? m.promotion : 'Q'));
        placed=(isWhite(piece)?promo:static_cast<char>(std::tolower(promo)));
    }
    n.sq[m.toRow][m.toCol]=placed;
    n.epRow=n.epCol=-1;
    if (upper(piece)=='P' && std::abs(m.toRow-m.fromRow)==2) {
        n.epRow=(m.fromRow+m.toRow)/2; n.epCol=m.fromCol;
    }
    if (piece=='K') { n.wCastleK=n.wCastleQ=false; }
    if (piece=='k') { n.bCastleK=n.bCastleQ=false; }
    if (piece=='R' && m.fromRow==7 && m.fromCol==0) n.wCastleQ=false;
    if (piece=='R' && m.fromRow==7 && m.fromCol==7) n.wCastleK=false;
    if (piece=='r' && m.fromRow==0 && m.fromCol==0) n.bCastleQ=false;
    if (piece=='r' && m.fromRow==0 && m.fromCol==7) n.bCastleK=false;
    if (m.toRow==7 && m.toCol==0) n.wCastleQ=false;
    if (m.toRow==7 && m.toCol==7) n.wCastleK=false;
    if (m.toRow==0 && m.toCol==0) n.bCastleQ=false;
    if (m.toRow==0 && m.toCol==7) n.bCastleK=false;
    n.whiteToMove=!n.whiteToMove;
    return n;
}

bool RuleValidator::isCheckmate(const BoardState& s) {
    return isInCheck(s,s.whiteToMove) && allLegalMoves(s).empty();
}

bool RuleValidator::isStalemate(const BoardState& s) {
    return !isInCheck(s,s.whiteToMove) && allLegalMoves(s).empty();
}

bool RuleValidator::checkDraw(const BoardState& s) {
    if (isStalemate(s)) return true;
    int nonKings=0; bool hasMinor=false;
    for (int r=0;r<8;++r) for (int c=0;c<8;++c) {
        char p=s.sq[r][c];
        if (p=='.'||upper(p)=='K') continue;
        ++nonKings;
        if (upper(p)=='B'||upper(p)=='N') hasMinor=true;
    }
    return nonKings==0 || (nonKings==1 && hasMinor);
}

void RuleValidator::pseudoMoves(const BoardState& s, int r, int c, std::vector<Move>& out) {
    pseudo(s,r,c,out);
}
