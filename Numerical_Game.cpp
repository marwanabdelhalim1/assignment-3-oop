#include "Numerical_Game.h"
#include <algorithm>
#include <iostream>
#include <limits>

static bool sums_to_15(int a, int b, int c) {
    if (a == 0 || b == 0 || c == 0) return false;
    return a + b + c == 15;
}

NumericalBoard::NumericalBoard() : bgf::Board<int>(3, 3, 0) {
    for (int i = 0; i < 10; i++) {
        used_numbers[i] = false;
    }
}

bool NumericalBoard::is_number_used(int num) const {
    if (num < 1 || num > 9) return true;
    return used_numbers[num];
}

bool NumericalBoard::update_board(const bgf::Move<int>& move) {
    int x = move.get_x();
    int y = move.get_y();
    int num = move.get_symbol();

    if (!in_bounds(x, y)) return false;
    if (board[x][y] != 0) return false;
    if (is_number_used(num)) return false;

    bool player1_turn = (n_moves % 2 == 0);
    if (player1_turn && num % 2 == 0) return false;
    if (!player1_turn && num % 2 != 0) return false;

    board[x][y] = num;
    used_numbers[num] = true;
    n_moves++;
    return true;
}

bool NumericalBoard::undo_move(const bgf::Move<int>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y)) return false;
    if (board[x][y] == 0) return false;

    used_numbers[board[x][y]] = false;
    board[x][y] = 0;
    n_moves--;
    return true;
}

bool NumericalBoard::is_win(const bgf::Player<int>& player) const {
    for (int i = 0; i < 3; i++) {
        if (sums_to_15(board[i][0], board[i][1], board[i][2])) return true;
        if (sums_to_15(board[0][i], board[1][i], board[2][i])) return true;
    }

    if (sums_to_15(board[0][0], board[1][1], board[2][2])) return true;
    if (sums_to_15(board[0][2], board[1][1], board[2][0])) return true;

    return false;
}

bool NumericalBoard::is_draw(const bgf::Player<int>& player) const {
    return n_moves == 9 && !is_win(player);
}

std::unique_ptr<bgf::Board<int>> NumericalBoard::clone() const {
    return std::make_unique<NumericalBoard>(*this);
}

std::vector<bgf::Move<int>> NumericalBoard::get_valid_moves(int symbol) const {
    std::vector<bgf::Move<int>> moves;

    for (int num = symbol; num <= 9; num += 2) {
        if (used_numbers[num]) continue;

        for (int i = 0; i < 3; i++) {
            for (int j = 0; j < 3; j++) {
                if (board[i][j] == 0) {
                    moves.emplace_back(i, j, num);
                }
            }
        }
    }
    return moves;
}

NumericalMinimaxPlayer::NumericalMinimaxPlayer(std::string name, int symbol)
    : bgf::Player<int>(std::move(name), symbol, bgf::PlayerType::AI) {
}

int NumericalMinimaxPlayer::opponent_symbol() const {
    return (this->symbol == 1) ? 2 : 1;
}

int NumericalMinimaxPlayer::minimax(bgf::Board<int>& sim_board, int depth, bool is_maximizing) const {
    bgf::Player<int> dummy("p", 1, bgf::PlayerType::AI);

    if (sim_board.is_win(dummy)) {
        return is_maximizing ? (depth - 10) : (10 - depth);
    }
    if (sim_board.is_draw(dummy) || depth >= 3) {
        return 0;
    }

    if (is_maximizing) {
        int best_score = std::numeric_limits<int>::min();
        for (const auto& move : sim_board.get_valid_moves(this->symbol)) {
            sim_board.update_board(move);
            best_score = std::max(best_score, minimax(sim_board, depth + 1, false));
            sim_board.undo_move(move);
        }
        return best_score;
    } else {
        int best_score = std::numeric_limits<int>::max();
        for (const auto& move : sim_board.get_valid_moves(opponent_symbol())) {
            sim_board.update_board(move);
            best_score = std::min(best_score, minimax(sim_board, depth + 1, true));
            sim_board.undo_move(move);
        }
        return best_score;
    }
}

std::optional<bgf::Move<int>> NumericalMinimaxPlayer::choose_move() {
    const bgf::Board<int>* board = this->get_board_ptr();
    if (!board) return std::nullopt;

    std::unique_ptr<bgf::Board<int>> sim_board = board->clone();
    if (!sim_board) return std::nullopt;

    std::vector<bgf::Move<int>> candidates = sim_board->get_valid_moves(this->symbol);
    if (candidates.empty()) return std::nullopt;

    int best_score = std::numeric_limits<int>::min();
    std::optional<bgf::Move<int>> best_move = std::nullopt;

    for (const auto& move : candidates) {
        sim_board->update_board(move);
        int score = minimax(*sim_board, 0, false);
        sim_board->undo_move(move);

        if (score > best_score) {
            best_score = score;
            best_move = move;
        }
    }

    return best_move;
}

NumericalConsoleUI::NumericalConsoleUI() : bgf::ConsoleUI<int>(3) {}

std::array<std::shared_ptr<bgf::Player<int>>, 2> NumericalConsoleUI::setup_players() {
    std::array<std::shared_ptr<bgf::Player<int>>, 2> players;

    std::string label1 = "Player 1 (Odd: 1,3,5,7,9)";
    std::string name1 = prompt_player_name(label1);
    bgf::PlayerType type1 = prompt_player_type(label1);
    if (type1 == bgf::PlayerType::RANDOM) {
        players[0] = std::make_shared<bgf::RandomPlayer<int>>(name1, 1);
    } else if (type1 == bgf::PlayerType::AI) {
        players[0] = std::make_shared<NumericalMinimaxPlayer>(name1, 1);
    } else {
        players[0] = std::make_shared<bgf::Player<int>>(name1, 1, bgf::PlayerType::HUMAN);
    }

    std::string label2 = "Player 2 (Even: 2,4,6,8)";
    std::string name2 = prompt_player_name(label2);
    bgf::PlayerType type2 = prompt_player_type(label2);
    if (type2 == bgf::PlayerType::RANDOM) {
        players[1] = std::make_shared<bgf::RandomPlayer<int>>(name2, 2);
    } else if (type2 == bgf::PlayerType::AI) {
        players[1] = std::make_shared<NumericalMinimaxPlayer>(name2, 2);
    } else {
        players[1] = std::make_shared<bgf::Player<int>>(name2, 2, bgf::PlayerType::HUMAN);
    }

    return players;
}

std::optional<bgf::Move<int>> NumericalConsoleUI::get_human_move(const bgf::Player<int>& player) {
    int x, y, num;

    std::string type = "Even";
    if (player.get_symbol() == 1) type = "Odd";

    std::cout << "\n" << player.get_name() << " (" << type << ")"
              << " - Enter row, col, and number: ";

    while (!(std::cin >> x >> y >> num)) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Try again: ";
    }

    return bgf::Move<int>(x, y, num);
}