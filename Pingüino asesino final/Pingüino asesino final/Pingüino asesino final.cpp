#include <iostream>
#include <clocale>
#include <windows.h>
#include <vector>
#include <string>
#include <unordered_set>
#include <conio.h>
#include <cstdlib>
#include <time.h>
#include <algorithm>

using namespace std;

const int WINDOW_WIDTH = 120;
const int WINDOW_HEIGHT = 30;
const int WIDTH = WINDOW_WIDTH;
const int HEIGHT = WINDOW_HEIGHT - 1;
const int CLOUD_ROWS = 3;
const int PLAY_TOP = CLOUD_ROWS + 1;
const int PLAY_BOTTOM = HEIGHT - 1;


const int SURFACE_LEFT = 1;
const int SURFACE_WIDTH = 12;
const int OCEAN_LEFT = SURFACE_LEFT + SURFACE_WIDTH;
const int OCEAN_RIGHT = WINDOW_WIDTH - 2;


int shotsFired = 0;
int hitsTotal = 0;
int shipsDestroyed = 0;
int hitsForShark = 0;


const int baseShips[3][3] = {
    {1,2,3},
    {2,3,4},
    {3,4,5}
};
struct Difficulty { int shipFireRate; };
Difficulty levels[3] = { {30},{20},{10} };


struct Attack { int x, y, damage; char symbol; };
struct Ship { int x, y, hp, cooldown; };
struct Cloud { int x, y; };


vector<string> pengAscii = {
    " (\\_/)",
    " (â€¢_â€¢)",
    "/   >"
};
vector<string> shipAscii = {
    "    |   |    ",
    "   )_)  )_)  ",
    "  )___))___) ",
    " )____)____) ",
    " _____|____/ ",
    "\\          /",
    "~~~~~~~~~~~~"
};


unordered_set<char> shipChars, pengChars;
void initCharSets() {
    for (auto& r : shipAscii)
        for (char c : r) if (c != ' ') shipChars.insert(c);
    for (auto& r : pengAscii)
        for (char c : r) if (c != ' ') pengChars.insert(c);
}


void initConsole() {
    HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);
    CONSOLE_CURSOR_INFO ci{ 1,FALSE };
    SetConsoleCursorInfo(h, &ci);
    COORD buf{ (SHORT)WINDOW_WIDTH,(SHORT)WINDOW_HEIGHT };
    SetConsoleScreenBufferSize(h, buf);
    SMALL_RECT win{ 0,0,(SHORT)(WINDOW_WIDTH - 1),(SHORT)(WINDOW_HEIGHT - 1) };
    SetConsoleWindowInfo(h, TRUE, &win);
}
void resetCursor() {
    COORD o{ 0,1 };
    SetConsoleCursorPosition(GetStdHandle(STD_OUTPUT_HANDLE), o);
}


void renderBuffer(char buf[HEIGHT][WIDTH]) {
    HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);
    resetCursor();
    for (int y = 0; y < HEIGHT; y++) {
        for (int x = 0; x < WIDTH; x++) {
            char ch = buf[y][x];
            WORD attr = 0;

            if (y >= PLAY_TOP && y <= PLAY_BOTTOM && x >= OCEAN_LEFT && x <= OCEAN_RIGHT)
                attr |= BACKGROUND_BLUE | BACKGROUND_GREEN;

            if (y >= PLAY_TOP && y <= PLAY_BOTTOM && x >= SURFACE_LEFT && x < SURFACE_LEFT + SURFACE_WIDTH)
                attr |= BACKGROUND_RED | BACKGROUND_GREEN | BACKGROUND_BLUE | BACKGROUND_INTENSITY;

            if (ch == '.o.')
                attr |= FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE;
            else if (ch == '-' || ch == '*')
                attr |= FOREGROUND_RED | FOREGROUND_INTENSITY;
            else if (shipChars.count(ch))
                ;
            else if (pengChars.count(ch))
                attr |= FOREGROUND_RED | FOREGROUND_BLUE | FOREGROUND_INTENSITY;
            else
                attr |= FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE;
            SetConsoleTextAttribute(h, attr);
            WriteConsoleA(h, &ch, 1, nullptr, nullptr);
        }
        cout << "\n";
    }
    SetConsoleTextAttribute(h, FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE);
}


