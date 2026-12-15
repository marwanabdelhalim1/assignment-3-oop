#include "WordTicTacToe.h"
#include <algorithm>
#include <cctype>
#include <fstream>
#include <iostream>
#include <limits>
#include <random>
#include <utility>

namespace {
    char other_player_symbol(char symbol) {
        return symbol == 'X' ? 'O' : 'X';
    }
}

WordTicTacToeBoard::WordTicTacToeBoard(const std::string& dictionary_file)
    : bgf::Board<char>(3, 3, BLANK) {
    if (!load_dictionary(dictionary_file))
        std::cerr << "Warning: Could not load dictionary file: " << dictionary_file << '\n';
}

bool WordTicTacToeBoard::load_dictionary(const std::string& filename) {
    std::ifstream file(filename);
    if (!file) return false;

    std::string word;
    while (file >> word) {
        if (word.size() != 3) continue;
        std::transform(word.begin(), word.end(), word.begin(),
            [](unsigned char ch) { return static_cast<char>(std::toupper(ch)); });
        dictionary.insert(word);
    }
    return !dictionary.empty();
}

bool WordTicTacToeBoard::update_board(const bgf::Move<char>& move) {
    const int row = move.get_x();
    const int col = move.get_y();
    const char letter = static_cast<char>(std::toupper(static_cast<unsigned char>(move.get_symbol())));

    if (!in_bounds(row, col) || board[row][col] != BLANK ||
        !std::isalpha(static_cast<unsigned char>(letter)) || n_moves >= 9) {
        return false;
    }

    board[row][col] = letter;
    last_row = row;
    last_col = col;
    ++n_moves;
    return true;
}


bool WordTicTacToeBoard::has_word_through(int row, int col) const {
    static const int lines[8][3][2] = {
        {{0,0},{0,1},{0,2}}, {{1,0},{1,1},{1,2}}, {{2,0},{2,1},{2,2}},
        {{0,0},{1,0},{2,0}}, {{0,1},{1,1},{2,1}}, {{0,2},{1,2},{2,2}},
        {{0,0},{1,1},{2,2}}, {{0,2},{1,1},{2,0}}
    };

    for (const auto& line : lines) {
        bool contains_last_move = false;
        std::string candidate;
        candidate.reserve(3);
        for (const auto& cell : line) {
            if (cell[0] == row && cell[1] == col) contains_last_move = true;
            candidate += board[cell[0]][cell[1]];
        }
        if (contains_last_move && candidate.find(BLANK) == std::string::npos &&
            dictionary.find(candidate) != dictionary.end()) {
            return true;
        }
    }
    return false;
}


bool WordTicTacToeBoard::would_make_word(int row, int col, char letter) const {
    static const int lines[8][3][2] = {
        {{0,0},{0,1},{0,2}}, {{1,0},{1,1},{1,2}}, {{2,0},{2,1},{2,2}},
        {{0,0},{1,0},{2,0}}, {{0,1},{1,1},{2,1}}, {{0,2},{1,2},{2,2}},
        {{0,0},{1,1},{2,2}}, {{0,2},{1,1},{2,0}}
    };

    for (const auto& line : lines) {
        bool includes_cell = false;
        std::string candidate;
        candidate.reserve(3);
        for (const auto& cell : line) {
            if (cell[0] == row && cell[1] == col) {
                includes_cell = true;
                candidate += letter;
            } else {
                candidate += board[cell[0]][cell[1]];
            }
        }
        if (includes_cell && candidate.find(BLANK) == std::string::npos &&
            dictionary.find(candidate) != dictionary.end()) {
            return true;
        }
    }
    return false;
}

int WordTicTacToeBoard::count_immediate_winning_cells(char) const {
    int winning_cells = 0;
    for (int row = 0; row < 3; ++row) {
        for (int col = 0; col < 3; ++col) {
            if (board[row][col] != BLANK) continue;
            bool can_win_here = false;
            for (char letter = 'A'; letter <= 'Z'; ++letter) {
                if (would_make_word(row, col, letter)) {
                    can_win_here = true;
                    break;
                }
            }
            if (can_win_here) ++winning_cells;
        }
    }
    return winning_cells;
}

