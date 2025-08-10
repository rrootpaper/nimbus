#include "nimbus.h"

int main() {
    // set locale for unicode support
    setlocale(LC_ALL, "");
    
    // initialize ncurses
    initscr();
    cbreak();
    noecho();
    keypad(stdscr, TRUE);
    timeout(100);  // non-blocking input
    
    PlayerState state;
    init_player_state(&state);
    load_playlist(&state); // auto-load playlist on startup
    
    // main loop
    while (1) {
        update_current_position(&state);
        draw_interface(&state);
        handle_input(&state);
    }
    
    // cleanup
    endwin();
    cleanup_player_state(&state);
    return 0;
}