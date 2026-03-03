#define SDL_MAIN_HANDLED
#include <SDL.h>
#include <SDL_ttf.h>
#include <stdbool.h>
#include <stdio.h>

#define WINDOW_WIDTH 600
#define WINDOW_HEIGHT 600
#define SIZE 3
#define SUB_SIZE 3

typedef enum { START, PLAYING, GAME_OVER } GameState;

typedef struct {
    SDL_Rect rect;
    const char *label;
} Button;

typedef struct {
    char name[50];
    char symbol;
} Player;

// Function to initialize a button
Button create_button(const char *label, int x, int y, int w, int h) {
    Button button;
    button.rect = (SDL_Rect){x, y, w, h};
    button.label = label;
    return button;
}

void initializeBoard(char board[SIZE][SIZE][SUB_SIZE][SUB_SIZE], char overallBoard[SIZE][SIZE]) {
    for (int i = 0; i < SIZE; i++) {
        for (int j = 0; j < SIZE; j++) {
            for (int k = 0; k < SUB_SIZE; k++) {
                for (int l = 0; l < SUB_SIZE; l++) {
                    board[i][j][k][l] = '.';
                }
            }
            overallBoard[i][j] = '.';
        }
    }
}

int checkWin(char board[SUB_SIZE][SUB_SIZE], char player) {
    for (int i = 0; i < SUB_SIZE; i++) {
        if ((board[i][0] == player && board[i][1] == player && board[i][2] == player) ||
            (board[0][i] == player && board[1][i] == player && board[2][i] == player)) {
            return 1;
        }
    }
    if ((board[0][0] == player && board[1][1] == player && board[2][2] == player) ||
        (board[0][2] == player && board[1][1] == player && board[2][0] == player)) {
        return 1;
    }
    return 0;
}

int checkOverallWin(char overallBoard[SIZE][SIZE], char player) {
    for (int i = 0; i < SIZE; i++) {
        if ((overallBoard[i][0] == player && overallBoard[i][1] == player && overallBoard[i][2] == player) ||
            (overallBoard[0][i] == player && overallBoard[1][i] == player && overallBoard[2][i] == player)) {
            return 1;
    }
    }
    if ((overallBoard[0][0] == player && overallBoard[1][1] == player && overallBoard[2][2] == player) ||
        (overallBoard[0][2] == player && overallBoard[1][1] == player && overallBoard[2][0] == player)) {
        return 1;
    }
    return 0;
}

void render_text(SDL_Renderer *renderer, const char *text, int x, int y, SDL_Color color, TTF_Font *font) {
    SDL_Surface *surface = TTF_RenderText_Solid(font, text, color);
    SDL_Texture *texture = SDL_CreateTextureFromSurface(renderer, surface);
    SDL_Rect dstrect = { x, y, surface->w, surface->h };
    SDL_RenderCopy(renderer, texture, NULL, &dstrect);
    SDL_FreeSurface(surface);
    SDL_DestroyTexture(texture);
}

