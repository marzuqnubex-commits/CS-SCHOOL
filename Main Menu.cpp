#include <stdio.h>
#include <stdbool.h>
#include <stdlib.h>
#include <allegro5/allegro.h>
#include <allegro5/allegro_primitives.h>
#include <allegro5/allegro_font.h>
#include <allegro5/allegro_ttf.h>
#include <allegro5/allegro_image.h>

const int SCREEN_W = 800;
const int SCREEN_H = 600;
const int SQUARE_SIZE = 64;
const int BOARD_START_X = 144;
const int BOARD_START_Y = 44;

int board[8][8] = {
    {-2, -3, -4, -5, -6, -4, -3, -2},
    {-1, -1, -1, -1, -1, -1, -1, -1},
    { 0,  0,  0,  0,  0,  0,  0,  0},
    { 0,  0,  0,  0,  0,  0,  0,  0},
    { 0,  0,  0,  0,  0,  0,  0,  0},
    { 0,  0,  0,  0,  0,  0,  0,  0},
    { 1,  1,  1,  1,  1,  1,  1,  1},
    { 2,  3,  4,  5,  6,  4,  3,  2}
};

ALLEGRO_BITMAP *whiteSprites[7];
ALLEGRO_BITMAP *blackSprites[7];
ALLEGRO_BITMAP *whiteAltSprites[7];
ALLEGRO_BITMAP *blackAltSprites[7];

void resetBoard();
void saveGame(int turn);
bool loadGame(int *turn);
void loadPieces();
void destroyPieces();
void drawMenu(int choice, ALLEGRO_FONT *font, ALLEGRO_FONT *titleFont);
void drawRules(ALLEGRO_FONT *font, ALLEGRO_FONT *titleFont);
void drawAncientBoard();
void drawPieces(ALLEGRO_FONT *font, int turn, int selR, int selC);
bool isPathClear(int r1, int c1, int r2, int c2);
bool isValidMove(int r1, int c1, int r2, int c2);

