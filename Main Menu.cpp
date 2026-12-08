#include <stdio.h>
#include <stdbool.h>
#include <allegro5/allegro.h>
#include <allegro5/allegro_primitives.h>
#include <allegro5/allegro_font.h>
#include <allegro5/allegro_ttf.h>

const int SCREEN_W = 800;
const int SCREEN_H = 600;

const int SQUARE_SIZE = 64;
const int BOARD_START_X = 144;
const int BOARD_START_Y = 44;

void drawMenu(int choice, ALLEGRO_FONT *font, ALLEGRO_FONT *titleFont);
void drawAncientBoard();
void drawRules(ALLEGRO_FONT *font, ALLEGRO_FONT *titleFont);

int main() {
    if (!al_init()) {
        return -1;
    }

    al_install_keyboard();
    al_install_mouse();
    al_init_primitives_addon();
    al_init_font_addon();
    al_init_ttf_addon();

    ALLEGRO_DISPLAY *display = al_create_display(SCREEN_W, SCREEN_H);

    ALLEGRO_FONT *font = al_load_ttf_font("ancient.ttf", 22, 0);
    if (font == NULL) {
        font = al_create_builtin_font();
    }

    ALLEGRO_FONT *titleFont = al_load_ttf_font("ancient.ttf", 48, 0);
    if (titleFont == NULL) {
        titleFont = al_create_builtin_font();
    }

    ALLEGRO_KEYBOARD_STATE keyState;
    ALLEGRO_MOUSE_STATE mouseState;

    int gameState = 0;
    int choice = 0;
    bool done = false;
    bool keyPressed = false;
    bool mousePressed = false;

    while (!done) {
        al_get_keyboard_state(&keyState);
        al_get_mouse_state(&mouseState);

        if (al_key_down(&keyState, ALLEGRO_KEY_ESCAPE)) {
            if (!keyPressed) {
                if (gameState == 0) {
                    done = true;
                } else {
                    gameState = 0;
                }
                keyPressed = true;
            }
        }
        else if (gameState == 0) {
            if (al_key_down(&keyState, ALLEGRO_KEY_UP) || al_key_down(&keyState, ALLEGRO_KEY_W)) {
                if (!keyPressed) {
                    choice--;
                    if (choice < 0) choice = 2;
                    keyPressed = true;
                }
            }
            else if (al_key_down(&keyState, ALLEGRO_KEY_DOWN) || al_key_down(&keyState, ALLEGRO_KEY_S)) {
                if (!keyPressed) {
                    choice++;
                    if (choice > 2) choice = 0;
                    keyPressed = true;
                }
            }
            else if (al_key_down(&keyState, ALLEGRO_KEY_ENTER)) {
                if (!keyPressed) {
                    if (choice == 0) gameState = 1;
                    if (choice == 1) gameState = 2;
                    if (choice == 2) done = true;
                    keyPressed = true;
                }
            }
            else {
                keyPressed = false;
            }

            if (mouseState.x >= 275 && mouseState.x <= 525) {
                if (mouseState.y >= 240 && mouseState.y <= 290) choice = 0;
                if (mouseState.y >= 320 && mouseState.y <= 370) choice = 1;
                if (mouseState.y >= 400 && mouseState.y <= 450) choice = 2;
            }

            if (mouseState.buttons & 1) {
                if (!mousePressed && mouseState.x >= 275 && mouseState.x <= 525) {
                    if (mouseState.y >= 240 && mouseState.y <= 290) gameState = 1;
                    if (mouseState.y >= 320 && mouseState.y <= 370) gameState = 2;
                    if (mouseState.y >= 400 && mouseState.y <= 450) done = true;
                    mousePressed = true;
                }
            } else {
                mousePressed = false;
            }
        }
        else {
            keyPressed = false;
        }

        if (gameState == 0) {
            drawMenu(choice, font, titleFont);
        }
        else if (gameState == 1) {
            drawAncientBoard();
        }
        else if (gameState == 2) {
            drawRules(font, titleFont);
        }

        al_flip_display();
        al_rest(1.0 / 60.0);
    }

    al_destroy_font(font);
    al_destroy_font(titleFont);
    al_destroy_display(display);

    return 0;
}

void drawMenu(int choice, ALLEGRO_FONT *font, ALLEGRO_FONT *titleFont) {
    al_clear_to_color(al_map_rgb(24, 18, 14));

    al_draw_rectangle(40, 40, SCREEN_W - 40, SCREEN_H - 40, al_map_rgb(200, 160, 60), 4);
    al_draw_text(titleFont, al_map_rgb(200, 160, 60), SCREEN_W / 2, 100, ALLEGRO_ALIGN_CENTER, "ANCIENT CHESS");

    char options[3][20] = {"PLAY", "RULES", "EXIT"};

    for (int i = 0; i < 3; i++) {
        int y = 240 + (i * 80);

        if (choice == i) {
            al_draw_filled_rectangle(275, y, 525, y + 50, al_map_rgb(200, 160, 60));
            al_draw_text(font, al_map_rgb(24, 18, 14), SCREEN_W / 2, y + 12, ALLEGRO_ALIGN_CENTER, options[i]);
        } else {
            al_draw_filled_rectangle(275, y, 525, y + 50, al_map_rgb(55, 45, 38));
            al_draw_rectangle(275, y, 525, y + 50, al_map_rgb(200, 160, 60), 2);
            al_draw_text(font, al_map_rgb(218, 192, 148), SCREEN_W / 2, y + 12, ALLEGRO_ALIGN_CENTER, options[i]);
        }
    }
}

