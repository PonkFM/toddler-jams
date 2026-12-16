# TODDLER JAMS

A music toy for very small hands, for the M-VAVE FM-1. Every key does something happy, nothing is a menu, nothing
flashes, and the sound never gets louder than the ceiling a grown-up sets.

![TODDLER JAMS](docs/card.png)

## Three games

SEL switches between them.

**ANIMALS.** The white keys are sixteen friends: a cow, a pig, a sheep and a horse from the farm; a puppy, a kitty, a
bunny and a bird from the backyard; a duck, a frog, a turtle and a fish from the pond; a bear, an owl, a fox and a
hedgehog from the forest. Each one pops up in its own place, says its sound and shows its name and its word (COW, MOO!).
The black keys are their babies: smaller, squeakier, faster. Left alone for a while, a friend falls asleep.

**RAINBOW.** A rainbow xylophone. Every key is a note of C major, so nothing sounds wrong, and every note sends up a
smiling shape in its colour, with its name: RED CIRCLE, YELLOW HEART, BLUE STAR. The colours follow the notes (C red,
D orange, E yellow, F green, G blue, A purple, B pink) and the shape follows the octave. At night it is a music box.

**SILLY.** Twenty-seven silly sounds: BOING, POP, whistles up and down, HONK, SQUEAK, BUBBLES, ZIP, WOBBLE, CUCKOO,
DING DONG, CHOO CHOO, BEEP BEEP, PEW, WHEE, WAH WAH, and on the black keys BOOM, CLAP, TICK TOCK, KAZOO, SPLASH,
BOUNCE, RATTLE, BLING, HIC, YAWN, TA-DA. A round blob does every one of them (jumps, squashes, spins, droops, hiccups)
and changes colour each time.

## The buttons

| | |
| --- | --- |
| SEL | the next game (a grown-up can lock it) |
| OCT- / OCT+ | BIG and LITTLE: bigger and lower, or smaller and squeakier, for everything |
| PLAY | a gentle band to jam with: kick, shaker, a soft clap, bass and keys on C G Am F, so the rainbow always fits |
| SEQ | a sing-along: OLD MACDONALD in ANIMALS (the friend she pressed last does the "moo moo here"), TWINKLE TWINKLE in RAINBOW (the key lights show the tune), POP GOES THE WEASEL in SILLY (the blob hides, then POP!) |
| REC | a drum roll and TA-DA, with confetti |
| FX | bubbles |
| LFO | twinkling stars |
| ENV | a rainbow across the sky |
| ARP | peekaboo (the curtains close and open again) |
| SAVE | good night and good morning (the night fades in over a second, the morning has a rooster) |
| EDIT | hearts; held 2 seconds: how to play |
| GLO | YAY! (claps); held 2 seconds: the grown-ups' page |
| HOME | quiet: the music stops |
| any knob | spins: through the friends, up and down the xylophone, a ratchet for the blob |

All the keys glow a little, so it is clear there is something to press.

## For grown-ups

Hold **GLO** for two seconds. The page closes again on any key (or by itself after a while), so she cannot get stuck
in it.

| | |
| --- | --- |
| K1 LOUDEST | SOFT, MEDIUM or LOUD: a ceiling on the sound. Press every key at once and it still stays under it. The MASTER knob is the volume as always, but it can never pass this |
| K2 GAME (SEL) | FREE or LOCKED: locked, SEL only clicks |
| K3 BAND SPEED | SLOW, MEDIUM or FAST |
| K4 NAP AFTER | 2 MIN, 5 MIN or NEVER: with nothing pressed for that long (and no music playing), the screen says NIGHT NIGHT, the sound stops and the lights go out; any key wakes it |

Hold **EDIT** for two seconds for a page of what every button does.

The settings, the game and day or night are kept (saved a few seconds after a change, while nothing sounds).

## What is in it

Everything is made here: no samples, no recordings, no pictures from anywhere else, no characters from shows or
books. The friends are drawn from shapes (round, soft, with eyes that blink and mouths that open with their voices).
Their calls come from a small voice synthesizer: a buzzy source through two resonances, the way a throat and a mouth
shape a sound, with pitch, vowel and loudness drawn as curves over time (`tools/gen_voices.py`). Every voice is levelled
against the others by `tools/level_voices.py`, so no friend is much louder than another. The songs are old ones
that belong to everyone.

## Building

TODDLER JAMS is built on [Dinghy](https://github.com/zvenson/dinghy). GitHub builds it on every push (`build.yml`)
and builds and signs a release on a tag (`release.yml`, the Firmware Hub's shared workflow). To build it yourself you
need the JieLi toolchain (`tools/get_toolchain.sh`) and the AC79 SDK:

    sh build.sh                      # build/toddlerjams.fwsc
    sh tests/run_tests.sh            # the host tests

On a computer, without an FM-1:

    sh tests/run_host.sh tests/scripts/tour.txt     # the screens as PNG, the sound as WAV
    cc -O2 -Ifirmware/src -o build/host/art_sheet tests/art_sheet.c && build/host/art_sheet   # all the friends

| | |
| --- | --- |
| `firmware/src/toddlerjams.c` | the games, the buttons, the pages, what moves on the screen |
| `tj_sound.h`, `tj_voices.h` | the engines and the voices |
| `tj_music.h` | the band, the songs, the surprises, the room and the volume ceiling (the audio interrupt) |
| `tj_art.h`, `tj_scene.h`, `tj_gfx.h` | the friends, the places, the shapes, the soft-edged drawing |
| `tj_font.h` | round letters (Fredoka, made by `tools/gen_font.py`) |

## Licence

GPL-3.0-only, like Dinghy. See [LICENSING.md](LICENSING.md) for who made what.