int WordTicTacToeBoard::letter_frequency(char letter) const {
    letter = static_cast<char>(std::toupper(static_cast<unsigned char>(letter)));
    int count = 0;
    for (const auto& word : dictionary)
        if (word.find(letter) != std::string::npos) ++count;
    return count;
}

bool WordTicTacToeBoard::is_win(const bgf::Player<char>&) const {
    return last_row != -1 && has_word_through(last_row, last_col);
}

bool WordTicTacToeBoard::is_draw(const bgf::Player<char>&) const {
    return n_moves == 9 && !has_word_through(last_row, last_col);
}

std::vector<bgf::Move<char>> WordTicTacToeBoard::get_valid_moves(char) const {
    std::vector<bgf::Move<char>> moves;
    for (int row = 0; row < 3; ++row)
        for (int col = 0; col < 3; ++col)
            if (board[row][col] == BLANK)
                for (char letter = 'A'; letter <= 'Z'; ++letter)
                    moves.emplace_back(row, col, letter);
    return moves;
}

WordRandomPlayer::WordRandomPlayer(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::RANDOM) {}

std::optional<bgf::Move<char>> WordRandomPlayer::choose_move() {
    const bgf::Board<char>* current_board = get_board_ptr();
    if (!current_board) return std::nullopt;
    const auto moves = current_board->get_valid_moves(symbol);
    if (moves.empty()) return std::nullopt;
    static thread_local std::mt19937 rng(std::random_device{}());
    std::uniform_int_distribution<std::size_t> pick(0, moves.size() - 1);
    return moves[pick(rng)];
}

WordTicTacToeAIPlayer::WordTicTacToeAIPlayer(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI) {}

std::optional<bgf::Move<char>> WordTicTacToeAIPlayer::choose_move() {
    const auto* current = dynamic_cast<const WordTicTacToeBoard*>(get_board_ptr());
    if (!current) return std::nullopt;

    const auto moves = current->get_valid_moves(symbol);
    if (moves.empty()) return std::nullopt;

    const char opponent = other_player_symbol(symbol);
    const bgf::Player<char> self("Smart AI", symbol, bgf::PlayerType::AI);
    int best_score = std::numeric_limits<int>::min();
    std::optional<bgf::Move<char>> best_move;

    for (const auto& move : moves) {
        WordTicTacToeBoard simulated = *current;
        if (!simulated.update_board(move)) continue;


        if (simulated.is_win(self)) return move;


        const int opponent_threats = simulated.count_immediate_winning_cells(opponent);
        const int our_threats = simulated.count_immediate_winning_cells(symbol);


        const int position_bonus = (move.get_x() == 1 && move.get_y() == 1) ? 3 :
            ((move.get_x() != 1 && move.get_y() != 1) ? 2 : 1);
        const int frequency_bonus = simulated.letter_frequency(move.get_symbol());

        const int score = -10000 * opponent_threats
                          + 100 * our_threats
                          + 10 * position_bonus
                          + frequency_bonus;
        if (!best_move || score > best_score) {
            best_score = score;
            best_move = move;
        }
    }
    return best_move;
}

WordTicTacToeConsoleUI::WordTicTacToeConsoleUI() : bgf::ConsoleUI<char>(3) {}

std::array<std::shared_ptr<bgf::Player<char>>, 2> WordTicTacToeConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);
        if (type == bgf::PlayerType::HUMAN)
            return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
        if (type == bgf::PlayerType::AI)
            return std::make_shared<WordTicTacToeAIPlayer>(name, symbol);
        return std::make_shared<WordRandomPlayer>(name, symbol);
    };
    return {create_player("Player 1", 'X'), create_player("Player 2", 'O')};
}

std::optional<bgf::Move<char>> WordTicTacToeConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int row, col;
    char letter;
    std::cout << "\n" << player.get_name() << ", enter row, column (0 to 2) and a letter: ";
    while (!(std::cin >> row >> col >> letter) || row < 0 || row > 2 || col < 0 || col > 2 ||
           !std::isalpha(static_cast<unsigned char>(letter))) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Enter row, column (0 to 2), and an English letter: ";
    }
    return bgf::Move<char>(row, col, static_cast<char>(std::toupper(static_cast<unsigned char>(letter))));
}
