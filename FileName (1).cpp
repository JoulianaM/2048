#define _CRT_SECURE_NO_WARNINGS
#include <raylib.h>
#include <cstring>
#include <cstdlib>
#include <ctime>
#include <string>
#include <cmath>
#include <stack>
#include <fstream>
using namespace std;

Color burgundy = {128, 0, 32, 255};
Color darkBlue = {8, 26, 53, 255};
Color christmasGold = {210, 184, 140, 255};

Color TileColor(int value)
{
    switch (value)
    {
    case 0:
        return Color{30, 43, 59, 255};
    case 2:
        return Color{210, 184, 140, 255}; // Gold
    case 4:
        return Color{128, 0, 32, 255}; // Burgundy
    case 8:
        return Color{168, 161, 142, 255}; // Sage
    case 16:
        return Color{49, 70, 56, 255}; // Forest green
    case 32:
        return Color{82, 106, 131, 255}; // Slate blue
    case 64:
        return Color{232, 221, 201, 255}; // Ivory
    case 128:
        return Color{166, 93, 85, 255}; // Cranberry
    case 256:
        return Color{198, 185, 159, 255}; // Champagne
    case 512:
        return Color{8, 26, 53, 255}; // Navy
    case 1024:
        return Color{184, 166, 160, 255}; // Dusty rose
    default:
        return Color{210, 184, 140, 255};
    }
}

struct info // player's name, score, max tile reached and games played
{
    char name[100] = "";
    int score = 0;
    int maxTile = 0;
    int gamesPlayed = 0;
};

const Color BACK = {11, 26, 54, 255};
const Color FRAME = {128, 0, 32, 255};
const Color TITLE = {210, 180, 140, 255};

void saveBoard(info arr[], int playersn)
{
    // saves the players to the file
    ofstream file("leaderboard.txt");
    for (int i = 0; i < playersn; i++)
        file << arr[i].score << " " << arr[i].maxTile << " " << arr[i].gamesPlayed << " " << arr[i].name
             << endl;
}

int loadBoard(info arr[], int size)
{
    ifstream file("leaderboard.txt");
    int playersn = 0;
    // Keep reading while there is room AND 3 numbers can be read.
    while (playersn < size &&
           file >> arr[playersn].score >> arr[playersn].maxTile >> arr[playersn].gamesPlayed)
    {
        file >> ws; // skips the space before the name
        file.getline(arr[playersn].name, 100);
        playersn++;
    }
    return playersn;
}

// Your function, fixed. currentplayer starts from 1.
void leaderboard(info arr[], int size, int currentscore, int currentmaxtile, int currentplayer)
{
    // update the current player (once)
    info &p = arr[currentplayer - 1];
    p.gamesPlayed++;
    p.score += currentscore; // total of all their games
    if (currentmaxtile > p.maxTile)
        p.maxTile = currentmaxtile;

    // sort: highest score first, equal scores by name
    for (int i = 0; i < size - 1; i++)
        for (int j = 0; j < size - 1 - i; j++)
            if (arr[j].score < arr[j + 1].score ||
                (arr[j].score == arr[j + 1].score && strcmp(arr[j].name, arr[j + 1].name) > 0))
            {
                info temp = arr[j];
                arr[j] = arr[j + 1];
                arr[j + 1] = temp;
            }

    saveBoard(arr, size); // write it to the file
}

// Finds the player (or adds a new one), then calls leaderboard()
void recordGame(info arr[], int &count, int size, const char *name, int score, int board[4][4])
{
    // remove spaces at the start and end of the name
    string clean = name;
    size_t first = clean.find_first_not_of(' ');
    if (first == string::npos)
        clean = "Player";
    else
        clean = clean.substr(first, clean.find_last_not_of(' ') - first + 1);
    name = clean.c_str();

    int tile = 0;
    for (int r = 0; r < 4; r++)
        for (int c = 0; c < 4; c++)
            if (board[r][c] > tile)
                tile = board[r][c];

    int p = -1;
    for (int i = 0; i < count; i++)
        if (strcmp(arr[i].name, name) == 0)
            p = i;

    if (p == -1)
    {
        if (count < size)
            p = count++;
        else
        {
            p = count - 1; // list is full: the last one has the lowest score
            if (score <= arr[p].score)
                return;
        }
        arr[p] = info();
        strncpy(arr[p].name, name, 99);
    }
    leaderboard(arr, count, score, tile, p + 1); // only real players
}

