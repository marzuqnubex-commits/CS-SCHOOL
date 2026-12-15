#include <stdio.h>
#include <stdbool.h>
#include <stdlib.h>
#include <allegro5/allegro.h>
#include <allegro5/allegro_primitives.h>
#include <allegro5/allegro_font.h>
#include <allegro5/allegro_ttf.h>
#include <allegro5/allegro_image.h>

const int SCREEN_WIDTH = 800;
const int SCREEN_HEIGHT = 600;
const int SQUARE_SIZE = 64;
const int BOARD_START_X = 144;
const int BOARD_START_Y = 44;

// positive = white, negative = black
// 1=pawn, 2=rook, 3=knight, 4=bishop, 5=queen, 6=king
int chessBoard[8][8] = {
    {-2, -3, -4, -5, -6, -4, -3, -2},
    {-1, -1, -1, -1, -1, -1, -1, -1},
    { 0,  0,  0,  0,  0,  0,  0,  0},
    { 0,  0,  0,  0,  0,  0,  0,  0},
    { 0,  0,  0,  0,  0,  0,  0,  0},
    { 0,  0,  0,  0,  0,  0,  0,  0},
    { 1,  1,  1,  1,  1,  1,  1,  1},
    { 2,  3,  4,  5,  6,  4,  3,  2}
};

ALLEGRO_BITMAP *whitePieceImages[7];
ALLEGRO_BITMAP *blackPieceImages[7];
ALLEGRO_BITMAP *whiteFlippedImages[7];
ALLEGRO_BITMAP *blackFlippedImages[7];

void resetBoard();
void saveGame(int playerTurn);
bool loadGame(int *playerTurn);
void loadPieceImages();
void destroyPieceImages();
void drawMenu(int menuSelection, ALLEGRO_FONT *gameFont, ALLEGRO_FONT *titleFont);
void drawRules(ALLEGRO_FONT *gameFont, ALLEGRO_FONT *titleFont);
void drawAncientBoard();
void drawPieces(ALLEGRO_FONT *gameFont, int playerTurn, int selectedRow, int selectedCol);
bool isPathClear(int startRow, int startCol, int targetRow, int targetCol);
bool isValidMove(int startRow, int startCol, int targetRow, int targetCol);

