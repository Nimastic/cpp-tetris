# cpp-tetris

> 📺 **Learnt from **[**javidx9 — "Tetris, but Simple!" on YouTube**](https://www.youtube.com/watch?v=8OK8_tHeCIA)

A Tetris clone written in **C++** that runs entirely inside the Windows console, using the Win32 API for rendering. No external libraries — just raw C++, `windows.h`, and the console screen buffer.

---

## How It Works

### Data Representation

Each of the 7 tetromino pieces is stored as a **16-character **`wstring` — a flat 4×4 grid read row by row:

```
Index:  0  1  2  3
        4  5  6  7
        8  9 10 11
       12 13 14 15
```

`X` = filled cell, `.` = empty cell.

The playing field (`pField`) is a flat `unsigned char` array of size `nFieldWidth × nFieldHeight` (12×18). Each cell stores a numeric code:

| Value | Meaning |
| --- | --- |
| `0` | Empty |
| `1–7` | Locked tetromino (maps to piece type) |
| `8` | Completed line (flash effect) |
| `9` | Border/wall |

The screen (`screen[]`) is a flat `wchar_t` array of size `80×30 = 2400`. Each frame, field and piece data is translated into display characters and written to this buffer, then flushed to the console in one call with `WriteConsoleOutputCharacter`.

---

### Rotation System

Pieces are stored in a single default orientation. All 4 rotations are derived on the fly using index math on the 4×4 grid:

```cpp
int Rotate(int x, int y, int r) {
    switch (r % 4) {
        case 0: return y * 4 + x;           // 0°
        case 1: return 12 + y - (x * 4);    // 90° clockwise
        case 2: return 15 - x - (4 * y);    // 180°
        case 3: return 3 + (4 * x) - y;     // 270° clockwise
    }
}
```

### Rendering

The game uses a **double-buffering** approach:
1. Each frame, the entire `screen[]` array is redrawn from `pField` + the current falling piece.
2. `WriteConsoleOutputCharacter` flushes the entire buffer to the console in one shot — avoiding the character-by-character tearing you'd get from `cout`.

### Game Loop Structure

```
while (!bGameOver) {
    sleep(50ms)           // fixed tick rate
    poll keyboard         // GetAsyncKeyState
    handle input          // move / rotate / force down
    force-down logic      // lock piece, check lines, spawn next
    draw field            // pField → screen[]
    draw current piece    // tetromino + Rotate() → screen[]
    flush frame           // WriteConsoleOutputCharacter
}
```

---

## Controls

| Key | Action |
| --- | --- |
| `→` | Move right |
| `←` | Move left |
| `↓` | Move down faster |
| `Z` | Rotate piece |

---

## Build & Run

```powershell
g++ -std=c++17 .\tetris.cpp -o tetris.exe
.\tetris.exe
```

> **Note:** Best run from a standalone `cmd.exe` window or by double-clicking the `.exe`. Running from Windows Terminal (PowerShell) may have rendering differences due to how it handles console screen buffers (see Bugs section below).

---

## Bugs Encountered & Lessons Learned

### 1. Missing semicolons on .append() calls
**Problem:** Initial tetromino definitions were written without `;` at the end of each `.append()` call, causing compile errors.
**Fix:** Every statement in C++ must end with a semicolon.

---

### 2. Wrong string length on J-piece last row
**Problem:** The J-piece's last row was accidentally typed as `L"......"` (6 dots) instead of `L"...."` (4 dots), making the tetromino string 17 characters instead of 16.
**Fix:** Each row must be exactly 4 characters. A 4×4 piece = 16 chars total.

---

### 3. WriteConsoleOutputCharacter type mismatch — wchar_t* vs LPCSTR
**Problem:**
```
error: cannot convert 'wchar_t*' to 'LPCSTR' {aka 'const char*'}
```
Without `UNICODE` defined, `WriteConsoleOutputCharacter` resolves to the ANSI variant (`WriteConsoleOutputCharacterA`), which expects `char*`, not `wchar_t*`.
**Fix:** Add `#define UNICODE` **before** `#include <windows.h>`:
```cpp
#define UNICODE
#include <windows.h>
```
This forces all Windows API macros to use their wide (`W`) variants.

---

### 4. Right border of the playing field never rendered
**Problem:** The border init condition was:
```cpp
x == nFieldWidth   // ❌ never true — x only goes 0 to nFieldWidth-1
```
The right wall was never drawn because `x` loops from `0` to `nFieldWidth - 1` (0–11), and `x == 12` is unreachable.
**Fix:**
```cpp
x == nFieldWidth - 1   // ✅ correct right border index
```

---

### 5. Game not rendering in Windows Terminal / PowerShell
**Problem:** `CreateConsoleScreenBuffer` + `SetConsoleActiveScreenBuffer` creates a new console buffer, but **Windows Terminal** does not support switching the active screen buffer. The game was writing to an invisible buffer.
**Fix:** Use `GetStdHandle(STD_OUTPUT_HANDLE)` to write directly to the visible terminal:
```cpp
HANDLE hConsole = GetStdHandle(STD_OUTPUT_HANDLE);
// No SetConsoleActiveScreenBuffer needed
```
> **Trade-off:** You lose the flicker-free double-buffer of the separate screen buffer. For best results, run the `.exe` directly from `cmd.exe` / conhost with `CreateConsoleScreenBuffer`.

---

### 6. Left/right movement directions swapped
**Problem:** The movement logic had the fit-check direction reversed for both left and right:
```cpp
// ❌ Moving right (+X) but checking one step to the LEFT
nCurrentX += (bKey[0] && DoesPieceFit(..., nCurrentX - 1, nCurrentY));
// ❌ Moving left (-X) but checking one step to the RIGHT
nCurrentX -= (bKey[1] && DoesPieceFit(..., nCurrentX + 1, nCurrentY));
```
**Fix:** The direction you check must match the direction you move:
```cpp
nCurrentX += (bKey[0] && DoesPieceFit(..., nCurrentX + 1, nCurrentY)); // right
nCurrentX -= (bKey[1] && DoesPieceFit(..., nCurrentX - 1, nCurrentY)); // left
```

---

### 7. Rotate key modified nCurrentX instead of nCurrentRotation
**Problem:** The rotation line was:
```cpp
nCurrentX += (bKey[3] && DoesPieceFit(nCurrentPiece, nCurrentRotation, nCurrentX - 1, nCurrentY));
```
This moved the piece sideways instead of rotating it, and checked the wrong position.
**Fix:**
```cpp
nCurrentRotation += (bKey[3] && DoesPieceFit(nCurrentPiece, nCurrentRotation + 1, nCurrentX, nCurrentY));
```
Check whether the **next rotation** fits at the **current position**, then increment the rotation counter.

---

### 8. New piece never spawned — variable shadowing bug
**Problem:** When locking a piece and spawning the next one, `int` was used in front of each variable:
```cpp
int nCurrentPiece = rand() % 7;   // ❌ creates a NEW local variable
int nCurrentRotation = 0;         // ❌ outer variable unchanged
int nCurrentX = nFieldWidth / 2;  // ❌ destroyed when block exits
int nCurrentY = 0;
```
These new local variables shadow the outer ones and are destroyed at the end of the `else` block, so the game loop kept using the original (unchanged) piece indefinitely.
**Fix:** Remove `int` to assign to the existing outer variables:
```cpp
nCurrentPiece = rand() % 7;   // ✅
nCurrentRotation = 0;
nCurrentX = nFieldWidth / 2;
nCurrentY = 0;
```

---

### 9. Typo in GetAsyncKeyState cast — unsigned cahr
**Problem:**
```cpp
(unsigned cahr)("\x27\x25\x28Z"[k])   // ❌ 'cahr' is not a type
```
**Fix:**
```cpp
(unsigned char)("\x27\x25\x28Z"[k])   // ✅
```

---

## Key Concepts Used

- `wstring`** / **`wchar_t` — 2-byte wide string type needed for the Windows console wide-character API
- **Win32 Console API** — `CreateConsoleScreenBuffer`, `SetConsoleActiveScreenBuffer`, `WriteConsoleOutputCharacter`, `GetAsyncKeyState`
- **Flat array indexing** — 2D grid stored as 1D array: `index = row * width + col`
- **Rotation by index math** — deriving 4 rotations from one stored orientation using coordinate transforms
- `bool`** arithmetic** — using `true`/`false` as `1`/`0` in expressions like `nCurrentX += (condition && fits)`
- **Variable shadowing** — declaring a variable with the same name inside a nested scope hides the outer one