Font pixelFont;

float textGap(int size)
{
    // raylib's default font needs a small gap between letters, the 8-bit font doesn't.
    if (pixelFont.texture.id == GetFontDefault().texture.id)
        return size / 10.0f;
    return 0;
}

void pixelText(const char *text, int x, int y, int size, Color color)
{
    DrawTextEx(pixelFont, text, {(float)x, (float)y}, (float)size, textGap(size), color);
}

void centerText(const char *text, int y, int size, Color color)
{
    float width = MeasureTextEx(pixelFont, text, (float)size, textGap(size)).x;
    pixelText(text, (int)((GetScreenWidth() - width) / 2), y, size, color);
}
// x moved from 485 to 555 because this window is 800 wide, not 660
const Rectangle menuButton = {555, 663, 115, 30};

void drawMenuButton()
{
    DrawRectangleRec(menuButton, BACK);
    DrawRectangleLinesEx(menuButton, 2, TITLE);
    float width = MeasureTextEx(pixelFont, "MENU", 16, textGap(16)).x;
    pixelText("MENU", (int)(menuButton.x + (menuButton.width - width) / 2), (int)menuButton.y + 7, 16, WHITE);
}

// Everything needed to go back one move
struct State
{
    int board[4][4];
    int score;
    int moves;
};
stack<State> undoStack;

struct Slide
{
    int fromR, fromC;
    int toR, toC;
    int value;
};

// 1 = won, 0 = still playing, -1 = lost
int checkstatus(int board[][4], int targetTile)
{
    for (int i = 0; i < 4; i++)
        for (int j = 0; j < 4; j++)
            if (board[i][j] == targetTile)
                return 1;
    for (int i = 0; i < 4; i++)
        for (int j = 0; j < 4; j++)
            if (board[i][j] == 0)
                return 0;
    for (int i = 0; i < 4; i++)
        for (int j = 0; j < 3; j++)
            if (board[i][j] == board[i][j + 1])
                return 0;
    for (int j = 0; j < 4; j++)
        for (int i = 0; i < 3; i++)
            if (board[i][j] == board[i + 1][j])
                return 0;
    return -1;
}

int planSlides(char m, int board[4][4], Slide slides[16])
{
    int count = 0;
    for (int line = 0; line < 4; line++)
    {
        int target = 0;
        int lastValue = 0;
        for (int i = 0; i < 4; i++)
        {
            int r = line, c = line;
            if (m == 'w')
                r = i;
            if (m == 's')
                r = 3 - i;
            if (m == 'a')
                c = i;
            if (m == 'd')
                c = 3 - i;
            int value = board[r][c];
            if (value == 0)
                continue;

            int spot;
            if (value == lastValue)
            {
                spot = target - 1;
                lastValue = 0;
            }
            else
            {
                spot = target;
                target++;
                lastValue = value;
            }

            int toR = r, toC = c;
            if (m == 'w')
                toR = spot;
            if (m == 's')
                toR = 3 - spot;
            if (m == 'a')
                toC = spot;
            if (m == 'd')
                toC = 3 - spot;
            slides[count] = {r, c, toR, toC, value};
            count++;
        }
    }
    return count;
}

void drawTile(float row, float col, int value)
{
    int x = 16 + col * (180 + 16);
    int y = 16 + row * (180 + 16) + 100;
    DrawRectangle(x, y, 180, 180, TileColor(value));
    if (value != 0)
    {
        const char *text = TextFormat("%d", value);
        int width = MeasureText(text, 50);
        Color ink = WHITE;
        if (value == 2 or value == 8 or value == 64 or value == 256 or value == 1024)
            ink = Color{8, 26, 53, 255};
        DrawText(text, x + (180 - width) / 2, y + 65, 50, ink);
    }
}

