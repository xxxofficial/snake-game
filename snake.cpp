#include <iostream>
#include <vector>
#include <deque>
#include <random>
#include <ctime>
#include <conio.h>
#include <thread>
#include <chrono>
#include <algorithm>
#include <string>

const int FIELD_HEIGHT = 6;
const int FIELD_WIDTH = 20;

const char BORDER_CORNER = '+';
const char BORDER_HORIZONTAL = '-';
const char BORDER_VERTICAL = '|';
const char EMPTY_CHAR = ' ';
const char SNAKE_HEAD = '0';
const char SNAKE_BODY = 'o';
const char APPLE_CHAR = '*';

const char KEY_UP = 'w';
const char KEY_DOWN = 's';
const char KEY_LEFT = 'a';
const char KEY_RIGHT = 'd';
const char KEY_QUIT = 'q';

const int DIR_UP = 0;
const int DIR_DOWN = 1;
const int DIR_LEFT = 2;
const int DIR_RIGHT = 3;

const int SNAKE_INITIAL_LENGTH = 3;
const int APPLE_POINTS = 10;
const int MOVE_DELAY_MS = 200;
const bool GAME_STARTS_IMMEDIATELY = true;

const std::string TEXT_SCORE = "Score: ";
const std::string TEXT_CONTROLS = "WASD - move, Q - quit";
const std::string TEXT_GAME_OVER = "Game Over!";
const std::string TEXT_FINAL_SCORE = "Final Score: ";
const std::string TEXT_PRESS_START = "Press any key to start...";
const std::string TEXT_PRESS_EXIT = "Press any key to exit...";

struct Position
{
    int x;
    int y;

    bool operator==(const Position& other) const
    {
        return x == other.x && y == other.y;
    }
};

struct GameState
{
    std::deque<Position> snake;
    Position apple;
    int dir;
    int score;
    bool isRunning;
};

std::vector<std::vector<char>> CreateField(int height, int width)
{
    std::vector<std::vector<char>> field;

    {
        std::vector<char> row(width + 2, BORDER_HORIZONTAL);
        row[0] = BORDER_CORNER;
        row[width + 1] = BORDER_CORNER;
        field.push_back(row);
    }

    for (int i = 0; i < height; ++i)
    {
        std::vector<char> row(width + 2, EMPTY_CHAR);
        row[0] = BORDER_VERTICAL;
        row[width + 1] = BORDER_VERTICAL;
        field.push_back(row);
    }

    {
        std::vector<char> row(width + 2, BORDER_HORIZONTAL);
        row[0] = BORDER_CORNER;
        row[width + 1] = BORDER_CORNER;
        field.push_back(row);
    }

    return field;
}

std::deque<Position> CreateInitialSnake(std::mt19937& rng)
{
    int min_x = 1 + (SNAKE_INITIAL_LENGTH - 1);
    int max_x = FIELD_WIDTH - 2;
    int min_y = 2;
    int max_y = FIELD_HEIGHT - 1;

    std::uniform_int_distribution<int> x_dist(min_x, max_x);
    std::uniform_int_distribution<int> y_dist(min_y, max_y);

    Position head{ x_dist(rng), y_dist(rng) };
    std::deque<Position> snake;
    snake.push_back(head);

    for (int i = 1; i < SNAKE_INITIAL_LENGTH; ++i)
    {
        snake.push_back(Position{ head.x - i, head.y });
    }

    return snake;
}

Position GenerateApple(const std::deque<Position>& snake, std::mt19937& rng)
{
    std::uniform_int_distribution<int> x_dist(1, FIELD_WIDTH);
    std::uniform_int_distribution<int> y_dist(1, FIELD_HEIGHT);

    Position apple;
    do
    {
        apple.x = x_dist(rng);
        apple.y = y_dist(rng);
    } while (std::find(snake.begin(), snake.end(), apple) != snake.end());

    return apple;
}

bool IsInsideField(int x, int y)
{
    return (x >= 1 && x <= FIELD_WIDTH && y >= 1 && y <= FIELD_HEIGHT);
}

