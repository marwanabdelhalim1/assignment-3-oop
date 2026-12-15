#include "FiveByFive.h"
#include <algorithm>
#include <iostream>
#include <limits>

namespace {
    char other_symbol(char symbol) {
        return symbol == 'X' ? 'O' : 'X';
    }


    int minimax(const FiveByFiveBoard& position, char perspective,
                char to_move, int depth, int alpha, int beta) {
        if (depth == 0 || position.get_n_moves() >= 24)
            return position.evaluate_position(perspective);

        const auto moves = position.get_valid_moves(to_move);
        if (moves.empty()) return position.evaluate_position(perspective);

        const bool maximizing = (to_move == perspective);
        int best = maximizing ? -100000000 : 100000000;

        for (const auto& move : moves) {
            auto next_base = position.clone();
            auto* next = dynamic_cast<FiveByFiveBoard*>(next_base.get());
            if (!next || !next->update_board(move)) continue;

            const int score = minimax(*next, perspective, other_symbol(to_move),
                                      depth - 1, alpha, beta);
            if (maximizing) {
                best = std::max(best, score);
                alpha = std::max(alpha, best);
            } else {
                best = std::min(best, score);
                beta = std::min(beta, best);
            }
            if (beta <= alpha) break;
        }
        return best;
    }
}

FiveByFiveBoard::FiveByFiveBoard() : bgf::Board<char>(5, 5, BLANK) {}

bool FiveByFiveBoard::update_board(const bgf::Move<char>& move) {
    const int x = move.get_x();
    const int y = move.get_y();
    const char symbol = move.get_symbol();

    if (!in_bounds(x, y) || board[x][y] != BLANK ||
        (symbol != 'X' && symbol != 'O') || n_moves >= 24) {
        return false;
    }

    board[x][y] = symbol;
    ++n_moves;
    return true;
}


int FiveByFiveBoard::count_sequences(char symbol) const {
    int total = 0;
    const int directions[4][2] = {{0, 1}, {1, 0}, {1, 1}, {1, -1}};

    for (int row = 0; row < 5; ++row) {
        for (int col = 0; col < 5; ++col) {
            for (const auto& direction : directions) {
                const int end_row = row + 2 * direction[0];
                const int end_col = col + 2 * direction[1];

                if (end_row < 0 || end_row >= 5 || end_col < 0 || end_col >= 5)
                    continue;

                if (board[row][col] == symbol &&
                    board[row + direction[0]][col + direction[1]] == symbol &&
                    board[end_row][end_col] == symbol) {
                    ++total;
                }
            }
        }
    }
    return total;
}

int FiveByFiveBoard::evaluate_position(char perspective) const {
    const char opponent = other_symbol(perspective);


    if (n_moves >= 24)
        return 10000 * (count_sequences(perspective) - count_sequences(opponent));

    int score = 0;
    const int directions[4][2] = {{0, 1}, {1, 0}, {1, 1}, {1, -1}};

    for (int row = 0; row < 5; ++row) {
        for (int col = 0; col < 5; ++col) {
            for (const auto& direction : directions) {
                const int end_row = row + 2 * direction[0];
                const int end_col = col + 2 * direction[1];
                if (end_row < 0 || end_row >= 5 || end_col < 0 || end_col >= 5)
                    continue;

                int mine = 0, theirs = 0;
                for (int step = 0; step < 3; ++step) {
                    const char cell = board[row + step * direction[0]][col + step * direction[1]];
                    if (cell == perspective) ++mine;
                    else if (cell == opponent) ++theirs;
                }


                if (mine > 0 && theirs > 0) continue;
                if (mine == 3) score += 100;
                else if (mine == 2) score += 12;
                else if (mine == 1) score += 2;
                else if (theirs == 3) score -= 100;
                else if (theirs == 2) score -= 12;
                else if (theirs == 1) score -= 2;
            }
        }
    }
    return score;
}

std::unique_ptr<bgf::Board<char>> FiveByFiveBoard::clone() const {
    return std::make_unique<FiveByFiveBoard>(*this);
}

bool FiveByFiveBoard::is_win(const bgf::Player<char>& player) const {
    if (n_moves != 24) return false;
    const char symbol = player.get_symbol();
    const char opponent = other_symbol(symbol);
    return count_sequences(symbol) > count_sequences(opponent);
}

bool FiveByFiveBoard::is_lose(const bgf::Player<char>& player) const {
    if (n_moves != 24) return false;
    const char symbol = player.get_symbol();
    const char opponent = other_symbol(symbol);
    return count_sequences(symbol) < count_sequences(opponent);
}

bool FiveByFiveBoard::is_draw(const bgf::Player<char>&) const {
    return n_moves == 24 && count_sequences('X') == count_sequences('O');
}

std::vector<bgf::Move<char>> FiveByFiveBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    moves.reserve(25 - n_moves);
    for (int row = 0; row < 5; ++row)
        for (int col = 0; col < 5; ++col)
            if (board[row][col] == BLANK)
                moves.emplace_back(row, col, symbol);
    return moves;
}

FiveByFiveAIPlayer::FiveByFiveAIPlayer(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI) {}

std::optional<bgf::Move<char>> FiveByFiveAIPlayer::choose_move() {
    const auto* current = dynamic_cast<const FiveByFiveBoard*>(get_board_ptr());
    if (!current) return std::nullopt;

    const auto moves = current->get_valid_moves(symbol);
    if (moves.empty()) return std::nullopt;

    const char opponent = other_symbol(symbol);
    int best_score = -100000000;
    std::optional<bgf::Move<char>> best_move;
    int alpha = -100000000;
    const int beta = 100000000;


    for (const auto& move : moves) {
        auto next_base = current->clone();
        auto* next = dynamic_cast<FiveByFiveBoard*>(next_base.get());
        if (!next || !next->update_board(move)) continue;

        const int score = minimax(*next, symbol, opponent, 2, alpha, beta);
        if (!best_move || score > best_score) {
            best_score = score;
            best_move = move;
        }
        alpha = std::max(alpha, best_score);
    }
    return best_move;
}

FiveByFiveConsoleUI::FiveByFiveConsoleUI() : bgf::ConsoleUI<char>(3) {}

std::array<std::shared_ptr<bgf::Player<char>>, 2> FiveByFiveConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);
        if (type == bgf::PlayerType::HUMAN)
            return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
        if (type == bgf::PlayerType::AI)
            return std::make_shared<FiveByFiveAIPlayer>(name, symbol);
        return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
    };
    return {create_player("Player X", 'X'), create_player("Player O", 'O')};
}

std::optional<bgf::Move<char>> FiveByFiveConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int row, col;
    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
              << "), enter row and column (0 to 4): ";
    while (!(std::cin >> row >> col) || row < 0 || row > 4 || col < 0 || col > 4) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Enter two numbers between 0 and 4: ";
    }
    return bgf::Move<char>(row, col, player.get_symbol());
}
