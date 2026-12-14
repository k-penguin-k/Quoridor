#include "raylib.h"

#include <algorithm>
#include <cmath>
#include <queue>
#include <string>
#include <utility>
#include <vector>
#include <cfloat>

// ゲームルール
struct GameConfig {
    int board_size=9;
    int initial_walls=10;
};

// 盤面上のマスを表す座標
// col = 横方向、row = 縦方向
struct Position {
    int col = -1;
    int row = -1;
    bool operator==(const Position& other) const {
        return col == other.col && row == other.row;
    }
};

// 壁の向き
// Horizontal : 横壁
// Vertical : 縦壁
enum class WallDirection {
    Horizontal,
    Vertical
};

// 壁を1本置く位置
// position は壁の左上側にあるマスを基準とした座標
// direction によって横壁・縦壁を区別
struct WallPosition {
    Position position;
    WallDirection direction = WallDirection::Horizontal;
};

// ルール設定のどのボタンが押されたか
struct RuleButton {
    bool board_size_decrease = false;
    bool board_size_increase = false;
    bool walls_decrease = false;
    bool walls_increase = false;
    bool on_reset = false;
};

// ウィンドウサイズを管理
struct WindowSize {
    int width = 0;
    int height = 0;
};

// 描画に用いる値
struct Layout {
    int cell_size = 40;
    int wall_thickness = 10;
    int board_x = 10;
    int board_y = 100;
    int player_radius_ = 16;

    int settings_column_posx = 10;
    int settings_column_posy = 10;
    int settings_column_width = 240;
    int settings_column_height = 100;
    int settings_number_width = 30;
    int settings_number_height = 30;
    int settings_button_width = 30;
    int settings_button_height = 30;
    int reset_button_width = 75;
    int reset_button_height = 60;

    Rectangle  board_size_decrease_rect =
    { static_cast<float>(settings_column_posx),
        static_cast<float>(settings_column_posy + 25),
        static_cast<float>(settings_number_width),
        static_cast<float>(settings_number_height)
    };
    Rectangle  board_size_num_rect =
    { static_cast<float>(settings_column_posx + settings_button_width),
        static_cast<float>(settings_column_posy + 25),
        static_cast<float>(settings_number_width),
        static_cast<float>(settings_number_height)
    };
    Rectangle  board_size_increase_rect =
    { static_cast<float>(settings_column_posx + settings_button_width + settings_number_width),
        static_cast<float>(settings_column_posy + 25),
        static_cast<float>(settings_number_width),
        static_cast<float>(settings_number_height)
    };

    Rectangle  walls_decrease_rect =
    { static_cast<float>(settings_column_posx + settings_button_width * 3 + settings_number_width),
        static_cast<float>(settings_column_posy + 25),
        static_cast<float>(settings_number_width),
        static_cast<float>(settings_number_height)
    };
    Rectangle  walls_num_rect =
    { static_cast<float>(settings_column_posx + settings_button_width * 4 + settings_number_width),
        static_cast<float>(settings_column_posy + 25),
        static_cast<float>(settings_number_width),
        static_cast<float>(settings_number_height)
    };
    Rectangle  walls_increase_rect =
    { static_cast<float>(settings_column_posx + settings_button_width * 4 + settings_number_width * 2),
        static_cast<float>(settings_column_posy + 25),
        static_cast<float>(settings_number_width),
        static_cast<float>(settings_number_height)
    };

    Rectangle  reset_rect =
    { static_cast<float>(settings_column_posx + settings_button_width * 6 + settings_number_width * 2),
        static_cast<float>(settings_column_posy),
        static_cast<float>(reset_button_width),
        static_cast<float>(reset_button_height)
    };

    int info_column_posx = 500;
    int info_column_posy = 100;
    int info_column_width = 160;
    int info_column_height = 100;

    int mode_button_posx = 500;
    int mode_button_posy = 360;
    int mode_button_width = 80;
    int mode_button_height = 40;

    Layout() = default;

    int BoardWidth(const GameConfig& config) const {
        return wall_thickness * (config.board_size + 1) + cell_size * config.board_size;
    }
    int BoardHeight(const GameConfig& config) const {
        return BoardWidth(config);
    }

    // マスの左上の座標を求める
    int CellX(int col) const {
        return board_x + wall_thickness * (col + 1) + cell_size * col;
    }
    int CellY(int row) const {
        return board_y + wall_thickness * (row + 1) + cell_size * row;
    }

    Rectangle GetWallRect(WallPosition wallpos) const {
        int col = wallpos.position.col;
        int row = wallpos.position.row;
        if (wallpos.direction == WallDirection::Horizontal) {
            int x = CellX(col);
            int y = CellY(row) + cell_size;
            return { static_cast<float>(x), static_cast<float>(y),
                static_cast<float>(cell_size * 2 + wall_thickness), static_cast<float>(wall_thickness) };
        }
        else {
            int x = CellX(col) + cell_size;
            int y = CellY(row);
            return { static_cast<float>(x), static_cast<float>(y),
                static_cast<float>(wall_thickness), static_cast<float>(cell_size * 2 + wall_thickness) };
        }
    }