Position ComputeNewHead(const Position& head, int dir)
{
    switch (dir)
    {
    case DIR_UP:    return Position{ head.x, head.y - 1 };
    case DIR_DOWN:  return Position{ head.x, head.y + 1 };
    case DIR_LEFT:  return Position{ head.x - 1, head.y };
    case DIR_RIGHT: return Position{ head.x + 1, head.y };
    default:        return head;
    }
}

bool HasCollision(const std::deque<Position>& snake)
{
    if (snake.empty()) return false;
    const Position& head = snake.front();

    if (!IsInsideField(head.x, head.y)) return true;

    for (size_t i = 1; i < snake.size(); ++i)
    {
        if (snake[i] == head) return true;
    }
    return false;
}

std::vector<std::vector<char>> RenderField(
    const std::vector<std::vector<char>>& base,
    const std::deque<Position>& snake,
    const Position& apple)
{
    auto field = base;
    if (!snake.empty())
    {
        const Position& head = snake.front();
        if (IsInsideField(head.x, head.y))
            field[head.y][head.x] = SNAKE_HEAD;

        for (size_t i = 1; i < snake.size(); ++i)
        {
            const Position& p = snake[i];
            if (IsInsideField(p.x, p.y))
                field[p.y][p.x] = SNAKE_BODY;
        }
    }

    if (IsInsideField(apple.x, apple.y))
        field[apple.y][apple.x] = APPLE_CHAR;

    return field;
}

void DisplayField(const std::vector<std::vector<char>>& field, int score)
{
    system("cls");
    for (const auto& row : field)
    {
        for (char c : row)
            std::cout << c;
        std::cout << '\n';
    }
    std::cout << "\n" << TEXT_SCORE << score << "\n";
    std::cout << TEXT_CONTROLS << "\n";
}

char GetInput()
{
    return _kbhit() ? static_cast<char>(_getch()) : '\0';
}

int UpdateDirection(char key, int current)
{
    switch (key)
    {
    case KEY_UP:    return DIR_UP;
    case KEY_DOWN:  return DIR_DOWN;
    case KEY_LEFT:  return DIR_LEFT;
    case KEY_RIGHT: return DIR_RIGHT;
    default:        return current;
    }
}

GameState GameStep(const GameState& state, std::mt19937& rng)
{
    GameState next = state;

    char key = GetInput();
    if (key == KEY_QUIT)
    {
        next.isRunning = false;
        return next;
    }
    if (key != '\0')
    {
        next.dir = UpdateDirection(key, state.dir);
    }

    Position newHead = ComputeNewHead(state.snake.front(), next.dir);
    next.snake.push_front(newHead);

    if (newHead.x == state.apple.x && newHead.y == state.apple.y)
    {
        next.apple = GenerateApple(next.snake, rng);
        next.score += APPLE_POINTS;
    }
    else
    {
        next.snake.pop_back();
    }

    if (HasCollision(next.snake))
    {
        next.isRunning = false;
    }

    return next;
}

int main()
{
    std::mt19937 rng(static_cast<unsigned>(std::time(nullptr)));
    auto snake = CreateInitialSnake(rng);
    auto apple = GenerateApple(snake, rng);

    GameState state;
    state.snake = snake;
    state.apple = apple;
    state.dir = DIR_RIGHT;
    state.score = 0;
    state.isRunning = true;

    auto baseField = CreateField(FIELD_HEIGHT, FIELD_WIDTH);

    if (!GAME_STARTS_IMMEDIATELY)
    {
        std::cout << TEXT_PRESS_START << "\n";
        _getch();
    }

    while (state.isRunning)
    {
        state = GameStep(state, rng);
        auto rendered = RenderField(baseField, state.snake, state.apple);
        DisplayField(rendered, state.score);
        std::this_thread::sleep_for(std::chrono::milliseconds(MOVE_DELAY_MS));
    }

    system("cls");
    std::cout << TEXT_GAME_OVER << "\n";
    std::cout << TEXT_FINAL_SCORE << state.score << "\n";
    std::cout << TEXT_PRESS_EXIT;
    _getch();

    return 0;
}