void drawHUD(int life, int level, int timeLeft) {
    HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);
    SetConsoleTextAttribute(h, FOREGROUND_GREEN | FOREGROUND_BLUE);
    COORD p{ 0,0 };
    SetConsoleCursorPosition(h, p);
    cout << "â†‘/â†“ :Mover  ESP:Disparar  ESC:Pausa"
        << "   Vida:" << life
        << "   Nivel:" << (level + 1);

    cout << "  Tiempo:";

    if (timeLeft <= 5)
        SetConsoleTextAttribute(h, FOREGROUND_RED | FOREGROUND_INTENSITY);
    else if (timeLeft <= 10)
        SetConsoleTextAttribute(h, FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_INTENSITY);
    else
        SetConsoleTextAttribute(h, FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE);

    cout << " " << timeLeft << "s";

    SetConsoleTextAttribute(h, FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE);
    cout << string(max(0, WINDOW_WIDTH - 60), ' ');
    SetConsoleTextAttribute(h, FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE);
}


void drawScene(int pengY, const vector<Ship>& ships, const vector<Attack>& atks, bool paused) {
    static char scr[HEIGHT][WIDTH];

    for (int y = 0; y < HEIGHT; y++)
        for (int x = 0; x < WIDTH; x++)
            scr[y][x] = (x == 0 || x == WIDTH - 1 ? '#' : ' ');

    for (int y = PLAY_TOP; y <= PLAY_BOTTOM; y++)
        for (int x = SURFACE_LEFT; x < SURFACE_LEFT + SURFACE_WIDTH; x++)
            scr[y][x] = '|';

    static vector<Cloud> clouds;
    static int cloudTick = 0;
    if (clouds.empty()) {
        srand((unsigned)time(nullptr));
        for (int i = 0; i < 5; i++)
            clouds.push_back({ rand() % (OCEAN_RIGHT - OCEAN_LEFT + 1) + OCEAN_LEFT,
                               PLAY_TOP + rand() % (PLAY_BOTTOM - PLAY_TOP + 1) });
    }
    if (++cloudTick >= 10) {
        for (auto& c : clouds)
            if (++c.x > OCEAN_RIGHT) c.x = OCEAN_LEFT;
        cloudTick = 0;
    }
    for (auto& c : clouds)
        scr[c.y][c.x] = 'o';

    int sh = shipAscii.size(), sw = shipAscii[0].size();
    for (auto& b : ships) {
        int top = b.y - sh / 2, left = b.x - sw / 2;
        int filled = b.hp * 5 / 20;

        for (int i = 0; i < 5; i++) {
            int px = b.x - 2 + i;
            if (px >= OCEAN_LEFT && px <= OCEAN_RIGHT && top - 1 >= 0)
                scr[top - 1][px] = (i < filled ? '=' : ' ');
        }

        for (int ry = 0; ry < sh; ry++) {
            for (int rx = 0; rx < sw; rx++) {
                char c = shipAscii[ry][rx];
                if (c != ' ') {
                    int yy = top + ry, xx = left + rx;
                    if (yy >= PLAY_TOP && yy <= PLAY_BOTTOM && xx >= OCEAN_LEFT && xx <= OCEAN_RIGHT)
                        scr[yy][xx] = c;
                }
            }
        }
    }

    int ph = pengAscii.size(), pw = pengAscii[0].size();
    int ptop = pengY - ph / 2, pleft = SURFACE_LEFT;
    for (int ry = 0; ry < ph; ry++)
        for (int rx = 0; rx < pw; rx++) {
            char c = pengAscii[ry][rx];
            if (c != ' ') {
                int yy = ptop + ry, xx = pleft + rx;
                scr[yy][xx] = c;
            }
        }

    for (auto& a : atks)
        if (a.x >= OCEAN_LEFT && a.x <= OCEAN_RIGHT && a.y >= PLAY_TOP && a.y <= PLAY_BOTTOM)
            scr[a.y][a.x] = a.symbol;

    renderBuffer(scr);
    if (paused) {
        HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);
        COORD p2{ (SHORT)(WIDTH / 2 - 12),(SHORT)(HEIGHT / 2 + 1) };
        SetConsoleCursorPosition(h, p2);
        SetConsoleTextAttribute(h, FOREGROUND_RED | FOREGROUND_GREEN);
        cout << "<<< PAUSA (ESC para continuar) >>>";
        SetConsoleTextAttribute(h, FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE);
    }
}