int main() {
    al_init();
    al_install_keyboard();
    al_install_mouse();
    al_init_primitives_addon();
    al_init_font_addon();
    al_init_ttf_addon();
    al_init_image_addon();

    ALLEGRO_DISPLAY *display = al_create_display(SCREEN_WIDTH, SCREEN_HEIGHT);
    ALLEGRO_FONT *gameFont = al_create_builtin_font();
    ALLEGRO_FONT *titleFont = al_load_ttf_font("ancient.ttf", 48, 0);
    if (titleFont == NULL) titleFont = gameFont;

    loadPieceImages();

    ALLEGRO_KEYBOARD_STATE keyboardState;
    ALLEGRO_MOUSE_STATE mouseState;

    // 0 = menu, 1 = game, 2 = rules
    int gameState = 0;
    int menuSelection = 0;
    int saveMessageTimer = 0;
    int playerTurn = 1; // 1 = white, -1 = black
    int selectedRow = -1;
    int selectedCol = -1;
    bool exitGame = false;
    bool keyPressed = false;
    bool mouseClicked = false;

    while (!exitGame) {
        al_get_keyboard_state(&keyboardState);
        al_get_mouse_state(&mouseState);

        if (al_key_down(&keyboardState, ALLEGRO_KEY_ESCAPE)) {
            if (!keyPressed) {
                if (gameState == 0) {
                    exitGame = true;
                } else {
                    gameState = 0;
                    selectedRow = -1;
                    selectedCol = -1;
                }
                keyPressed = true;
            }
        } else if (gameState == 0) {
            if (al_key_down(&keyboardState, ALLEGRO_KEY_UP) || al_key_down(&keyboardState, ALLEGRO_KEY_W)) {
                if (!keyPressed) {
                    menuSelection--;
                    if (menuSelection < 0) menuSelection = 3;
                    keyPressed = true;
                }
            } else if (al_key_down(&keyboardState, ALLEGRO_KEY_DOWN) || al_key_down(&keyboardState, ALLEGRO_KEY_S)) {
                if (!keyPressed) {
                    menuSelection++;
                    if (menuSelection > 3) menuSelection = 0;
                    keyPressed = true;
                }
            } else if (al_key_down(&keyboardState, ALLEGRO_KEY_ENTER)) {
                if (!keyPressed) {
                    if (menuSelection == 0) {
                        resetBoard();
                        playerTurn = 1;
                        selectedRow = -1;
                        selectedCol = -1;
                        gameState = 1;
                    }
                    if (menuSelection == 1) {
                        if (loadGame(&playerTurn)) {
                            selectedRow = -1;
                            selectedCol = -1;
                            gameState = 1;
                        }
                    }
                    if (menuSelection == 2) gameState = 2;
                    if (menuSelection == 3) exitGame = true;
                    keyPressed = true;
                }
            } else {
                keyPressed = false;
            }

            if (mouseState.x >= 275 && mouseState.x <= 525) {
                if (mouseState.y >= 210 && mouseState.y <= 260) menuSelection = 0;
                if (mouseState.y >= 285 && mouseState.y <= 335) menuSelection = 1;
                if (mouseState.y >= 360 && mouseState.y <= 410) menuSelection = 2;
                if (mouseState.y >= 435 && mouseState.y <= 485) menuSelection = 3;
            }

            if (mouseState.buttons & 1) {
                if (!mouseClicked && mouseState.x >= 275 && mouseState.x <= 525) {
                    if (mouseState.y >= 210 && mouseState.y <= 260) {
                        resetBoard();
                        playerTurn = 1;
                        selectedRow = -1;
                        selectedCol = -1;
                        gameState = 1;
                    }
                    if (mouseState.y >= 285 && mouseState.y <= 335) {
                        if (loadGame(&playerTurn)) {
                            selectedRow = -1;
                            selectedCol = -1;
                            gameState = 1;
                        }
                    }
                    if (mouseState.y >= 360 && mouseState.y <= 410) gameState = 2;
                    if (mouseState.y >= 435 && mouseState.y <= 485) exitGame = true;
                    mouseClicked = true;
                }
            } else {
                mouseClicked = false;
            }
        } else if (gameState == 1) {
            if (al_key_down(&keyboardState, ALLEGRO_KEY_S)) {
                if (!keyPressed) {
                    saveGame(playerTurn);
                    saveMessageTimer = 90;
                    keyPressed = true;
                }
            } else {
                keyPressed = false;
            }

            if (mouseState.buttons & 1) {
                if (!mouseClicked) {
                    if (mouseState.x >= BOARD_START_X && mouseState.x < BOARD_START_X + 512 &&
                        mouseState.y >= BOARD_START_Y && mouseState.y < BOARD_START_Y + 512) {
                        
                        int clickedCol = (mouseState.x - BOARD_START_X) / SQUARE_SIZE;
                        int clickedRow = (mouseState.y - BOARD_START_Y) / SQUARE_SIZE;

                        // flip board coordinates when it is black's turn
                        if (playerTurn == -1) {
                            clickedRow = 7 - clickedRow;
                            clickedCol = 7 - clickedCol;
                        }

                        if (selectedRow == -1) {
                            if ((playerTurn == 1 && chessBoard[clickedRow][clickedCol] > 0) ||
                                (playerTurn == -1 && chessBoard[clickedRow][clickedCol] < 0)) {
                                selectedRow = clickedRow;
                                selectedCol = clickedCol;
                            }
                        } else {
                            if (clickedRow == selectedRow && clickedCol == selectedCol) {
                                selectedRow = -1;
                                selectedCol = -1;
                            } else if ((playerTurn == 1 && chessBoard[clickedRow][clickedCol] > 0) ||
                                       (playerTurn == -1 && chessBoard[clickedRow][clickedCol] < 0)) {
                                selectedRow = clickedRow;
                                selectedCol = clickedCol;
                            } else if (isValidMove(selectedRow, selectedCol, clickedRow, clickedCol)) {
                                chessBoard[clickedRow][clickedCol] = chessBoard[selectedRow][selectedCol];
                                chessBoard[selectedRow][selectedCol] = 0;

                                // pawn promotion
                                if (chessBoard[clickedRow][clickedCol] == 1 && clickedRow == 0) {
                                    chessBoard[clickedRow][clickedCol] = 5;
                                }
                                if (chessBoard[clickedRow][clickedCol] == -1 && clickedRow == 7) {
                                    chessBoard[clickedRow][clickedCol] = -5;
                                }

                                playerTurn = -playerTurn;
                                selectedRow = -1;
                                selectedCol = -1;
                            }
                        }
                    }
                    mouseClicked = true;
                }
            } else {
                mouseClicked = false;
            }
        } else {
            keyPressed = false;
        }

        if (gameState == 0) {
            drawMenu(menuSelection, gameFont, titleFont);
        } else if (gameState == 1) {
            drawAncientBoard();
            drawPieces(gameFont, playerTurn, selectedRow, selectedCol);

            if (playerTurn == 1) {
                al_draw_text(gameFont, al_map_rgb(242, 230, 201), SCREEN_WIDTH / 2, 15, ALLEGRO_ALIGN_CENTER, "WHITE'S TURN");
            } else {
                al_draw_text(gameFont, al_map_rgb(212, 155, 56), SCREEN_WIDTH / 2, 15, ALLEGRO_ALIGN_CENTER, "BLACK'S TURN");
            }

            al_draw_text(gameFont, al_map_rgb(200, 160, 60), SCREEN_WIDTH / 2, 575, ALLEGRO_ALIGN_CENTER, "Press S to Save  |  ESC for Menu");
            if (saveMessageTimer > 0) {
                al_draw_text(gameFont, al_map_rgb(225, 180, 70), SCREEN_WIDTH / 2, 560, ALLEGRO_ALIGN_CENTER, "GAME SAVED!");
                saveMessageTimer--;
            }
        } else if (gameState == 2) {
            drawRules(gameFont, titleFont);
        }

        al_flip_display();
        al_rest(1.0 / 60.0);
    }

    destroyPieceImages();
    if (titleFont != gameFont) al_destroy_font(titleFont);
    al_destroy_font(gameFont);
    al_destroy_display(display);

    return 0;
}