void drawRules(ALLEGRO_FONT *font, ALLEGRO_FONT *titleFont) {
    al_clear_to_color(al_map_rgb(24, 18, 14));
    al_draw_rectangle(40, 40, SCREEN_W - 40, SCREEN_H - 40, al_map_rgb(200, 160, 60), 4);

    al_draw_text(titleFont, al_map_rgb(200, 160, 60), SCREEN_W / 2, 65, ALLEGRO_ALIGN_CENTER, "GAME RULES");

    al_draw_text(font, al_map_rgb(200, 160, 60), SCREEN_W / 2, 140, ALLEGRO_ALIGN_CENTER, "GOAL: Checkmate the enemy King. White moves first.");
    al_draw_text(font, al_map_rgb(218, 192, 148), SCREEN_W / 2, 175, ALLEGRO_ALIGN_CENTER, "CONTROLS: Click a piece, then click a square to move.");

    al_draw_text(font, al_map_rgb(218, 192, 148), SCREEN_W / 2, 230, ALLEGRO_ALIGN_CENTER, "PAWN: Moves forward 1 (or 2 on first move). Captures diagonally.");
    al_draw_text(font, al_map_rgb(218, 192, 148), SCREEN_W / 2, 265, ALLEGRO_ALIGN_CENTER, "ROOK: Moves any number of squares straight horizontally or vertically.");
    al_draw_text(font, al_map_rgb(218, 192, 148), SCREEN_W / 2, 300, ALLEGRO_ALIGN_CENTER, "KNIGHT: Moves in an L-shape (2 squares one way, 1 square sideways).");
    al_draw_text(font, al_map_rgb(218, 192, 148), SCREEN_W / 2, 335, ALLEGRO_ALIGN_CENTER, "BISHOP: Moves any number of squares diagonally.");
    al_draw_text(font, al_map_rgb(218, 192, 148), SCREEN_W / 2, 370, ALLEGRO_ALIGN_CENTER, "QUEEN: Moves any number of squares in any direction.");
    al_draw_text(font, al_map_rgb(218, 192, 148), SCREEN_W / 2, 405, ALLEGRO_ALIGN_CENTER, "KING: Moves 1 square in any direction. Must stay safe from capture.");

    al_draw_text(font, al_map_rgb(200, 160, 60), SCREEN_W / 2, 495, ALLEGRO_ALIGN_CENTER, "Press ESC to go back");
}

void drawAncientBoard() {
    int boardWidth = SQUARE_SIZE * 8;
    int rightEdge = BOARD_START_X + boardWidth;
    int bottomEdge = BOARD_START_Y + boardWidth;

    al_clear_to_color(al_map_rgb(24, 18, 14));

    al_draw_filled_circle(60, 60, 140, al_map_rgb(45, 30, 18));
    al_draw_filled_circle(SCREEN_W - 60, 60, 140, al_map_rgb(45, 30, 18));

    al_draw_filled_rectangle(BOARD_START_X - 24, BOARD_START_Y - 24,
                             rightEdge + 24, bottomEdge + 24,
                             al_map_rgb(55, 45, 38));
    al_draw_rectangle(BOARD_START_X - 24, BOARD_START_Y - 24,
                      rightEdge + 24, bottomEdge + 24,
                      al_map_rgb(20, 15, 12), 3);

    al_draw_filled_rectangle(BOARD_START_X - 8, BOARD_START_Y - 8,
                             rightEdge + 8, bottomEdge + 8,
                             al_map_rgb(195, 150, 50));

    al_draw_filled_circle(BOARD_START_X - 15, BOARD_START_Y - 15, 5, al_map_rgb(225, 180, 70));
    al_draw_filled_circle(rightEdge + 15, BOARD_START_Y - 15, 5, al_map_rgb(225, 180, 70));
    al_draw_filled_circle(BOARD_START_X - 15, bottomEdge + 15, 5, al_map_rgb(225, 180, 70));
    al_draw_filled_circle(rightEdge + 15, bottomEdge + 15, 5, al_map_rgb(225, 180, 70));

    for (int row = 0; row < 8; row++) {
        for (int col = 0; col < 8; col++) {
            int x = BOARD_START_X + (col * SQUARE_SIZE);
            int y = BOARD_START_Y + (row * SQUARE_SIZE);

            if ((row + col) % 2 == 0) {
                al_draw_filled_rectangle(x, y, x + SQUARE_SIZE, y + SQUARE_SIZE,
                                         al_map_rgb(218, 192, 148));
            }
            else {
                al_draw_filled_rectangle(x, y, x + SQUARE_SIZE, y + SQUARE_SIZE,
                                         al_map_rgb(115, 62, 42));
            }

            al_draw_rectangle(x, y, x + SQUARE_SIZE, y + SQUARE_SIZE,
                              al_map_rgb(45, 30, 22), 1);
        }
    }

    al_draw_line(BOARD_START_X - 24, BOARD_START_Y + 120,
                 BOARD_START_X - 10, BOARD_START_Y + 132,
                 al_map_rgb(25, 20, 16), 2);
    al_draw_line(rightEdge + 24, bottomEdge - 90,
                 rightEdge + 11, bottomEdge - 105,
                 al_map_rgb(25, 20, 16), 2);
}