    // 盤面サイズに伴う情報欄の移動
    void Update(const GameConfig& config) {
        int board_width = BoardWidth(config);
        info_column_posx = board_x + board_width + 20;
        info_column_posy = board_y;
        mode_button_posx = info_column_posx;
        mode_button_posy = info_column_posy + info_column_height * 2 + 20;
    }
};

struct Theme {
    Color background = { 244, 241, 235, 255 };
    Color board_cell = { 233, 214, 187, 255 };
    Color board_gap = { 180, 154, 122, 255 };
    Color wall = { 81, 59, 43, 255 };

    Color player1 = { 200, 70, 70, 255 };
    Color player2 = { 52, 105, 182, 255 };

    Color accent = { 54, 93, 75, 255 };
    Color illegal = { 229, 138, 38, 255 };

    Color text = { 53, 46, 40, 255 };
    Color panel = { 255, 255, 255, 255 };
};

// プレイヤーの状態を管理する。
class Player {
public:
    void SetPosition(Position pos) {
        position_ = pos;
    }

    void SetWall(int walls) {
        walls_remaining_ = walls;
    }

    // 壁を１本使用
    void UseWall() {
        if (walls_remaining_ > 0) {
            walls_remaining_--;
        }
    }

    Position GetPosition() const {
        return position_;
    }

    int GetWallsRemaining() const {
        return walls_remaining_;
    }

private:
    Position position_;
    int walls_remaining_= 10 ;
};

// マスの右・下の壁があるか
// 交差を防ぐためマスの右下の点も保持
struct Cell {
    bool right_wall_ = false;
    bool bottom_wall_ = false;
    bool right_bottom_point_ = false;
};

// 盤面のルール・壁・移動判定を管理
class Board {
public:
    explicit Board(int size = 9) {
        Resize(size);
    }

    // 盤面サイズを変更し、すべてのマス情報を初期化
    void Resize(int size) {
        board_size_ = std::max(2, size);
        cells_.assign(board_size_, std::vector<Cell>(board_size_));
    }

    int GetSize()const {
        return board_size_;
    }

    // 座標が現在の盤面内に存在するか
    bool IsInside(Position pos) const {
        return pos.col >= 0 && pos.col < board_size_ &&
            pos.row >= 0 && pos.row < board_size_;
    }

    // 上下左右の隣接マスか
    bool IsAdjacent(Position pos1, Position pos2) const {
        return (std::abs(pos1.col - pos2.col) + std::abs(pos1.row - pos2.row)) == 1;
    }

    // 2つのマスの間に壁が存在するか
    // 盤外を指定した場合は「壁がある」とみなす
    bool HasWallBetween(Position pos1, Position pos2) const {
        if (!IsInside(pos1) || !IsInside(pos2)) {
            return true;
        }
        // 上下方向
        if (pos1.col == pos2.col) {
            int min_row = std::min(pos1.row, pos2.row);
            return cells_[pos1.col][min_row].bottom_wall_;
        }
        // 左右方向
        if (pos1.row == pos2.row) {
            int min_col = std::min(pos1.col, pos2.col);
            return cells_[min_col][pos1.row].right_wall_;
        }
        // 隣接していない
        return false;
    }

    // プレイヤーが currentpos から newpos へ移動できるか
    bool CanMove(Position currentpos, Position opponentpos, Position newpos) const {
        if (!IsInside(newpos)) {
            return false;
        }
        if (newpos == opponentpos) {
            return false;
        }
        if (newpos == currentpos) {
            return false;
        }
        // 通常の１マス移動
        if (IsAdjacent(currentpos, newpos)) {
            if (!HasWallBetween(currentpos, newpos)) {
                return true;
            }
            return false;
        }
        // 相手を超えるジャンプ移動
        if (!IsAdjacent(currentpos, opponentpos)) {
            return false;
        }
        if (HasWallBetween(currentpos, opponentpos)) {
            return false;
        }
        if (!IsAdjacent(opponentpos, newpos)) {
            return false;
        }
        if (HasWallBetween(opponentpos, newpos)) {
            return false;
        }

        // 相手の真後ろの座標を計算
        int dx = opponentpos.col - currentpos.col;
        int dy = opponentpos.row - currentpos.row;
        Position behind_opponent = { opponentpos.col + dx, opponentpos.row + dy };

        // 相手の真後ろが移動先であれば、まっすぐジャンプ
        if (newpos == behind_opponent) {
            return true;
        }

        // まっすぐジャンプできないときの斜めジャンプ
        if (currentpos.col != newpos.col && currentpos.row != newpos.row) {
            // 相手の後ろが盤外であれば、ジャンプ可能
            if (!IsInside(behind_opponent)) {
                return true;
            }
            // 相手の後ろに壁があれば、ジャンプ可能
            if (HasWallBetween(opponentpos, behind_opponent)) {
                return true;
            }
        }
        return false;
    }

