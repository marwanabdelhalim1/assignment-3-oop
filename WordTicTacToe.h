#pragma once

#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <unordered_set>
#include <vector>

class WordTicTacToeBoard : public bgf::Board<char> {
private:
    static constexpr char BLANK = ' ';
    std::unordered_set<std::string> dictionary;
    int last_row = -1;
    int last_col = -1;
    bool load_dictionary(const std::string& filename);
    bool has_word_through(int row, int col) const;
    bool would_make_word(int row, int col, char letter) const;

public:
    explicit WordTicTacToeBoard(const std::string& dictionary_file = "dic.txt");

    bool update_board(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;

    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;


    int count_immediate_winning_cells(char player_symbol) const;
    int letter_frequency(char letter) const;
};

class WordRandomPlayer : public bgf::Player<char> {
public:
    WordRandomPlayer(std::string name, char symbol);
    std::optional<bgf::Move<char>> choose_move() override;
};

class WordTicTacToeAIPlayer : public bgf::Player<char> {
public:
    WordTicTacToeAIPlayer(std::string name, char symbol);
    std::optional<bgf::Move<char>> choose_move() override;
};

class WordTicTacToeConsoleUI : public bgf::ConsoleUI<char> {
public:
    WordTicTacToeConsoleUI();
    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};