int navigableMainMenu() {

    vector<string> fullLogo = {
        "     ::::::::: ::::::::: ::::    :::  :::::::  :::    ::: ::::::::: ::::    :::  ::::::          :::       ::::::::    :::::::::: :::::::: ::::::::::: ::::    :::  :::::::: ",
        "    :+:    :+:   :+:    :+:+:   :+: :+:    +: :+:    :+:    :+:    :+:+:   :+: :+:    :        :+: :+:    :+:         :+: :+:   :+:    :+:    :+:     :+:+:   :+: :+:    :+: ",
        "   +:+    +:+   +:+    :+:+:+  +:+ +:+       +:+    +:+    +:+    :+:+:+  +:+ +:+    +:       +:+   +:+  +:+         +:+       +:+           +:+     :+:+:+  +:+ +:+    +:+  ",
        "  +#++:++#+    +#+    +#+ +:+ +#+ :#:       +#+    +:+    +#+    +#+ +:+ +#+ +#+    +:       +#++:++#++: +#++:++#++ +#++:++#  +#++:++#++    +#+     +#+ +:+ +#+ +#+    +:+   ",
        " +#+          +#+    +#+  +#+#+# +#+   #+# +#+    +#+    +#+    +#+  +#+#+# +#+    +#+      +#+     +#+        +#+ +#+              +#+    +#+     +#+  +#+#+# +#+    +#+    ",
        "#+#          #+#    #+#   #+#+# #+#   #+# #+#    #+#    #+#    #+#   #+#+# #+#    #+#      #+#     #+# #+#    #+# #+#       #+#    #+#    #+#     #+#   #+#+# #+#    #+#     ",
        "##      ########## ###    ####  #######   ########  ######### ###    ####  ########       ###     ###  ########  ########## ######## ########### ###    ####  ########        "
    };


    int mid = fullLogo[0].size() / 2;
    vector<string> logo1, logo2;
    for (auto& L : fullLogo) {
        logo1.push_back(L.substr(0, mid));
        logo2.push_back(L.substr(mid));
    }

    vector<string> opts = { "Jugar", "Creditos", "Salir", "Controles" };
    int sel = 0;
    HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);

    while (true) {
        system("cls");
        cout << "\n";


        SetConsoleTextAttribute(h, FOREGROUND_RED | FOREGROUND_INTENSITY);
        for (auto& L : logo1) {
            int indent = max(0, (WINDOW_WIDTH - (int)L.size()) / 2);
            cout << string(indent, ' ') << L << "\n";
        }
        cout << "\n";


        for (auto& L : logo2) {
            int indent = max(0, (WINDOW_WIDTH - (int)L.size()) / 2);
            cout << string(indent, ' ') << L << "\n";
        }
        cout << "\n";


        for (int i = 0; i < opts.size(); i++) {
            int indent = max(0, (WINDOW_WIDTH - (int)opts[i].size() - 2) / 2);
            cout << string(indent, ' ');
            if (i == sel) {
                SetConsoleTextAttribute(h, FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_INTENSITY);
                cout << "> " << opts[i] << "\n";
            }
            else {
                SetConsoleTextAttribute(h, FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE);
                cout << "  " << opts[i] << "\n";
            }
        }


        SetConsoleTextAttribute(h, FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE);


        int c = _getch();
        if (c == 224) {
            c = _getch();
            if (c == 72) sel = (sel + opts.size() - 1) % opts.size();
            if (c == 80) sel = (sel + 1) % opts.size();
        }
        else if (c == 13) {
            return sel;
        }
    }
}





