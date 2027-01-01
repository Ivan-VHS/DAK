#include "crown_four_rules.hpp"

#include <algorithm>
#include <array>
#include <cassert>
#include <cstdio>
#include <iostream>

using namespace dak::games::crown_four;

int main()
{
    State state = newGame();
    assert(stateValid(state));
    assert(!inCheck(state, Side::Light));
    assert(!inCheck(state, Side::Dark));

    const std::vector<Move> darkOpening = legalMoves(state, Side::Dark);
    assert(darkOpening.size() == 1U);
    assert(darkOpening.front() == (Move{0U, 1U}));

    constexpr std::array<Move, 4U> line{{
        {7U, 9U}, {17U, 7U}, {7U, 5U}, {9U, 6U}
    }};
    constexpr std::array<Move, 3U> replies{{
        {0U, 1U}, {1U, 0U}, {0U, 1U}
    }};

    for (std::size_t index = 0U; index < line.size(); ++index) {
        assert(hintFor(static_cast<std::uint8_t>(index)) == line[index]);
        assert(applyPlayerMove(state, line[index]));
        assert(stateValid(state));
        if (index == 2U) assert(inCheck(state, Side::Dark));
        assert(state.playerMoves == index + 1U);

        if (index + 1U < line.size()) {
            assert(opponentReplyFor(static_cast<std::uint8_t>(index + 1U)) == replies[index]);
            assert(applyOpponentReply(state));
            assert(stateValid(state));
            assert(!state.checkmate);
        }
    }

    assert(state.checkmate);
    assert(!state.failed);
    assert(inCheck(state, Side::Dark));
    assert(isCheckmate(state, Side::Dark));
    assert(legalMoves(state, Side::Dark).empty());

    char name[3]{};
    assert(squareName(0U, name, sizeof(name)));
    assert(name[0] == 'A' && name[1] == '5');
    assert(squareName(24U, name, sizeof(name)));
    assert(name[0] == 'E' && name[1] == '1');

    State missed = newGame();
    const auto playerMoves = legalMoves(missed, Side::Light);
    const auto wrong = std::find(playerMoves.begin(), playerMoves.end(), Move{7U, 8U});
    assert(wrong != playerMoves.end());
    assert(!applyPlayerMove(missed, *wrong));
    assert(missed.failed);
    assert(missed.playerMoves == 0U);
    assert(stateValid(missed));

    State invalid = newGame();
    assert(!applyPlayerMove(invalid, Move{7U, 24U}));
    assert(!invalid.failed);
    assert(invalid.playerMoves == 0U);
    assert(!applyOpponentReply(invalid));

    std::cout << "CROWN//FOUR rules: PASS; mate in exactly four player moves.\n";
    return 0;
}
