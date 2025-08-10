#define MINIAUDIO_IMPLEMENTATION
#include "nimbus.h"

// initialize player state
void init_player_state(PlayerState *state) {
    memset(state, 0, sizeof(PlayerState));
    state->selected = 0;
    state->current_playing = -1;
    state->focus_area = FOCUS_TRACKLIST;
    state->control_selected = 0;
    state->repeat_mode = 0;
    state->scroll_offset = 0;
    strcpy(state->status_msg, "Ready");
    pthread_mutex_init(&state->mutex, NULL);
    
    if (ma_engine_init(NULL, &state->engine) != MA_SUCCESS) {
        strcpy(state->status_msg, "Failed to initialize audio engine");
    }
}

// cleanup resources
void cleanup_player_state(PlayerState *state) {
    save_playlist(state);
    pthread_mutex_lock(&state->mutex);
    if (state->sound_loaded) {
        ma_sound_uninit(&state->sound);
        state->sound_loaded = 0;
    }
    ma_engine_uninit(&state->engine);
    pthread_mutex_unlock(&state->mutex);
    pthread_mutex_destroy(&state->mutex);
}

// update current playback position
void update_current_position(PlayerState *state) {
    pthread_mutex_lock(&state->mutex);
    if (state->sound_loaded && state->current_playing >= 0) {
        ma_uint64 current_frame;
        ma_sound_get_cursor_in_pcm_frames(&state->sound, &current_frame);
        ma_uint32 sample_rate = ma_engine_get_sample_rate(&state->engine);
        state->current_position = (double)current_frame / (double)sample_rate;
        
        // auto advance to next track
        if (state->is_playing && ma_sound_at_end(&state->sound)) {
            if (state->repeat_mode) {
                ma_sound_seek_to_pcm_frame(&state->sound, 0);
                ma_sound_start(&state->sound);
                strcpy(state->status_msg, "Repeating track");
            } else {
                next_track(state);
            }
        }
    }
    pthread_mutex_unlock(&state->mutex);
}