    std::vector<Position> GetLegalMoves(
        Position currentpos,
        Position opponentpos
    ) const {
        std::vector<Position> legal_moves;
        for (int dcol = -2; dcol <= 2; dcol++) {
            for (int drow = -2; drow <= 2; drow++) {
                if (std::abs(dcol) + std::abs(drow) > 2) {
                    continue;
                }
                Position newpos = { currentpos.col + dcol, currentpos.row + drow };
                if (CanMove(currentpos, opponentpos, newpos)) {
                    legal_moves.push_back(newpos);
                }
            }
        }
        return legal_moves;
    }

    // プレイヤーがゴールに到達したか
    // Player1は上端(row == 0)がゴール
    // Player2は下端(row == board_size - 1)がゴール
    bool CheckWin(const Player& player, bool player1) const {
        Position playerpos = player.GetPosition();
        if (player1) {
            return playerpos.row == 0;
        }
        else {
            return playerpos.row == board_size_ - 1;
        }
    }

    // 壁が置けるか
    bool CanPlaceWall(WallPosition wallpos, const Player& current_player) {
        // 壁が残っているか
        if (current_player.GetWallsRemaining() <= 0) {
            return false;
        }
        int col = wallpos.position.col;
        int row = wallpos.position.row;

        // 盤からはみ出しておけない
        if (col < 0 || col >= board_size_ - 1 ||
            row < 0 || row >= board_size_ - 1) {
            return false;
        }

        // 横壁の場合
        if (wallpos.direction == WallDirection::Horizontal) {
            if (cells_[col][row].bottom_wall_ ||
                cells_[col + 1][row].bottom_wall_ ||
                cells_[col][row].right_bottom_point_) {
                return false;
            }
            return true;
        }

        // 縦壁の場合
        if (wallpos.direction == WallDirection::Vertical) {
            if (cells_[col][row].right_wall_ ||
                cells_[col][row + 1].right_wall_ ||
                cells_[col][row].right_bottom_point_) {
                return false;
            }
            return true;
        }
        return false;
    }

    // ゴールまでの経路が残っているか
    bool CanReach(WallPosition wallpos, const Player& player, bool player1) {
        // 壁の仮配置
        PlaceWallInternal(wallpos, true);

        // BFS用の訪問済み配列
        std::vector<std::vector<bool>> visited(
            board_size_, std::vector<bool>(board_size_, false));

        std::queue<Position> q;

        // ゴールの設定
        int goalrow;
        if (player1) {
            goalrow = 0;
        }
        else {
            goalrow = board_size_ - 1;
        }

        // ゴール側全マスをスタート地点としてBFS
        for (int col = 0; col < board_size_; col++) {
            visited[col][goalrow] = true;
            q.push({col, goalrow});
        }

        bool reachable = false;

        while (!q.empty()) {
            Position current = q.front();
            q.pop();
            // 現在のプレイヤー位置に到達すれば、経路が存在
            if (current == player.GetPosition()) {
                reachable = true;
                break;
            }
            // 上下左右4方向を探索
            for (auto [dcol, drow] : std::vector<std::pair<int, int>>{ {1,0},{-1,0},{0,1},{0,-1} }) {
                Position next = { current.col + dcol,current.row + drow };
                if (!IsInside(next)) {
                    continue;
                }
                if (visited[next.col][next.row]) {
                    continue;
                }
                if (HasWallBetween(current, next)) {
                    continue;
                }
                visited[next.col][next.row] = true;
                q.push(next);
            }
        }
        // 仮配置した壁を消す
        PlaceWallInternal(wallpos, false);
        return reachable;
    }

    // 壁を配置
    void PlaceWall(WallPosition wallPos) {
        PlaceWallInternal(wallPos, true);
    }

    // Rendererが壁の状態を参照
    const Cell& GetCell(int col, int row) const {
        return cells_[col][row];
    }

private:
    // 壁を配置・削除
    // place == true : 壁を配置
    // place == false : 壁を削除
    void PlaceWallInternal(WallPosition wallPos, bool place) {
        int col = wallPos.position.col;
        int row = wallPos.position.row;

        if (wallPos.direction == WallDirection::Horizontal) {
            cells_[col][row].bottom_wall_ = place;
            cells_[col + 1][row].bottom_wall_ = place;
            cells_[col][row].right_bottom_point_ = place;
        }

        else if (wallPos.direction == WallDirection::Vertical) {
            cells_[col][row].right_wall_ = place;
            cells_[col][row + 1].right_wall_ = place;
            cells_[col][row].right_bottom_point_ = place;
        }
    }
    int board_size_ = 9;

    // cells_[col][row]の形式で盤面を管理
    std::vector<std::vector<Cell>> cells_;
};

// 描画
class Renderer {
public:

    explicit Renderer(
        const Layout& layout,
        const Theme& theme
    )
        : layout_(layout),
          theme_(theme) {
    }

    void LoadResources() {
        font_ = LoadFontEx(
            "assets/fonts/Inter-VariableFont_opsz,wght.ttf",
            48,
            nullptr,
            0
        );

        SetTextureFilter(
            font_.texture,
            TEXTURE_FILTER_BILINEAR
        );
    }

    void UnloadResources() {
        UnloadFont(font_);
    }

    void DrawLabel(
        const char* text,
        int x,
        int y,
        int font_size,
        Color color
    ) const {
        DrawTextEx(
            font_,
            text,
            {
                static_cast<float>(x),
                static_cast<float>(y)
            },
            static_cast<float>(font_size),
            1.0f,
            color
        );
    }

    void DrawCenteredLabel(
        const char* text,
        Rectangle rect,
        int font_size,
        Color color
    ) const {
        Vector2 text_size = MeasureTextEx(font_, text, static_cast<float>(font_size), 1.0f);
        float x = rect.x + (rect.width - text_size.x) / 2;
        float y = rect.y + (rect.height - text_size.y) / 2;
        DrawTextEx(
            font_,
            text,
            {
                static_cast<float>(x),
                static_cast<float>(y)
            },
            static_cast<float>(font_size),
            1.0f,
            color
        );
    }

    void DrawBackground(const GameConfig& config) {
        int boardWidth = layout_.BoardWidth(config);
        int boardHeight = layout_.BoardHeight(config);

        DrawRectangle(layout_.board_x, layout_.board_y,
            boardWidth, boardHeight, theme_.wall);

        DrawRectangle(layout_.board_x + layout_.wall_thickness,
            layout_.board_y + layout_.wall_thickness,
            layout_.wall_thickness * (config.board_size - 1) + layout_.cell_size * config.board_size,
            layout_.wall_thickness * (config.board_size - 1) + layout_.cell_size * config.board_size,
            theme_.board_gap);
    }

    void DrawBoard(const GameConfig& config) {
        for (int col = 0; col < config.board_size; col++) {
            for (int row = 0;row < config.board_size; row++) {
                DrawRectangle(layout_.CellX(col), layout_.CellY(row),
                    layout_.cell_size, layout_.cell_size,
                    theme_.board_cell);
                if (row == 0) {
                    DrawRectangle(layout_.CellX(col), layout_.CellY(row),
                        layout_.cell_size, layout_.cell_size,
                        Fade(theme_.player1, 0.2f));
                }
                if (row == config.board_size - 1) {
                    DrawRectangle(layout_.CellX(col), layout_.CellY(row),
                        layout_.cell_size, layout_.cell_size,
                        Fade(theme_.player2, 0.2f));
                }
            }
        }
    }

    void DrawPlayer(const Player& player1, const Player& player2) {
        DrawPlayerOne(player1, theme_.player1);
        DrawPlayerOne(player2, theme_.player2);
    }

    void DrawWall(const Board& board) {
        int board_size = board.GetSize();
        for (int col = 0;col < board_size;col++) {
            for (int row = 0;row < board_size; row++) {
                const Cell& cell = board.GetCell(col, row);
                if (cell.right_wall_) {
                    int x = layout_.board_x
                            + layout_.wall_thickness * (col + 1)
                            + layout_.cell_size * (col + 1);
                    int y = layout_.board_y
                            + layout_.wall_thickness * (row + 1)
                            + layout_.cell_size * row;
                    DrawRectangle(x, y, layout_.wall_thickness, layout_.cell_size, theme_.wall);
                }
                if (cell.bottom_wall_) {
                    int x = layout_.board_x
                            + layout_.wall_thickness * (col + 1)
                            + layout_.cell_size * col;
                    int y = layout_.board_y
                            + layout_.wall_thickness * (row + 1)
                            + layout_.cell_size * (row + 1);
                    DrawRectangle(x, y, layout_.cell_size, layout_.wall_thickness, theme_.wall);
                }
                if (cell.right_bottom_point_) {
                    int x = layout_.board_x
                            + layout_.wall_thickness * (col + 1)
                            + layout_.cell_size * (col + 1);
                    int y = layout_.board_y
                            + layout_.wall_thickness * (row + 1)
                            + layout_.cell_size * (row + 1);
                    DrawRectangle(x, y, layout_.wall_thickness, layout_.wall_thickness, theme_.wall);
                }
            }
        }
    }

    // マウスがどのマス上にあるかを表示
    void DrawMouseCell(Position boardpos, bool player1_turn) {
        if (boardpos.col == -1 && boardpos.row == -1) {
            return;
        }
        int x = layout_.CellX(boardpos.col);
        int y = layout_.CellY(boardpos.row);

        if (player1_turn) {
            DrawRectangle(x, y, layout_.cell_size, layout_.cell_size, Fade(theme_.player1, 0.5f));
        }
        else {
            DrawRectangle(x, y, layout_.cell_size, layout_.cell_size, Fade(theme_.player2, 0.5f));
        }
    };

