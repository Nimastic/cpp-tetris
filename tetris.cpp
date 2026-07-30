#include <iostream>
#define UNICODE
#include <windows.h>
#include <thread>
#include <chrono>
#include <vector>

using namespace std;

wstring tetromino[7];
// what is wstring
// 2 byte string type that accepts more characters

//playing field
int nFieldWidth = 12;
int nFieldHeight = 18;
unsigned char *pField = nullptr;

int nScreenWidth = 80;
int nScreenHeight = 30;


    // Template
    /*
    tetromino[N].append(L"0 1 2 3");
    tetromino[N].append(L"4 5 6 7");
    tetromino[N].append(L"8 9 10 11");
    tetromino[N].append(L"12 13 14 15");

    no rotation: i = y * 4 + x;
    90 r rotation: i = 12 + y - x * 4;
    180 r rotation: i = 15 - x - 4y;
    270 r rotation: i = 3 + 4x - y;

    */

// Returns the index into a tetromino's 4x4 grid string
// given cell (x, y) and rotation r (0=0°, 1=90°, 2=180°, 3=270°)
int Rotate(int x, int y, int r) {
    switch (r % 4) {
        case 0: return y * 4 + x;          // no rotation
        case 1: return 12 + y - (x * 4);   // 90° clockwise
        case 2: return 15 - x - (4 * y);   // 180°
        case 3: return 3 + (4 * x) - y;    // 270° clockwise
    }
    return 0; // unreachable, keeps compiler happy
}

bool DoesPieceFit(int nTetromino, int nRotation, int nPosX, int nPosY) {
    for (int px = 0; px < 4; px++)
        for (int py = 0; py < 4; py++) {

            // Get index into piece
            int pi = Rotate(px, py, nRotation);

            // Get index into field
            int fi = (nPosY + py) * nFieldWidth + (nPosX + px);

            if (nPosX + px >= 0 && nPosX + px < nFieldWidth) {
                if (nPosY + py >= 0 && nPosY + py < nFieldHeight) {
                    if (tetromino[nTetromino][pi] == L'X' && pField[fi] != 0)
                    return false;
                }
            }

    }




    return true;

}

