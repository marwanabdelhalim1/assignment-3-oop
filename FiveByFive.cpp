#include "FiveByFive.h"
#include <iostream>
#include <limits>
using namespace std;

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

bool FiveByFiveBoard::is_win(const bgf::Player<char>& player) const {

    if (n_moves != 24) return false;

    const char symbol = player.get_symbol();

    const char opponent = (symbol == 'X') ? 'O' : 'X';

    return count_sequences(symbol) > count_sequences(opponent);
}

bool FiveByFiveBoard::is_lose(const bgf::Player<char>& player) const {
    if (n_moves != 24) return false;

    const char symbol = player.get_symbol();

    const char opponent = (symbol == 'X') ? 'O' : 'X';

    return count_sequences(symbol) < count_sequences(opponent);
}

bool FiveByFiveBoard::is_draw(const bgf::Player<char>&) const {
    return n_moves == 24 && count_sequences('X') == count_sequences('O');
}

vector<bgf::Move<char>> FiveByFiveBoard::get_valid_moves(char symbol) const {

    vector<bgf::Move<char>> moves;

    moves.reserve(25 - n_moves);

    for (int row = 0; row < 5; ++row)

        for (int col = 0; col < 5; ++col)

            if (board[row][col] == BLANK)

                moves.emplace_back(row, col, symbol);

    return moves;
}

FiveByFiveConsoleUI::FiveByFiveConsoleUI() : bgf::ConsoleUI<char>(3) {}

array<shared_ptr<bgf::Player<char>>, 2> FiveByFiveConsoleUI::setup_players() {

    auto create_player = [this](const string& label, char symbol) -> shared_ptr<bgf::Player<char>> {

        string name = prompt_player_name(label);

        bgf::PlayerType type = prompt_player_type(label);

        if (type == bgf::PlayerType::HUMAN)

            return make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);

        if (type == bgf::PlayerType::AI)

            display_message("Smart AI is not implemented yet; using a random computer player.");

        return make_shared<bgf::RandomPlayer<char>>(name, symbol);
    };
    return {create_player("Player X", 'X'), create_player("Player O", 'O')};
}

optional<bgf::Move<char>> FiveByFiveConsoleUI::get_human_move(const bgf::Player<char>& player) {

    int row, col;

    cout << "\n" << player.get_name() << " (" << player.get_symbol()

              << "), enter row and column (0 to 4): ";

    while (!(cin >> row >> col) || row < 0 || row > 4 || col < 0 || col > 4) {

        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        cout << "Invalid input. Enter two numbers between 0 and 4: ";
    }
    return bgf::Move<char>(row, col, player.get_symbol());
}
