# Step 08 — Equalizer and ReplayGain

The Figma has no design for either, so both go in Options › audio in the
style of the rows above them (label on the left, control at x=551, the M3
slider, checkbox and dropdown). The tab scrolls when the window is too short.

## ReplayGain
Plays every song at about the same loudness, using the gain a tagger (foobar2000,
beets, Picard, `rsgain`, …) wrote into the file, or, for songs without tags,
the loudness Musica measured itself (see "Measuring" below).

- **replaygain** row: dropdown with *off*, *track* (every song at the same
  loudness), *album* (albums keep their own quiet and loud songs; the album
  gain moves the whole album together) and *global* (Musica decides: the album
  gain while an album plays in order, the track gain when the queue mixes
  songs). Default: *off*: songs play as they always did until you pick a mode.
- *global* counts a song as played in its album when shuffle is off and the
  song before or after it in the queue has the same album name; singles never
  are. It's worked out again whenever the queue changes, so turning shuffle on
  switches the playing song to its track gain at once.
- A song without the chosen gain uses the other one (album → track and back);
  a song with neither, and not measured (yet), plays unchanged. Under the
  dropdown: what the playing song gets ("this song: −6.2 dB", "this song isn't
  measured yet", "this song couldn't be measured"), and the songs left to measure.
- Tags read: `REPLAYGAIN_TRACK_GAIN`, `REPLAYGAIN_TRACK_PEAK`,
  `REPLAYGAIN_ALBUM_GAIN`, `REPLAYGAIN_ALBUM_PEAK` (ID3 `TXXX`, Vorbis comments,
  APE, MP4 freeform, Matroska tags: FFmpeg exposes them all under these names),
  and Opus' `R128_TRACK_GAIN` / `R128_ALBUM_GAIN` (Q7.8 dB relative to −23 LUFS;
  +5 dB brings them to ReplayGain's −18 LUFS reference).
- Clipping: when a peak tag is there, the gain is lowered so the peak stays
  under full scale.
- The gain is a per-song factor applied while the engine mixes, so it also
  holds during a crossfade (each song fades with its own gain). Changing the
  mode applies at once.

## Measuring
Most downloaded music has no ReplayGain tags, so the library measures it:
- After each scan, every song whose loudness isn't known yet is measured in
  the background, one at a time at low priority: integrated loudness per
  EBU R128 / ITU-R BS.1770-4 (K-weighting at 48 kHz, 400 ms blocks with 75%
  overlap, -70 LUFS absolute and -10 LU relative gates) and the sample peak.
  `audio/Loudness.cpp`; checked against FFmpeg's `ebur128` filter (within
  0.05 LU on mono, stereo, AAC, Opus and FLAC files).
- Songs that already have a track gain aren't decoded: their tag value is
  stored instead (-18 LUFS minus the gain).
- Stored in the library (`tracks.loudness`, `tracks.peak`, schema v5), never
  in the files. A changed file is measured again; one that can't be measured
  (silent, under 400 ms, undecodable) is stored as -1000 so it isn't retried.
- Gain = -18 LUFS (ReplayGain 2.0's reference) minus the loudness. The album
  value combines its songs' energies weighted by length, close to measuring
  them back to back (*Shed*: -7.8 vs -7.7 LUFS measured whole); it is known
  once every song of the album is measured, and until then album mode uses
  the track value.
- Options › audio shows how many songs are left. A rescan stops the
  measuring and starts it again after the scan. About half a second per song.
- File tags always win over a measurement.

## Equalizer
- **equalizer?** row: checkbox, and a preset dropdown next to it: *flat*,
  *bass boost*, *bass cut*, *treble boost*, *vocal*, *loudness*, *rock*,
  *electronic*, *classical*, and *custom* (shown once a band is moved by hand).
- Below it, 10 vertical sliders: 31, 62, 125, 250, 500 Hz, 1, 2, 4, 8, 16 kHz,
  −12…+12 dB in 0.5 dB steps, with the value above each and the frequency
  below. Double-click a slider to put it back to 0.
- Filters: one peaking biquad per band (RBJ Audio EQ Cookbook, Q = √2, one
  octave), per channel, on the mixed float output before the 16-bit
  conversion. Off, or all bands at 0, costs nothing (skipped).
- Headroom: boosting would clip loud songs, so the output is lowered by the
  largest boost (a +6 dB bass boost plays the bass at the old level and the
  rest 6 dB lower). Raise the volume to compensate.
- The coefficients are recomputed when a band or the device's sample rate
  changes; the filter state carries over, so moving a slider doesn't click.

## Settings
Saved under `audio/` like the rest of the tab: `replayGain` (0 off, 1 track,
2 album, 3 global), `equalizer` (bool), `equalizerGains` (10 dB values),
`equalizerPreset`.

## Out of scope
- A ReplayGain pre-amp.
- True-peak measuring (4× oversampled); the sample peak is used.
- More bands, a parametric EQ, or per-device EQ profiles.
