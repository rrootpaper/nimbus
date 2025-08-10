#include "nimbus.h"

// save playlist to file
void save_playlist(PlayerState *state) {
    FILE *file = fopen(".playlist.txt", "w");
    if (!file) return;
    
    fprintf(file, "%d\n", state->count);
    for (int i = 0; i < state->count; i++) {
        fprintf(file, "%s|%s\n", state->tracks[i].path, state->tracks[i].name);
    }
    fclose(file);
}

// load playlist from file
void load_playlist(PlayerState *state) {
    FILE *file = fopen(".playlist.txt", "r");
    if (!file) return;
    
    int count;
    if (fscanf(file, "%d\n", &count) != 1) {
        fclose(file);
        return;
    }
    
    char line[MAX_PATH + MAX_NAME + 10];
    state->count = 0;
    
    while (fgets(line, sizeof(line), file) && state->count < count && state->count < MAX_TRACKS) {
        line[strcspn(line, "\n")] = 0;
        
        char *separator = strchr(line, '|');
        if (!separator) continue;
        
        *separator = '\0';
        char *path = line;
        char *name = separator + 1;
        
        // check if file exists
        if (access(path, F_OK) == 0) {
            Track *track = &state->tracks[state->count];
            strncpy(track->path, path, MAX_PATH - 1);
            track->path[MAX_PATH - 1] = '\0';
            strncpy(track->name, name, MAX_NAME - 1);
            track->name[MAX_NAME - 1] = '\0';
            track->duration = get_sound_length_in_seconds(&state->engine, path);
            track->valid = 1;
            
            if (track->duration > 0) {
                state->count++;
            }
        }
    }
    
    fclose(file);
    if (state->count > 0) {
        snprintf(state->status_msg, sizeof(state->status_msg), "Loaded %d tracks", state->count);
    }
}

// add track to playlist
void add_track(PlayerState *state, const char *path) {
    if (state->count >= MAX_TRACKS) {
        strcpy(state->status_msg, "Maximum tracks reached");
        return;
    }
    
    if (access(path, F_OK) != 0) {
        strcpy(state->status_msg, "File not found");
        return;
    }
    
    Track *track = &state->tracks[state->count];
    strncpy(track->path, path, MAX_PATH - 1);
    track->path[MAX_PATH - 1] = '\0';
    
    // extract filename
    const char *filename = strrchr(path, '/');
    if (filename) {
        filename++;
    } else {
        filename = path;
    }
    strncpy(track->name, filename, MAX_NAME - 1);
    track->name[MAX_NAME - 1] = '\0';
    
    track->duration = get_sound_length_in_seconds(&state->engine, path);
    track->valid = 1;
    
    if (track->duration <= 0) {
        strcpy(state->status_msg, "Unsupported audio format");
        return;
    }
    
    state->count++;
    save_playlist(state);
    snprintf(state->status_msg, sizeof(state->status_msg), "Added: %s", track->name);
}

// delete track from playlist
void delete_track(PlayerState *state, int index) {
    if (index < 0 || index >= state->count) return;
    
    // stop if currently playing
    if (state->current_playing == index) {
        pthread_mutex_lock(&state->mutex);
        if (state->sound_loaded) {
            ma_sound_stop(&state->sound);
            ma_sound_uninit(&state->sound);
            state->sound_loaded = 0;
        }
        pthread_mutex_unlock(&state->mutex);
        state->current_playing = -1;
        state->is_playing = 0;
    } else if (state->current_playing > index) {
        state->current_playing--;
    }
    
    // shift tracks
    for (int i = index; i < state->count - 1; i++) {
        state->tracks[i] = state->tracks[i + 1];
    }
    state->count--;
    
    // adjust selection
    if (state->selected >= state->count && state->count > 0) {
        state->selected = state->count - 1;
    }
    
    save_playlist(state);
    strcpy(state->status_msg, "Track deleted");
}