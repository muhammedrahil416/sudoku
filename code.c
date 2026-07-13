#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <string.h>

#define SIZE 9
#define MAX_UNDO 81

/* Structure to track moves for Undo feature */
typedef struct {
    int row;
    int col;
    int prev_val;
} Move;

/* Global Game State */
int solution_grid[SIZE][SIZE];
int play_grid[SIZE][SIZE];
int initial_grid[SIZE][SIZE];

/* Undo Stack variables */
Move undo_stack[MAX_UNDO];
int top = -1;

/* Scoring and Timing */
time_t start_time;
int current_score = 1000;
int current_difficulty = 1;

/* --- FUNCTION PROTOTYPES --- */
int is_safe(int grid[SIZE][SIZE], int row, int col, int num);
int solve_sudoku(int grid[SIZE][SIZE]);
void generate_puzzle(int difficulty);
int check_win();
void push_move(int row, int col, int prev_val);
int pop_move(int *row, int *col, int *prev_val);
void undo_last_move();
void give_hint();
void save_game(const char* filename);
void load_game(const char* filename);
void display_board();

/* --- CORE LOGIC: VALIDATION & SOLVER --- */

int is_safe(int grid[SIZE][SIZE], int row, int col, int num) {
    int x, i, j, start_row, start_col;
    
    /* Check Row */
    for (x = 0; x < SIZE; x++) {
        if (grid[row][x] == num && x != col) return 0;
    }
    /* Check Column */
    for (x = 0; x < SIZE; x++) {
        if (grid[x][col] == num && x != row) return 0;
    }
    /* Check 3x3 Box */
    start_row = row - row % 3;
    start_col = col - col % 3;
    for (i = 0; i < 3; i++) {
        for (j = 0; j < 3; j++) {
            if (grid[i + start_row][j + start_col] == num && (i + start_row != row || j + start_col != col)) {
                return 0;
            }
        }
    }
    return 1;
}

int solve_sudoku(int grid[SIZE][SIZE]) {
    int row = -1, col = -1;
    int empty_found = 0;
    int i, j, num;
    
    for (i = 0; i < SIZE; i++) {
        for (j = 0; j < SIZE; j++) {
            if (grid[i][j] == 0) {
                row = i;
                col = j;
                empty_found = 1;
                break;
            }
        }
        if (empty_found) break;
    }

    if (!empty_found) return 1; /* Puzzle completely solved */

    for (num = 1; num <= 9; num++) {
        if (is_safe(grid, row, col, num)) {
            grid[row][col] = num;
            if (solve_sudoku(grid)) return 1;
            grid[row][col] = 0; /* Backtrack */
        }
    }
    return 0;
}

/* --- DYNAMIC GRID GENERATION & DIFFICULTY --- */

void generate_puzzle(int difficulty) {
    int i, j, r, c, num;
    int cells_to_remove;

    /* Clear grids */
    memset(solution_grid, 0, sizeof(solution_grid));
    memset(play_grid, 0, sizeof(play_grid));
    memset(initial_grid, 0, sizeof(initial_grid));
    top = -1;

    /* Fill diagonal 3x3 blocks */
    for (i = 0; i < SIZE; i += 3) {
        for (r = 0; r < 3; r++) {
            for (c = 0; c < 3; c++) {
                do {
                    num = (rand() % 9) + 1;
                } while (!is_safe(solution_grid, i + r, i + c, num));
                solution_grid[i + r][i + c] = num;
            }
        }
    }

    /* Solve the rest of the board */
    solve_sudoku(solution_grid);

    /* Copy full solution to playable grid */
    memcpy(play_grid, solution_grid, sizeof(solution_grid));

    /* Determine cells to remove based on difficulty */
    cells_to_remove = (difficulty == 1) ? 30 : (difficulty == 2) ? 45 : 55;
    current_difficulty = difficulty;

    while (cells_to_remove > 0) {
        r = rand() % SIZE;
        c = rand() % SIZE;
        if (play_grid[r][c] != 0) {
            play_grid[r][c] = 0;
            cells_to_remove--;
        }
    }

    /* Lock system-generated numbers */
    for (i = 0; i < SIZE; i++) {
        for (j = 0; j < SIZE; j++) {
            if (play_grid[i][j] != 0) {
                initial_grid[i][j] = 1;
            }
        }
    }
    start_time = time(NULL);
}

