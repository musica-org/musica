# Step 07 — Shuffle and repeat

Figma has no design for these, so they borrow the player bar's language:
Material Symbols `shuffle`, `repeat` and `repeat_one` at 24px, in `#E7E0E8`
when off and the accent `#c054ff` when on. They sit either side of the
progress bar, outside the times, so the transport and right-side controls
stay where the Figma puts them.

## Shuffle
- Turning it on moves the current song to the top of the queue and puts every
  other song (played or not) after it in random order. The queue panel shows
  the real play order.
- Turning it off puts the queue back in its original order and carries on
  from the current song.
- Each queue entry remembers its place in the original order
  (`Player::m_order`), so songs added while shuffled keep a sensible place:
  "play next" stays right after the song it was added after, and "add to
  queue" stays at the end.
- With shuffle on, the album and playlist play buttons start on a random song
  (`playTracks(tracks)` with no index). Clicking a particular song starts on
  that song and shuffles the rest.

## Repeat
The button cycles off → all → one.

| mode | end of a song | end of the queue | next / previous |
|---|---|---|---|
| off | next song | stop | stop at the ends |
| all | next song | back to the first song | wrap around |
| one | same song again | n/a | move on, wrapping around |

- The song that repeat leads to is preloaded like any next song, so both modes
  stay gapless (and crossfade, if it's on).
- Repeat all doesn't reshuffle when the queue starts over.

## Saved
`playback/shuffle` and `playback/repeat` in QSettings.

## Hotkeys
S toggles shuffle, R cycles repeat (rebindable in options › hotkeys).