int main() {
    al_init();
    al_install_keyboard();
    al_install_mouse();
    al_init_primitives_addon();
    al_init_font_addon();
    al_init_ttf_addon();
    al_init_image_addon();

    ALLEGRO_DISPLAY *display = al_create_display(SCREEN_W, SCREEN_H);
    ALLEGRO_FONT *font = al_create_builtin_font();
    ALLEGRO_FONT *titleFont = al_load_ttf_font("ancient.ttf", 48, 0);
    if (titleFont == NULL) titleFont = font;

    loadPieces();

    ALLEGRO_KEYBOARD_STATE keyState;
    ALLEGRO_MOUSE_STATE mouseState;

    int gameState = 0;
    int choice = 0;
    int saveTimer = 0;
    int turn = 1;
    int selR = -1;
    int selC = -1;
    bool done = false;
    bool keyPressed = false;
    bool mousePressed = false;

    while (!done) {
        al_get_keyboard_state(&keyState);
        al_get_mouse_state(&mouseState);

        if (al_key_down(&keyState, ALLEGRO_KEY_ESCAPE)) {
            if (!keyPressed) {
                if (gameState == 0) done = true;
                else {
                    gameState = 0;
                    selR = -1;
                    selC = -1;
                }
                keyPressed = true;
            }
        } else if (gameState == 0) {
            if (al_key_down(&keyState, ALLEGRO_KEY_UP) || al_key_down(&keyState, ALLEGRO_KEY_W)) {
                if (!keyPressed) {
                    choice--;
                    if (choice < 0) choice = 3;
                    keyPressed = true;
                }
            } else if (al_key_down(&keyState, ALLEGRO_KEY_DOWN) || al_key_down(&keyState, ALLEGRO_KEY_S)) {
                if (!keyPressed) {
                    choice++;
                    if (choice > 3) choice = 0;
                    keyPressed = true;
                }
            } else if (al_key_down(&keyState, ALLEGRO_KEY_ENTER)) {
                if (!keyPressed) {
                    if (choice == 0) {
                        resetBoard();
                        turn = 1;
                        selR = -1;
                        selC = -1;
                        gameState = 1;
                    }
                    if (choice == 1) {
                        if (loadGame(&turn)) {
                            selR = -1;
                            selC = -1;
                            gameState = 1;
                        }
                    }
                    if (choice == 2) gameState = 2;
                    if (choice == 3) done = true;
                    keyPressed = true;
                }
            } else {
                keyPressed = false;
            }

            if (mouseState.x >= 275 && mouseState.x <= 525) {
                if (mouseState.y >= 210 && mouseState.y <= 260) choice = 0;
                if (mouseState.y >= 285 && mouseState.y <= 335) choice = 1;
                if (mouseState.y >= 360 && mouseState.y <= 410) choice = 2;
                if (mouseState.y >= 435 && mouseState.y <= 485) choice = 3;
            }

            if (mouseState.buttons & 1) {
                if (!mousePressed && mouseState.x >= 275 && mouseState.x <= 525) {
                    if (mouseState.y >= 210 && mouseState.y <= 260) {
                        resetBoard();
                        turn = 1;
                        selR = -1;
                        selC = -1;
                        gameState = 1;
                    }
                    if (mouseState.y >= 285 && mouseState.y <= 335) {
                        if (loadGame(&turn)) {
                            selR = -1;
                            selC = -1;
                            gameState = 1;
                        }
                    }
                    if (mouseState.y >= 360 && mouseState.y <= 410) gameState = 2;
                    if (mouseState.y >= 435 && mouseState.y <= 485) done = true;
                    mousePressed = true;
                }
            } else {
                mousePressed = false;
            }
        } else if (gameState == 1) {
            if (al_key_down(&keyState, ALLEGRO_KEY_S)) {
                if (!keyPressed) {
                    saveGame(turn);
                    saveTimer = 90;
                    keyPressed = true;
                }
            } else {
                keyPressed = false;
            }

            if (mouseState.buttons & 1) {
                if (!mousePressed) {
                    if (mouseState.x >= BOARD_START_X && mouseState.x < BOARD_START_X + 512 &&
                        mouseState.y >= BOARD_START_Y && mouseState.y < BOARD_START_Y + 512) {
                        int c = (mouseState.x - BOARD_START_X) / SQUARE_SIZE;
                        int r = (mouseState.y - BOARD_START_Y) / SQUARE_SIZE;

                        if (turn == -1) {
                            r = 7 - r;
                            c = 7 - c;
                        }

                        if (selR == -1) {
                            if ((turn == 1 && board[r][c] > 0) || (turn == -1 && board[r][c] < 0)) {
                                selR = r;
                                selC = c;
                            }
                        } else {
                            if (r == selR && c == selC) {
                                selR = -1;
                                selC = -1;
                            } else if ((turn == 1 && board[r][c] > 0) || (turn == -1 && board[r][c] < 0)) {
                                selR = r;
                                selC = c;
                            } else if (isValidMove(selR, selC, r, c)) {
                                board[r][c] = board[selR][selC];
                                board[selR][selC] = 0;

                                if (board[r][c] == 1 && r == 0) board[r][c] = 5;
                                if (board[r][c] == -1 && r == 7) board[r][c] = -5;

                                turn = -turn;
                                selR = -1;
                                selC = -1;
                            }
                        }
                    }
                    mousePressed = true;
                }
            } else {
                mousePressed = false;
            }
        } else {
            keyPressed = false;
        }

        if (gameState == 0) {
            drawMenu(choice, font, titleFont);
        } else if (gameState == 1) {
            drawAncientBoard();
            drawPieces(font, turn, selR, selC);

            if (turn == 1) {
                al_draw_text(font, al_map_rgb(242, 230, 201), SCREEN_W / 2, 15, ALLEGRO_ALIGN_CENTER, "WHITE'S TURN");
            } else {
                al_draw_text(font, al_map_rgb(212, 155, 56), SCREEN_W / 2, 15, ALLEGRO_ALIGN_CENTER, "BLACK'S TURN");
            }

            al_draw_text(font, al_map_rgb(200, 160, 60), SCREEN_W / 2, 575, ALLEGRO_ALIGN_CENTER, "Press S to Save  |  ESC for Menu");
            if (saveTimer > 0) {
                al_draw_text(font, al_map_rgb(225, 180, 70), SCREEN_W / 2, 560, ALLEGRO_ALIGN_CENTER, "GAME SAVED!");
                saveTimer--;
            }
        } else if (gameState == 2) {
            drawRules(font, titleFont);
        }

        al_flip_display();
        al_rest(1.0 / 60.0);
    }

    destroyPieces();
    if (titleFont != font) al_destroy_font(titleFont);
    al_destroy_font(font);
    al_destroy_display(display);

    return 0;
}

