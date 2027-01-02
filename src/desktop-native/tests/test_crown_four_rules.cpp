#include "crown_four_rules.hpp"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <string_view>
#include <vector>

using namespace dak::games::crown_four;

namespace {

unsigned failures = 0U;

void expect(bool condition, std::string_view label)
{
    if (condition) return;
    ++failures;
    std::cerr << "FAIL: " << label << '\n';
}

bool sameBoard(const State &left, const State &right)
{
    for (std::size_t index = 0U; index < left.board.size(); ++index) {
        if (left.board[index].kind != right.board[index].kind
            || left.board[index].side != right.board[index].side) {
            return false;
        }
    }
    return true;
}

} // namespace

int main()
{
    State state = newGame();
    expect(stateValid(state), "new game has a valid board");
    expect(!inCheck(state, Side::Light), "light king starts outside check");
    expect(!inCheck(state, Side::Dark), "dark king starts outside check");

    const std::vector<Move> darkOpening = legalMoves(state, Side::Dark);
    expect(darkOpening.size() == 1U, "the opening dark reply is forced");
    if (darkOpening.size() == 1U) {
        expect(darkOpening.front() == (Move{0U, 1U}), "the opening reply is A5 to B5");
    }

    constexpr std::array<Move, kMovesToMate> line{{
        {7U, 9U}, {17U, 7U}, {7U, 5U}, {9U, 6U}
    }};
    constexpr std::array<Move, 3U> replies{{
        {0U, 1U}, {1U, 0U}, {0U, 1U}
    }};

    for (std::size_t index = 0U; index < line.size(); ++index) {
        const std::vector<Move> playerLegal = legalMoves(state, Side::Light);
        expect(std::find(playerLegal.begin(), playerLegal.end(), line[index]) != playerLegal.end(),
               "each authored player move is legal");
        expect(hintFor(static_cast<std::uint8_t>(index)) == line[index],
               "hint agrees with the canonical move line");

        const bool playerMoved = applyPlayerMove(state, line[index]);
        expect(playerMoved, "canonical player move is accepted");
        if (!playerMoved) break;

        expect(stateValid(state), "state remains valid after a player move");
        expect(state.playerMoves == index + 1U, "player move counter advances once");
        if (index == 2U) {
            expect(inCheck(state, Side::Dark), "the third player move gives check");
        }

        if (index + 1U < line.size()) {
            const std::vector<Move> darkLegal = legalMoves(state, Side::Dark);
            expect(darkLegal.size() == 1U, "opponent has exactly one legal reply");
            if (darkLegal.size() == 1U) {
                expect(darkLegal.front() == replies[index],
                       "the only legal opponent move matches the authored reply");
            }
            expect(opponentReplyFor(static_cast<std::uint8_t>(index + 1U)) == replies[index],
                   "opponent reply contract matches the authored line");

            const bool darkMoved = applyOpponentReply(state);
            expect(darkMoved, "forced opponent reply is accepted");
            if (!darkMoved) break;
            expect(stateValid(state), "state remains valid after an opponent reply");
            expect(!state.checkmate, "game is not terminal before the fourth player move");
        }
    }

    expect(state.checkmate, "final position records checkmate");
    expect(!state.failed, "winning line is not marked as failed");
    expect(state.playerMoves == kMovesToMate, "mate is reached in exactly four player moves");
    expect(inCheck(state, Side::Dark), "dark king is in check in the final position");
    expect(isCheckmate(state, Side::Dark), "final position satisfies checkmate");
    expect(legalMoves(state, Side::Dark).empty(), "mated king has no legal escape");
    expect(!applyPlayerMove(state, Move{9U, 10U}), "terminal game rejects further player moves");

    char name[3]{};
    expect(squareName(0U, name, sizeof(name)), "top-left square can be named");
    expect(name[0] == 'A' && name[1] == '5', "top-left square maps to A5");
    expect(squareName(24U, name, sizeof(name)), "bottom-right square can be named");
    expect(name[0] == 'E' && name[1] == '1', "bottom-right square maps to E1");
    expect(!squareName(25U, name, sizeof(name)), "out-of-range square name is rejected");
    expect(!squareName(0U, nullptr, sizeof(name)), "null square-name output is rejected");
    expect(!squareName(0U, name, 2U), "short square-name buffer is rejected");

    State missed = newGame();
    const State missedBefore = missed;
    const std::vector<Move> playerMoves = legalMoves(missed, Side::Light);
    const auto wrong = std::find(playerMoves.begin(), playerMoves.end(), Move{7U, 8U});
    expect(wrong != playerMoves.end(), "wrong-line regression move is legal");
    if (wrong != playerMoves.end()) {
        expect(!applyPlayerMove(missed, *wrong), "legal move outside the authored line is rejected");
    }
    expect(missed.failed, "wrong legal move ends the puzzle attempt");
    expect(missed.playerMoves == 0U, "wrong move does not advance the move counter");
    expect(sameBoard(missed, missedBefore), "wrong move does not mutate the board");
    expect(stateValid(missed), "failed attempt retains a structurally valid board");
    expect(!applyOpponentReply(missed), "opponent cannot reply after a failed attempt");

    State invalid = newGame();
    const State invalidBefore = invalid;
    expect(!applyPlayerMove(invalid, Move{7U, 24U}), "illegal move is rejected");
    expect(!invalid.failed, "illegal input does not consume the attempt");
    expect(invalid.playerMoves == 0U, "illegal input does not advance the move counter");
    expect(sameBoard(invalid, invalidBefore), "illegal input does not mutate the board");
    expect(!applyOpponentReply(invalid), "opponent cannot move before a player move");

    State malformed = newGame();
    malformed.board[3U] = {};
    expect(!stateValid(malformed), "a board without the light king is invalid");
    expect(legalMoves(malformed, Side::Light).empty(), "malformed board has no legal moves");

    if (failures != 0U) {
        std::cerr << "CROWN//FOUR rules: " << failures << " failure(s).\n";
        return 1;
    }

    std::cout << "CROWN//FOUR rules: PASS; legal forced line, mate in exactly four player moves.\n";
    return 0;
}