    // マウスがどの壁上にあるかを表示
    void DrawMouseWall(WallPosition wallPos, bool player1_turn, bool legal_wall) {
        if (wallPos.position.col == -1 && wallPos.position.row == -1) {
            return;
        }
        Rectangle rectangle= layout_.GetWallRect(wallPos);
        Color color = legal_wall
            ? Fade(player1_turn ? theme_.player1 : theme_.player2, 0.5f)
            : Fade(theme_.illegal, 0.6f);
        DrawRectangleRec(rectangle, color);
    }

    void DrawLegalMoves(const Board& board, const Player& player1, const Player& player2, bool player1_turn) {
        Position currentpos = player1_turn ? player1.GetPosition() : player2.GetPosition();
        Position opponentpos = player1_turn ? player2.GetPosition() : player1.GetPosition();
        std::vector<Position> legal_moves = board.GetLegalMoves(currentpos, opponentpos);
        Color color = Fade(player1_turn ? theme_.player1 : theme_.player2, 0.5f);
        for (const auto& pos : legal_moves) {
            int x = layout_.CellX(pos.col) + layout_.cell_size / 2;
            int y = layout_.CellY(pos.row) + layout_.cell_size / 2;
            DrawCircle(x, y, layout_.cell_size / 4, color);
        }
    }

    // プレイヤー情報・残り壁数・現在のターンを表示
    void DrawInfoColumn(const Player& player1, const Player& player2, const bool player1_turn, const bool game_over) {
        int x = layout_.info_column_posx;
        int y = layout_.info_column_posy;
        DrawPlayerCard(player1,
            { static_cast<float>(x), static_cast<float>(y), static_cast<float>(layout_.info_column_width), static_cast<float>(layout_.info_column_height) },
            theme_.player1,
            "Player 1",
            player1_turn,
            game_over);
        DrawPlayerCard(player2,
            { static_cast<float>(x), static_cast<float>(y + layout_.info_column_height + 10), static_cast<float>(layout_.info_column_width), static_cast<float>(layout_.info_column_height) },
            theme_.player2,
            "Player 2",
            !player1_turn,
            game_over);
    }

    void DrawOperationMode(const bool move_mode) {
        Color move_base_color = move_mode ? theme_.accent : theme_.panel;
        Color wall_base_color = move_mode ? theme_.panel : theme_.wall;
        Color move_text_color = move_mode ? theme_.panel : theme_.text;
        Color wall_text_color = move_mode ? theme_.text : theme_.panel;
        DrawRectangle(layout_.mode_button_posx,
            layout_.mode_button_posy,
            layout_.mode_button_width,
            layout_.mode_button_height,
            move_base_color);
        DrawLabel("MOVE",
            layout_.mode_button_posx + 5,
            layout_.mode_button_posy + 10,
            22, move_text_color);

        DrawRectangle(layout_.mode_button_posx + layout_.mode_button_width,
            layout_.mode_button_posy,
            layout_.mode_button_width,
            layout_.mode_button_height,
            wall_base_color);
        DrawLabel("WALL",
            layout_.mode_button_posx + layout_.mode_button_width + 5,
            layout_.mode_button_posy + 10,
            22, wall_text_color);
    }

    void DrawControls(const bool move_mode, const bool game_over) {
        if (game_over) {
            DrawLabel("RESET",
                layout_.mode_button_posx,
                layout_.mode_button_posy + layout_.mode_button_height + 60,
                20,
                theme_.text);
            DrawLabel("to Restart",
                layout_.mode_button_posx,
                layout_.mode_button_posy + layout_.mode_button_height + 80,
                20,
                theme_.text);
        }
        else{
            DrawLabel("Left Click",
                layout_.mode_button_posx,
                layout_.mode_button_posy + layout_.mode_button_height + 10,
                20,
                theme_.text);
            DrawLabel("Right Click",
                layout_.mode_button_posx,
                layout_.mode_button_posy + layout_.mode_button_height + 60,
                20,
                theme_.text);
            DrawLabel("Switch Mode",
                layout_.mode_button_posx,
                layout_.mode_button_posy + layout_.mode_button_height + 80,
                20,
                theme_.text);
            if (move_mode) {
                DrawLabel("Move",
                    layout_.mode_button_posx,
                    layout_.mode_button_posy + layout_.mode_button_height + 30,
                    20,
                    theme_.text);
            }
            else {
                DrawLabel("Place Wall",
                    layout_.mode_button_posx,
                    layout_.mode_button_posy + layout_.mode_button_height + 30,
                    20,
                    theme_.text);
            }
        }
    }