void resetBoard() {
    int startingBoard[8][8] = {
        {-2, -3, -4, -5, -6, -4, -3, -2},
        {-1, -1, -1, -1, -1, -1, -1, -1},
        { 0,  0,  0,  0,  0,  0,  0,  0},
        { 0,  0,  0,  0,  0,  0,  0,  0},
        { 0,  0,  0,  0,  0,  0,  0,  0},
        { 0,  0,  0,  0,  0,  0,  0,  0},
        { 1,  1,  1,  1,  1,  1,  1,  1},
        { 2,  3,  4,  5,  6,  4,  3,  2}
    };

    for (int row = 0; row < 8; row++) {
        for (int col = 0; col < 8; col++) {
            chessBoard[row][col] = startingBoard[row][col];
        }
    }
}

void saveGame(int playerTurn) {
    FILE *saveFile = fopen("savegame.txt", "w");
    if (saveFile != NULL) {
        fprintf(saveFile, "%d\n", playerTurn);
        for (int row = 0; row < 8; row++) {
            for (int col = 0; col < 8; col++) {
                fprintf(saveFile, "%d ", chessBoard[row][col]);
            }
            fprintf(saveFile, "\n");
        }
        fclose(saveFile);
    }
}

bool loadGame(int *playerTurn) {
    FILE *saveFile = fopen("savegame.txt", "r");
    if (saveFile == NULL) return false;

    fscanf(saveFile, "%d", playerTurn);
    for (int row = 0; row < 8; row++) {
        for (int col = 0; col < 8; col++) {
            fscanf(saveFile, "%d", &chessBoard[row][col]);
        }
    }
    fclose(saveFile);
    return true;
}

void loadPieceImages() {
    whitePieceImages[1] = al_load_bitmap("w_pawn_flip.png");
    whitePieceImages[2] = al_load_bitmap("w_rook_flip.png");
    whitePieceImages[3] = al_load_bitmap("w_knight_flip.png");
    whitePieceImages[4] = al_load_bitmap("w_bishop_flip.png");
    whitePieceImages[5] = al_load_bitmap("w_queen_flip.png");
    whitePieceImages[6] = al_load_bitmap("w_king_flip.png");

    blackPieceImages[1] = al_load_bitmap("b_pawn.png");
    blackPieceImages[2] = al_load_bitmap("b_rook.png");
    blackPieceImages[3] = al_load_bitmap("b_knight.png");
    blackPieceImages[4] = al_load_bitmap("b_bishop.png");
    blackPieceImages[5] = al_load_bitmap("b_queen.png");
    blackPieceImages[6] = al_load_bitmap("b_king.png");

    whiteFlippedImages[1] = al_load_bitmap("w_pawn.png");
    whiteFlippedImages[2] = al_load_bitmap("w_rook.png");
    whiteFlippedImages[3] = al_load_bitmap("w_knight.png");
    whiteFlippedImages[4] = al_load_bitmap("w_bishop.png");
    whiteFlippedImages[5] = al_load_bitmap("w_queen.png");
    whiteFlippedImages[6] = al_load_bitmap("w_king.png");

    blackFlippedImages[1] = al_load_bitmap("b_pawn_flip.png");
    blackFlippedImages[2] = al_load_bitmap("b_rook_flip.png");
    blackFlippedImages[3] = al_load_bitmap("b_knight_flip.png");
    blackFlippedImages[4] = al_load_bitmap("b_bishop_flip.png");
    blackFlippedImages[5] = al_load_bitmap("b_queen_flip.png");
    blackFlippedImages[6] = al_load_bitmap("b_king_flip.png");
}