void render_grid(SDL_Renderer *renderer, int nextBoardRow, int nextBoardCol) {
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, SDL_ALPHA_OPAQUE);
    int cell_size = WINDOW_WIDTH / (SIZE * SUB_SIZE);

    // Highlight the sub-grid where the player must make the next move
    if (nextBoardRow != -1 && nextBoardCol != -1) {
        SDL_SetRenderDrawColor(renderer, 255, 255, 0, SDL_ALPHA_OPAQUE);
        SDL_Rect highlight_rect = {nextBoardRow * SIZE * cell_size, nextBoardCol * SIZE * cell_size, SIZE * cell_size, SIZE * cell_size};
        for (int i = 0; i < 4; i++) { // Thicker border
            SDL_RenderDrawRect(renderer, &highlight_rect);
            highlight_rect.x += 1;
            highlight_rect.y += 1;
            highlight_rect.w -= 2;
            highlight_rect.h -= 2;
        }
    }

    SDL_SetRenderDrawColor(renderer, 0, 0, 0, SDL_ALPHA_OPAQUE);

    // Draw sub-grid lines
    for (int i = 1; i < SIZE * SUB_SIZE; i++) {
        SDL_RenderDrawLine(renderer, i * cell_size, 0, i * cell_size, WINDOW_HEIGHT);
        SDL_RenderDrawLine(renderer, 0, i * cell_size, WINDOW_WIDTH, i * cell_size);
    }

    // Draw main grid lines with thicker borders
    int main_grid_thickness = 4;
    for (int i = 1; i < SIZE; i++) {
        // Vertical main grid lines
        SDL_Rect rect;
        rect.x = i * (WINDOW_WIDTH / SIZE) - main_grid_thickness / 2;
        rect.y = 0;
        rect.w = main_grid_thickness;
        rect.h = WINDOW_HEIGHT;
        SDL_RenderFillRect(renderer, &rect);
        
        // Horizontal main grid lines
        rect.x = 0;
        rect.y = i * (WINDOW_HEIGHT / SIZE) - main_grid_thickness / 2;
        rect.w = WINDOW_WIDTH;
        rect.h = main_grid_thickness;
        SDL_RenderFillRect(renderer, &rect);
    }
}

void draw_symbol(SDL_Renderer *renderer, char player, int x, int y, bool fullTile) {
    int cell_size = WINDOW_WIDTH / (SIZE * SUB_SIZE);
    SDL_Rect symbol_rect = {x * cell_size + 10, y * cell_size + 10, cell_size - 20, cell_size - 20};
    
    if (fullTile) {
        // Expand the symbol to fill the whole main board tile
        int main_tile_size = WINDOW_WIDTH / SIZE;
        symbol_rect = (SDL_Rect){x * main_tile_size, y * main_tile_size, main_tile_size, main_tile_size};
        
        // Draw thicker border with player color
        if (player == 'X') {
            SDL_SetRenderDrawColor(renderer, 0, 0, 255, SDL_ALPHA_OPAQUE);
        } else if (player == 'O') {
            SDL_SetRenderDrawColor(renderer, 255, 0, 0, SDL_ALPHA_OPAQUE);
        }
        for (int i = 0; i < 8; i++) { // Thicker border
            SDL_RenderDrawRect(renderer, &symbol_rect);
            symbol_rect.x += 1;
            symbol_rect.y += 1;
            symbol_rect.w -= 2;
            symbol_rect.h -= 2;
        }
    }

    if (player == 'X') {
        SDL_SetRenderDrawColor(renderer, 0, 0, 255, SDL_ALPHA_OPAQUE);
        SDL_RenderDrawLine(renderer, symbol_rect.x, symbol_rect.y, symbol_rect.x + symbol_rect.w, symbol_rect.y + symbol_rect.h);
        SDL_RenderDrawLine(renderer, symbol_rect.x, symbol_rect.y + symbol_rect.h, symbol_rect.x + symbol_rect.w, symbol_rect.y);
    } else if (player == 'O') {
        SDL_SetRenderDrawColor(renderer, 255, 0, 0, SDL_ALPHA_OPAQUE);
        SDL_RenderDrawRect(renderer, &symbol_rect);
    }
}

void render_board(SDL_Renderer *renderer, char board[SIZE][SIZE][SUB_SIZE][SUB_SIZE], char overallBoard[SIZE][SIZE]) {
    for (int i = 0; i < SIZE; i++) {
        for (int j = 0; j < SIZE; j++) {
            if (overallBoard[i][j] != '.') {
                // If a player has won the sub-board, render their symbol across the entire main board tile
                draw_symbol(renderer, overallBoard[i][j], i, j, true);
            } else {
                for (int k = 0; k < SUB_SIZE; k++) {
                    for (int l = 0; l < SUB_SIZE; l++) {
                        char cell_value = board[i][j][k][l];
                        if (cell_value != '.') {
                            draw_symbol(renderer, cell_value, (i * SUB_SIZE + k), (j * SUB_SIZE + l), false);
                        }
                    }
                }
            }
        }
    }
}

