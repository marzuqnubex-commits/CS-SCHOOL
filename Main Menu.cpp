#include <allegro5/allegro.h>
#include <allegro5/allegro_primitives.h>
#include <allegro5/allegro_font.h>

int main() {
    // 1. Start Allegro and addons
    al_init();
    al_init_primitives_addon();
    al_init_font_addon();
    al_install_mouse();

    // 2. Create window, event queue, and font
    ALLEGRO_DISPLAY *display = al_create_display(800, 600);
    ALLEGRO_EVENT_QUEUE *queue = al_create_event_queue();
    ALLEGRO_FONT *font = al_create_builtin_font();

    al_register_event_source(queue, al_get_display_event_source(display));
    al_register_event_source(queue, al_get_mouse_event_source());

    // screen = 1 means Main Menu, screen = 2 means Game Started
    int screen = 1;
    bool running = true;

    while (running) {
        ALLEGRO_EVENT event;
        al_wait_for_event(queue, &event);

        // Close window if X is clicked
        if (event.type == ALLEGRO_EVENT_DISPLAY_CLOSE) {
            running = false;
        }

        // Check if left mouse button was clicked
        if (event.type == ALLEGRO_EVENT_MOUSE_BUTTON_DOWN && event.mouse.button == 1) {
            int mx = event.mouse.x;
            int my = event.mouse.y;

            if (screen == 1) {
                // Clicked PLAY button (x: 300 to 500, y: 220 to 280)
                if (mx >= 300 && mx <= 500 && my >= 220 && my <= 280) {
                    screen = 2;
                }

                // Clicked QUIT button (x: 300 to 500, y: 320 to 380)
                if (mx >= 300 && mx <= 500 && my >= 320 && my <= 380) {
                    running = false;
                }
            }
        }

        // --- DRAW SCREEN 1: MAIN MENU ---
        if (screen == 1) {
            al_clear_to_color(al_map_rgb(25, 25, 45));

            // Title
            al_draw_text(font, al_map_rgb(255, 255, 255), 400, 120, ALLEGRO_ALIGN_CENTER, "MY GAME");

            // Play Button (Green box + text)
            al_draw_filled_rectangle(300, 220, 500, 280, al_map_rgb(40, 160, 40));
            al_draw_text(font, al_map_rgb(255, 255, 255), 400, 245, ALLEGRO_ALIGN_CENTER, "PLAY");

            // Quit Button (Red box + text)
            al_draw_filled_rectangle(300, 320, 500, 380, al_map_rgb(180, 40, 40));
            al_draw_text(font, al_map_rgb(255, 255, 255), 400, 345, ALLEGRO_ALIGN_CENTER, "QUIT");
        }

        // --- DRAW SCREEN 2: ACTUAL GAME ---
        if (screen == 2) {
            al_clear_to_color(al_map_rgb(0, 120, 180));
            al_draw_text(font, al_map_rgb(255, 255, 255), 400, 280, ALLEGRO_ALIGN_CENTER, "GAME STARTED!");
        }

        al_flip_display();
    }

    // 3. Clean up memory
    al_destroy_font(font);
    al_destroy_display(display);
    al_destroy_event_queue(queue);

    return 0;
}
