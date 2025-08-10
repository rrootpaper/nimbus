#ifndef NIMBUS_H
#define NIMBUS_H

#include "miniaudio.h"
#include <ncurses.h>
#include <string.h>
#include <stdlib.h>
#include <pthread.h>
#include <locale.h>
#include <unistd.h>

#define MAX_TRACKS 100
#define MAX_PATH 512
#define MAX_NAME 256

// track structure
typedef struct {
    char path[MAX_PATH];
    char name[MAX_NAME];
    double duration;
    int valid;
} Track;

// main player state
typedef struct {
    Track tracks[MAX_TRACKS];
    int count;
    int selected;
    int current_playing;
    int is_playing;
    int repeat_mode;
    double current_position;
    ma_engine engine;
    ma_sound sound;
    int sound_loaded;
    int focus_area;
    int control_selected;
    char input_buffer[MAX_PATH];
    int input_mode;
    char status_msg[512];
    pthread_mutex_t mutex;
    int scroll_offset;
} PlayerState;

// interface focus areas
enum FocusArea {
    FOCUS_TRACKLIST = 0,
    FOCUS_CONTROLS = 1,
    FOCUS_PLAYER = 2
};

// input modes
enum InputMode {
    INPUT_NONE = 0,
    INPUT_ADD_TRACK = 1,
    INPUT_RENAME = 2
};

// functions from core.c
void init_player_state(PlayerState *state);
void cleanup_player_state(PlayerState *state);
void update_current_position(PlayerState *state);

// functions from playlist.c
void save_playlist(PlayerState *state);
void load_playlist(PlayerState *state);
void add_track(PlayerState *state, const char *path);
void delete_track(PlayerState *state, int index);

// functions from audio.c
double get_sound_length_in_seconds(ma_engine* engine, const char* filepath);
void play_track(PlayerState *state, int index);
void toggle_playback(PlayerState *state);
void seek_track(PlayerState *state, double offset);
void next_track(PlayerState *state);
void prev_track(PlayerState *state);

// functions from ui.c
void update_scroll(PlayerState *state);
void draw_interface(PlayerState *state);
void handle_input(PlayerState *state);
void handle_controls_input(PlayerState *state, int ch);

#endif // NIMBUS_H