void destroyPieceImages() {
    for (int index = 1; index <= 6; index++) {
        if (whitePieceImages[index] != NULL) al_destroy_bitmap(whitePieceImages[index]);
        if (blackPieceImages[index] != NULL) al_destroy_bitmap(blackPieceImages[index]);
        if (whiteFlippedImages[index] != NULL) al_destroy_bitmap(whiteFlippedImages[index]);
        if (blackFlippedImages[index] != NULL) al_destroy_bitmap(blackFlippedImages[index]);
    }
}

void drawMenu(int menuSelection, ALLEGRO_FONT *gameFont, ALLEGRO_FONT *titleFont) {
    al_clear_to_color(al_map_rgb(24, 18, 14));
    al_draw_rectangle(40, 40, SCREEN_WIDTH - 40, SCREEN_HEIGHT - 40, al_map_rgb(200, 160, 60), 4);
    al_draw_text(titleFont, al_map_rgb(200, 160, 60), SCREEN_WIDTH / 2, 110, ALLEGRO_ALIGN_CENTER, "ANCIENT CHESS");

    char menuOptions[4][20] = {"NEW GAME", "LOAD GAME", "RULES", "EXIT"};
    for (int index = 0; index < 4; index++) {
        int buttonY = 210 + (index * 75);
        if (menuSelection == index) {
            al_draw_filled_rectangle(275, buttonY, 525, buttonY + 50, al_map_rgb(200, 160, 60));
            al_draw_text(gameFont, al_map_rgb(24, 18, 14), SCREEN_WIDTH / 2, buttonY + 20, ALLEGRO_ALIGN_CENTER, menuOptions[index]);
        } else {
            al_draw_filled_rectangle(275, buttonY, 525, buttonY + 50, al_map_rgb(55, 45, 38));
            al_draw_rectangle(275, buttonY, 525, buttonY + 50, al_map_rgb(200, 160, 60), 2);
            al_draw_text(gameFont, al_map_rgb(218, 192, 148), SCREEN_WIDTH / 2, buttonY + 20, ALLEGRO_ALIGN_CENTER, menuOptions[index]);
        }
    }
}

void drawRules(ALLEGRO_FONT *gameFont, ALLEGRO_FONT *titleFont) {
    al_clear_to_color(al_map_rgb(24, 18, 14));
    al_draw_rectangle(40, 40, SCREEN_WIDTH - 40, SCREEN_HEIGHT - 40, al_map_rgb(200, 160, 60), 4);
    al_draw_text(titleFont, al_map_rgb(200, 160, 60), SCREEN_WIDTH / 2, 80, ALLEGRO_ALIGN_CENTER, "GAME RULES");
    al_draw_text(gameFont, al_map_rgb(200, 160, 60), SCREEN_WIDTH / 2, 150, ALLEGRO_ALIGN_CENTER, "GOAL: Capture the enemy King. White moves first.");
    al_draw_text(gameFont, al_map_rgb(218, 192, 148), SCREEN_WIDTH / 2, 180, ALLEGRO_ALIGN_CENTER, "CONTROLS: Click a piece, then click a square to move.");
    al_draw_text(gameFont, al_map_rgb(218, 192, 148), SCREEN_WIDTH / 2, 235, ALLEGRO_ALIGN_CENTER, "PAWN: Forward 1 (or 2 on first move). Captures diagonally.");
    al_draw_text(gameFont, al_map_rgb(218, 192, 148), SCREEN_WIDTH / 2, 270, ALLEGRO_ALIGN_CENTER, "ROOK: Any number of squares straight.");
    al_draw_text(gameFont, al_map_rgb(218, 192, 148), SCREEN_WIDTH / 2, 305, ALLEGRO_ALIGN_CENTER, "KNIGHT: L-shape (2 squares one way, 1 square sideways).");
    al_draw_text(gameFont, al_map_rgb(218, 192, 148), SCREEN_WIDTH / 2, 340, ALLEGRO_ALIGN_CENTER, "BISHOP: Any number of squares diagonally.");
    al_draw_text(gameFont, al_map_rgb(218, 192, 148), SCREEN_WIDTH / 2, 375, ALLEGRO_ALIGN_CENTER, "QUEEN: Any number of squares in any direction.");
    al_draw_text(gameFont, al_map_rgb(218, 192, 148), SCREEN_WIDTH / 2, 410, ALLEGRO_ALIGN_CENTER, "KING: 1 square in any direction.");
    al_draw_text(gameFont, al_map_rgb(200, 160, 60), SCREEN_WIDTH / 2, 500, ALLEGRO_ALIGN_CENTER, "Press ESC to go back");
}

