# Broken Linux tarball

The Linux tarball that comes with Qt and FFmpeg inside
(`musica-<version>-linux-x86_64.tar.gz`, from `platform/linux/package.sh`,
added in eb5621d) crashes as soon as it starts. Until that's fixed it isn't
attached to a release: 0.4.1-dev.1 is Windows only, and Linux users stay on
0.4.0-dev.1.

## What happens
The `linux` workflow's `try` job starts `musica/musica` under Xvfb and
expects it to keep running for 10 seconds. Instead it dies with a
segmentation fault, exit code 139, about 2 seconds after starting:

```
qt.multimedia.symbolsresolver: Couldn't load pipewire-0.3 library
qt.multimedia.symbolsresolver: Couldn't resolve pipewire-0.3 symbols
Detected locale "C" with character encoding "ANSI_X3.4-1968", which is not UTF-8.
Qt depends on a UTF-8 locale, and has switched to "C.UTF-8" instead.
...
Segmentation fault         DISPLAY=:99 timeout 10 "$app"
musica/musica quit with 139
```

It happened in both runs that built it:
- run 49351673026, on fb71ded (the merge of the packages branch)
- run 49353880183, on 774d79a (version 0.4.1)

The `package` job that builds the tarball passes. Only starting it fails.
The log shows no backtrace, so where it crashes isn't known yet.

## Not in 0.4.1 either
The AppImage and the Flatpak wait for 0.5 on purpose. The Flatpak also
doesn't build in CI yet: the FFmpeg module stops with
`bwrap: Can't find source path .../rofiles/...: Permission denied`.

## To do
- [ ] Get a backtrace of the crash (core dump, or gdb in the `try` job)
- [ ] Fix it, and see the `try` job pass
- [ ] Attach the tarball to the next release