void mergeandslide(char m, int board[4][4], int &score, int &moves)
{
    //--------------------------foo2 w ta7t -------------------------------------
    bool change = false;
    if (m == 'w' || m == 'W')
    {
        for (int j = 0; j <= 3; j++)
        {
            for (int i = 0; i < 3; i++)
            {
                if (board[i][j] == 0)
                {
                    board[i][j] = board[i + 1][j];
                    board[i + 1][j] = 0;
                }
            }
            for (int i = 0; i < 3; i++)
            {
                if (board[i][j] == 0)
                {
                    board[i][j] = board[i + 1][j];
                    board[i + 1][j] = 0;
                    change = true;
                }
            }
            for (int i = 0; i < 3; i++)
            {
                if (board[i][j] == 0)
                {
                    board[i][j] = board[i + 1][j];
                    board[i + 1][j] = 0;
                    change = true;
                }
            }
            for (int i = 0; i <= 2; i++)
            {
                if (board[i][j] == board[i + 1][j])
                {
                    score += 2 * board[i + 1][j];
                    board[i][j] = 2 * board[i + 1][j];
                    board[i + 1][j] = 0;
                    change = true;
                }
            }
            for (int i = 0; i < 3; i++)
            {
                if (board[i][j] == 0)
                {
                    board[i][j] = board[i + 1][j];
                    board[i + 1][j] = 0;
                    change = true;
                }
            }
            for (int i = 0; i < 3; i++)
            {
                if (board[i][j] == 0)
                {
                    board[i][j] = board[i + 1][j];
                    board[i + 1][j] = 0;
                    change = true;
                }
            }
        }
    }
    else if (m == 's' || m == 'S')
    {
        for (int j = 0; j <= 3; j++)
        {
            for (int i = 1; i <= 3; i++)
            {
                if (board[i][j] == 0)
                {
                    board[i][j] = board[i - 1][j];
                    board[i - 1][j] = 0;
                    change = true;
                }
            }
            for (int i = 1; i <= 3; i++)
            {
                if (board[i][j] == 0)
                {
                    board[i][j] = board[i - 1][j];
                    board[i - 1][j] = 0;
                    change = true;
                }
            }
            for (int i = 1; i <= 3; i++)
            {
                if (board[i][j] == 0)
                {
                    board[i][j] = board[i - 1][j];
                    board[i - 1][j] = 0;
                    change = true;
                }
            }
            for (int i = 2; i >= 0; i--)
            {
                if (board[i][j] == board[i + 1][j])
                {
                    score += 2 * board[i][j];
                    board[i + 1][j] = 2 * board[i][j];
                    change = true;
                    board[i][j] = 0;
                }
            }
            for (int i = 1; i <= 3; i++)
            {
                if (board[i][j] == 0)
                {
                    board[i][j] = board[i - 1][j];
                    board[i - 1][j] = 0;
                    change = true;
                }
            }
            for (int i = 1; i <= 3; i++)
            {
                if (board[i][j] == 0)
                {
                    board[i][j] = board[i - 1][j];
                    board[i - 1][j] = 0;
                    change = true;
                }
            }
        }
    }
    else if (m == 'd' || m == 'D')
    {
        for (int i = 0; i <= 3; i++)
        {
            for (int j = 1; j <= 3; j++)
            {
                if (board[i][j] == 0)
                {
                    board[i][j] = board[i][j - 1];
                    board[i][j - 1] = 0;
                    change = true;
                }
            }
            for (int j = 1; j <= 3; j++)
            {
                if (board[i][j] == 0)
                {
                    board[i][j] = board[i][j - 1];
                    board[i][j - 1] = 0;
                    change = true;
                }
            }
            for (int j = 1; j <= 3; j++)
            {
                if (board[i][j] == 0)
                {
                    board[i][j] = board[i][j - 1];
                    board[i][j - 1] = 0;
                    change = true;
                }
            }
            for (int j = 2; j >= 0; j--)
            {
                if (board[i][j] == board[i][j + 1])
                {
                    score += 2 * board[i][j];
                    board[i][j + 1] = 2 * board[i][j];
                    board[i][j] = 0;
                    change = true;
                }
            }
            for (int j = 1; j <= 3; j++)
            {
                if (board[i][j] == 0)
                {
                    board[i][j] = board[i][j - 1];
                    board[i][j - 1] = 0;
                    change = true;
                }
            }
            for (int j = 1; j <= 3; j++)
            {
                if (board[i][j] == 0)
                {
                    board[i][j] = board[i][j - 1];
                    board[i][j - 1] = 0;
                    change = true;
                }
            }
        }
    }
    else if (m == 'a' || m == 'A')
    {
        for (int i = 0; i <= 3; i++)
        {
            for (int j = 0; j <= 2; j++)
            {
                if (board[i][j] == 0)
                {
                    board[i][j] = board[i][j + 1];
                    board[i][j + 1] = 0;
                    change = true;
                }
            }
            for (int j = 0; j <= 2; j++)
            {
                if (board[i][j] == 0)
                {
                    board[i][j] = board[i][j + 1];
                    board[i][j + 1] = 0;
                    change = true;
                }
            }
            for (int j = 0; j <= 2; j++)
            {
                if (board[i][j] == 0)
                {
                    board[i][j] = board[i][j + 1];
                    board[i][j + 1] = 0;
                    change = true;
                }
            }
            for (int j = 1; j <= 3; j++)
            {
                if (board[i][j] == board[i][j - 1])
                {
                    score += 2 * board[i][j];
                    board[i][j - 1] = 2 * board[i][j];
                    board[i][j] = 0;
                    change = true;
                }
            }
            for (int j = 0; j <= 2; j++)
            {
                if (board[i][j] == 0)
                {
                    board[i][j] = board[i][j + 1];
                    board[i][j + 1] = 0;
                    change = true;
                }
            }
            for (int j = 0; j <= 2; j++)
            {
                if (board[i][j] == 0)
                {
                    board[i][j] = board[i][j + 1];
                    board[i][j + 1] = 0;
                    change = true;
                }
            }
        }
    }
}