void resetBoard() {
    int startBoard[8][8] = {
        {-2, -3, -4, -5, -6, -4, -3, -2},
        {-1, -1, -1, -1, -1, -1, -1, -1},
        { 0,  0,  0,  0,  0,  0,  0,  0},
        { 0,  0,  0,  0,  0,  0,  0,  0},
        { 0,  0,  0,  0,  0,  0,  0,  0},
        { 0,  0,  0,  0,  0,  0,  0,  0},
        { 1,  1,  1,  1,  1,  1,  1,  1},
        { 2,  3,  4,  5,  6,  4,  3,  2}
    };

    for (int r = 0; r < 8; r++) {
        for (int c = 0; c < 8; c++) {
            board[r][c] = startBoard[r][c];
        }
    }
}

void saveGame(int turn) {
    FILE *fp = fopen("savegame.txt", "w");
    if (fp != NULL) {
        fprintf(fp, "%d\n", turn);
        for (int r = 0; r < 8; r++) {
            for (int c = 0; c < 8; c++) {
                fprintf(fp, "%d ", board[r][c]);
            }
            fprintf(fp, "\n");
        }
        fclose(fp);
    }
}

bool loadGame(int *turn) {
    FILE *fp = fopen("savegame.txt", "r");
    if (fp == NULL) return false;

    fscanf(fp, "%d", turn);
    for (int r = 0; r < 8; r++) {
        for (int c = 0; c < 8; c++) {
            fscanf(fp, "%d", &board[r][c]);
        }
    }
    fclose(fp);
    return true;
}

void loadPieces() {
    whiteSprites[1] = al_load_bitmap("w_pawn.png");
    whiteSprites[2] = al_load_bitmap("w_rook.png");
    whiteSprites[3] = al_load_bitmap("w_knight.png");
    whiteSprites[4] = al_load_bitmap("w_bishop.png");
    whiteSprites[5] = al_load_bitmap("w_queen.png");
    whiteSprites[6] = al_load_bitmap("w_king.png");

    blackSprites[1] = al_load_bitmap("b_pawn.png");
    blackSprites[2] = al_load_bitmap("b_rook.png");
    blackSprites[3] = al_load_bitmap("b_knight.png");
    blackSprites[4] = al_load_bitmap("b_bishop.png");
    blackSprites[5] = al_load_bitmap("b_queen.png");
    blackSprites[6] = al_load_bitmap("b_king.png");

    whiteAltSprites[1] = al_load_bitmap("w_pawn_flip.png");
    whiteAltSprites[2] = al_load_bitmap("w_rook_flip.png");
    whiteAltSprites[3] = al_load_bitmap("w_knight_flip.png");
    whiteAltSprites[4] = al_load_bitmap("w_bishop_flip.png");
    whiteAltSprites[5] = al_load_bitmap("w_queen_flip.png");
    whiteAltSprites[6] = al_load_bitmap("w_king_flip.png");

    blackAltSprites[1] = al_load_bitmap("b_pawn_flip.png");
    blackAltSprites[2] = al_load_bitmap("b_rook_flip.png");
    blackAltSprites[3] = al_load_bitmap("b_knight_flip.png");
    blackAltSprites[4] = al_load_bitmap("b_bishop_flip.png");
    blackAltSprites[5] = al_load_bitmap("b_queen_flip.png");
    blackAltSprites[6] = al_load_bitmap("b_king_flip.png");
}

