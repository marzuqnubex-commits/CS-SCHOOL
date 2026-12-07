#include <stdio.h>
#include <stdbool.h>
#include <string.h>
#include <allegro5/allegro.h>
#include <allegro5/allegro_font.h>
#include <allegro5/allegro_ttf.h>
#include <allegro5/allegro_primitives.h>
#include <allegro5/allegro_image.h>

// Screen size and FPS
const int SCREEN_W = 800;
const int SCREEN_H = 600;
const float FPS = 60.0;

// Struct for the menu buttons
struct Button {
    char text[20];
    int x;
    int y;
    int width;
    int height;
};

struct player {
    int x;
    int y;
    int health;
    int speed;
    int width;
    int height;
    bool hasWeapon;
    ALLEGRO_BITMAP *sprite;
};

// Function prototypes
void setupplayer(struct player *p);
void movePlayer(struct player *p, bool keys[]);
void drawPlayer(struct player *p, ALLEGRO_FONT *font);
void setupButtons(struct Button menuButtons[]);
void drawMenu(struct Button menuButtons[], int choice, ALLEGRO_FONT *font);
void drawControls(ALLEGRO_FONT *font);

int main() {
    // Initialize Allegro   
    if (!al_init()) {
        printf("Error starting Allegro\n");
        return -1;
    }

    al_install_keyboard();
    al_install_mouse();
    al_init_font_addon();
    al_init_ttf_addon();
    al_init_primitives_addon();
    al_init_image_addon();

    ALLEGRO_DISPLAY *display = al_create_display(SCREEN_W, SCREEN_H);
    ALLEGRO_TIMER *timer = al_create_timer(1.0 / FPS);
    ALLEGRO_EVENT_QUEUE *queue = al_create_event_queue();

    // Load font (uses default font if cyberpunk.ttf isn't found)
    ALLEGRO_FONT *font = al_load_ttf_font("cyberpunk.ttf", 24, 0);
    if (font == NULL) {
        font = al_create_builtin_font();
    }

    al_register_event_source(queue, al_get_display_event_source(display));
    al_register_event_source(queue, al_get_timer_event_source(timer));
    al_register_event_source(queue, al_get_keyboard_event_source());
    al_register_event_source(queue, al_get_mouse_event_source());

    // Array of 4 buttons using our struct
    struct Button menuButtons[4];
    setupButtons(menuButtons);

    // Game states: 0 = Menu, 1 = Playing Game, 2 = Controls Screen
    int gameState = 0;
    int choice = 0; // Which button is currently selected (0 to 3)
    bool done = false;
    bool redraw = true;

    al_start_timer(timer);

    // Main game loop
    while (!done) {
        ALLEGRO_EVENT ev;
        al_wait_for_event(queue, &ev);

        if (ev.type == ALLEGRO_EVENT_DISPLAY_CLOSE) {
            done = true;
        }
        else if (ev.type == ALLEGRO_EVENT_TIMER) {
            redraw = true;
        }
        else if (ev.type == ALLEGRO_EVENT_KEY_DOWN) {
            // Controls for the Main Menu
            if (gameState == 0) {
                if (ev.keyboard.keycode == ALLEGRO_KEY_W || ev.keyboard.keycode == ALLEGRO_KEY_UP) {
                    choice--;
                    if (choice < 0) choice = 3; // Wrap to bottom
                }
                else if (ev.keyboard.keycode == ALLEGRO_KEY_S || ev.keyboard.keycode == ALLEGRO_KEY_DOWN) {
                    choice++;
                    if (choice > 3) choice = 0; // Wrap to top
                }
                else if (ev.keyboard.keycode == ALLEGRO_KEY_ENTER) {
                    if (choice == 0) {
                        gameState = 1; // Start New Game
                    }
                    else if (choice == 1) {
                        // TODO: Call loadGame() here later
                        gameState = 1;
                    }
                    else if (choice == 2) {
                        gameState = 2; // Open Controls
                    }
                    else if (choice == 3) {
                        done = true; // Exit Game
                    }
                }
            }
            // Press ESC to go back to the menu from Gameplay or Controls
            else if (gameState == 1 || gameState == 2) {
                if (ev.keyboard.keycode == ALLEGRO_KEY_ESCAPE) {
                    gameState = 0;
                }
            }
        }
        // Check if mouse hovers over a button
        else if (ev.type == ALLEGRO_EVENT_MOUSE_AXES && gameState == 0) {
            for (int i = 0; i < 4; i++) {
                if (ev.mouse.x >= menuButtons[i].x && ev.mouse.x <= menuButtons[i].x + menuButtons[i].width &&
                    ev.mouse.y >= menuButtons[i].y && ev.mouse.y <= menuButtons[i].y + menuButtons[i].height) {
                    choice = i;
                }
            }
        }
        // Check if mouse clicks a button
        else if (ev.type == ALLEGRO_EVENT_MOUSE_BUTTON_DOWN && gameState == 0) {
            if (ev.mouse.button == 1) { // Left click
                for (int i = 0; i < 4; i++) {
                    if (ev.mouse.x >= menuButtons[i].x && ev.mouse.x <= menuButtons[i].x + menuButtons[i].width &&
                        ev.mouse.y >= menuButtons[i].y && ev.mouse.y <= menuButtons[i].y + menuButtons[i].height) {
                        if (i == 0) gameState = 1;
                        else if (i == 1) gameState = 1;
                        else if (i == 2) gameState = 2;
                        else if (i == 3) done = true;
                    }
                }
            }
        }

        // Draw everything on screen
        if (redraw && al_is_event_queue_empty(queue)) {
            redraw = false;

            if (gameState == 0) {
                drawMenu(menuButtons, choice, font);
            }
            else if (gameState == 1) {
                al_clear_to_color(al_map_rgb(15, 20, 30));
                al_draw_text(font, al_map_rgb(0, 255, 200), SCREEN_W / 2, 280, ALLEGRO_ALIGN_CENTER, "GAMEPLAY SCREEN (Press ESC for Menu)");
            }
            else if (gameState == 2) {
                drawControls(font);
            }

            al_flip_display();
        }
    }

    // Clean up memory before closing
    al_destroy_font(font);
    al_destroy_timer(timer);
    al_destroy_event_queue(queue);
    al_destroy_display(display);

    return 0;
}

