# 🧩 Sudoku Solver & Game

A modern web-based Sudoku game built using a **C backend** and a **HTML/CSS/JavaScript frontend**. The application generates Sudoku puzzles of different difficulty levels, allows users to save and load their progress, provides hints and undo functionality, and offers a clean, responsive user interface.

---

## 📌 Features

- 🎮 Interactive 9×9 Sudoku board
- 🧠 Multiple difficulty levels
  - Easy
  - Medium
  - Hard
- 💾 Save and Load game progress
- ↩️ Undo moves
- 💡 Hint system
- ⏱️ Timer
- 🏆 Score tracking
- 📱 Responsive UI
- 🎨 Modern and user-friendly design
- ⚡ Fast puzzle generation using a C backend

---

## 🛠️ Tech Stack

### Frontend
- HTML5
- CSS3
- JavaScript (Vanilla)

### Backend
- C
- Winsock (Windows Socket Programming)
- HTTP Server

---

## 📂 Project Structure

```
Sudoku/
│
├── index.html          # Frontend
├── server.c            # Backend HTTP Server
├── sudoku_save.json    # Saved game data (generated automatically)
├── README.md
```

---

## 🚀 How to Run

### Prerequisites

- GCC (MinGW on Windows)
- Modern Web Browser
- Git (optional)

### Compile

```bash
gcc server.c -o sudoku_server.exe -lws2_32
```

### Run

```bash
sudoku_server.exe
```

The server starts at:

```
http://localhost:8000
```

Open your browser and visit:

```
http://localhost:8000
```

---

## 🎯 Gameplay

- Select a cell using the mouse.
- Enter numbers (1–9) using the keyboard.
- Fixed cells cannot be modified.
- Use **Undo** to revert your last move.
- Use **Hint** if you're stuck.
- Save your game and continue later.
- Complete the puzzle correctly to win.

---

## 📡 Backend API

### Generate New Puzzle

```
GET /api/new?difficulty=1
```

Difficulty:

- 1 → Easy
- 2 → Medium
- 3 → Hard

---

### Save Game

```
POST /api/save
```

Stores the current game state as JSON.

---

### Load Game

```
GET /api/load
```

Returns the previously saved game state.

---

## 🎨 UI Highlights

- Responsive design
- Soft color palette
- Smooth animations
- Rounded cards and buttons
- Professional Sudoku layout
- Interactive cell highlighting

---

## 📸 Screenshots



<img width="933" height="607" alt="ss" src="https://github.com/user-attachments/assets/7ed79c91-bf25-41d5-b64d-60cc8de92471" />


---

## 🔮 Future Improvements

- Multiple themes
- Dark mode
- Sudoku solver visualization
- Leaderboard
- User authentication
- Sound effects
- Mobile app version

---

## 👨‍💻 Authors

**Muhammed Rahil** - [muhammedrahil416](https://github.com/muhammedrahil416)


---

## 📄 License

This project is intended for educational use.