/* --- WIN & ERROR DETECTION --- */

int check_win() {
    int i, j;
    for (i = 0; i < SIZE; i++) {
        for (j = 0; j < SIZE; j++) {
            if (play_grid[i][j] == 0 || !is_safe(play_grid, i, j, play_grid[i][j])) {
                return 0;
            }
        }
    }
    return 1;
}

/* --- UNDO FUNCTIONALITY --- */

void push_move(int row, int col, int prev_val) {
    if (top < MAX_UNDO - 1) {
        top++;
        undo_stack[top].row = row;
        undo_stack[top].col = col;
        undo_stack[top].prev_val = prev_val;
    }
}

int pop_move(int *row, int *col, int *prev_val) {
    if (top >= 0) {
        *row = undo_stack[top].row;
        *col = undo_stack[top].col;
        *prev_val = undo_stack[top].prev_val;
        top--;
        return 1;
    }
    return 0;
}

void undo_last_move() {
    int r, c, val;
    if (pop_move(&r, &c, &val)) {
        play_grid[r][c] = val;
        printf("<<< Last move undone successfully! >>>\n");
    } else {
        printf("--- No moves left to undo! ---\n");
    }
}

/* --- HINT SYSTEM --- */

void give_hint() {
    int empty_cells[81][2];
    int count = 0;
    int i, j, index, r, c;

    for (i = 0; i < SIZE; i++) {
        for (j = 0; j < SIZE; j++) {
            if (play_grid[i][j] == 0) {
                empty_cells[count][0] = i;
                empty_cells[count][1] = j;
                count++;
            }
        }
    }

    if (count > 0) {
        index = rand() % count;
        r = empty_cells[index][0];
        c = empty_cells[index][1];

        push_move(r, c, play_grid[r][c]);
        play_grid[r][c] = solution_grid[r][c];
        current_score -= 100;
        printf("<<< Hint: Cell [%d, %d] filled with %d. (Score Deducted!) >>>\n", r + 1, c + 1, solution_grid[r][c]);
    } else {
        printf("--- No empty cells available for a hint! ---\n");
    }
}

/* --- SAVE AND LOAD SYSTEM --- */

void save_game(const char* filename) {
    int i, j;
    FILE *file = fopen(filename, "w");
    if (!file) {
        printf("--- Error: Could not save game state! ---\n");
        return;
    }
    
    fprintf(file, "%d %d\n", current_difficulty, current_score);
    for(i = 0; i < SIZE; i++) {
        for(j = 0; j < SIZE; j++) {
            fprintf(file, "%d %d %d ", play_grid[i][j], solution_grid[i][j], initial_grid[i][j]);
        }
        fprintf(file, "\n");
    }
    fclose(file);
    printf("<<< Game progress saved successfully to '%s'! >>>\n", filename);
}

void load_game(const char* filename) {
    int i, j, init;
    FILE *file = fopen(filename, "r");
    if (!file) {
        printf("--- Error: Save file not found! ---\n");
        return;
    }

    fscanf(file, "%d %d\n", &current_difficulty, &current_score);
    for(i = 0; i < SIZE; i++) {
        for(j = 0; j < SIZE; j++) {
            fscanf(file, "%d %d %d ", &play_grid[i][j], &solution_grid[i][j], &init);
            initial_grid[i][j] = init;
        }
    }
    fclose(file);
    top = -1;
    start_time = time(NULL);
    printf("<<< Game progress loaded successfully from '%s'! >>>\n", filename);
}

/* --- CUSTOM USER SOLVER INTERFACE --- */