int navigableMenu(const vector<string>& opts, const string& title) {
    int sel = 0;
    HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);
    while (true) {
        system("cls");
        cout << title << "\n\n";
        for (int i = 0; i < opts.size(); i++) {
            int indent = max(0, (WINDOW_WIDTH - opts[i].size() - 2) / 2);
            cout << string(indent, ' ');
            if (i == sel) {
                SetConsoleTextAttribute(h, FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_INTENSITY);
                cout << "> " << opts[i] << "\n";
            }
            else {
                SetConsoleTextAttribute(h, FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE);
                cout << "  " << opts[i] << "\n";
            }
        }
        SetConsoleTextAttribute(h, FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE);
        int c = _getch();
        if (c == 224) {
            c = _getch();
            if (c == 72) sel = (sel + opts.size() - 1) % opts.size();
            if (c == 80) sel = (sel + 1) % opts.size();
        }
        else if (c == 13) return sel;
    }
}


void loadingAnimation() {
    HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);
    const int barW = 40;

    vector<vector<string>> frames = {
        {
            "    (\\_/)",
            "       (â€¢_â€¢)--->",
            "   /   >"
        },
        {
            "    (\\_/)",
            "       (â€¢_â€¢)   >",
            "  /   >"
        }
    };

    for (int pct = 0; pct <= 100; pct += 5) {
        system("cls");

        int f = (pct / 5) % 2;
        auto& ping = frames[f];


        int topOff = (WINDOW_HEIGHT - (int)ping.size() - 2) / 2;
        for (int i = 0; i < topOff; i++) cout << "\n";


        SetConsoleTextAttribute(h, FOREGROUND_RED | FOREGROUND_INTENSITY);
        for (auto& line : ping) {
            int indent = (WINDOW_WIDTH - (int)line.size()) / 2;
            cout << string(max(0, indent), ' ') << line << "\n";
        }
        cout << "\n";


        int filled = barW * pct / 100;
        int indent = (WINDOW_WIDTH - (barW + 7)) / 2;
        cout << string(max(0, indent), ' ') << "[";

        SetConsoleTextAttribute(h, FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_INTENSITY);
        cout << string(filled, '#');

        SetConsoleTextAttribute(h, FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE);
        cout << string(barW - filled, '-');
        cout << "] ";

        SetConsoleTextAttribute(h, FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_INTENSITY);
        cout << pct << "%\n";


        SetConsoleTextAttribute(h, FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE);

        Sleep(120);
    }
    system("cls");
}



bool playLevel(int diff, int lvl) {
    int baseHp = 20 + diff * 15 + lvl * 5;
    int rate = levels[diff].shipFireRate * 2;
    int life = 5;
    int pengY = (PLAY_TOP + PLAY_BOTTOM) / 2;
    bool paused = false;
    int hitsForShark = 0;
    vector<Ship> ships;
    vector<Attack> atks;


    for (int i = 0; i < baseShips[diff][lvl]; i++) {
        int y = PLAY_TOP + rand() % (PLAY_BOTTOM - PLAY_TOP + 1);
        ships.push_back({ OCEAN_RIGHT - 5, y, baseHp, rate });
    }

    const int maxTime = 30;
    int startTime = (int)time(nullptr);

    while (true) {

        if (_kbhit()) {
            int c = _getch();
            if (c == 224) {
                c = _getch();
                if (c == 72 && pengY > PLAY_TOP)      pengY--;
                if (c == 80 && pengY < PLAY_BOTTOM)   pengY++;
            }
            else if (c == 32 && !paused) {
                atks.push_back({ SURFACE_LEFT + SURFACE_WIDTH, pengY, 1, '-' });
                shotsFired++;
            }
            else if (c == 27) {
                paused = !paused;
            }
        }


        if (!paused) {

            for (auto& b : ships) {
                b.y = max(PLAY_TOP, min(PLAY_BOTTOM, b.y + (rand() % 3 - 1)));
                if (--b.cooldown <= 0) {
                    atks.push_back({ b.x - 1, b.y, 1, '*' });
                    b.cooldown = rate;
                }
            }

            vector<Attack> nextA;
            int sh = shipAscii.size(), sw = shipAscii[0].size();
            for (auto& a : atks) {
                a.x += (a.symbol == '-' ? +2 : -2);
                bool removed = false;

                if (a.symbol == '-') {

                    for (auto& b : ships) {
                        int top = b.y - sh / 2, left = b.x - sw / 2;
                        int ry = a.y - top, rx = a.x - left;
                        if (ry >= 0 && ry < sh && rx >= 0 && rx < sw && shipAscii[ry][rx] != ' ') {
                            b.hp--; hitsTotal++; hitsForShark++;
                            removed = true;
                            if (b.hp <= 0) shipsDestroyed++;
                            break;
                        }
                    }
                }
                else {

                    if (a.x <= SURFACE_LEFT + SURFACE_WIDTH && a.y == pengY) {
                        life--; removed = true;
                    }
                }

                if (!removed && a.x >= OCEAN_LEFT && a.x <= OCEAN_RIGHT)
                    nextA.push_back(a);
            }
            atks.swap(nextA);


            if (hitsForShark >= 5) {
                vector<int> vivos;
                for (int i = 0; i < ships.size(); i++)
                    if (ships[i].hp > 0) vivos.push_back(i);
                if (!vivos.empty()) {
                    int idx = vivos[rand() % vivos.size()];
                    ships[idx].hp -= 5;
                    if (ships[idx].hp <= 0) shipsDestroyed++;
                }
                hitsForShark = 0;
            }

            vector<Ship> nextS;
            for (auto& b : ships) if (b.hp > 0) nextS.push_back(b);
            ships.swap(nextS);
        }


        int now = (int)time(nullptr);
        int timeLeft = maxTime - (now - startTime);


        drawHUD(life, lvl, timeLeft);
        drawScene(pengY, ships, atks, paused);


        if (timeLeft <= 0) {

            HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);
            string msg = "<<<  GAME OVER  >>>";
            int indent = (WINDOW_WIDTH - (int)msg.size()) / 2;
            COORD p{ (SHORT)indent, (SHORT)(HEIGHT / 2) };
            SetConsoleCursorPosition(h, p);
            SetConsoleTextAttribute(h, FOREGROUND_RED | FOREGROUND_INTENSITY);
            cout << msg;
            SetConsoleTextAttribute(h, FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE);
            Sleep(2000);
            return false;
        }
        if (ships.empty()) return true;
        if (life <= 0)     return false;

        Sleep(60);
    }
}


