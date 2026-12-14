#include "WordTicTacToe.h"
#include <algorithm>
#include <cctype>
#include <fstream>
#include <iostream>
#include <limits>
#include <random>
using namespace std;

WordTicTacToeBoard::WordTicTacToeBoard(const string& dictionary_file)
    : bgf::Board<char>(3, 3, BLANK) {
    if (!load_dictionary(dictionary_file))
        cerr << "Warning: Could not load dictionary file: " << dictionary_file << '\n';
}

bool WordTicTacToeBoard::load_dictionary(const string& filename) {
    ifstream file(filename);
    if (!file) return false;

    string word;
    while (file >> word) {
        if (word.size() != 3) continue;
        transform(word.begin(), word.end(), word.begin(),
            [](unsigned char ch) { return static_cast<char>(toupper(ch)); });
        dictionary.insert(word);
    }
    return !dictionary.empty();
}

bool WordTicTacToeBoard::update_board(const bgf::Move<char>& move) {
    const int row = move.get_x();
    const int col = move.get_y();
    const char letter = static_cast<char>(toupper(static_cast<unsigned char>(move.get_symbol())));

    if (!in_bounds(row, col) || board[row][col] != BLANK ||
        !isalpha(static_cast<unsigned char>(letter)) || n_moves >= 9) {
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
        string candidate;
        candidate.reserve(3);
        for (const auto& cell : line) {
            if (cell[0] == row && cell[1] == col) contains_last_move = true;
            candidate += board[cell[0]][cell[1]];
        }
        if (contains_last_move && candidate.find(BLANK) == string::npos &&
            dictionary.find(candidate) != dictionary.end()) {
            return true;
        }
    }
    return false;
}

bool WordTicTacToeBoard::is_win(const bgf::Player<char>&) const {
    return last_row != -1 && has_word_through(last_row, last_col);
}

bool WordTicTacToeBoard::is_draw(const bgf::Player<char>&) const {
    return n_moves == 9 && !has_word_through(last_row, last_col);
}

vector<bgf::Move<char>> WordTicTacToeBoard::get_valid_moves(char) const {
    vector<bgf::Move<char>> moves;
    for (int row = 0; row < 3; ++row)
        for (int col = 0; col < 3; ++col)
            if (board[row][col] == BLANK)
                for (char letter = 'A'; letter <= 'Z'; ++letter)
                    moves.emplace_back(row, col, letter);
    return moves;
}

WordRandomPlayer::WordRandomPlayer(string name, char symbol)
    : bgf::Player<char>(move(name), symbol, bgf::PlayerType::RANDOM) {}

optional<bgf::Move<char>> WordRandomPlayer::choose_move() {
    const bgf::Board<char>* current_board = get_board_ptr();
    if (!current_board) return nullopt;
    const auto moves = current_board->get_valid_moves(symbol);
    if (moves.empty()) return nullopt;
    static thread_local mt19937 rng(random_device{}());
    uniform_int_distribution<size_t> pick(0, moves.size() - 1);
    return moves[pick(rng)];
}

WordTicTacToeConsoleUI::WordTicTacToeConsoleUI() : bgf::ConsoleUI<char>(3) {}

array<shared_ptr<bgf::Player<char>>, 2> WordTicTacToeConsoleUI::setup_players() {
    auto create_player = [this](const string& label, char symbol) -> shared_ptr<bgf::Player<char>> {
        string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);
        if (type == bgf::PlayerType::HUMAN)
            return make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
        if (type == bgf::PlayerType::AI)
            display_message("Smart AI is not implemented yet; using a random computer player.");
        return make_shared<WordRandomPlayer>(name, symbol);
    };
    return {create_player("Player 1", 'X'), create_player("Player 2", 'O')};
}

optional<bgf::Move<char>> WordTicTacToeConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int row, col;
    char letter;
    cout << "\n" << player.get_name() << ", enter row, column (0 to 2) and a letter: ";
    while (!(cin >> row >> col >> letter) || row < 0 || row > 2 || col < 0 || col > 2 ||
           !isalpha(static_cast<unsigned char>(letter))) {
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        cout << "Invalid input. Enter row, column (0 to 2), and an English letter: ";
    }
    return bgf::Move<char>(row, col, static_cast<char>(toupper(static_cast<unsigned char>(letter))));
}
