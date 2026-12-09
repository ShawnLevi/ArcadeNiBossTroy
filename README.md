# Arcade ni Boss Troy

**Arcade ni Boss Troy** is a retro 80x25 text-mode mini-arcade written in 16-bit x86 Assembly (compatible with both **MASM** and **TASM**) for DOS / DOSBox. Built by **Team Bomba**, it bundles three classic arcade games—**Snake**, **Breakout**, and **Tetris**—behind one colorful, blinking interactive launcher with session high-score tracking.

## Features Showcased
- **80x25 Color Text Mode (`INT 10h, AX=0003h`)** with direct video memory writes (`0B800h`) for flicker-free rendering
- **Hardware Blinking Text (`INT 10h, AX=1003h, BL=01h`)** using bit 7 of the VGA attribute byte (e.g., `8Eh` blinking yellow, `8Ch` blinking red)
- **Cursor Control (`INT 10h, AH=01h`)** — hidden during gameplay, cleanly restored on DOS exit
- **Non-Blocking & Blocking Keyboard Input (`INT 16h`)**
- **Consistent Frame Pacing (`INT 15h, AH=86h` with `INT 1Ah` fallback)**
- **Pseudo-Random Number Generation (LCG seeded from BIOS timer)**
- **PC Speaker Retro Sound Effects (PIT ports `42h`/`43h` & `61h`)**

## Project Structure

```text
ArcadeNiBossTroy/
├── .gitignore
├── README.md
├── BUILD.BAT                # Build helper for TASM, MASM 5.x, or MASM 6.x (ML)
├── dosasm.jsonc             # VS Code MASM/TASM extension multi-file config
├── MAIN.ASM                 # Only file with .MODEL, .STACK, .DATA, .CODE, END MAIN
└── src/
    ├── eng_data.inc         # Shared engine variables (prefix: ENG_)
    ├── eng_code.inc         # Shared engine routines  (prefix: ENG_)
    ├── mnu_data.inc         # Menu & Game Over data   (prefix: MNU_)
    ├── mnu_code.inc         # Main launcher loop      (prefix: MNU_)
    ├── snk_data.inc         # Snake data              (prefix: SNK_)
    ├── snk_code.inc         # Snake code              (prefix: SNK_)
    ├── brk_data.inc         # Breakout data           (prefix: BRK_)
    ├── brk_code.inc         # Breakout code           (prefix: BRK_)
    ├── tet_data.inc         # Tetris data             (prefix: TET_)
    └── tet_code.inc         # Tetris code             (prefix: TET_)
```

## Building & Running

### Option A: VS Code (`MASM/TASM` extension by `clcxsrolau`) — Recommended
1. Open the `ArcadeNiBossTroy` folder in VS Code.
2. Open `MAIN.ASM` (always run from `MAIN.ASM`, not from a `.inc` file).
3. Right-click inside `MAIN.ASM` -> click **Run ASM code**.
   - `dosasm.jsonc` automatically mounts the full project folder as `D:\`, assembles `MAIN.ASM`, links `MAIN.OBJ`, and launches `MAIN.EXE`.

### Option B: Manual DOSBox
1. Mount both your assembler folder (e.g., `C:\TASM` or `C:\MASM`) and this repository folder in DOSBox:
   ```dos
   MOUNT C C:\Users\Dell\Desktop\ArcadeNiBossTroy\ArcadeNiBossTroy
   MOUNT D C:\TASM
   SET PATH=%PATH%;D:\
   C:
   ```
   *(Adjust drive/folder paths to match where TASM/MASM and this repo live on your machine.)*

2. Build with `BUILD.BAT`:
   - **TASM (default):**
     ```dos
     BUILD
     ```
     *(or manually: `TASM MAIN.ASM` then `TLINK MAIN.OBJ`)*
   - **MASM 5.x:**
     ```dos
     BUILD MASM
     ```
     *(or manually: `MASM MAIN.ASM;` then `LINK MAIN.OBJ;`)*
   - **MASM 6.x (`ML`):**
     ```dos
     BUILD ML
     ```
   - **Clean build artifacts:**
     ```dos
     BUILD CLEAN
     ```

3. Run the arcade:
   ```dos
   MAIN.EXE
   ```

## Controls

### Main Menu
| Key | Action |
|---|---|
| `Up` / `Down` or `W` / `S` | Move cursor |
| `Enter` or `Space` | Launch selected game / Exit |
| `1`, `2`, `3`, `4` | Quick-select Snake / Breakout / Tetris / Exit |
| `Esc` | Exit to DOS |

### In-Game (Contract)
| Key | Action |
|---|---|
| `Esc` | Quit current game and return to Game Over / Main Menu |

## Team Workflow & Coding Rules (Team Bomba)
- Each member works on their own branch (`menu`, `snake`, `breakout`, `tetris`) and edits **only** their two assigned `src\*_*.inc` files.
- Every label and variable MUST start with the module prefix (`ENG_`, `MNU_`, `SNK_`, `BRK_`, `TET_`).
- `.INC` files must NOT contain `.MODEL`, `.STACK`, `.DATA`, `.CODE`, or `END`.
- Every procedure must preserve all modified registers via `PUSH`/`POP` (except return registers like `AX`).
- Each game entry point (`SNK_Play`, `BRK_Play`, `TET_Play`) must reset its own state on entry, support `ESC` to exit, and return the final unsigned 16-bit score in `AX`.
- Use only 8086-safe instructions (no `PUSHA`/`POPA`, no immediate shifts > 1) and keep all filenames DOS 8.3 compliant.
