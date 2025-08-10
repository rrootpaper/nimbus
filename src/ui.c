#include "nimbus.h"

// update scroll position
void update_scroll(PlayerState *state) {
    int height, width;
    getmaxyx(stdscr, height, width);
    
    int visible_tracks = height - 6; // account for header, status and player
    if (visible_tracks <= 0) return;
    
    // scroll to keep selected item visible
    if (state->selected < state->scroll_offset) {
        state->scroll_offset = state->selected;
    }
    
    if (state->selected >= state->scroll_offset + visible_tracks) {
        state->scroll_offset = state->selected - visible_tracks + 1;
    }
    
    // limit scroll range
    if (state->scroll_offset < 0) {
        state->scroll_offset = 0;
    }
    
    int max_scroll = state->count + 1 - visible_tracks; // +1 for "Add..."
    if (max_scroll < 0) max_scroll = 0;
    if (state->scroll_offset > max_scroll) {
        state->scroll_offset = max_scroll;
    }
}

// draw main interface
void draw_interface(PlayerState *state) {
    clear();
    
    int height, width;
    getmaxyx(stdscr, height, width);
    
    // check minimum window size
    if (height < 10 || width < 40) {
        mvprintw(height/2, width/2 - 10, "Terminal too small");
        refresh();
        return;
    }
    
    update_scroll(state);
    
    int tracklist_width = width * 2 / 3;
    int visible_tracks = height - 6;
    
    // headers
    if (state->focus_area == FOCUS_TRACKLIST) {
        attron(A_BOLD);
    }
    mvprintw(0, 0, "Tracks:");
    if (state->focus_area == FOCUS_TRACKLIST) {
        attroff(A_BOLD);
    }
    
    if (state->focus_area == FOCUS_CONTROLS) {
        attron(A_BOLD);
    }
    mvprintw(0, tracklist_width, "Controls:");
    if (state->focus_area == FOCUS_CONTROLS) {
        attroff(A_BOLD);
    }
    
    mvvline(1, tracklist_width - 1, '|', height - 5);
    
    // display tracks with scrolling
    for (int i = 0; i < visible_tracks && i + state->scroll_offset <= state->count; i++) {
        int track_index = i + state->scroll_offset;
        int y = i + 2;
        
        if (track_index == state->selected && state->focus_area == FOCUS_TRACKLIST) {
            attron(A_REVERSE);
        }
        
        if (track_index < state->count) {
            // regular track
            if (track_index == state->current_playing && state->is_playing) {
                mvprintw(y, 0, "> ");
            } else if (track_index == state->current_playing) {
                mvprintw(y, 0, "| ");
            } else {
                mvprintw(y, 0, "  ");
            }
            
            char display_name[tracklist_width - 3];
            snprintf(display_name, sizeof(display_name), "%s", state->tracks[track_index].name);
            mvprintw(y, 2, "%-*.*s", tracklist_width - 5, tracklist_width - 5, display_name);
        } else if (track_index == state->count) {
            // "Add..." option
            mvprintw(y, 0, "  Add...");
        }
        
        if (track_index == state->selected && state->focus_area == FOCUS_TRACKLIST) {
            attroff(A_REVERSE);
        }
    }
    
    // scroll indicator
    if (state->count + 1 > visible_tracks) {
        int scroll_pos = (state->scroll_offset * (visible_tracks - 1)) / (state->count + 1 - visible_tracks);
        for (int i = 0; i < visible_tracks; i++) {
            char scroll_char = (i == scroll_pos) ? '#' : '|';
            mvaddch(i + 2, tracklist_width - 1, scroll_char);
        }
    }
    
    // control panel
    if (state->selected < state->count) {
        int y = 2;
        
        const char* controls[] = {
            " Play/Pause",
            " Rename",
            " Delete", 
            " Info",
            " Repeat: %s"
        };
        
        for (int i = 0; i < 5; i++) {
            if (state->focus_area == FOCUS_CONTROLS && state->control_selected == i) {
                attron(A_REVERSE);
            }
            
            if (i == 4) {
                mvprintw(y++, tracklist_width, controls[i], state->repeat_mode ? "ON" : "OFF");
            } else {
                mvprintw(y++, tracklist_width, "%s", controls[i]);
            }
            
            if (state->focus_area == FOCUS_CONTROLS && state->control_selected == i) {
                attroff(A_REVERSE);
            }
        }
        
        if (y < height - 4) {
            mvprintw(y + 1, tracklist_width, "Duration: %.1fs", state->tracks[state->selected].duration);
        }
    }
    
    // separator line
    mvhline(height - 4, 0, '-', width);
    
    // player area
    if (state->focus_area == FOCUS_PLAYER) {
        attron(A_BOLD);
    }
    mvprintw(height - 3, 0, "Player: ");
    if (state->focus_area == FOCUS_PLAYER) {
        attroff(A_BOLD);
    }
    
    if (state->current_playing >= 0) {
        char player_info[256];
        snprintf(player_info, sizeof(player_info), "%s [%.1f/%.1fs] %s%s",
                state->tracks[state->current_playing].name,
                state->current_position,
                state->tracks[state->current_playing].duration,
                state->is_playing ? "Playing" : "Paused",
                state->repeat_mode ? " (Repeat)" : "");
        mvprintw(height - 3, 8, "%-*.*s", width - 10, width - 10, player_info);
        
        // progress bar
        int progress_width = width - 2;
        if (progress_width > 0 && state->tracks[state->current_playing].duration > 0) {
            double progress = state->current_position / state->tracks[state->current_playing].duration;
            if (progress > 1.0) progress = 1.0;
            if (progress < 0.0) progress = 0.0;
            
            int filled_chars = (int)(progress * (progress_width - 2));
            
            mvprintw(height - 2, 0, "[");
            for (int i = 0; i < progress_width - 2; i++) {
                if (i < filled_chars) {
                    mvaddch(height - 2, i + 1, '=');
                } else if (i == filled_chars && state->is_playing) {
                    mvaddch(height - 2, i + 1, '>');
                } else {
                    mvaddch(height - 2, i + 1, '-');
                }
            }
            mvaddch(height - 2, progress_width - 1, ']');
        }
    } else {
        mvprintw(height - 3, 8, "%-*.*s", width - 10, width - 10, "No track loaded");
        mvprintw(height - 2, 0, "[%*s]", width - 3, "");
    }
    
    // status line
    mvprintw(height - 1, 0, "%-*s", width - 1, "");
    if (state->input_mode != INPUT_NONE) {
        mvprintw(height - 1, 0, "Enter path: %s", state->input_buffer);
    } else {
        mvprintw(height - 1, 0, "Status: %s | Tracks: %d | Selected: %d", 
                state->status_msg, state->count, state->selected + 1);
    }
    
    refresh();
}