int main() {

    // I-piece (cyan)
    // 32 bytes of contiguous memory
    tetromino[0].append(L"..X.");
    tetromino[0].append(L"..X.");
    tetromino[0].append(L"..X.");
    tetromino[0].append(L"..X.");

    // O-piece (yellow)
    tetromino[1].append(L"....");
    tetromino[1].append(L".XX.");
    tetromino[1].append(L".XX.");
    tetromino[1].append(L"....");

    // T-piece (purple)
    tetromino[2].append(L"....");
    tetromino[2].append(L".XXX");
    tetromino[2].append(L"..X.");
    tetromino[2].append(L"....");

    // S-piece (green)
    tetromino[3].append(L"....");
    tetromino[3].append(L".XX.");
    tetromino[3].append(L"XX..");
    tetromino[3].append(L"....");

    // Z-piece (red)
    tetromino[4].append(L"....");
    tetromino[4].append(L"XX..");
    tetromino[4].append(L".XX.");
    tetromino[4].append(L"....");

    // L-piece (orange)
    tetromino[5].append(L"..X.");
    tetromino[5].append(L"..X.");
    tetromino[5].append(L".XX.");
    tetromino[5].append(L"....");

    // J-piece (blue)
    tetromino[6].append(L".X..");
    tetromino[6].append(L".X..");
    tetromino[6].append(L".XX.");
    tetromino[6].append(L"....");

    pField = new unsigned char[nFieldWidth * nFieldHeight];
    for (int x = 0; x < nFieldWidth; x++) 
        for (int y = 0; y < nFieldHeight; y++) 
            pField[y*nFieldWidth + x] = (x == 0 || x == nFieldWidth - 1 || y == nFieldHeight - 1) ? 9 : 0;

    // Screen buffer - a flat array of wide characters (one per console cell)
    wchar_t *screen = new wchar_t[nScreenWidth * nScreenHeight];
    // allocate flat 1D arr on heap to represent the entire console 80x30=2400 cells screen
    // each element is a wchar_t, row order
    for (int i = 0; i < nScreenWidth * nScreenHeight; i++) screen[i] = L' ';
    // fills every cell with " "

    // Create a new console screen buffer and make it active
    HANDLE hConsole = CreateConsoleScreenBuffer(GENERIC_READ | GENERIC_WRITE, 0, NULL, CONSOLE_TEXTMODE_BUFFER, NULL);
    //creates a new Windows console screen buffer with full read/write access
    // HANDLE (Windows resource pointer) to write to it later
    // windows API call hence #include <windows.h>
    SetConsoleActiveScreenBuffer(hConsole);
    // swaps new buffer in as visible console window, flicker free rendering

    // Tracks how many characters were actually written each frame
    DWORD dwBytesWritten = 0;
    // A DWORD (32-bit unsigned int) that WriteConsoleOutputCharacter will use as an output parameter — 
    // it writes back how many characters were actually drawn. Initialized to 0, updated every frame in the game loop.

    // overall pattern, double-buffering approach for smooth console rendering
    // screen[] ──(you draw here each frame)──► WriteConsoleOutputCharacter ──► hConsole ──► visible window
    

    // Game Logic Variables
    bool bGameOver = false;

    int nCurrentPiece = 0;
    int nCurrentRotation = 0;
    int nCurrentX = nFieldWidth / 2;
    int nCurrentY = 0;

    bool bKey[4]; // < > V Z
    bool bRotateHold = false;

    int nSpeed = 20; //difficult of game too
    int nSpeedCounter = 0;
    bool bForceDown = false;


    // game loop
    while (!bGameOver) {
        // most game loops will have to consider, game timing, game input, game logic, and output
        // Game Timing
        this_thread::sleep_for(50ms); // one game tick
        nSpeedCounter++;
        bForceDown = (nSpeedCounter == nSpeed);

        vector<int> vLines;

        // Input
        for (int k = 0; k < 4; k++) {                            //R   L   D  Z hexadecimal
            bKey[k] = (0x8000 & GetAsyncKeyState((unsigned char)("\x27\x25\x28Z"[k]))) != 0;
        }



        // Game Logic
        // if (bKey[1]) { // left
        //     if (DoesPieceFit(nCurrentPiece, nCurrentRotation, nCurrentX - 1, nCurrentY)) nCurrentX--;
        // }
        // if (bKey[0]) { // right
        //     if (DoesPieceFit(nCurrentPiece, nCurrentRotation, nCurrentX + 1, nCurrentY)) nCurrentX++;
        // }
        // if (bKey[2]) { // down
        //     if (DoesPieceFit(nCurrentPiece, nCurrentRotation, nCurrentX, nCurrentY + 1)) nCurrentY++;
        // }
        // if (bKey[3]) { // z rotate
        //     if (DoesPieceFit(nCurrentPiece, nCurrentRotation, nCurrentX, nCurrentY)) nCurrentX--;
        // }
        nCurrentX += (bKey[0] && DoesPieceFit(nCurrentPiece, nCurrentRotation, nCurrentX + 1, nCurrentY)); // right
        nCurrentX -= (bKey[1] && DoesPieceFit(nCurrentPiece, nCurrentRotation, nCurrentX - 1, nCurrentY)); // left
        nCurrentY += (bKey[2] && DoesPieceFit(nCurrentPiece, nCurrentRotation, nCurrentX, nCurrentY + 1)); // down
        if (bKey[3]) {
            nCurrentRotation += (!bRotateHold && DoesPieceFit(nCurrentPiece, nCurrentRotation + 1, nCurrentX, nCurrentY)); // rotate
            bRotateHold = true;
        } else {
            bRotateHold = false;
        }

        if (bForceDown) {

            if (DoesPieceFit(nCurrentPiece, nCurrentRotation, nCurrentX, nCurrentY + 1))
                nCurrentY++;
            else {
                // lock current piece into field
                for (int px = 0; px < 4; px++)
                    for (int py = 0; py < 4; py++) 
                        if (tetromino[nCurrentPiece][Rotate(px, py, nCurrentRotation)] == L'X')
                            pField[(nCurrentY + py) * nFieldWidth + (nCurrentX + px)] = nCurrentPiece + 1;

                // check for full horizontal line
                for (int py = 0;py < 4; py++) {
                    if (nCurrentY + py < nFieldHeight - 1) {
                        bool bLine = true;
                        for (int px = 1; px < nFieldWidth - 1; px++) {
                            bLine &= (pField[(nCurrentY + py) * nFieldWidth + px]) != 0;
                        }
                        if (bLine) {
                            // Remove Line, set to = 
                            for (int px = 1; px < nFieldWidth - 1; px++) {
                                pField[(nCurrentY + py) * nFieldWidth + px] = 8; // ==
                            }
                            vLines.push_back(nCurrentY + py);
                        }
                    }
                }

                // choose next piece
                nCurrentPiece = rand() % 7;
                nCurrentRotation = 0;
                nCurrentX = nFieldWidth / 2;
                nCurrentY = 0;

                // if piece does not fit == gameover
                bGameOver = !DoesPieceFit(nCurrentPiece, nCurrentRotation, nCurrentX, nCurrentY);

            }
            nSpeedCounter = 0;
        }

        // Render Output

        // Draw Field
        // Loop every cell in the playing field
        for (int x = 0; x < nFieldWidth; x++)
            for (int y = 0; y < nFieldHeight; y++)
                // Map field value → display character, then place it in the screen buffer
                // +2 offset = small margin from the console edge
                screen[(y + 2) * nScreenWidth + (x + 2)] = L" ABCDEFG=#"[pField[y * nFieldWidth + x]];
                // index: 0123456789
        
        // Draw Current Piece
        for (int px = 0; px < 4; px++)
            for (int py = 0; py < 4; py++)
                if (tetromino[nCurrentPiece][Rotate(px, py, nCurrentRotation)] == L'X')
                    screen[(nCurrentY + py + 2) * nScreenWidth + (nCurrentX + px + 2)] = nCurrentPiece + 65;
                
        if (!vLines.empty()) {
            // Display Frame
            WriteConsoleOutputCharacter(hConsole, screen, nScreenWidth * nScreenHeight, {0, 0}, &dwBytesWritten);
            this_thread::sleep_for(400ms); //delay abit

            // remove line and move pieces down
            for (auto& v: vLines) {
                for (int px = 1; px < nFieldWidth - 1; px++) {
                    for (int py = v; py > 0; py--) {
                        pField[py * nFieldWidth + px] = pField[(py - 1) * nFieldWidth + px];

                    }
                    pField[px] = 0;
                }
            }
            vLines.clear();
        }

        // Display Frame
        WriteConsoleOutputCharacter(hConsole, screen, nScreenWidth * nScreenHeight, {0, 0}, &dwBytesWritten);


    }
/*
WriteConsoleOutputCharacter(
    hConsole,                      // 1. WHERE  - the console buffer to write to
    screen,                        // 2. WHAT   - the array of characters to write
    nScreenWidth * nScreenHeight,  // 3. HOW MANY - write all 2400 characters
    {0, 0},                        // 4. START  - begin at top-left (col 0, row 0)
    &dwBytesWritten                // 5. OUTPUT - Windows writes back how many chars were written
);

screen[] in memory          Console window
┌──────────────────┐        ┌──────────────────┐
│ ' '' '' ''X'' '  │  ───►  │          X       │
│ ' '' ''X''X'' '  │        │         XX       │
│ ' ''X''X''X'' '  │        │        XXX       │
│ ...2400 cells... │        │ ...80x30 grid... │
└──────────────────┘        └──────────────────┘
   (your back-buffer)            (visible output)

{0, 0} is a COORD struct — a Windows type meaning column 0, row 0 (top-left corner)
The function writes characters sequentially left-to-right, top-to-bottom, matching how your screen[] is stored in row-major order
&dwBytesWritten gets filled in by Windows after the call — not something you use much, but the API requires it


*/
    return 0;
}