bool handle_mouse_click(char board[SIZE][SIZE][SUB_SIZE][SUB_SIZE], char overallBoard[SIZE][SIZE], int *nextBoardRow, int *nextBoardCol, Player *currentPlayer, int x, int y) {
    int cell_size = WINDOW_WIDTH / (SIZE * SUB_SIZE);
    int grid_x = x / cell_size;
    int grid_y = y / cell_size;

    int subgrid_x = grid_x / SUB_SIZE;
    int subgrid_y = grid_y / SUB_SIZE;

    int cell_x = grid_x % SUB_SIZE;
    int cell_y = grid_y % SUB_SIZE;

    // Ensure the move is valid (within the correct sub-grid and empty cell)
    if ((*nextBoardRow != -1 && *nextBoardCol != -1 && (subgrid_x != *nextBoardRow || subgrid_y != *nextBoardCol)) ||
        board[subgrid_x][subgrid_y][cell_x][cell_y] != '.' ||
        overallBoard[subgrid_x][subgrid_y] != '.') {
        return false;
    }

    // Place the player's symbol in the selected cell
    board[subgrid_x][subgrid_y][cell_x][cell_y] = currentPlayer->symbol;

    // Check if the move won the sub-grid
    if (checkWin(board[subgrid_x][subgrid_y], currentPlayer->symbol)) {
        overallBoard[subgrid_x][subgrid_y] = currentPlayer->symbol;
    }

    // Determine the next board the opponent must play in
    if (overallBoard[cell_x][cell_y] == '.') {
        *nextBoardRow = cell_x;
        *nextBoardCol = cell_y;
    } else {
        *nextBoardRow = -1;
        *nextBoardCol = -1;
    }

    return true;
}

void render_button(SDL_Renderer *renderer, Button button, TTF_Font *font, SDL_Color color) {
    SDL_SetRenderDrawColor(renderer, 200, 200, 200, SDL_ALPHA_OPAQUE);
    SDL_RenderFillRect(renderer, &button.rect);
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, SDL_ALPHA_OPAQUE);
    SDL_RenderDrawRect(renderer, &button.rect);
    render_text(renderer, button.label, button.rect.x + 10, button.rect.y + 10, color, font);
}