// handle controls input
void handle_controls_input(PlayerState *state, int ch) {
    switch (ch) {
        case KEY_UP:
            if (state->control_selected > 0) state->control_selected--;
            break;
        case KEY_DOWN:
            if (state->control_selected < 4) state->control_selected++;
            break;
        case KEY_LEFT:
            // seek only if track is playing
            if (state->current_playing >= 0 && state->sound_loaded) {
                seek_track(state, -5.0);
            } else {
                snprintf(state->status_msg, sizeof(state->status_msg), "No track playing");
            }
            break;
        case KEY_RIGHT:
            // seek only if track is playing
            if (state->current_playing >= 0 && state->sound_loaded) {
                seek_track(state, 5.0);
            } else {
                snprintf(state->status_msg, sizeof(state->status_msg), "No track playing");
            }
            break;
        case '\n':
        case '\r':
            if (state->selected < state->count) {
                switch (state->control_selected) {
                    case 0:
                        if (state->current_playing == state->selected) {
                            toggle_playback(state);
                        } else {
                            play_track(state, state->selected);
                        }
                        break;
                    case 1:
                        state->input_mode = INPUT_RENAME;
                        strcpy(state->input_buffer, state->tracks[state->selected].name);
                        break;
                    case 2:
                        delete_track(state, state->selected);
                        break;
                    case 3:
                        snprintf(state->status_msg, sizeof(state->status_msg), 
                                "Track: %s, Duration: %.1fs", 
                                state->tracks[state->selected].name, 
                                state->tracks[state->selected].duration);
                        break;
                    case 4:
                        state->repeat_mode = !state->repeat_mode;
                        snprintf(state->status_msg, sizeof(state->status_msg), 
                                "Repeat mode: %s", state->repeat_mode ? "ON" : "OFF");
                        break;
                }
            }
            break;
        case '\t':
            state->focus_area = FOCUS_PLAYER;
            break;
        case 27: // ESC
            state->focus_area = FOCUS_TRACKLIST;
            break;
    }
}

