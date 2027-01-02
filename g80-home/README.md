# My G80

A clean, large-type home screen for the 2017 Genesis G80 9.2" head unit, as an app for the unofficial
[G80 Apps](https://github.com/VladislavEkimtcov/g80-platform) launcher. Korean interface.

| Screen | State |
|---|---|
| Home: clock, date, Park state, light / dark | done |
| Fireplace, sketchpad | done |
| Theater: lists MP4 files in `Documents/myg80/videos` on the card | list done, **playback not yet** |

Everything but the home screen opens only in Park, and closes when the car leaves Park. An unknown state counts as driving.

**Not run in a car yet.** Tested headless on a computer; the i686 build links against the unit's library versions.

```sh
export G80_PLATFORM=/path/to/g80-platform
./test.sh           # pictures in build/shots
./build.sh target   # dist/myg80-<version>.g80pkg (run $G80_PLATFORM/tools/sysroot/make_sysroot.sh once before)
```

The package is not signed, so the G80 Apps desktop installer does not offer it yet.
NanumGothic is copied into the package at build time; its licence is in `FONT-LICENSE.txt`.