    // 盤面サイズ・壁数・リセットボタンを表示する。
    void DrawSettingsColumn(const GameConfig& config) {
        // 盤面サイズ
        DrawLabel("BoardSize", layout_.settings_column_posx, layout_.settings_column_posy, 20, theme_.text);
        DrawRectangleRounded(layout_.board_size_decrease_rect, 0.2f, 8, theme_.panel);
        DrawRectangleRounded(layout_.board_size_increase_rect, 0.2f, 8, theme_.panel);
        DrawCenteredLabel("-", layout_.board_size_decrease_rect, 30, theme_.text);
        DrawCenteredLabel("+", layout_.board_size_increase_rect, 30, theme_.text);
        DrawCenteredLabel(std::to_string(config.board_size).c_str(), layout_.board_size_num_rect, 20, theme_.text);

        // 初期壁数
        DrawLabel("Walls", layout_.settings_column_posx + layout_.settings_button_width * 3 + layout_.settings_number_width, layout_.settings_column_posy, 20, theme_.text);
        DrawRectangleRounded(layout_.walls_decrease_rect, 0.2f, 8, theme_.panel);
        DrawRectangleRounded(layout_.walls_increase_rect, 0.2f, 8, theme_.panel);
        DrawCenteredLabel("-", layout_.walls_decrease_rect, 30, theme_.text);
        DrawCenteredLabel("+", layout_.walls_increase_rect, 30, theme_.text);
        DrawCenteredLabel(std::to_string(config.initial_walls).c_str(), layout_.walls_num_rect, 20, theme_.text);

        // リセットボタン
        DrawRectangleRounded(layout_.reset_rect, 0.2f, 8, theme_.accent);
        DrawCenteredLabel("RESET", layout_.reset_rect, 20, theme_.panel);

        DrawLabel("Press RESET to apply settings.", layout_.settings_column_posx, layout_.settings_column_posy + 60, 20, theme_.text);
    }

    // 勝者を表示
    void DrawEnd(const bool player1_win) {
        if (player1_win) {
            DrawLabel("RED WIN",
                layout_.mode_button_posx,
                layout_.mode_button_posy,
                30, theme_.player1);
        }
        else {
            DrawLabel("BLUE WIN",
                layout_.mode_button_posx,
                layout_.mode_button_posy,
                30, theme_.player2);
        }
    }

private:
    void DrawPlayerOne(const Player& player, Color color) {
        Position pos = player.GetPosition();
        int x = layout_.CellX(pos.col) + layout_.cell_size / 2;
        int y = layout_.CellY(pos.row) + layout_.cell_size / 2;
        DrawCircle(x, y, layout_.player_radius_, color);
    }
    void DrawPlayerCard(
        const Player& player,
        Rectangle rect,
        Color player_color,
        const char* player_name,
        bool is_current_turn,
        bool game_over
    ) {
        DrawRectangleRounded(rect, 0.2f, 8, theme_.panel);
        DrawLabel(player_name, rect.x + 10, rect.y + 10, 20, player_color);
        DrawLabel("Walls ",
            rect.x + 10, rect.y + 40, 15, theme_.text);
        DrawLabel(std::to_string(player.GetWallsRemaining()).c_str(),
            rect.x + 10, rect.y + 60, 40, theme_.text);
        if (!game_over&&is_current_turn) {
            DrawRectangleLinesEx(rect, 3, player_color);
        }
    }
    const Layout& layout_;
    const Theme& theme_;
    Font font_{};
};

// ゲーム全体を管理
// 入力・ルール判定・プレイヤー状態・描画への橋渡し
class Game {
public:

    Game()
        : board_(config_.board_size),
        renderer_(layout_, theme_) {
        // 初期設定を適用
        applied_config_ = config_;
        layout_.Update(
            applied_config_
        );
    }

    // ゲーム開始時の初期化
    void Start() {
        ApplyConfigAndReset();
        InitWindow(
            window_size.width,
            window_size.height,
            "Quoridor"
        );
        SetTargetFPS(60);
        renderer_.LoadResources();
    }

    // 画面上のマウス座標を盤面座標へ変換
    Position ScreenToBoard(Vector2 mousePos) const {
        int board_size= applied_config_.board_size;
        for (int col = 0; col < board_size; col++) {
            for (int row = 0; row < board_size; row++) {
                int x = layout_.CellX(col);
                int y = layout_.CellY(row);
                if (mousePos.x >= x && mousePos.x < x + layout_.cell_size &&
                    mousePos.y >= y && mousePos.y < y + layout_.cell_size) {
                    return {col, row};
                }
            }
        }
        // 盤面外
        return {-1, -1};
    }