void destroyPieces() {
    for (int i = 1; i <= 6; i++) {
        if (whiteSprites[i] != NULL) al_destroy_bitmap(whiteSprites[i]);
        if (blackSprites[i] != NULL) al_destroy_bitmap(blackSprites[i]);
        if (whiteAltSprites[i] != NULL) al_destroy_bitmap(whiteAltSprites[i]);
        if (blackAltSprites[i] != NULL) al_destroy_bitmap(blackAltSprites[i]);
    }
}

void drawMenu(int choice, ALLEGRO_FONT *font, ALLEGRO_FONT *titleFont) {
    al_clear_to_color(al_map_rgb(24, 18, 14));
    al_draw_rectangle(40, 40, SCREEN_W - 40, SCREEN_H - 40, al_map_rgb(200, 160, 60), 4);
    al_draw_text(titleFont, al_map_rgb(200, 160, 60), SCREEN_W / 2, 110, ALLEGRO_ALIGN_CENTER, "ANCIENT CHESS");

    char options[4][20] = {"NEW GAME", "LOAD GAME", "RULES", "EXIT"};
    for (int i = 0; i < 4; i++) {
        int y = 210 + (i * 75);
        if (choice == i) {
            al_draw_filled_rectangle(275, y, 525, y + 50, al_map_rgb(200, 160, 60));
            al_draw_text(font, al_map_rgb(24, 18, 14), SCREEN_W / 2, y + 20, ALLEGRO_ALIGN_CENTER, options[i]);
        } else {
            al_draw_filled_rectangle(275, y, 525, y + 50, al_map_rgb(55, 45, 38));
            al_draw_rectangle(275, y, 525, y + 50, al_map_rgb(200, 160, 60), 2);
            al_draw_text(font, al_map_rgb(218, 192, 148), SCREEN_W / 2, y + 20, ALLEGRO_ALIGN_CENTER, options[i]);
        }
    }
}

void drawRules(ALLEGRO_FONT *font, ALLEGRO_FONT *titleFont) {
    al_clear_to_color(al_map_rgb(24, 18, 14));
    al_draw_rectangle(40, 40, SCREEN_W - 40, SCREEN_H - 40, al_map_rgb(200, 160, 60), 4);
    al_draw_text(titleFont, al_map_rgb(200, 160, 60), SCREEN_W / 2, 80, ALLEGRO_ALIGN_CENTER, "GAME RULES");
    al_draw_text(font, al_map_rgb(200, 160, 60), SCREEN_W / 2, 150, ALLEGRO_ALIGN_CENTER, "GOAL: Capture the enemy King. White moves first.");
    al_draw_text(font, al_map_rgb(218, 192, 148), SCREEN_W / 2, 180, ALLEGRO_ALIGN_CENTER, "CONTROLS: Click a piece, then click a square to move.");
    al_draw_text(font, al_map_rgb(218, 192, 148), SCREEN_W / 2, 235, ALLEGRO_ALIGN_CENTER, "PAWN: Forward 1 (or 2 on first move). Captures diagonally.");
    al_draw_text(font, al_map_rgb(218, 192, 148), SCREEN_W / 2, 270, ALLEGRO_ALIGN_CENTER, "ROOK: Any number of squares straight.");
    al_draw_text(font, al_map_rgb(218, 192, 148), SCREEN_W / 2, 305, ALLEGRO_ALIGN_CENTER, "KNIGHT: L-shape (2 squares one way, 1 square sideways).");
    al_draw_text(font, al_map_rgb(218, 192, 148), SCREEN_W / 2, 340, ALLEGRO_ALIGN_CENTER, "BISHOP: Any number of squares diagonally.");
    al_draw_text(font, al_map_rgb(218, 192, 148), SCREEN_W / 2, 375, ALLEGRO_ALIGN_CENTER, "QUEEN: Any number of squares in any direction.");
    al_draw_text(font, al_map_rgb(218, 192, 148), SCREEN_W / 2, 410, ALLEGRO_ALIGN_CENTER, "KING: 1 square in any direction.");
    al_draw_text(font, al_map_rgb(200, 160, 60), SCREEN_W / 2, 500, ALLEGRO_ALIGN_CENTER, "Press ESC to go back");
}