int main(int argc, char *argv[]) {
    SDL_Init(SDL_INIT_VIDEO);
    TTF_Init();
    SDL_Window *window = SDL_CreateWindow("Ultimate Tic-Tac-Toe", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, WINDOW_WIDTH, WINDOW_HEIGHT, SDL_WINDOW_SHOWN);
    SDL_Renderer *renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED);

    TTF_Font *font = TTF_OpenFont("C:/Users/jerit/OneDrive/Desktop/C/Roboto-Medium.ttf", 24);
    if (!font) {
        printf("TTF_OpenFont: %s\n", TTF_GetError());
        return 1;
    }

    char board[SIZE][SIZE][SUB_SIZE][SUB_SIZE];
    char overallBoard[SIZE][SIZE];
    int nextBoardRow = -1, nextBoardCol = -1;
    bool gameOver = false;
    GameState gameState = START;

    Player player1 = {"Player 1", 'X'};
    Player player2 = {"Player 2", 'O'};
    Player *currentPlayer = &player1;

    initializeBoard(board, overallBoard);

    Button startButton = create_button("Start Game", WINDOW_WIDTH / 2 - 100, WINDOW_HEIGHT / 2 - 50, 200, 50);
    Button restartButton = create_button("Restart", WINDOW_WIDTH / 2 - 100, WINDOW_HEIGHT / 2 + 50, 200, 50);
    Button exitButton = create_button("Exit", WINDOW_WIDTH / 2 - 100, WINDOW_HEIGHT / 2 + 120, 200, 50);

    bool running = true;
    SDL_Event event;

    while (running) {
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_QUIT) {
                running = false;
            } else if (event.type == SDL_MOUSEBUTTONDOWN) {
                int mouseX = event.button.x;
                int mouseY = event.button.y;

                if (gameState == START) {
                    if (SDL_PointInRect(&(SDL_Point){mouseX, mouseY}, &startButton.rect)) {
                        gameState = PLAYING;
                    } else if (SDL_PointInRect(&(SDL_Point){mouseX, mouseY}, &exitButton.rect)) {
                        running = false;
                    }
                } else if (gameState == PLAYING) {
                    if (!gameOver && handle_mouse_click(board, overallBoard, &nextBoardRow, &nextBoardCol, currentPlayer, mouseX, mouseY)) {
                        // Check for overall win
                        if (checkOverallWin(overallBoard, currentPlayer->symbol)) {
                            gameOver = true;
                        } else {
                            // Switch to the next player
                            currentPlayer = (currentPlayer == &player1) ? &player2 : &player1;
                        }
                    }
                } else if (gameState == GAME_OVER) {
                    if (SDL_PointInRect(&(SDL_Point){mouseX, mouseY}, &restartButton.rect)) {
                        // Restart the game
                        initializeBoard(board, overallBoard);
                        nextBoardRow = -1;
                        nextBoardCol = -1;
                        currentPlayer = &player1;
                        gameOver = false;
                        gameState = PLAYING;
                    } else if (SDL_PointInRect(&(SDL_Point){mouseX, mouseY}, &exitButton.rect)) {
                        running = false;
                    }
                }
            }
        }

        SDL_SetRenderDrawColor(renderer, 255, 255, 255, SDL_ALPHA_OPAQUE);
        SDL_RenderClear(renderer);

        if (gameState == START) {
            SDL_Color black = {0, 0, 0};
            render_text(renderer, "Ultimate Tic-Tac-Toe", WINDOW_WIDTH / 2 - 120, WINDOW_HEIGHT / 2 - 150, black, font);
            render_button(renderer, startButton, font, black);
            render_button(renderer, exitButton, font, black);
        } else if (gameState == PLAYING) {
            render_grid(renderer, nextBoardRow, nextBoardCol);
            render_board(renderer, board, overallBoard);

            // Display current player's turn
            SDL_Color black = {0, 0, 0};
            char playerTurn[100];
            snprintf(playerTurn, sizeof(playerTurn), "Current Player: %s (%c)", currentPlayer->name, currentPlayer->symbol);
            render_text(renderer, playerTurn, 10, 10, black, font);

            if (gameOver) {
                gameState = GAME_OVER;
            }
        } else if (gameState == GAME_OVER) {
            SDL_Color black = {0, 0, 0};
            SDL_Color red = {255, 0, 0};

            // Display "Game Over" title
            render_text(renderer, "Game Over!", WINDOW_WIDTH / 2 - 70, WINDOW_HEIGHT / 2 - 150, red, font);

            // Display winner or draw message
            if (gameOver) {
                char resultMessage[100];
                snprintf(resultMessage, sizeof(resultMessage), "%s Wins!", currentPlayer->name);
                render_text(renderer, resultMessage, WINDOW_WIDTH / 2 - 70, WINDOW_HEIGHT / 2 - 100, black, font);
            } else {
                render_text(renderer, "It's a Draw!", WINDOW_WIDTH / 2 - 70, WINDOW_HEIGHT / 2 - 100, black, font);
            }

            // Render restart and exit buttons
            render_button(renderer, restartButton, font, black);
            render_button(renderer, exitButton, font, black);
        }

        SDL_RenderPresent(renderer);
    }

    TTF_CloseFont(font);
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    TTF_Quit();
    SDL_Quit();

    return 0;
}