    // マウス座標を壁の位置へ変換
    WallPosition ScreenToWall(Vector2 mousePos) const {
        int boardSize = applied_config_.board_size;
        WallPosition min_wallpos = { { -1, -1 }, WallDirection::Horizontal };
        if (mousePos.x >= layout_.board_x &&
            mousePos.x < layout_.board_x + layout_.wall_thickness * (boardSize + 1) + layout_.cell_size * boardSize &&
            mousePos.y >= layout_.board_y &&
            mousePos.y < layout_.board_y + layout_.wall_thickness * (boardSize + 1) + layout_.cell_size * boardSize) {
            float min_distance = FLT_MAX;
            for (int col = 0; col < boardSize - 1; col++) {
                for (int row = 0; row < boardSize - 1; row++) {
                    Rectangle wallRect = layout_.GetWallRect({ { col, row }, WallDirection::Vertical });
                    if(mousePos.x >= wallRect.x && mousePos.x < wallRect.x + wallRect.width &&
                        mousePos.y >= wallRect.y && mousePos.y < wallRect.y + wallRect.height) {
                        // マウスが壁の範囲内にいる場合
                        float dx = wallRect.x + (wallRect.width / 2) - mousePos.x;
                        float dy = wallRect.y + (wallRect.height / 2) - mousePos.y;
                        float distance = dx * dx + dy * dy;
                        if (distance < min_distance) {
                            min_distance = distance;
                            min_wallpos = { { col, row }, WallDirection::Vertical };
                        }
                    }
                    wallRect = layout_.GetWallRect({ { col, row }, WallDirection::Horizontal });
                    if (mousePos.x >= wallRect.x && mousePos.x < wallRect.x + wallRect.width &&
                        mousePos.y >= wallRect.y && mousePos.y < wallRect.y + wallRect.height) {
                        // マウスが壁の範囲内にいる場合
                        float dx = wallRect.x + (wallRect.width / 2) - mousePos.x;
                        float dy = wallRect.y + (wallRect.height / 2) - mousePos.y;
                        float distance = dx * dx + dy * dy;
                        if (distance < min_distance) {
                            min_distance = distance;
                            min_wallpos = { { col, row }, WallDirection::Horizontal };
                        }
                    }
                }
            }
        }
        return min_wallpos;
    }

    // マウス座標がどのルール設定ボタンに対応しているか
    RuleButton OnRuleButton(Vector2 mousepos) const {
        bool board_size_decrease = CheckCollisionPointRec(mousepos, layout_.board_size_decrease_rect);
        bool board_size_increase = CheckCollisionPointRec(mousepos, layout_.board_size_increase_rect);
        bool walls_decrease = CheckCollisionPointRec(mousepos, layout_.walls_decrease_rect);
        bool walls_increase = CheckCollisionPointRec(mousepos, layout_.walls_increase_rect);
        bool on_reset = CheckCollisionPointRec(mousepos, layout_.reset_rect);

        return {board_size_decrease, board_size_increase, walls_decrease, walls_increase, on_reset };
    }

    // 移動モードと壁配置モードを切り替える
    void ChangeMode() {
        if (!player1_win && !player2_win) {
            move_mode = !move_mode;
        }
    }

    // 現在のモードに応じてゲーム状態を更新
    void Update(Position boardpos, WallPosition wallpos) {
        if (player1_win || player2_win) {
            return;
        }
        if (move_mode) {
            UpdatePlayerPos(boardpos);
        }
        else {
            PlaceWall(wallpos);
        }
    }

    // プレイヤーの移動処理
    void UpdatePlayerPos(Position newpos) {
        if (player1_turn) {
            Position currentpos = player1_.GetPosition();
            Position opponentpos = player2_.GetPosition();
            // 移動可能か判定
            if (board_.CanMove(currentpos, opponentpos, newpos)) {
                player1_.SetPosition(newpos);
                // ゴールに到達したらゲーム終了
                if (board_.CheckWin(player1_, true)) {
                    player1_win = true;
                    return;
                }
                // Player2のターンへ
                ChangeTurn();
            }
        }
        else {
            Position currentpos = player2_.GetPosition();
            Position opponentpos = player1_.GetPosition();
            if (board_.CanMove(currentpos, opponentpos, newpos)) {
                player2_.SetPosition(newpos);
                if (board_.CheckWin(player2_, false)) {
                    player2_win = true;
                    return;
                }
                // Player1のターンへ
                ChangeTurn();
            }
        }
    }

    bool IsLegalWall(WallPosition wallpos) {
        const Player& current_player = player1_turn ? player1_ : player2_;
        // 壁が置けるか
        if (!board_.CanPlaceWall(wallpos, current_player)) {
            return false;
        }
        // ゴールに到達できるか
        if (!board_.CanReach(wallpos, player1_, true) ||
            !board_.CanReach(wallpos, player2_, false)) {
            return false;
        }
        return true;
    }

    // 壁を配置
    void PlaceWall(WallPosition wallpos) {
        Player& current_player = player1_turn ? player1_ : player2_;
        // 壁が置けるか
        if (IsLegalWall(wallpos)) {
            // 実際に配置
            board_.PlaceWall(wallpos);
            current_player.UseWall();
            ChangeTurn();
        }
    }