void drawAncientBoard() {
    int boardRight = BOARD_START_X + 512;
    int boardBottom = BOARD_START_Y + 512;

    al_clear_to_color(al_map_rgb(24, 18, 14));

    al_draw_filled_circle(60, 60, 140, al_map_rgb(45, 30, 18));
    al_draw_filled_circle(SCREEN_WIDTH - 60, 60, 140, al_map_rgb(45, 30, 18));

    al_draw_filled_rectangle(BOARD_START_X - 24, BOARD_START_Y - 24, boardRight + 24, boardBottom + 24, al_map_rgb(55, 45, 38));
    al_draw_rectangle(BOARD_START_X - 24, BOARD_START_Y - 24, boardRight + 24, boardBottom + 24, al_map_rgb(20, 15, 12), 3);

    al_draw_filled_rectangle(BOARD_START_X - 8, BOARD_START_Y - 8, boardRight + 8, boardBottom + 8, al_map_rgb(195, 150, 50));
    al_draw_filled_circle(BOARD_START_X - 15, BOARD_START_Y - 15, 5, al_map_rgb(225, 180, 70));
    al_draw_filled_circle(boardRight + 15, BOARD_START_Y - 15, 5, al_map_rgb(225, 180, 70));
    al_draw_filled_circle(BOARD_START_X - 15, boardBottom + 15, 5, al_map_rgb(225, 180, 70));
    al_draw_filled_circle(boardRight + 15, boardBottom + 15, 5, al_map_rgb(225, 180, 70));

    for (int row = 0; row < 8; row++) {
        for (int col = 0; col < 8; col++) {
            int squareX = BOARD_START_X + (col * SQUARE_SIZE);
            int squareY = BOARD_START_Y + (row * SQUARE_SIZE);

            if ((row + col) % 2 == 0) {
                al_draw_filled_rectangle(squareX, squareY, squareX + SQUARE_SIZE, squareY + SQUARE_SIZE, al_map_rgb(218, 192, 148));
            } else {
                al_draw_filled_rectangle(squareX, squareY, squareX + SQUARE_SIZE, squareY + SQUARE_SIZE, al_map_rgb(115, 62, 42));
            }

            al_draw_rectangle(squareX, squareY, squareX + SQUARE_SIZE, squareY + SQUARE_SIZE, al_map_rgb(45, 30, 22), 1);
        }
    }
}

