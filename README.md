# nimbus

***lightweight terminal audio player built on c, ncurses and miniaudio. currently linux only.***

# features

* supports wav, mp3, flac, ogg and more
* autosave tracklist and playback state
* simple ncurses-based tui
* minimal dependencies (ncurses, miniaudio, pthread)
* fast startup and low resource usage
* keyboard-only control

# controls

**general**:

* q - quit
* tab - switch between areas (tracklist → controls → player)
* esc - return to tracklist
* ↑/↓ - navigate menu items
* ←/→ - seek backward/forward 5 seconds (when track is playing)
* enter - execute selected action (play/pause, rename, delete, info, repeat toggle)

**tracklist**:

* ↑/↓ - navigate tracks
* ←/→ - previous/next track
* enter - play selected track (or add new if on "Add...")
* space - pause/play
* d - delete selected track
* p - switch to player area

**player**:

* ↑ - return to tracklist
* ↓ - next track
* ←/→ - seek backward/forward 5 seconds
* space/enter - pause/play

**text input**:
* enter - confirm input
* esc - cancel input
* backspace - delete character

# building

**installation**:
```git clone https://github.com/rrootpaper/nimbus```

**dependencies**:

* ncurses
* miniaudio.h
* pthread
* gcc

**compilation**: 
    ```gcc src/*.c -o player -lncurses -lpthread -ldl -lm```