void showStats() {
    cout << "\n=== ESTADÃSTICAS ===\n"
        << "Barcos derrotados: " << shipsDestroyed << "\n"
        << "Disparos realizados: " << shotsFired << "\n"
        << "PrecisiÃ³n: " << (shotsFired ? hitsTotal * 100.0f / shotsFired : 0) << "%\n\n"
        << "1) Volver al menÃº    2) Salir\n";
    while (true) {
        int c = _getch();
        if (c == '1') return;
        if (c == '2') exit(0);
    }
}
void showControls() {
    system("cls");
    cout << "CONTROLES:\n â†‘/â†“:Mover  ESP:Disparar  ESC:Pausa\n\nPresiona una tecla...";
    _getch();
}
void showCredits() {
    system("cls");
    cout << "CRÉDITOS:\nUPC - Percy Serrano & Marco Flores\n\nPresiona una tecla...";
    _getch();
}


int main() {
    setlocale(LC_ALL, "es_ES.UTF-8");
    SetConsoleOutputCP(65001); // Salida UTF-8
    SetConsoleCP(65001);       // Entrada UTF-8
    initCharSets();
    initConsole();

    while (true) {
        int sel = navigableMainMenu();
        if (sel == 0) {
            vector<string> diffs = { "FÃ¡cil","Normal","DifÃ­cil" };
            int d = navigableMenu(diffs, "Selecciona dificultad:");
            loadingAnimation();
            bool allWin = true;
            for (int lvl = 0; lvl < 3; lvl++) {
                bool win = playLevel(d, lvl);
                if (win) {
                    system("cls");
                    cout << "Ganaste nivel " << (lvl + 1) << "!\n";
                    Sleep(800);
                }
                else {
                    system("cls");
                    cout << "Perdiste nivel " << (lvl + 1) << "...\n";
                    showStats();
                    allWin = false;
                    break;
                }
            }
            if (allWin) {
                showStats();
                showCredits();
                cout << "\nÂ¡GRACIAS POR JUGAR!\n\n1) Volver al menÃº    2) Salir\n";
                while (_getch() != '1');
            }
        }
        else if (sel == 1) showCredits();
        else if (sel == 2) break;
        else if (sel == 3) showControls();
    }
    return 0;
}