void drawPieces(ALLEGRO_FONT *gameFont, int playerTurn, int selectedRow, int selectedCol) {
    char pieceLetters[7][2] = {"", "P", "R", "N", "B", "Q", "K"};

    for (int screenRow = 0; screenRow < 8; screenRow++) {
        for (int screenCol = 0; screenCol < 8; screenCol++) {
            int boardRow = screenRow;
            int boardCol = screenCol;

            if (playerTurn == -1) {
                boardRow = 7 - screenRow;
                boardCol = 7 - screenCol;
            }

            int squareX = BOARD_START_X + (screenCol * SQUARE_SIZE);
            int squareY = BOARD_START_Y + (screenRow * SQUARE_SIZE);

            if (boardRow == selectedRow && boardCol == selectedCol) {
                al_draw_rectangle(squareX + 3, squareY + 3, squareX + SQUARE_SIZE - 3, squareY + SQUARE_SIZE - 3, al_map_rgb(240, 200, 60), 4);
            }

            int pieceValue = chessBoard[boardRow][boardCol];

            if (pieceValue > 0) {
                ALLEGRO_BITMAP *pieceSprite = whitePieceImages[pieceValue];
                if (playerTurn == -1 && whiteFlippedImages[pieceValue] != NULL) {
                    pieceSprite = whiteFlippedImages[pieceValue];
                }

                if (pieceSprite != NULL) {
                    al_draw_scaled_bitmap(pieceSprite, 0, 0, al_get_bitmap_width(pieceSprite), al_get_bitmap_height(pieceSprite),
                                          squareX + 4, squareY + 4, SQUARE_SIZE - 8, SQUARE_SIZE - 8, 0);
                } else {
                    al_draw_filled_circle(squareX + 32, squareY + 32, 22, al_map_rgb(242, 230, 201));
                    al_draw_circle(squareX + 32, squareY + 32, 22, al_map_rgb(38, 26, 18), 2);
                    al_draw_text(gameFont, al_map_rgb(38, 26, 18), squareX + 32, squareY + 28, ALLEGRO_ALIGN_CENTER, pieceLetters[pieceValue]);
                }
            } else if (pieceValue < 0) {
                int pieceType = -pieceValue;
                ALLEGRO_BITMAP *pieceSprite = blackPieceImages[pieceType];
                if (playerTurn == -1 && blackFlippedImages[pieceType] != NULL) {
                    pieceSprite = blackFlippedImages[pieceType];
                }

                if (pieceSprite != NULL) {
                    al_draw_scaled_bitmap(pieceSprite, 0, 0, al_get_bitmap_width(pieceSprite), al_get_bitmap_height(pieceSprite),
                                          squareX + 4, squareY + 4, SQUARE_SIZE - 8, SQUARE_SIZE - 8, 0);
                } else {
                    al_draw_filled_circle(squareX + 32, squareY + 32, 22, al_map_rgb(43, 40, 48));
                    al_draw_circle(squareX + 32, squareY + 32, 22, al_map_rgb(212, 155, 56), 2);
                    al_draw_text(gameFont, al_map_rgb(212, 155, 56), squareX + 32, squareY + 28, ALLEGRO_ALIGN_CENTER, pieceLetters[pieceType]);
                }
            }
        }
    }
}

// checks if squares between start and target are empty
bool isPathClear(int startRow, int startCol, int targetRow, int targetCol) {
    int rowStep = 0;
    int colStep = 0;
    if (targetRow > startRow) rowStep = 1;
    if (targetRow < startRow) rowStep = -1;
    if (targetCol > startCol) colStep = 1;
    if (targetCol < startCol) colStep = -1;

    int currentRow = startRow + rowStep;
    int currentCol = startCol + colStep;

    while (currentRow != targetRow || currentCol != targetCol) {
        if (chessBoard[currentRow][currentCol] != 0) return false;
        currentRow += rowStep;
        currentCol += colStep;
    }
    return true;
}

bool isValidMove(int startRow, int startCol, int targetRow, int targetCol) {
    int movingPiece = chessBoard[startRow][startCol];
    int targetPiece = chessBoard[targetRow][targetCol];
    int rowChange = targetRow - startRow;
    int colChange = targetCol - startCol;
    int rowDistance = abs(rowChange);
    int colDistance = abs(colChange);

    // white pawn
    if (movingPiece == 1) {
        if (colChange == 0 && targetPiece == 0) {
            if (rowChange == -1) return true;
            if (startRow == 6 && rowChange == -2 && chessBoard[5][startCol] == 0) return true;
        }
        if (colDistance == 1 && rowChange == -1 && targetPiece < 0) return true;
        return false;
    }

    // black pawn
    if (movingPiece == -1) {
        if (colChange == 0 && targetPiece == 0) {
            if (rowChange == 1) return true;
            if (startRow == 1 && rowChange == 2 && chessBoard[2][startCol] == 0) return true;
        }
        if (colDistance == 1 && rowChange == 1 && targetPiece > 0) return true;
        return false;
    }

    int pieceType = abs(movingPiece);

    if (pieceType == 2) { // rook
        if (rowChange == 0 || colChange == 0) return isPathClear(startRow, startCol, targetRow, targetCol);
        return false;
    }
    if (pieceType == 3) { // knight
        if ((rowDistance == 2 && colDistance == 1) || (rowDistance == 1 && colDistance == 2)) return true;
        return false;
    }
    if (pieceType == 4) { // bishop
        if (rowDistance == colDistance) return isPathClear(startRow, startCol, targetRow, targetCol);
        return false;
    }
    if (pieceType == 5) { // queen
        if (rowChange == 0 || colChange == 0 || rowDistance == colDistance) return isPathClear(startRow, startCol, targetRow, targetCol);
        return false;
    }
    if (pieceType == 6) { // king
        if (rowDistance <= 1 && colDistance <= 1) return true;
        return false;
    }

    return false;
}