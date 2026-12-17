#include <stdio.h>
#include <stdbool.h>
#include <stdlib.h>
#include <allegro5/allegro.h>
#include <allegro5/allegro_primitives.h>
#include <allegro5/allegro_font.h>
#include <allegro5/allegro_ttf.h>
#include <allegro5/allegro_image.h>
#include <allegro5/allegro_audio.h>
#include <allegro5/allegro_acodec.h>

const int SCREEN_WIDTH = 800;
const int SCREEN_HEIGHT = 600;
const int SQUARE_SIZE = 64;
const int BOARD_START_X = 144;
const int BOARD_START_Y = 44;

// Represents a single row and column position on the board
struct Square {
    int row;
    int col;
};

// Represents one chess piece sitting on a square
struct Piece {
    int type;       // 0=empty, 1=pawn, 2=rook, 3=knight, 4=bishop, 5=queen, 6=king
    int color;      // 0=none, 1=white, -1=black
    bool hasMoved;  // used for pawn 2-square start and castling
};

// Stores all main data for the current game session
struct GameData {
    struct Piece board[8][8];
    int playerTurn;          // 1 = white, -1 = black
    int gameState;           // 0 = menu, 1 = playing, 2 = rules
    int winner;              // 0 = playing, 1 = white wins, -1 = black wins, 2 = draw
    struct Square selected;  // currently clicked square (-1, -1 if none)
    struct Square enPassant; // empty square behind a pawn that just jumped 2 spaces
};

// Image arrays for normal view (White's turn) and flipped view (Black's turn)
ALLEGRO_BITMAP *whitePieceImages[7];
ALLEGRO_BITMAP *blackPieceImages[7];
ALLEGRO_BITMAP *whiteFlippedImages[7];
ALLEGRO_BITMAP *blackFlippedImages[7];

// Sound effect pointers
ALLEGRO_SAMPLE *moveSound = NULL;
ALLEGRO_SAMPLE *captureSound = NULL;
ALLEGRO_SAMPLE *checkSound = NULL;

void resetBoard(struct GameData *game);
void saveGame(struct GameData *game);
bool loadGame(struct GameData *game);
void loadPieceImages();
void destroyPieceImages();
void loadSounds();
void destroySounds();
void drawMenu(int menuSelection, ALLEGRO_FONT *gameFont, ALLEGRO_FONT *titleFont);
void drawRules(ALLEGRO_FONT *gameFont, ALLEGRO_FONT *titleFont);
void drawAncientBoard();
void drawPieces(struct GameData *game, ALLEGRO_FONT *gameFont);
bool isPathClear(struct GameData *game, struct Square start, struct Square target);
bool isValidPieceMove(struct GameData *game, struct Square start, struct Square target);
bool isKingInCheck(struct GameData *game, int kingColor);
bool isLegalMove(struct GameData *game, struct Square start, struct Square target);
bool hasAnyLegalMoves(struct GameData *game, int playerColor);

