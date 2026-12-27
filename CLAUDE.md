# Infernal Machine for iOS: notes for Claude Code sessions

An unofficial iPhone/iPad build of Indiana Jones and the Infernal Machine (1999), on Indycompiled (loerting), which
builds on OpenJones3D (smlu): the engine reimplemented, with a native SDL3 + OpenGL ES 3 layer. The owner plays it on
an iPhone (iOS 18+), isn't a programmer, and reads everything on a phone.

- **Repo:** sithewok13-dev/Indycompiled (public fork, AGPL-3.0). **Build branch:** `ios`. `main` follows loerting's
  `main`; don't commit to it.
- **iOS code:**
  - `Libs/std/SDL/stdIosSDL.c/.h`: game data in Documents (the folder holding CD1.GOB, up to two folders down,
    becomes the working dir; the "Add your game files" screen until it's there), the log (`Documents/IndyLog.txt`),
    run-loop waits, and the GLES 3 context through ANGLE (Metal) on SDL's CAMetalLayer.
  - Hooks, all `#ifdef INDY_IOS`: `Jones3D/main.c`, `Libs/wkernel/wkernelSDL.c` (window), `stdDisplaySDL.c`
    (context, swap), `stdGLES.c` (function loading), the waits in `stdCrtCompat.c` (J3D_Sleep), `smushPlaySDL.c`,
    `JonesMenuSDL.c`.
  - Build: `cmake/toolchains/ios-arm64.cmake`, `cmake/ios.cmake` (ANGLE, frameworks, the .app), `packaging/ios/`.
  - CI: `.github/workflows/ios.yml` (macos-15, GitHub's hosted runners; never the owner's self-hosted Mac: this
    repo is public). Builds and caches ANGLE, builds the app, packs an unsigned IPA as the run's artifact, and fails
    if game data is in the app. It publishes nothing.
- **Touch controls:** for now Indycompiled's own (`Libs/indy/indyTouch.c`, made for Android). The owner's shared
  standard (move stick, SAVE/LOAD, MENU and its tray, weapon wheel, CHEAT `sithewok`, safe areas) is still to do;
  see the openjkdf2-ios CLAUDE.md for it.
- **Waits on the main thread** must run the run loop (`stdIos_Wait`), never sleep: UIKit holds touches back.

## Rules

- **Never commit, upload, bundle or publish game files** (GOB, CND/NDY, MAT, 3DO, KEY, SNM, the .exe, installers,
  zips), here or anywhere public. The owner's copy is in the private repo sithewok13-dev/jk-files, release
  `infernal-data` (made by its `extract-infernal-gog.yml`); use it only for a local Linux test rig.
- **Nothing public** (a release, the AltStore / SideStore source, the website) without the owner's explicit go.
- **Licence:** AGPL-3.0 (LICENSE). Keep the notices; credit smlu (OpenJones3D), loerting (Indycompiled) and
  Lucasfilm / LucasArts (the game). No Lucasfilm logos or box art in the app or its icon.
- **Commits:** identity `Claude <noreply@anthropic.com>`; subject `iOS: ...`, then a plain wrapped body; end with
  the session's attribution trailer lines. No AI model names in commits, code or docs. No PRs (above all none to
  smlu's or loerting's repos). Never force-push or push tags. Use `gh api` REST only.
- **Testing:** Linux build with the real data (local only, under Xvfb), compile checks in CI. The owner tests on
  the device. Say plainly what was and wasn't tested.
- **Talking to the owner:** plain words, short messages, direct links, honesty about mistakes and untested things.