void solve_custom_user_input() {
    int user_grid[SIZE][SIZE] = {0};
    int i, j;
    
    printf("\n--- CUSTOM SUDOKU SOLVER ---\n");
    printf("Enter your 9x9 Sudoku row by row. Use '0' for blank cells:\n");
    
    for (i = 0; i < SIZE; i++) {
        printf("Row %d (Enter 9 numbers separated by spaces): ", i + 1);
        for (j = 0; j < SIZE; j++) {
            scanf("%d", &user_grid[i][j]);
        }
    }

    printf("\nProcessing your puzzle...\n");
    if (solve_sudoku(user_grid)) {
        printf("\n<<< Puzzle Solved Successfully! >>>\n");
        for (i = 0; i < SIZE; i++) {
            if (i % 3 == 0 && i != 0) printf("------+-------+------\n");
            for (j = 0; j < SIZE; j++) {
                if (j % 3 == 0 && j != 0) printf("| ");
                printf("%d ", user_grid[i][j]);
            }
            printf("\n");
        }
    } else {
        printf("--- Unsolvable Puzzle! Check your configuration values. ---\n");
    }
}

/* --- COORDINATE INPUT & GAME ENGINE VIEW --- */

void display_board() {
    int time_spent = (int)difftime(time(NULL), start_time);
    int i, j;
    
    printf("\n=== SUDOKU GAME | Score: %d | Time: %ds ===\n", current_score, time_spent);
    printf("    1 2 3   4 5 6   7 8 9\n");
    printf("  +-------+-------+-------+\n");
    for (i = 0; i < SIZE; i++) {
        printf("%d | ", i + 1);
        for (j = 0; j < SIZE; j++) {
            if (play_grid[i][j] == 0)
                printf(". ");
            else
                printf("%d ", play_grid[i][j]);

            if ((j + 1) % 3 == 0) printf("| ");
        }
        printf("\n");
        if ((i + 1) % 3 == 0) printf("  +-------+-------+-------+\n");
    }
}

int main() {
    int choice, diff, r, c, v, cmd;
    srand((unsigned int)time(NULL));

    while (1) {
        printf("\n=== MAIN MENU ===\n");
        printf("1. Play Sudoku\n");
        printf("2. Solve Custom Sudoku Input\n");
        printf("3. Exit\n");
        printf("Select Option: ");
        scanf("%d", &choice);

        if (choice == 3) break;
        if (choice == 2) {
            solve_custom_user_input();
            continue;
        }
        if (choice == 1) {
            printf("Choose Difficulty (1: Easy, 2: Medium, 3: Hard): ");
            scanf("%d", &diff);
            generate_puzzle(diff);

            while (1) {
                display_board();
                printf("\nCOMMANDS: [1-9] Row, Col, Val | -1 For Custom Action Menu\n");
                printf("Enter Row Col Val (separated by space): ");
                scanf("%d", &r);
                
                if (r == -1) {
                    printf("\n--- ACTION PANEL ---\n1. Undo Move\n2. Get Hint\n3. Save Game\n4. Load Game\n5. Quit to Main Menu\nSelect Command: ");
                    scanf("%d", &cmd);
                    if (cmd == 1) undo_last_move();
                    else if (cmd == 2) give_hint();
                    else if (cmd == 3) save_game("sudoku_save.txt");
                    else if (cmd == 4) load_game("sudoku_save.txt");
                    else if (cmd == 5) break;
                    continue;
                }
                
                scanf("%d %d", &c, &v);
                
                /* Normalizing 1-indexed view to 0-indexed arrays */
                r--; c--;

                if (r < 0 || r >= SIZE || c < 0 || c >= SIZE || v < 1 || v > 9) {
                    printf("--- Invalid input ranges! Try again. ---\n");
                    continue;
                }
                if (initial_grid[r][c]) {
                    printf("--- Error: Cannot overwrite permanent layout values! ---\n");
                    continue;
                }

                if (!is_safe(play_grid, r, c, v)) {
                    printf("--- Rule Violation! Real-time checker blocks move. ---\n");
                    current_score -= 10;
                    continue;
                }

                push_move(r, c, play_grid[r][c]);
                play_grid[r][c] = v;

                if (check_win()) {
                    display_board();
                    printf("\n*** CONGRATULATIONS! You solved the Sudoku! Final Score: %d ***\n", current_score);
                    break;
                }
            }
        }
    }
    return 0;
}