void drawAncientBoard() {
    int rightEdge = BOARD_START_X + 512;
    int bottomEdge = BOARD_START_Y + 512;

    al_clear_to_color(al_map_rgb(24, 18, 14));

    al_draw_filled_circle(60, 60, 140, al_map_rgb(45, 30, 18));
    al_draw_filled_circle(SCREEN_W - 60, 60, 140, al_map_rgb(45, 30, 18));

    al_draw_filled_rectangle(BOARD_START_X - 24, BOARD_START_Y - 24, rightEdge + 24, bottomEdge + 24, al_map_rgb(55, 45, 38));
    al_draw_rectangle(BOARD_START_X - 24, BOARD_START_Y - 24, rightEdge + 24, bottomEdge + 24, al_map_rgb(20, 15, 12), 3);

    al_draw_filled_rectangle(BOARD_START_X - 8, BOARD_START_Y - 8, rightEdge + 8, bottomEdge + 8, al_map_rgb(195, 150, 50));

    al_draw_filled_circle(BOARD_START_X - 15, BOARD_START_Y - 15, 5, al_map_rgb(225, 180, 70));
    al_draw_filled_circle(rightEdge + 15, BOARD_START_Y - 15, 5, al_map_rgb(225, 180, 70));
    al_draw_filled_circle(BOARD_START_X - 15, bottomEdge + 15, 5, al_map_rgb(225, 180, 70));
    al_draw_filled_circle(rightEdge + 15, bottomEdge + 15, 5, al_map_rgb(225, 180, 70));

    for (int r = 0; r < 8; r++) {
        for (int c = 0; c < 8; c++) {
            int x = BOARD_START_X + (c * SQUARE_SIZE);
            int y = BOARD_START_Y + (r * SQUARE_SIZE);

            if ((r + c) % 2 == 0) {
                al_draw_filled_rectangle(x, y, x + SQUARE_SIZE, y + SQUARE_SIZE, al_map_rgb(218, 192, 148));
            } else {
                al_draw_filled_rectangle(x, y, x + SQUARE_SIZE, y + SQUARE_SIZE, al_map_rgb(115, 62, 42));
            }

            al_draw_rectangle(x, y, x + SQUARE_SIZE, y + SQUARE_SIZE, al_map_rgb(45, 30, 22), 1);
        }
    }
}

