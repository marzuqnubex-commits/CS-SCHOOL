#include <stdio.h>
#include <stdbool.h>
#include <allegro5/allegro.h>
#include <allegro5/allegro_primitives.h>
#include <allegro5/allegro_font.h>
#include <allegro5/allegro_ttf.h>

const int SCREEN_W = 800;
const int SCREEN_H = 600;

void drawMenu(int choice, ALLEGRO_FONT *font, ALLEGRO_FONT *titleFont);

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

    ALLEGRO_FONT *font = al_load_ttf_font("ancient.ttf", 24, 0);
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
            if (gameState == 0) {
                done = true;
            } else {
                gameState = 0;
            }
        }

        if (gameState == 0) {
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

        if (gameState == 0) {
            drawMenu(choice, font, titleFont);
        }
        else if (gameState == 1) {
            al_clear_to_color(al_map_rgb(24, 18, 14));
            al_draw_text(font, al_map_rgb(218, 192, 148), SCREEN_W / 2, 280, ALLEGRO_ALIGN_CENTER, "BOARD GOES HERE (ESC for Menu)");
        }
        else if (gameState == 2) {
            al_clear_to_color(al_map_rgb(24, 18, 14));
            al_draw_text(titleFont, al_map_rgb(200, 160, 60), SCREEN_W / 2, 100, ALLEGRO_ALIGN_CENTER, "RULES");
            al_draw_text(font, al_map_rgb(218, 192, 148), SCREEN_W / 2, 230, ALLEGRO_ALIGN_CENTER, "Click a piece to select it");
            al_draw_text(font, al_map_rgb(218, 192, 148), SCREEN_W / 2, 280, ALLEGRO_ALIGN_CENTER, "Click a valid square to move");
            al_draw_text(font, al_map_rgb(200, 160, 60), SCREEN_W / 2, 420, ALLEGRO_ALIGN_CENTER, "Press ESC to go back");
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