void drawLeaderboard(info arr[], int count, int size)
{
    int x = (GetScreenWidth() - 579) / 2; // centers the frame
    DrawRectangle(x, 37, 579, 662, FRAME);
    DrawRectangle(x + 17, 53, 546, 133, BACK);
    DrawRectangle(x + 17, 202, 546, 455, BACK);

    centerText("LEADER BOARD", 85, 40, TITLE);
    centerText("Merry Christmas!", 145, 16, WHITE);

    int left = x + 17;
    pixelText("#", left + 10, 220, 16, TITLE);
    pixelText("NAME", left + 58, 220, 16, TITLE);
    pixelText("SCORE", left + 230, 220, 16, TITLE);
    pixelText("MAXTILE", left + 324, 220, 16, TITLE);
    pixelText("GAMES", left + 460, 220, 16, TITLE);

    for (int i = 0; i < size; i++)
    {
        int y = 260 + i * 39;
        Color c = (i == 0) ? GOLD : WHITE;
        pixelText(TextFormat("%d", i + 1), left + 10, y, 16, c);
        if (i < count)
        {
            pixelText(string(arr[i].name).substr(0, 10).c_str(), left + 58, y, 16, c);
            pixelText(TextFormat("%d", arr[i].score), left + 230, y, 16, c);
            pixelText(TextFormat("%d", arr[i].maxTile), left + 324, y, 16, WHITE);
            pixelText(TextFormat("%d", arr[i].gamesPlayed), left + 460, y, 16, WHITE);
        }
        else
            pixelText("---", left + 58, y, 16, c);
    }
}

// Restores the previous state. Returns false if there is nothing to undo.
bool undoMove(int board[4][4], int &score, int &moves)
{
    if (undoStack.empty())
        return false;
    State s = undoStack.top();
    undoStack.pop();
    memcpy(board, s.board, sizeof(s.board));
    score = s.score;
    moves++;
    return true;
}