void drawPieces(ALLEGRO_FONT *font, int turn, int selR, int selC) {
    char letters[7][2] = {"", "P", "R", "N", "B", "Q", "K"};

    for (int screenR = 0; screenR < 8; screenR++) {
        for (int screenC = 0; screenC < 8; screenC++) {
            int r = screenR;
            int c = screenC;
            if (turn == -1) {
                r = 7 - screenR;
                c = 7 - screenC;
            }

            int x = BOARD_START_X + (screenC * SQUARE_SIZE);
            int y = BOARD_START_Y + (screenR * SQUARE_SIZE);

            if (r == selR && c == selC) {
                al_draw_rectangle(x + 3, y + 3, x + SQUARE_SIZE - 3, y + SQUARE_SIZE - 3, al_map_rgb(240, 200, 60), 4);
            }

            int piece = board[r][c];
            if (piece > 0) {
                ALLEGRO_BITMAP *img = whiteSprites[piece];
                if (turn == -1 && whiteAltSprites[piece] != NULL) img = whiteAltSprites[piece];

                if (img != NULL) {
                    al_draw_scaled_bitmap(img, 0, 0, al_get_bitmap_width(img), al_get_bitmap_height(img), x + 4, y + 4, SQUARE_SIZE - 8, SQUARE_SIZE - 8, 0);
                } else {
                    al_draw_filled_circle(x + 32, y + 32, 22, al_map_rgb(242, 230, 201));
                    al_draw_circle(x + 32, y + 32, 22, al_map_rgb(38, 26, 18), 2);
                    al_draw_text(font, al_map_rgb(38, 26, 18), x + 32, y + 28, ALLEGRO_ALIGN_CENTER, letters[piece]);
                }
            } else if (piece < 0) {
                int id = -piece;
                ALLEGRO_BITMAP *img = blackSprites[id];
                if (turn == -1 && blackAltSprites[id] != NULL) img = blackAltSprites[id];

                if (img != NULL) {
                    al_draw_scaled_bitmap(img, 0, 0, al_get_bitmap_width(img), al_get_bitmap_height(img), x + 4, y + 4, SQUARE_SIZE - 8, SQUARE_SIZE - 8, 0);
                } else {
                    al_draw_filled_circle(x + 32, y + 32, 22, al_map_rgb(43, 40, 48));
                    al_draw_circle(x + 32, y + 32, 22, al_map_rgb(212, 155, 56), 2);
                    al_draw_text(font, al_map_rgb(212, 155, 56), x + 32, y + 28, ALLEGRO_ALIGN_CENTER, letters[id]);
                }
            }
        }
    }
}

bool isPathClear(int r1, int c1, int r2, int c2) {
    int stepR = 0;
    int stepC = 0;
    if (r2 > r1) stepR = 1;
    if (r2 < r1) stepR = -1;
    if (c2 > c1) stepC = 1;
    if (c2 < c1) stepC = -1;

    int currR = r1 + stepR;
    int currC = c1 + stepC;
    while (currR != r2 || currC != c2) {
        if (board[currR][currC] != 0) return false;
        currR += stepR;
        currC += stepC;
    }
    return true;
}

bool isValidMove(int r1, int c1, int r2, int c2) {
    int piece = board[r1][c1];
    int target = board[r2][c2];
    int dr = r2 - r1;
    int dc = c2 - c1;
    int absR = abs(dr);
    int absC = abs(dc);

    if (piece == 1) {
        if (dc == 0 && target == 0) {
            if (dr == -1) return true;
            if (r1 == 6 && dr == -2 && board[5][c1] == 0) return true;
        }
        if (absC == 1 && dr == -1 && target < 0) return true;
        return false;
    }

    if (piece == -1) {
        if (dc == 0 && target == 0) {
            if (dr == 1) return true;
            if (r1 == 1 && dr == 2 && board[2][c1] == 0) return true;
        }
        if (absC == 1 && dr == 1 && target > 0) return true;
        return false;
    }

    int type = abs(piece);
    if (type == 2) {
        if (dr == 0 || dc == 0) return isPathClear(r1, c1, r2, c2);
        return false;
    }
    if (type == 3) {
        if ((absR == 2 && absC == 1) || (absR == 1 && absC == 2)) return true;
        return false;
    }
    if (type == 4) {
        if (absR == absC) return isPathClear(r1, c1, r2, c2);
        return false;
    }
    if (type == 5) {
        if (dr == 0 || dc == 0 || absR == absC) return isPathClear(r1, c1, r2, c2);
        return false;
    }
    if (type == 6) {
        if (absR <= 1 && absC <= 1) return true;
        return false;
    }

    return false;
}