// Main function: starts Allegro, runs the game loop, handles input, and cleans up memory
int main() {
    al_init();
    al_install_keyboard();
    al_install_mouse();
    al_init_primitives_addon();
    al_init_font_addon();
    al_init_ttf_addon();
    al_init_image_addon();
    al_install_audio();
    al_init_acodec_addon();
    al_reserve_samples(4); // allows up to 4 sound effects to play at once

    ALLEGRO_DISPLAY *display = al_create_display(SCREEN_WIDTH, SCREEN_HEIGHT);
    ALLEGRO_FONT *gameFont = al_create_builtin_font();
    ALLEGRO_FONT *titleFont = al_load_ttf_font("ancient.ttf", 48, 0);
    if (titleFont == NULL) titleFont = gameFont;

    loadPieceImages();
    loadSounds();

    ALLEGRO_KEYBOARD_STATE keyboardState;
    ALLEGRO_MOUSE_STATE mouseState;

    struct GameData game;
    resetBoard(&game);
    game.gameState = 0;

    int menuSelection = 0;
    int saveMessageTimer = 0;
    bool exitGame = false;
    bool keyPressed = false;
    bool mouseClicked = false;

    while (!exitGame) {
        al_get_keyboard_state(&keyboardState);
        al_get_mouse_state(&mouseState);

        if (al_key_down(&keyboardState, ALLEGRO_KEY_ESCAPE)) {
            if (!keyPressed) {
                if (game.gameState == 0) {
                    exitGame = true;
                } else {
                    game.gameState = 0;
                    game.selected.row = -1;
                    game.selected.col = -1;
                }
                keyPressed = true;
            }
        } else if (game.gameState == 0) {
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
                        resetBoard(&game);
                        game.gameState = 1;
                    }
                    if (menuSelection == 1) {
                        if (loadGame(&game)) {
                            game.gameState = 1;
                        }
                    }
                    if (menuSelection == 2) game.gameState = 2;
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
                        resetBoard(&game);
                        game.gameState = 1;
                    }
                    if (mouseState.y >= 285 && mouseState.y <= 335) {
                        if (loadGame(&game)) {
                            game.gameState = 1;
                        }
                    }
                    if (mouseState.y >= 360 && mouseState.y <= 410) game.gameState = 2;
                    if (mouseState.y >= 435 && mouseState.y <= 485) exitGame = true;
                    mouseClicked = true;
                }
            } else {
                mouseClicked = false;
            }
        } else if (game.gameState == 1) {
            if (al_key_down(&keyboardState, ALLEGRO_KEY_S)) {
                if (!keyPressed) {
                    saveGame(&game);
                    saveMessageTimer = 90;
                    keyPressed = true;
                }
            } else {
                keyPressed = false;
            }

            if (game.winner == 0 && (mouseState.buttons & 1)) {
                if (!mouseClicked) {
                    if (mouseState.x >= BOARD_START_X && mouseState.x < BOARD_START_X + 512 &&
                        mouseState.y >= BOARD_START_Y && mouseState.y < BOARD_START_Y + 512) {
                        
                        struct Square clicked;
                        clicked.col = (mouseState.x - BOARD_START_X) / SQUARE_SIZE;
                        clicked.row = (mouseState.y - BOARD_START_Y) / SQUARE_SIZE;

                        // Flip coordinates during black's turn
                        if (game.playerTurn == -1) {
                            clicked.row = 7 - clicked.row;
                            clicked.col = 7 - clicked.col;
                        }

                        if (game.selected.row == -1) {
                            if (game.board[clicked.row][clicked.col].color == game.playerTurn) {
                                game.selected = clicked;
                            }
                        } else {
                            if (clicked.row == game.selected.row && clicked.col == game.selected.col) {
                                game.selected.row = -1;
                                game.selected.col = -1;
                            } else if (game.board[clicked.row][clicked.col].color == game.playerTurn) {
                                game.selected = clicked;
                            } else if (isLegalMove(&game, game.selected, clicked)) {
                                struct Piece movingPiece = game.board[game.selected.row][game.selected.col];

                                // Check if this move captures an enemy piece (normal or en passant)
                                bool isCapture = (game.board[clicked.row][clicked.col].type != 0) ||
                                                 (movingPiece.type == 1 && clicked.row == game.enPassant.row && clicked.col == game.enPassant.col);

                                // En passant capture removes the pawn beside us
                                if (movingPiece.type == 1 && clicked.row == game.enPassant.row && clicked.col == game.enPassant.col) {
                                    game.board[game.selected.row][clicked.col].type = 0;
                                    game.board[game.selected.row][clicked.col].color = 0;
                                }

                                // Castling slides the corner rook beside the king
                                if (movingPiece.type == 6 && abs(clicked.col - game.selected.col) == 2) {
                                    if (clicked.col == 6) {
                                        game.board[game.selected.row][5] = game.board[game.selected.row][7];
                                        game.board[game.selected.row][5].hasMoved = true;
                                        game.board[game.selected.row][7].type = 0;
                                        game.board[game.selected.row][7].color = 0;
                                    } else if (clicked.col == 2) {
                                        game.board[game.selected.row][3] = game.board[game.selected.row][0];
                                        game.board[game.selected.row][3].hasMoved = true;
                                        game.board[game.selected.row][0].type = 0;
                                        game.board[game.selected.row][0].color = 0;
                                    }
                                }

                                // Move piece and mark it as having moved
                                movingPiece.hasMoved = true;
                                game.board[clicked.row][clicked.col] = movingPiece;
                                game.board[game.selected.row][game.selected.col].type = 0;
                                game.board[game.selected.row][game.selected.col].color = 0;
                                game.board[game.selected.row][game.selected.col].hasMoved = false;

                                // Record en passant square if pawn jumped 2 spaces
                                if (movingPiece.type == 1 && abs(clicked.row - game.selected.row) == 2) {
                                    game.enPassant.row = (game.selected.row + clicked.row) / 2;
                                    game.enPassant.col = game.selected.col;
                                } else {
                                    game.enPassant.row = -1;
                                    game.enPassant.col = -1;
                                }

                                // Promote pawn to queen at the opposite end
                                if (movingPiece.type == 1 && (clicked.row == 0 || clicked.row == 7)) {
                                    game.board[clicked.row][clicked.col].type = 5;
                                }

                                // Switch turn and clear selection
                                game.playerTurn = -game.playerTurn;
                                game.selected.row = -1;
                                game.selected.col = -1;

                                // Play the matching sound effect
                                if (isKingInCheck(&game, game.playerTurn)) {
                                    if (checkSound != NULL) al_play_sample(checkSound, 1.0, 0.0, 1.0, ALLEGRO_PLAYMODE_ONCE, NULL);
                                } else if (isCapture) {
                                    if (captureSound != NULL) al_play_sample(captureSound, 1.0, 0.0, 1.0, ALLEGRO_PLAYMODE_ONCE, NULL);
                                } else {
                                    if (moveSound != NULL) al_play_sample(moveSound, 1.0, 0.0, 1.0, ALLEGRO_PLAYMODE_ONCE, NULL);
                                }

                                // Check for checkmate or stalemate
                                if (!hasAnyLegalMoves(&game, game.playerTurn)) {
                                    if (isKingInCheck(&game, game.playerTurn)) {
                                        game.winner = -game.playerTurn;
                                    } else {
                                        game.winner = 2;
                                    }
                                }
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

        if (game.gameState == 0) {
            drawMenu(menuSelection, gameFont, titleFont);
        } else if (game.gameState == 1) {
            drawAncientBoard();
            drawPieces(&game, gameFont);

            if (game.winner == 1) {
                al_draw_text(gameFont, al_map_rgb(240, 200, 60), SCREEN_WIDTH / 2, 15, ALLEGRO_ALIGN_CENTER, "CHECKMATE! WHITE WINS!");
            } else if (game.winner == -1) {
                al_draw_text(gameFont, al_map_rgb(240, 200, 60), SCREEN_WIDTH / 2, 15, ALLEGRO_ALIGN_CENTER, "CHECKMATE! BLACK WINS!");
            } else if (game.winner == 2) {
                al_draw_text(gameFont, al_map_rgb(240, 200, 60), SCREEN_WIDTH / 2, 15, ALLEGRO_ALIGN_CENTER, "STALEMATE! DRAW GAME!");
            } else if (game.playerTurn == 1) {
                if (isKingInCheck(&game, 1)) {
                    al_draw_text(gameFont, al_map_rgb(255, 90, 90), SCREEN_WIDTH / 2, 15, ALLEGRO_ALIGN_CENTER, "WHITE'S TURN - CHECK!");
                } else {
                    al_draw_text(gameFont, al_map_rgb(242, 230, 201), SCREEN_WIDTH / 2, 15, ALLEGRO_ALIGN_CENTER, "WHITE'S TURN");
                }
            } else {
                if (isKingInCheck(&game, -1)) {
                    al_draw_text(gameFont, al_map_rgb(255, 90, 90), SCREEN_WIDTH / 2, 15, ALLEGRO_ALIGN_CENTER, "BLACK'S TURN - CHECK!");
                } else {
                    al_draw_text(gameFont, al_map_rgb(212, 155, 56), SCREEN_WIDTH / 2, 15, ALLEGRO_ALIGN_CENTER, "BLACK'S TURN");
                }
            }

            al_draw_text(gameFont, al_map_rgb(200, 160, 60), SCREEN_WIDTH / 2, 575, ALLEGRO_ALIGN_CENTER, "Press S to Save  |  ESC for Menu");
            if (saveMessageTimer > 0) {
                al_draw_text(gameFont, al_map_rgb(225, 180, 70), SCREEN_WIDTH / 2, 560, ALLEGRO_ALIGN_CENTER, "GAME SAVED!");
                saveMessageTimer--;
            }
        } else if (game.gameState == 2) {
            drawRules(gameFont, titleFont);
        }

        al_flip_display();
        al_rest(1.0 / 60.0);
    }

    destroySounds();
    destroyPieceImages();
    if (titleFont != gameFont) al_destroy_font(titleFont);
    al_destroy_font(gameFont);
    al_destroy_display(display);

    return 0;
}

// Resets all pieces to starting chess positions and clears game flags
void resetBoard(struct GameData *game) {
    int backRow[8] = {2, 3, 4, 5, 6, 4, 3, 2};

    for (int row = 0; row < 8; row++) {
        for (int col = 0; col < 8; col++) {
            game->board[row][col].type = 0;
            game->board[row][col].color = 0;
            game->board[row][col].hasMoved = false;

            if (row == 0) {
                game->board[row][col].type = backRow[col];
                game->board[row][col].color = -1;
            } else if (row == 1) {
                game->board[row][col].type = 1;
                game->board[row][col].color = -1;
            } else if (row == 6) {
                game->board[row][col].type = 1;
                game->board[row][col].color = 1;
            } else if (row == 7) {
                game->board[row][col].type = backRow[col];
                game->board[row][col].color = 1;
            }
        }
    }

    game->playerTurn = 1;
    game->winner = 0;
    game->selected.row = -1;
    game->selected.col = -1;
    game->enPassant.row = -1;
    game->enPassant.col = -1;
}

// Saves turn, winner, en passant square, and every piece struct to savegame.txt
void saveGame(struct GameData *game) {
    FILE *saveFile = fopen("savegame.txt", "w");
    if (saveFile != NULL) {
        fprintf(saveFile, "%d %d %d %d\n", game->playerTurn, game->winner, game->enPassant.row, game->enPassant.col);

        for (int row = 0; row < 8; row++) {
            for (int col = 0; col < 8; col++) {
                int movedFlag = game->board[row][col].hasMoved ? 1 : 0;
                fprintf(saveFile, "%d %d %d ", game->board[row][col].type, game->board[row][col].color, movedFlag);
            }
            fprintf(saveFile, "\n");
        }
        fclose(saveFile);
    }
}

// Loads a saved game from savegame.txt; returns false if the file does not exist
bool loadGame(struct GameData *game) {
    FILE *saveFile = fopen("savegame.txt", "r");
    if (saveFile == NULL) return false;

    fscanf(saveFile, "%d %d %d %d", &game->playerTurn, &game->winner, &game->enPassant.row, &game->enPassant.col);

    for (int row = 0; row < 8; row++) {
        for (int col = 0; col < 8; col++) {
            int movedFlag;
            fscanf(saveFile, "%d %d %d", &game->board[row][col].type, &game->board[row][col].color, &movedFlag);
            game->board[row][col].hasMoved = (movedFlag == 1);
        }
    }

    game->selected.row = -1;
    game->selected.col = -1;
    fclose(saveFile);
    return true;
}

// Loads normal and flipped PNG sprite images for all White and Black pieces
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

// Frees all loaded piece images from memory when closing the game
void destroyPieceImages() {
    for (int index = 1; index <= 6; index++) {
        if (whitePieceImages[index] != NULL) al_destroy_bitmap(whitePieceImages[index]);
        if (blackPieceImages[index] != NULL) al_destroy_bitmap(blackPieceImages[index]);
        if (whiteFlippedImages[index] != NULL) al_destroy_bitmap(whiteFlippedImages[index]);
        if (blackFlippedImages[index] != NULL) al_destroy_bitmap(blackFlippedImages[index]);
    }
}

// Loads the WAV sound effects for moving, capturing, and check
void loadSounds() {
    moveSound = al_load_sample("move.wav");
    captureSound = al_load_sample("capture.wav");
    checkSound = al_load_sample("check.wav");
}

// Frees all loaded sound effects from memory when closing the game
void destroySounds() {
    if (moveSound != NULL) al_destroy_sample(moveSound);
    if (captureSound != NULL) al_destroy_sample(captureSound);
    if (checkSound != NULL) al_destroy_sample(checkSound);
}

// Draws the main menu title and highlights the currently selected button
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

// Draws the rules screen listing the goal, controls, and how each piece moves
void drawRules(ALLEGRO_FONT *gameFont, ALLEGRO_FONT *titleFont) {
    al_clear_to_color(al_map_rgb(24, 18, 14));
    al_draw_rectangle(40, 40, SCREEN_WIDTH - 40, SCREEN_HEIGHT - 40, al_map_rgb(200, 160, 60), 4);
    al_draw_text(titleFont, al_map_rgb(200, 160, 60), SCREEN_WIDTH / 2, 80, ALLEGRO_ALIGN_CENTER, "GAME RULES");
    al_draw_text(gameFont, al_map_rgb(200, 160, 60), SCREEN_WIDTH / 2, 145, ALLEGRO_ALIGN_CENTER, "GOAL: Checkmate the enemy King. White moves first.");
    al_draw_text(gameFont, al_map_rgb(218, 192, 148), SCREEN_WIDTH / 2, 175, ALLEGRO_ALIGN_CENTER, "CONTROLS: Click a piece, then click a square to move.");
    al_draw_text(gameFont, al_map_rgb(218, 192, 148), SCREEN_WIDTH / 2, 225, ALLEGRO_ALIGN_CENTER, "PAWN: Forward 1 (or 2 on start). Diagonal capture & en passant.");
    al_draw_text(gameFont, al_map_rgb(218, 192, 148), SCREEN_WIDTH / 2, 260, ALLEGRO_ALIGN_CENTER, "ROOK: Any number of squares straight.");
    al_draw_text(gameFont, al_map_rgb(218, 192, 148), SCREEN_WIDTH / 2, 295, ALLEGRO_ALIGN_CENTER, "KNIGHT: L-shape (2 squares one way, 1 square sideways).");
    al_draw_text(gameFont, al_map_rgb(218, 192, 148), SCREEN_WIDTH / 2, 330, ALLEGRO_ALIGN_CENTER, "BISHOP: Any number of squares diagonally.");
    al_draw_text(gameFont, al_map_rgb(218, 192, 148), SCREEN_WIDTH / 2, 365, ALLEGRO_ALIGN_CENTER, "QUEEN: Any number of squares in any direction.");
    al_draw_text(gameFont, al_map_rgb(218, 192, 148), SCREEN_WIDTH / 2, 400, ALLEGRO_ALIGN_CENTER, "KING: 1 square any direction, or castle 2 squares toward rook.");
    al_draw_text(gameFont, al_map_rgb(200, 160, 60), SCREEN_WIDTH / 2, 500, ALLEGRO_ALIGN_CENTER, "Press ESC to go back");
}

// Draws the stone border, gold trim, and 64 alternating squares of the board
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

// Draws all pieces onto the board and flips the perspective on Black's turn
void drawPieces(struct GameData *game, ALLEGRO_FONT *gameFont) {
    char pieceLetters[7][2] = {"", "P", "R", "N", "B", "Q", "K"};

    for (int screenRow = 0; screenRow < 8; screenRow++) {
        for (int screenCol = 0; screenCol < 8; screenCol++) {
            int boardRow = screenRow;
            int boardCol = screenCol;

            if (game->playerTurn == -1) {
                boardRow = 7 - screenRow;
                boardCol = 7 - screenCol;
            }

            int squareX = BOARD_START_X + (screenCol * SQUARE_SIZE);
            int squareY = BOARD_START_Y + (screenRow * SQUARE_SIZE);

            if (boardRow == game->selected.row && boardCol == game->selected.col) {
                al_draw_rectangle(squareX + 3, squareY + 3, squareX + SQUARE_SIZE - 3, squareY + SQUARE_SIZE - 3, al_map_rgb(240, 200, 60), 4);
            }

            struct Piece currentPiece = game->board[boardRow][boardCol];

            if (currentPiece.color == 1) {
                ALLEGRO_BITMAP *pieceSprite = whitePieceImages[currentPiece.type];
                if (game->playerTurn == -1 && whiteFlippedImages[currentPiece.type] != NULL) {
                    pieceSprite = whiteFlippedImages[currentPiece.type];
                }

                if (pieceSprite != NULL) {
                    al_draw_scaled_bitmap(pieceSprite, 0, 0, al_get_bitmap_width(pieceSprite), al_get_bitmap_height(pieceSprite),
                                          squareX + 4, squareY + 4, SQUARE_SIZE - 8, SQUARE_SIZE - 8, 0);
                } else {
                    al_draw_filled_circle(squareX + 32, squareY + 32, 22, al_map_rgb(242, 230, 201));
                    al_draw_circle(squareX + 32, squareY + 32, 22, al_map_rgb(38, 26, 18), 2);
                    al_draw_text(gameFont, al_map_rgb(38, 26, 18), squareX + 32, squareY + 28, ALLEGRO_ALIGN_CENTER, pieceLetters[currentPiece.type]);
                }
            } else if (currentPiece.color == -1) {
                ALLEGRO_BITMAP *pieceSprite = blackPieceImages[currentPiece.type];
                if (game->playerTurn == -1 && blackFlippedImages[currentPiece.type] != NULL) {
                    pieceSprite = blackFlippedImages[currentPiece.type];
                }

                if (pieceSprite != NULL) {
                    al_draw_scaled_bitmap(pieceSprite, 0, 0, al_get_bitmap_width(pieceSprite), al_get_bitmap_height(pieceSprite),
                                          squareX + 4, squareY + 4, SQUARE_SIZE - 8, SQUARE_SIZE - 8, 0);
                } else {
                    al_draw_filled_circle(squareX + 32, squareY + 32, 22, al_map_rgb(43, 40, 48));
                    al_draw_circle(squareX + 32, squareY + 32, 22, al_map_rgb(212, 155, 56), 2);
                    al_draw_text(gameFont, al_map_rgb(212, 155, 56), squareX + 32, squareY + 28, ALLEGRO_ALIGN_CENTER, pieceLetters[currentPiece.type]);
                }
            }
        }
    }
    // Highlight all legal destination squares for the selected piece
if (game->selected.row != -1) {
    for (int targetRow = 0; targetRow < 8; targetRow++) {
        for (int targetCol = 0; targetCol < 8; targetCol++) {
            // Skip squares with your own pieces
            if (game->board[targetRow][targetCol].color == game->playerTurn) {
                continue;
            }

            struct Square target = {targetRow, targetCol};
            if (isLegalMove(game, game->selected, target)) {
                // Convert board coordinates to screen coordinates (handle board flip)
                int drawRow = (game->playerTurn == -1) ? (7 - targetRow) : targetRow;
                int drawCol = (game->playerTurn == -1) ? (7 - targetCol) : targetCol;

                int hintX = BOARD_START_X + (drawCol * SQUARE_SIZE);
                int hintY = BOARD_START_Y + (drawRow * SQUARE_SIZE);

                // If it's a capture (enemy piece or en passant), draw a red ring
                bool isCapture = (game->board[targetRow][targetCol].color == -game->playerTurn) ||
                                 (game->board[game->selected.row][game->selected.col].type == 1 &&
                                  targetRow == game->enPassant.row && targetCol == game->enPassant.col);

                if (isCapture) {
                    al_draw_circle(hintX + 32, hintY + 32, 26, al_map_rgb(220, 70, 60), 3);
                } else {
                    // Empty square: draw a small green/gold dot in the center
                    al_draw_filled_circle(hintX + 32, hintY + 32, 8, al_map_rgb(90, 200, 120));
                }
            }
        }
    }
}
}

// Walks between start and target squares and returns false if any piece blocks the path
bool isPathClear(struct GameData *game, struct Square start, struct Square target) {
    int rowStep = 0;
    int colStep = 0;
    if (target.row > start.row) rowStep = 1;
    if (target.row < start.row) rowStep = -1;
    if (target.col > start.col) colStep = 1;
    if (target.col < start.col) colStep = -1;

    int currentRow = start.row + rowStep;
    int currentCol = start.col + colStep;

    while (currentRow != target.row || currentCol != target.col) {
        if (game->board[currentRow][currentCol].type != 0) return false;
        currentRow += rowStep;
        currentCol += colStep;
    }
    return true;
}

// Checks if moving a piece from start to target matches that piece's movement rules
bool isValidPieceMove(struct GameData *game, struct Square start, struct Square target) {
    struct Piece movingPiece = game->board[start.row][start.col];
    struct Piece targetPiece = game->board[target.row][target.col];
    int rowChange = target.row - start.row;
    int colChange = target.col - start.col;
    int rowDistance = abs(rowChange);
    int colDistance = abs(colChange);

    // Pawn rules (including en passant)
    if (movingPiece.type == 1) {
        int forwardDir = -movingPiece.color; // white moves -1, black moves +1

        if (colChange == 0 && targetPiece.type == 0) {
            if (rowChange == forwardDir) return true;
            if (!movingPiece.hasMoved && rowChange == forwardDir * 2 && game->board[start.row + forwardDir][start.col].type == 0) {
                return true;
            }
        }
        if (colDistance == 1 && rowChange == forwardDir) {
            if (targetPiece.color == -movingPiece.color) return true;
            if (target.row == game->enPassant.row && target.col == game->enPassant.col) return true;
        }
        return false;
    }

    // Rook rules (straight lines)
    if (movingPiece.type == 2) {
        if (rowChange == 0 || colChange == 0) return isPathClear(game, start, target);
        return false;
    }

    // Knight rules (L-shape jump)
    if (movingPiece.type == 3) {
        if ((rowDistance == 2 && colDistance == 1) || (rowDistance == 1 && colDistance == 2)) return true;
        return false;
    }

    // Bishop rules (diagonals)
    if (movingPiece.type == 4) {
        if (rowDistance == colDistance) return isPathClear(game, start, target);
        return false;
    }

    // Queen rules (straight or diagonal)
    if (movingPiece.type == 5) {
        if (rowChange == 0 || colChange == 0 || rowDistance == colDistance) return isPathClear(game, start, target);
        return false;
    }

    // King rules (1 square any direction, or 2 sideways to castle)
    if (movingPiece.type == 6) {
        if (rowDistance <= 1 && colDistance <= 1) return true;

        if (!movingPiece.hasMoved && rowChange == 0 && colDistance == 2) {
            if (target.col == 6) {
                struct Piece rightRook = game->board[start.row][7];
                if (rightRook.type == 2 && rightRook.color == movingPiece.color && !rightRook.hasMoved &&
                    game->board[start.row][5].type == 0 && game->board[start.row][6].type == 0) {
                    return true;
                }
            }
            if (target.col == 2) {
                struct Piece leftRook = game->board[start.row][0];
                if (leftRook.type == 2 && leftRook.color == movingPiece.color && !leftRook.hasMoved &&
                    game->board[start.row][1].type == 0 && game->board[start.row][2].type == 0 && game->board[start.row][3].type == 0) {
                    return true;
                }
            }
        }
        return false;
    }

    return false;
}

// Finds kingColor's king and checks if any enemy piece can attack its square
bool isKingInCheck(struct GameData *game, int kingColor) {
    struct Square kingPos = {-1, -1};

    for (int row = 0; row < 8; row++) {
        for (int col = 0; col < 8; col++) {
            if (game->board[row][col].type == 6 && game->board[row][col].color == kingColor) {
                kingPos.row = row;
                kingPos.col = col;
            }
        }
    }

    if (kingPos.row == -1) return true;

    for (int row = 0; row < 8; row++) {
        for (int col = 0; col < 8; col++) {
            if (game->board[row][col].color == -kingColor) {
                struct Square attackerPos = {row, col};
                if (isValidPieceMove(game, attackerPos, kingPos)) {
                    return true;
                }
            }
        }
    }
    return false;
}

// Checks if a move is valid AND does not leave the player's own king in check
bool isLegalMove(struct GameData *game, struct Square start, struct Square target) {
    if (!isValidPieceMove(game, start, target)) return false;

    struct Piece movingPiece = game->board[start.row][start.col];

    // Cannot castle out of check or through an attacked square
    if (movingPiece.type == 6 && abs(target.col - start.col) == 2) {
        if (isKingInCheck(game, movingPiece.color)) return false;

        int middleCol = (start.col + target.col) / 2;
        game->board[start.row][middleCol] = movingPiece;
        game->board[start.row][start.col].type = 0;
        game->board[start.row][start.col].color = 0;

        bool middleAttacked = isKingInCheck(game, movingPiece.color);

        game->board[start.row][start.col] = movingPiece;
        game->board[start.row][middleCol].type = 0;
        game->board[start.row][middleCol].color = 0;

        if (middleAttacked) return false;
    }

    // Temporarily test the move on the board
    struct Piece savedTarget = game->board[target.row][target.col];
    struct Piece savedEnPassantPawn = {0, 0, false};
    bool didEnPassant = false;

    if (movingPiece.type == 1 && target.row == game->enPassant.row && target.col == game->enPassant.col) {
        didEnPassant = true;
        savedEnPassantPawn = game->board[start.row][target.col];
        game->board[start.row][target.col].type = 0;
        game->board[start.row][target.col].color = 0;
    }

    game->board[target.row][target.col] = movingPiece;
    game->board[start.row][start.col].type = 0;
    game->board[start.row][start.col].color = 0;

    bool leavesKingInCheck = isKingInCheck(game, movingPiece.color);

    // Undo the temporary test move
    game->board[start.row][start.col] = movingPiece;
    game->board[target.row][target.col] = savedTarget;
    if (didEnPassant) {
        game->board[start.row][target.col] = savedEnPassantPawn;
    }

    return !leavesKingInCheck;
}

// Tests every possible move to see if playerColor has at least one legal move left
bool hasAnyLegalMoves(struct GameData *game, int playerColor) {
    for (int startRow = 0; startRow < 8; startRow++) {
        for (int startCol = 0; startCol < 8; startCol++) {
            if (game->board[startRow][startCol].color == playerColor) {
                struct Square start = {startRow, startCol};

                for (int targetRow = 0; targetRow < 8; targetRow++) {
                    for (int targetCol = 0; targetCol < 8; targetCol++) {
                        if (game->board[targetRow][targetCol].color == playerColor) {
                            continue;
                        }
                        struct Square target = {targetRow, targetCol};
                        if (isLegalMove(game, start, target)) {
                            return true;
                        }
                    }
                }
            }
        }
    }
    return false;
}