    // ルール設定画面の変更を受け取る
    void RuleChange(RuleButton button) {
        if(button.board_size_decrease && config_.board_size > 3) {
            config_.board_size--;
        }
        if(button.board_size_increase && config_.board_size < 15) {
            config_.board_size++;
        }
        if (button.walls_decrease && config_.initial_walls > 0) {
            config_.initial_walls--;
        }
        if (button.walls_increase && config_.initial_walls < 99) {
            config_.initial_walls++;
        }
    }
    // RESETボタンが押された場合、設定を盤面へ適用してゲームを最初からやり直す
    void Reset(RuleButton button) {
        if (!button.on_reset) {
            return;
        }
        ApplyConfigAndReset();
        // 新しい盤面サイズに合わせてウィンドウサイズも変更
        SetWindowSize(
            window_size.width,
            window_size.height
        );
    }

    // 描画
    void Render(Position boardpos, WallPosition wallpos, RuleButton button) {
        ClearBackground(theme_.background);
        bool game_over = player1_win || player2_win;
        renderer_.DrawBackground(applied_config_);
        renderer_.DrawBoard(applied_config_);
        renderer_.DrawWall(board_);
        if (!game_over) {
            if (move_mode) {
                renderer_.DrawMouseCell(boardpos, player1_turn);
                renderer_.DrawLegalMoves(board_, player1_, player2_, player1_turn);
            }
            else {
                bool legal_wall = IsLegalWall(wallpos);
                renderer_.DrawMouseWall(wallpos, player1_turn, legal_wall);
            }
        }
        renderer_.DrawPlayer(player1_, player2_);
        renderer_.DrawInfoColumn(player1_, player2_, player1_turn, game_over);
        renderer_.DrawSettingsColumn(config_);
        renderer_.DrawControls(move_mode, game_over);
        if (!game_over) {
            renderer_.DrawOperationMode(move_mode);
        }
        if (player1_win) {
            renderer_.DrawEnd(true);
        }
        if (player2_win) {
            renderer_.DrawEnd(false);
        }
    }

    void End() {
        renderer_.UnloadResources();
        CloseWindow();
    }

private:

    void ChangeTurn() {
        if (!player1_win && !player2_win) {
            player1_turn = !player1_turn;
            move_mode = true;
        }
    }

    // 現在のconfig_を実際のゲーム状態へ適用
    void ApplyConfigAndReset() {

        // UI上で変更された設定を実際に適用
        applied_config_ = config_;

        // 新しい盤面サイズに合わせてレイアウトを更新
        layout_.Update(applied_config_);

        // 盤面を作り直す
        board_.Resize(applied_config_.board_size);

        // ゲーム状態を初期化
        player1_.SetPosition({ applied_config_.board_size / 2, applied_config_.board_size - 1 });
        player1_.SetWall(applied_config_.initial_walls);

        player2_.SetPosition({applied_config_.board_size / 2, 0});
        player2_.SetWall(applied_config_.initial_walls);

        player1_turn = true;
        move_mode = true;
        player1_win = false;
        player2_win = false;

        // ウィンドウサイズを計算
        window_size.width = layout_.board_x
                            + layout_.BoardWidth(applied_config_)
                            + 30
                            + layout_.info_column_width
                            + 10;

        window_size.height = std::max(layout_.board_y
                            + layout_.BoardHeight(applied_config_)
                            + 20,
                            layout_.mode_button_posy
                            + layout_.mode_button_height
                            + 120);
    }
    // UI上で現在設定されているルール
    GameConfig config_;
    // RESETによって実際のゲームへ適用されたルール
    GameConfig applied_config_;

    Layout layout_;
    Theme theme_;
    Board board_;
    Player player1_;
    Player player2_;
    Renderer renderer_;

    // true : 移動モード
    // false : 壁配置モード
    bool move_mode = true;
    // trueならPlayer1、falseならPlayer2のターン
    bool player1_turn = true;
    bool player1_win = false;
    bool player2_win = false;

    WindowSize window_size;
};

int main() {

    Game game;

    // ウィンドウとゲーム状態を初期化
    game.Start();

    // ゲームループ
    while (!WindowShouldClose()) {
        // マウス位置を取得
        Vector2 mousepos = GetMousePosition();
        //ゲーム内座標に変換
        Position boardpos = game.ScreenToBoard(mousepos);
        WallPosition wallpos = game.ScreenToWall(mousepos);
        // ルール設定ボタンの判定
        RuleButton rule_button = game.OnRuleButton(mousepos);

        // 右クリックで移動と壁配置を切り替え
        if (IsMouseButtonReleased(MOUSE_RIGHT_BUTTON)) {
            game.ChangeMode();
        }

        // 左クリックでゲーム操作
        if (IsMouseButtonReleased(MOUSE_LEFT_BUTTON)) {
            if (rule_button.on_reset) {
                game.Reset(rule_button);
            }
            else {
                game.RuleChange(rule_button);
            }
            game.Update(boardpos, wallpos);
        }

        // 描画
        BeginDrawing();

        game.Render(boardpos, wallpos, rule_button);

        EndDrawing();
    }

    // 終了
    game.End();

    return 0;

}