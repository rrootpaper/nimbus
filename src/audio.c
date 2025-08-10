#include "nimbus.h"

// get audio file duration
double get_sound_length_in_seconds(ma_engine* engine, const char* filepath) {
    ma_sound temp_sound;
    if (ma_sound_init_from_file(engine, filepath, 0, NULL, NULL, &temp_sound) != MA_SUCCESS) {
        return 0.0;
    }
    
    ma_uint64 length_in_frames;
    ma_sound_get_length_in_pcm_frames(&temp_sound, &length_in_frames);
    ma_uint32 sample_rate = ma_engine_get_sample_rate(engine);
    double length_in_seconds = (double)length_in_frames / (double)sample_rate;
    
    ma_sound_uninit(&temp_sound);
    return length_in_seconds;
}

// play track
void play_track(PlayerState *state, int index) {
    if (index < 0 || index >= state->count) return;
    
    pthread_mutex_lock(&state->mutex);
    
    // unload current sound
    if (state->sound_loaded) {
        ma_sound_uninit(&state->sound);
        state->sound_loaded = 0;
    }
    
    // load new file
    if (ma_sound_init_from_file(&state->engine, state->tracks[index].path, 0, NULL, NULL, &state->sound) != MA_SUCCESS) {
        pthread_mutex_unlock(&state->mutex);
        strcpy(state->status_msg, "Failed to load audio file");
        return;
    }
    
    state->sound_loaded = 1;
    state->current_playing = index;
    
    // start playback
    if (ma_sound_start(&state->sound) != MA_SUCCESS) {
        ma_sound_uninit(&state->sound);
        state->sound_loaded = 0;
        pthread_mutex_unlock(&state->mutex);
        strcpy(state->status_msg, "Failed to start playback");
        return;
    }
    
    state->is_playing = 1;
    pthread_mutex_unlock(&state->mutex);
    
    snprintf(state->status_msg, sizeof(state->status_msg), "Playing: %s", state->tracks[index].name);
}

// toggle play/pause
void toggle_playback(PlayerState *state) {
    pthread_mutex_lock(&state->mutex);
    if (state->sound_loaded && state->current_playing >= 0) {
        if (state->is_playing) {
            ma_sound_stop(&state->sound);
            state->is_playing = 0;
            strcpy(state->status_msg, "Paused");
        } else {
            ma_sound_start(&state->sound);
            state->is_playing = 1;
            snprintf(state->status_msg, sizeof(state->status_msg), "Playing: %s", 
                    state->tracks[state->current_playing].name);
        }
    }
    pthread_mutex_unlock(&state->mutex);
}

// seek track position
void seek_track(PlayerState *state, double offset) {
    pthread_mutex_lock(&state->mutex);
    if (state->sound_loaded && state->current_playing >= 0) {
        ma_uint64 current_frame;
        ma_sound_get_cursor_in_pcm_frames(&state->sound, &current_frame);
        
        ma_uint32 sample_rate = ma_engine_get_sample_rate(&state->engine);
        double current_time = (double)current_frame / (double)sample_rate;
        double new_time = current_time + offset;
        
        if (new_time < 0) new_time = 0;
        if (new_time > state->tracks[state->current_playing].duration) {
            new_time = state->tracks[state->current_playing].duration;
        }
        
        ma_uint64 new_frame = (ma_uint64)(new_time * sample_rate);
        ma_sound_seek_to_pcm_frame(&state->sound, new_frame);
        
        snprintf(state->status_msg, sizeof(state->status_msg), "Seek: %.1fs", new_time);
    }
    pthread_mutex_unlock(&state->mutex);
}

// play next track
void next_track(PlayerState *state) {
    if (state->count == 0) return;
    
    int next_index = state->current_playing + 1;
    if (next_index >= state->count) {
        if (state->repeat_mode) {
            next_index = 0;
        } else {
            return;
        }
    }
    
    play_track(state, next_index);
    state->selected = next_index;
}

// play previous track
void prev_track(PlayerState *state) {
    if (state->count == 0) return;
    
    int prev_index = state->current_playing - 1;
    if (prev_index < 0) {
        if (state->repeat_mode) {
            prev_index = state->count - 1;
        } else {
            return;
        }
    }
    
    play_track(state, prev_index);
    state->selected = prev_index;
}