// handle main input
void handle_input(PlayerState *state) {
    int ch = getch();
    
    if (state->input_mode != INPUT_NONE) {
        if (ch == '\n' || ch == '\r') {
            if (state->input_mode == INPUT_ADD_TRACK) {
                add_track(state, state->input_buffer);
            } else if (state->input_mode == INPUT_RENAME && state->selected < state->count) {
                strncpy(state->tracks[state->selected].name, state->input_buffer, MAX_NAME - 1);
                state->tracks[state->selected].name[MAX_NAME - 1] = '\0';
                save_playlist(state);
                strcpy(state->status_msg, "Track renamed");
            }
            state->input_mode = INPUT_NONE;
            state->input_buffer[0] = '\0';
        } else if (ch == 27) {  // ESC
            state->input_mode = INPUT_NONE;
            state->input_buffer[0] = '\0';
            strcpy(state->status_msg, "Cancelled");
        } else if (ch == KEY_BACKSPACE || ch == 127 || ch == 8) {
            int len = strlen(state->input_buffer);
            if (len > 0) {
                state->input_buffer[len - 1] = '\0';
            }
        } else if (ch >= 32 && ch < 127) {
            int len = strlen(state->input_buffer);
            if (len < MAX_PATH - 1) {
                state->input_buffer[len] = ch;
                state->input_buffer[len + 1] = '\0';
            }
        }
        return;
    }
    
    switch (state->focus_area) {
        case FOCUS_TRACKLIST:
            switch (ch) {
                case KEY_UP:
                    if (state->selected > 0) {
                        state->selected--;
                    }
                    break;
                case KEY_DOWN:
                    // special logic: if at end of list, switch to player
                    if (state->selected < state->count) {
                        state->selected++;
                    } else {
                        state->focus_area = FOCUS_PLAYER;
                    }
                    break;
                case KEY_LEFT:
                    // in tracklist mode - previous track
                    prev_track(state);
                    break;
                case KEY_RIGHT:
                    // in tracklist mode - next track
                    next_track(state);
                    break;
                case '\n':
                case '\r':
                    if (state->selected == state->count) {
                        state->input_mode = INPUT_ADD_TRACK;
                        state->input_buffer[0] = '\0';
                    } else if (state->selected < state->count) {
                        if (state->current_playing == state->selected) {
                            toggle_playback(state);
                        } else {
                            play_track(state, state->selected);
                        }
                    }
                    break;
                case '\t':
                    if (state->selected < state->count) {
                        state->focus_area = FOCUS_CONTROLS;
                    } else {
                        state->focus_area = FOCUS_PLAYER;
                    }
                    break;
                case 'p':
                case 'P':
                    state->focus_area = FOCUS_PLAYER;
                    break;
                case 'd':
                case 'D':
                    if (state->selected < state->count) {
                        delete_track(state, state->selected);
                    }
                    break;
                case ' ':
                    toggle_playback(state);
                    break;
            }
            break;
            
        case FOCUS_CONTROLS:
            handle_controls_input(state, ch);
            break;
            
        case FOCUS_PLAYER:
            switch (ch) {
                case KEY_UP:
                    // switch back to tracklist
                    state->focus_area = FOCUS_TRACKLIST;
                    if (state->selected > state->count) {
                        state->selected = state->count;
                    }
                    break;
                case '\n':
                case '\r':
                case ' ':  // space for pause/play
                    toggle_playback(state);
                    break;
                case KEY_LEFT:
                    // in player mode - seek backward
                    seek_track(state, -5.0);
                    break;
                case KEY_RIGHT:
                    // in player mode - seek forward
                    seek_track(state, 5.0);
                    break;
                case KEY_DOWN:
                    // next track
                    next_track(state);
                    break;
                case 27:  // ESC
                    state->focus_area = FOCUS_TRACKLIST;
                    break;
                case '\t':
                    state->focus_area = FOCUS_TRACKLIST;
                    break;
            }
            break;
    }
    
    if (ch == 'q' || ch == 'Q') {
        endwin();
        cleanup_player_state(state);
        exit(0);
    }
}