void addTile(int board[4][4])
{
    int r, c;
    do
    {
        r = GetRandomValue(0, 3);
        c = GetRandomValue(0, 3);
    } while (board[r][c] != 0);
    board[r][c] = (GetRandomValue(1, 10) == 1) ? 4 : 2;
}

int main()
{
    srand(time(0));
    Rectangle startButton = {200, 400, 400, 100};
    Rectangle rankingsButton = {200, 550, 400, 100};
    Rectangle quitButton = {200, 700, 400, 100};
    int currentmenu = 0; // 0 = start menu, 1 = name and level, 2 = rankings, 3 = game
    // Tree's positions
    int treeX = 10;
    int treeY = 670;
    InitWindow(800, 900, "2048"); // only ONE window for the whole program
    SetExitKey(KEY_NULL);         // Esc no longer closes the game
	InitAudioDevice();
	Music music = LoadMusicStream("music.mp3");
	SetMusicVolume(music, 0.4f); // 0.0 to 1.0
	PlayMusicStream(music);
    // Tree's colors :)
    Color treeGreen = {20, 105, 57, 255};
    Color snowWhite = {235, 245, 240, 255};
    Color trunkBrown = {125, 65, 58, 255};
    Color ornamentRed = {210, 45, 60, 255};
    Color ornamentBlue = {45, 160, 190, 255};
    Color ornamentGold = {245, 195, 60, 255};
    Color starGold = {255, 175, 40, 255};
    Color woodBrown = {101, 55, 40, 255};

    // Snowflakes, generated once
    const int snowCount = 50;
    int snowX[snowCount], snowY[snowCount], snowSpeed[snowCount], snowRadius[snowCount];
    for (int i = 0; i < snowCount; i++)
    {
        snowX[i] = rand() % 800;
        snowY[i] = rand() % 900;
        snowSpeed[i] = 1 + rand() % 2;
        snowRadius[i] = 2 + rand() % 3;
    }

    // Game state lives outside the loop so it survives between frames
    int targetTile = 8;
    int board[4][4] = {};
    int score = 0, moves = 0;
    Slide slides[16];
    int count = 0;
    float progress = 1.0f;

    SetTargetFPS(90);

    // Username
    Rectangle usernameBox = {100, 100, 600, 120};
    const int maxuserchars = 20;
    char username[maxuserchars + 1] = "";
    int usernamelength = 0;
    bool usernameactive = false;

    // Leaderboard
    const int size = 10;
    info player[size];
    int playerCount = loadBoard(player, size);
    pixelFont = LoadFontEx("PressStart2P-Regular.ttf", 40, 0, 0);
    if (pixelFont.texture.id == 0)
        pixelFont = GetFontDefault();
    SetTextureFilter(pixelFont.texture, TEXTURE_FILTER_POINT);
    while (!WindowShouldClose())
    {
		UpdateMusicStream(music);
		static bool muted = false;
		if (currentmenu != 1 && IsKeyPressed(KEY_P))
		{
			muted = !muted;
			SetMusicVolume(music, muted ? 0.0f : 0.4f);
		}
        Vector2 mouse = GetMousePosition();
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
        {
            if (currentmenu == 0)
            {
                if (CheckCollisionPointRec(mouse, startButton))
                    currentmenu = 1;
                else if (CheckCollisionPointRec(mouse, rankingsButton))
                    currentmenu = 2;
                else if (CheckCollisionPointRec(mouse, quitButton))
                    break;
            }
            else if (currentmenu == 1)
            {
                usernameactive = CheckCollisionPointRec(mouse, usernameBox);

                int chosen = 0; // the target of the difficulty that was clicked
                if (CheckCollisionPointRec(mouse, startButton))
                    chosen = 512;
                if (CheckCollisionPointRec(mouse, rankingsButton))
                    chosen = 1024;
                if (CheckCollisionPointRec(mouse, quitButton))
                    chosen = 2048;

                if (chosen != 0)
                {
                    // fresh game
                    targetTile = chosen;
                    memset(board, 0, sizeof(board));
                    score = 0;
                    moves = 0;
                    count = 0;
                    progress = 1.0f;
                    undoStack = stack<State>();
                    addTile(board);
                    addTile(board);
                    currentmenu = 3;
                }
            }
            else if (currentmenu == 2 && CheckCollisionPointRec(mouse, menuButton))
                currentmenu = 0;
        }
        // ---------- UPDATE ----------
        if (currentmenu == 1 && IsKeyPressed(KEY_ESCAPE))
            currentmenu = 0; // back to the start menu

        if (currentmenu == 0 || currentmenu == 2)
        {
            for (int i = 0; i < snowCount; i++)
            {
                snowY[i] += snowSpeed[i];
                if (snowY[i] > 900)
                {
                    snowY[i] = 0;
                    snowX[i] = rand() % 800;
                }
            }
        }
        else if (currentmenu == 1 && usernameactive)
        {
            int key = GetCharPressed();
            while (key > 0)
            {
                if (key >= 32 && key <= 126 && usernamelength < maxuserchars)
                {
                    username[usernamelength] = (char)key;
                    usernamelength++;
                    username[usernamelength] = '\0';
                }
                key = GetCharPressed();
            }
            if (IsKeyPressed(KEY_BACKSPACE) && usernamelength > 0)
            {
                usernamelength--;
                username[usernamelength] = '\0';
            }
            if (IsKeyPressed(KEY_ENTER))
                usernameactive = false;
        }
        else if (currentmenu == 3)
        {
            char m = 0;
            if (IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W))
                m = 'w';
            if (IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S))
                m = 's';
            if (IsKeyPressed(KEY_LEFT) || IsKeyPressed(KEY_A))
                m = 'a';
            if (IsKeyPressed(KEY_RIGHT) || IsKeyPressed(KEY_D))
                m = 'd';

            int stat = checkstatus(board, targetTile);
            if (stat != 0)
                m = 0; // no moving after win or loss
            if (stat == 1 && IsKeyPressed(KEY_N))
                targetTile *= 2; // next level
            if (stat != 0 && (IsKeyPressed(KEY_L) || IsKeyPressed(KEY_M)))
            {
                recordGame(player, playerCount, size, username, score, board); // game finished
                currentmenu = IsKeyPressed(KEY_L) ? 2 : 0;
                m = 0;
            }

            if (IsKeyPressed(KEY_U))
            {
                if (undoMove(board, score, moves))
                    progress = 1.0f;
            }
            else if (m != 0)
            {
                State before;
                memcpy(before.board, board, sizeof(before.board));
                before.score = score;
                before.moves = moves;

                Slide planned[16];
                int n = planSlides(m, board, planned); // note old positions
                mergeandslide(m, board, score, moves); // then really move

                if (memcmp(before.board, board, sizeof(before.board)) != 0)
                {
                    undoStack.push(before);
                    addTile(board);
                    moves++;
                    for (int k = 0; k < n; k++)
                        slides[k] = planned[k];
                    count = n;
                    progress = 0.0f; // start the animation
                }
                else
                    score = before.score; // nothing moved
            }
            progress += GetFrameTime() / 0.12f;
            if (progress > 1.0f)
                progress = 1.0f;
        }
        else if (currentmenu == 2)
        {
            if (IsKeyPressed(KEY_M))
                currentmenu = 0;
        }

        // ---------- DRAW ----------
        BeginDrawing();
        ClearBackground(darkBlue);
        if (currentmenu == 0)
        {
            for (int i = 0; i < snowCount; i++)
                DrawCircle(snowX[i], snowY[i], snowRadius[i], snowWhite);
            // TOP LAYER
            DrawRectangle(treeX + 96, treeY + 24, 28, 12, treeGreen);
            DrawRectangle(treeX + 84, treeY + 36, 52, 12, treeGreen);
            DrawRectangle(treeX + 72, treeY + 48, 76, 12, treeGreen);
            DrawRectangle(treeX + 60, treeY + 60, 100, 12, treeGreen);
            DrawRectangle(treeX + 48, treeY + 72, 124, 12, treeGreen);
            DrawRectangle(treeX + 40, treeY + 84, 140, 12, treeGreen);
            // MIDDLE LAYER
            DrawRectangle(treeX + 55, treeY + 100, 110, 12, treeGreen);
            DrawRectangle(treeX + 43, treeY + 112, 134, 12, treeGreen);
            DrawRectangle(treeX + 30, treeY + 124, 160, 12, treeGreen);
            DrawRectangle(treeX + 18, treeY + 136, 184, 12, treeGreen);
            // BOTTOM LAYER
            DrawRectangle(treeX + 43, treeY + 153, 134, 12, treeGreen);
            DrawRectangle(treeX + 28, treeY + 165, 164, 12, treeGreen);
            DrawRectangle(treeX + 12, treeY + 177, 196, 12, treeGreen);
            DrawRectangle(treeX, treeY + 189, 220, 12, treeGreen);
            // SNOW ON THE BRANCHES
            DrawRectangle(treeX + 91, treeY + 34, 20, 4, snowWhite);
            DrawRectangle(treeX + 73, treeY + 57, 18, 4, snowWhite);
            DrawRectangle(treeX + 126, treeY + 57, 18, 4, snowWhite);
            DrawRectangle(treeX + 49, treeY + 80, 20, 4, snowWhite);
            DrawRectangle(treeX + 150, treeY + 80, 20, 4, snowWhite);
            DrawRectangle(treeX + 40, treeY + 92, 26, 4, snowWhite);
            DrawRectangle(treeX + 154, treeY + 92, 26, 4, snowWhite);
            DrawRectangle(treeX + 32, treeY + 120, 28, 4, snowWhite);
            DrawRectangle(treeX + 160, treeY + 120, 28, 4, snowWhite);
            DrawRectangle(treeX + 18, treeY + 144, 30, 4, snowWhite);
            DrawRectangle(treeX + 172, treeY + 144, 30, 4, snowWhite);
            DrawRectangle(treeX + 30, treeY + 168, 28, 4, snowWhite);
            DrawRectangle(treeX + 162, treeY + 168, 28, 4, snowWhite);
            DrawRectangle(treeX + 2, treeY + 190, 30, 4, snowWhite);
            DrawRectangle(treeX + 188, treeY + 190, 30, 4, snowWhite);
            // STAR
            DrawRectangle(treeX + 106, treeY + 0, 8, 24, starGold);
            DrawRectangle(treeX + 98, treeY + 8, 24, 8, starGold);
            DrawRectangle(treeX + 106, treeY + 8, 8, 8, christmasGold);
            // ORNAMENTS
            DrawRectangle(treeX + 106, treeY + 64, 8, 8, ornamentRed);
            DrawRectangle(treeX + 74, treeY + 90, 8, 8, ornamentGold);
            DrawRectangle(treeX + 137, treeY + 105, 8, 8, ornamentBlue);
            DrawRectangle(treeX + 102, treeY + 128, 8, 8, ornamentRed);
            DrawRectangle(treeX + 51, treeY + 154, 8, 8, ornamentBlue);
            DrawRectangle(treeX + 158, treeY + 174, 8, 8, ornamentRed);
            DrawRectangle(treeX + 120, treeY + 180, 8, 8, ornamentGold);
            // TRUNK
            DrawRectangle(treeX + 88, treeY + 201, 44, 33, trunkBrown);
            DrawRectangle(treeX + 99, treeY + 207, 9, 27, woodBrown);
            // TITLE (centered so it can't run off screen)
            DrawText("welcome to team", (800 - MeasureText("welcome to team", 80)) / 2, 100, 80, WHITE);
            DrawText("2's 2048", (800 - MeasureText("2's 2048", 80)) / 2, 200, 80, WHITE);
            DrawText("Merry Christmas!", 260, 830, 40, WHITE);
            // BUTTONS
            DrawRectangleRounded(startButton, 0.3f, 16, burgundy);
            DrawRectangleRoundedLinesEx(startButton, 0.3f, 16, 4, christmasGold);
            DrawText("Start game", 290, 430, 40, WHITE);
            DrawRectangleRounded(rankingsButton, 0.3f, 16, burgundy);
            DrawRectangleRoundedLinesEx(rankingsButton, 0.3f, 16, 4, christmasGold);
            DrawText("Rankings", 310, 580, 40, WHITE);
            DrawRectangleRounded(quitButton, 0.3f, 16, burgundy);
            DrawRectangleRoundedLinesEx(quitButton, 0.3f, 16, 4, christmasGold);
            DrawText("Quit :(", 330, 730, 40, WHITE);
        }
        else if (currentmenu == 3)
        {
            DrawText(TextFormat("Moves: %d", moves), 30, 35, 30, WHITE);
            DrawText(TextFormat("Target: %d", targetTile), 300, 35, 30, WHITE);
            DrawText(TextFormat("Score: %d", score), 580, 35, 30, WHITE);

            for (int r = 0; r < 4; r++)
                for (int c = 0; c < 4; c++)
                    drawTile(r, c, progress < 1.0f ? 0 : board[r][c]);

            if (progress < 1.0f)
            {
                for (int k = 0; k < count; k++)
                {
                    Slide t = slides[k];
                    float row = t.fromR + (t.toR - t.fromR) * progress;
                    float col = t.fromC + (t.toC - t.fromC) * progress;
                    drawTile(row, col, t.value);
                }
            }

            int stat = checkstatus(board, targetTile);
            if (stat != 0)
            {
                const char *msg = (stat == 1) ? "YOU WON" : "YOU LOST";
                const char *help =
                    (stat == 1) ? "N: next level   M: menu   L: leaderboard" : "M: menu    L: leaderboard";
                Color ink = (stat == 1) ? Color{80, 200, 120, 255} : Color{200, 50, 55, 255};
                DrawRectangle(0, 0, 800, 900, Color{14, 22, 20, 200});
                DrawText(msg, (800 - MeasureText(msg, 60)) / 2, 420, 60, ink);
                DrawText(help, (800 - MeasureText(help, 30)) / 2, 510, 30, WHITE);
            }
        }
        else if (currentmenu == 1)
        {
            DrawText("wareeny nafsak", 100, 270, 80, WHITE);

            DrawRectangleRounded(usernameBox, 0.3f, 16, burgundy);
            DrawText("USERNAME:", 120, 115, 24, christmasGold);
            DrawRectangleRoundedLinesEx(usernameBox, 0.3f, 16, 4, usernameactive ? ornamentGold : snowWhite);
            DrawText(username, 140, 170, 38, christmasGold);

            DrawRectangleRounded(startButton, 0.3f, 16, burgundy);
            DrawRectangleRoundedLinesEx(startButton, 0.3f, 16, 4, christmasGold);
            DrawText("Easy...(da3eef)", 270, 430, 40, WHITE);
            DrawRectangleRounded(rankingsButton, 0.3f, 16, burgundy);
            DrawRectangleRoundedLinesEx(rankingsButton, 0.3f, 16, 4, christmasGold);
            DrawText("Medium...(meh)", 280, 580, 40, WHITE);

            DrawRectangleRounded(quitButton, 0.3f, 16, burgundy);
            DrawRectangleRoundedLinesEx(quitButton, 0.3f, 16, 4, christmasGold);
            DrawText("Hard...(ostoora)", 250, 730, 40, WHITE);
        }
        else if (currentmenu == 2)
        {
            drawLeaderboard(player, playerCount, size);
            for (int i = 0; i < snowCount; i++)
                DrawCircle(snowX[i], snowY[i], snowRadius[i], WHITE);
            drawMenuButton();
        }
        EndDrawing();
    } // game loop ends

    // save a game that was still open when the window closed
    if (currentmenu == 3 && moves > 0)
        recordGame(player, playerCount, size, username, score, board);

    UnloadFont(pixelFont);
	UnloadMusicStream(music);
	CloseAudioDevice();
    CloseWindow();
    return 0;
}