// Set positions and text for each button
void setupButtons(struct Button menuButtons[]) {
    strcpy(menuButtons[0].text, "NEW GAME");
    strcpy(menuButtons[1].text, "LOAD GAME");
    strcpy(menuButtons[2].text, "CONTROLS");
    strcpy(menuButtons[3].text, "EXIT");

    for (int i = 0; i < 4; i++) {
        menuButtons[i].width = 250;
        menuButtons[i].height = 50;
        menuButtons[i].x = (SCREEN_W / 2) - (menuButtons[i].width / 2);
        menuButtons[i].y = 220 + (i * 70);
    }
}

// Draw the main menu buttons and title
void drawMenu(struct Button menuButtons[], int choice, ALLEGRO_FONT *font) {
    // Dark background
    al_clear_to_color(al_map_rgb(15, 15, 30));

    // Title
    al_draw_text(font, al_map_rgb(0, 255, 255), SCREEN_W / 2, 100, ALLEGRO_ALIGN_CENTER, "NEON ARCHIVES");

    // Draw all 4 buttons
    for (int i = 0; i < 4; i++) {
        if (i == choice) {
            // Highlighted button (neon blue)
            al_draw_filled_rectangle(menuButtons[i].x, menuButtons[i].y,
                                     menuButtons[i].x + menuButtons[i].width, menuButtons[i].y + menuButtons[i].height,
                                     al_map_rgb(0, 180, 200));
            al_draw_text(font, al_map_rgb(0, 0, 0), SCREEN_W / 2, menuButtons[i].y + 18,
                         ALLEGRO_ALIGN_CENTER, menuButtons[i].text);
        }
        else {
            // Normal button (dark box with pink border)
            al_draw_filled_rectangle(menuButtons[i].x, menuButtons[i].y,
                                     menuButtons[i].x + menuButtons[i].width, menuButtons[i].y + menuButtons[i].height,
                                     al_map_rgb(30, 30, 50));
            al_draw_rectangle(menuButtons[i].x, menuButtons[i].y,
                              menuButtons[i].x + menuButtons[i].width, menuButtons[i].y + menuButtons[i].height,
                              al_map_rgb(255, 0, 150), 2);
            al_draw_text(font, al_map_rgb(255, 255, 255), SCREEN_W / 2, menuButtons[i].y + 18,
                         ALLEGRO_ALIGN_CENTER, menuButtons[i].text);
        }
    }
}

// Draw the controls screen
void drawControls(ALLEGRO_FONT *font) {
    al_clear_to_color(al_map_rgb(15, 15, 30));

    al_draw_text(font, al_map_rgb(0, 255, 255), SCREEN_W / 2, 80, ALLEGRO_ALIGN_CENTER, "HOW TO PLAY");
    al_draw_text(font, al_map_rgb(255, 255, 255), SCREEN_W / 2, 180, ALLEGRO_ALIGN_CENTER, "WASD - Move");
    al_draw_text(font, al_map_rgb(255, 255, 255), SCREEN_W / 2, 220, ALLEGRO_ALIGN_CENTER, "E - Interact (No weapon in hand)");
    al_draw_text(font, al_map_rgb(255, 255, 255), SCREEN_W / 2, 260, ALLEGRO_ALIGN_CENTER, "I - Inventory");
    al_draw_text(font, al_map_rgb(255, 255, 255), SCREEN_W / 2, 300, ALLEGRO_ALIGN_CENTER, "J - Journal");
    al_draw_text(font, al_map_rgb(255, 255, 255), SCREEN_W / 2, 340, ALLEGRO_ALIGN_CENTER, "Left Click - Aim | Right Click - Attack");

    al_draw_text(font, al_map_rgb(255, 0, 150), SCREEN_W / 2, 480, ALLEGRO_ALIGN_CENTER, "Press ESC to go back");

}

void setupplayer(struct player *p) {
    p->x = 400;
    p->y = 300;
    p->speed = 4;
    p->health = 100;
    p->hasWeapon = false;

    // Load the image
    p->sprite = al_load_bitmap("detective.png");

    if (p->sprite != NULL) {
        p->width = al_get_bitmap_width(p->sprite);
        p->height = al_get_bitmap_height(p->sprite);
    } else {
        // Fallback size if the image fails to load
        printf("Could not load detective.png!\n");
        p->width = 32;
        p->height = 32;
    }
}