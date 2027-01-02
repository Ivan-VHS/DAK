#include "crown_four_rules.hpp"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdlib>

namespace dak::games::crown_four {
namespace {
constexpr std::array<Move, kMovesToMate> kWinningLine{{
    {7U, 9U},   // C4 -> E4
    {17U, 7U},  // C2 -> C4
    {7U, 5U},   // C4 -> A4
    {9U, 6U}    // E4 -> B4
}};
constexpr std::array<Move, 3U> kDarkReplies{{
    {0U, 1U},   // A5 -> B5
    {1U, 0U},   // B5 -> A5
    {0U, 1U}    // A5 -> B5
}};
constexpr std::array<std::array<int, 2>, 4> kDirections{{
    {{-1, 0}}, {{1, 0}}, {{0, -1}}, {{0, 1}}
}};

bool inside(int row, int column) noexcept
{
    return row >= 0 && row < static_cast<int>(kBoardSize)
        && column >= 0 && column < static_cast<int>(kBoardSize);
}

int rowOf(std::uint8_t square) noexcept
{
    return static_cast<int>(square / kBoardSize);
}

int columnOf(std::uint8_t square) noexcept
{
    return static_cast<int>(square % kBoardSize);
}

std::uint8_t squareAt(int row, int column) noexcept
{
    return static_cast<std::uint8_t>(row * static_cast<int>(kBoardSize) + column);
}

std::uint8_t kingSquare(const State &state, Side side) noexcept
{
    for (std::uint8_t index = 0U; index < kSquareCount; ++index) {
        const Piece piece = state.board[index];
        if (piece.kind == Kind::King && piece.side == side) return index;
    }
    return kSquareCount;
}

bool attackedBy(const State &state, std::uint8_t square, Side attacker) noexcept
{
    if (square >= kSquareCount || attacker == Side::None) return false;
    const int targetRow = rowOf(square);
    const int targetColumn = columnOf(square);

    for (std::uint8_t source = 0U; source < kSquareCount; ++source) {
        const Piece piece = state.board[source];
        if (piece.side != attacker || piece.kind == Kind::Empty) continue;

        const int sourceRow = rowOf(source);
        const int sourceColumn = columnOf(source);
        const int deltaRow = targetRow - sourceRow;
        const int deltaColumn = targetColumn - sourceColumn;

        if (piece.kind == Kind::King) {
            if ((deltaRow != 0 || deltaColumn != 0)
                && std::abs(deltaRow) <= 1 && std::abs(deltaColumn) <= 1) {
                return true;
            }
            continue;
        }

        if (piece.kind == Kind::Tower) {
            if (deltaRow != 0 && deltaColumn != 0) continue;
            if (deltaRow == 0 && deltaColumn == 0) continue;
            const int stepRow = (deltaRow > 0) - (deltaRow < 0);
            const int stepColumn = (deltaColumn > 0) - (deltaColumn < 0);
            int row = sourceRow + stepRow;
            int column = sourceColumn + stepColumn;
            bool blocked = false;
            while (row != targetRow || column != targetColumn) {
                if (state.board[squareAt(row, column)].kind != Kind::Empty) {
                    blocked = true;
                    break;
                }
                row += stepRow;
                column += stepColumn;
            }
            if (!blocked) return true;
        }
    }
    return false;
}

void addIfInside(std::vector<Move> &moves, const State &state,
                 std::uint8_t from, int row, int column, Side side)
{
    if (!inside(row, column)) return;
    const std::uint8_t to = squareAt(row, column);
    const Piece target = state.board[to];
    if (target.side == side || target.kind == Kind::King) return;
    moves.push_back({from, to});
}

std::vector<Move> pseudoMoves(const State &state, Side side)
{
    std::vector<Move> moves;
    moves.reserve(48U);
    for (std::uint8_t from = 0U; from < kSquareCount; ++from) {
        const Piece piece = state.board[from];
        if (piece.side != side || piece.kind == Kind::Empty) continue;
        const int row = rowOf(from);
        const int column = columnOf(from);

        if (piece.kind == Kind::King) {
            for (int rowStep = -1; rowStep <= 1; ++rowStep) {
                for (int columnStep = -1; columnStep <= 1; ++columnStep) {
                    if (rowStep == 0 && columnStep == 0) continue;
                    addIfInside(moves, state, from, row + rowStep,
                                column + columnStep, side);
                }
            }
            continue;
        }

        if (piece.kind == Kind::Tower) {
            for (const auto &direction : kDirections) {
                int nextRow = row + direction[0];
                int nextColumn = column + direction[1];
                while (inside(nextRow, nextColumn)) {
                    const std::uint8_t to = squareAt(nextRow, nextColumn);
                    const Piece target = state.board[to];
                    if (target.side == side || target.kind == Kind::King) break;
                    moves.push_back({from, to});
                    if (target.kind != Kind::Empty) break;
                    nextRow += direction[0];
                    nextColumn += direction[1];
                }
            }
        }
    }
    return moves;
}

bool applyRaw(State &state, Move move, Side side) noexcept
{
    if (move.from >= kSquareCount || move.to >= kSquareCount || move.from == move.to) return false;
    const Piece moving = state.board[move.from];
    const Piece target = state.board[move.to];
    if (moving.side != side || moving.kind == Kind::Empty
        || target.side == side || target.kind == Kind::King) return false;
    state.board[move.to] = moving;
    state.board[move.from] = {};
    return true;
}

} // namespace

State newGame() noexcept
{
    State state;
    state.board[0U] = {Kind::King, Side::Dark};
    state.board[3U] = {Kind::King, Side::Light};
    state.board[7U] = {Kind::Tower, Side::Light};
    state.board[17U] = {Kind::Tower, Side::Light};
    return state;
}

bool stateValid(const State &state) noexcept
{
    unsigned lightKings = 0U;
    unsigned darkKings = 0U;
    unsigned lightTowers = 0U;
    unsigned darkTowers = 0U;
    for (const Piece piece : state.board) {
        if (piece.kind == Kind::Empty) {
            if (piece.side != Side::None) return false;
            continue;
        }
        if (piece.side != Side::Light && piece.side != Side::Dark) return false;
        if (piece.kind == Kind::King) {
            if (piece.side == Side::Light) ++lightKings;
            else if (piece.side == Side::Dark) ++darkKings;
        } else if (piece.kind == Kind::Tower) {
            if (piece.side == Side::Light) ++lightTowers;
            else if (piece.side == Side::Dark) ++darkTowers;
        } else {
            return false;
        }
    }
    return lightKings == 1U && darkKings == 1U
        && lightTowers == 2U && darkTowers == 0U
        && state.playerMoves <= kMovesToMate
        && !(state.checkmate && state.failed)
        && (!state.checkmate || state.playerMoves == kMovesToMate);
}

bool inCheck(const State &state, Side side) noexcept
{
    if (side == Side::None) return false;
    const std::uint8_t king = kingSquare(state, side);
    if (king >= kSquareCount) return true;
    const Side opponent = side == Side::Light ? Side::Dark : Side::Light;
    return attackedBy(state, king, opponent);
}

std::vector<Move> legalMoves(const State &state, Side side)
{
    std::vector<Move> legal;
    if (!stateValid(state) || side == Side::None) return legal;
    const std::vector<Move> candidates = pseudoMoves(state, side);
    legal.reserve(candidates.size());
    for (const Move move : candidates) {
        State next = state;
        if (applyRaw(next, move, side) && !inCheck(next, side)) legal.push_back(move);
    }
    return legal;
}

bool isCheckmate(const State &state, Side side)
{
    return stateValid(state) && side != Side::None && inCheck(state, side)
        && legalMoves(state, side).empty();
}

Move hintFor(std::uint8_t completedPlayerMoves) noexcept
{
    return completedPlayerMoves < kWinningLine.size()
        ? kWinningLine[completedPlayerMoves] : Move{};
}

Move opponentReplyFor(std::uint8_t completedPlayerMoves) noexcept
{
    return completedPlayerMoves > 0U && completedPlayerMoves <= kDarkReplies.size()
        ? kDarkReplies[completedPlayerMoves - 1U] : Move{};
}

bool applyPlayerMove(State &state, Move move)
{
    if (!stateValid(state) || state.failed || state.checkmate
        || state.playerMoves >= kMovesToMate) return false;

    const std::vector<Move> legal = legalMoves(state, Side::Light);
    if (std::find(legal.begin(), legal.end(), move) == legal.end()) return false;

    if (!(move == hintFor(state.playerMoves))) {
        state.failed = true;
        return false;
    }

    if (!applyRaw(state, move, Side::Light)) return false;
    ++state.playerMoves;
    if (state.playerMoves == kMovesToMate) {
        state.checkmate = isCheckmate(state, Side::Dark);
        if (!state.checkmate) state.failed = true;
        return state.checkmate;
    }
    return true;
}

bool applyOpponentReply(State &state)
{
    if (!stateValid(state) || state.failed || state.checkmate
        || state.playerMoves == 0U || state.playerMoves >= kMovesToMate) return false;
    const Move reply = opponentReplyFor(state.playerMoves);
    const std::vector<Move> legal = legalMoves(state, Side::Dark);
    if (std::find(legal.begin(), legal.end(), reply) == legal.end()) return false;
    return applyRaw(state, reply, Side::Dark) && stateValid(state);
}

bool squareName(std::uint8_t square, char *output, std::uint32_t capacity) noexcept
{
    if (square >= kSquareCount || output == nullptr || capacity < 3U) return false;
    output[0] = static_cast<char>('A' + columnOf(square));
    output[1] = static_cast<char>('5' - rowOf(square));
    output[2] = '\0';
    return true;
}

} // namespace dak::games::crown_four
