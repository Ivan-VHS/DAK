#pragma once

#include <array>
#include <cstdint>
#include <vector>

namespace dak::games::crown_four {

inline constexpr std::uint8_t kBoardSize = 5U;
inline constexpr std::uint8_t kSquareCount = 25U;
inline constexpr std::uint8_t kMovesToMate = 4U;

enum class Side : std::uint8_t { None = 0U, Light = 1U, Dark = 2U };
enum class Kind : std::uint8_t { Empty = 0U, King = 1U, Tower = 2U };

struct Piece final {
    Kind kind = Kind::Empty;
    Side side = Side::None;
};

struct Move final {
    std::uint8_t from = 0U;
    std::uint8_t to = 0U;

    friend constexpr bool operator==(Move left, Move right) noexcept
    {
        return left.from == right.from && left.to == right.to;
    }
};

struct State final {
    std::array<Piece, kSquareCount> board{};
    std::uint8_t playerMoves = 0U;
    bool checkmate = false;
    bool failed = false;
};

[[nodiscard]] State newGame() noexcept;
[[nodiscard]] bool stateValid(const State &state) noexcept;
[[nodiscard]] bool inCheck(const State &state, Side side) noexcept;
[[nodiscard]] bool isCheckmate(const State &state, Side side) noexcept;
[[nodiscard]] std::vector<Move> legalMoves(const State &state, Side side);
[[nodiscard]] Move hintFor(std::uint8_t completedPlayerMoves) noexcept;
[[nodiscard]] Move opponentReplyFor(std::uint8_t completedPlayerMoves) noexcept;

/* A legal move outside the puzzle line fails the attempt without corrupting the board. */
[[nodiscard]] bool applyPlayerMove(State &state, Move move) noexcept;
[[nodiscard]] bool applyOpponentReply(State &state) noexcept;
[[nodiscard]] bool squareName(std::uint8_t square, char *output, std::uint32_t capacity) noexcept;

} // namespace dak::games::crown_four
