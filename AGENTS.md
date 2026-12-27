# ChooChoo Touch

Läs denna fil och relevanta delar av SPECIFICATION.md samt originalkoden före varje uppdrag.
Följ arbetsreglerna i §20. Prioritera läsbarhet, enkel användning och snabb redigering.
Arbeta i små testbara ändringar. Behåll fungerande musikfunktioner, projektformat och originalets historik.
Kräv godkännande för att ta bort krav eller musikfunktioner. Dokumentera avvikelser och arkitekturbeslut.
Håll nycklar och lösenord utanför Git. Länka inte Ableton Link utan rättighetskontroll enligt LICENSE_NOTES.md.

Efter varje godkänd AMBR-version, följ [säkerhetskopieringen](BUILD.md#ambr-backup).
Kontrollera godkännande för offentlig publicering av just den versionen och dess historik.
Verifiera återläsningen och GitHub Actions före slutrapporten. Flytta aldrig en arkiverad version.

Använd BUILD.md för Touch. Bygg efter varje större ändring, kör relevanta tester enligt TESTING.md,
rätta byggfel och uppdatera ROADMAP.md och CHANGELOG.md före tydliga, avgränsade commits.
Skilj automatiska kontroller från emulator- och hårdvarutester. Rapportera kvarstående risker.
Användaren har godkänt start av 0.2. Testa och utvärdera före 0.3. Nedan följer originalets plattformsanvisningar.

# ChooChooTracker agent notes

## Builds

- Windows: run from `tracker` with MSYS2 UCRT64: `make -j4 windows`.
- From PowerShell, invoke MSYS2 Bash and escape the workspace spaces; set
  `HOME` and `TMPDIR` inside the workspace because the sandbox may block
  MSYS2's default locations:

  ```powershell
  & 'C:\msys64\usr\bin\bash.exe' -lc 'export PATH=/ucrt64/bin:/usr/bin; cd tracker; mkdir -p build/msys-home build/msys-tmp; export HOME="$(pwd)/build/msys-home"; export TMPDIR="$(pwd)/build/msys-tmp"; make -j4 windows'
  ```
- Windows releases must ship as a complete package: include the executable,
  required DLLs, and all runtime assets/dependencies, like the PortMaster
  package.
- PortMaster: use the existing WSL2 ARM64 toolchain: `make -j4 PortMaster`.
- For a PortMaster release, run `make -j4 -f Makefile.portmaster PortMaster-deploy`.
  It writes `releases/choochootracker.zip`; validate it with
  `unzip -t releases/choochootracker.zip`. Final releases still require a
  hardware check on the target console.
- Linux AppImage: run `make -j4 -f Makefile.linux appimage` from `tracker`.
  Writes `releases/ChooChooTracker-<date>-<version>-x86_64.AppImage`. See
  `docs/build-notes.md` for what it bundles and why.
- macOS (experimental): on a Mac, from `tracker`, run
  `bash platforms/macos/check-sdl2.sh --download`, then `make -j4 macOS-deploy`.
  This builds a self-contained universal Intel/Apple Silicon `.app` ZIP in
  `releases/`, ad-hoc signed but not notarized. `.github/workflows/macos.yml`
  validates it on both architectures and publishes on release publication or
  an explicit manual `release_tag`. See `docs/build-notes.md` for backfills.
- Linux tar.gz package: ALWAYS build with `make -j4 -f Makefile.linux
  linux-package` from `tracker` (not the bare `linux` target). It builds the
  app and packs `build/linux/ChooChooTracker-<date>-<version>-Linux-<arch>.tar.gz`
  with the launcher script, README, USER_MANUAL and licenses. The bare
  `make linux` target is for quick compile checks only.
- PS4 homebrew (experimental): with the OpenOrbis toolchain
  (`export OO_PS4_TOOLCHAIN=...`, see `docs/build-notes.md`), from `tracker` run
  `make -j4 -f Makefile.ps4 ps4-pkg`. Writes
  `releases/ChooChooTracker-<date>-<version>-PS4.pkg`; needs a hardware check.
- Haiku / RenkuOS (experimental): built natively inside the Haiku VM, from
  `tracker` run `make -j2 -f Makefile.haiku haiku-hpkg`. Writes
  `releases/choochootracker-<version>-1-x86_64.hpkg`; needs a hardware/VM
  check. See `docs/build-notes.md`.
- Web: Emscripten is already installed at `.tmp/emsdk`. Use PowerShell, not
  MSYS2 Bash. The SDK requires its bundled Python:

  ```powershell
  Set-ExecutionPolicy -Scope Process -ExecutionPolicy Bypass -Force
  . .\.tmp\emsdk\emsdk_env.ps1
  $env:PATH += ';C:\msys64\usr\bin;C:\msys64\ucrt64\bin'
  $empy = $env:EMSDK_PYTHON -replace '\\','/'
  $empp = "$env:EMSDK/upstream/emscripten/em++.py"
  Set-Location tracker
  & 'C:\msys64\usr\bin\make.exe' -j8 -f Makefile.web web-deploy `
    'COMMON_CFLAGS=-std=c++17 -Wall -Os -DTEST' `
    "EMXX=$empy $empp"
  ```

- If web reports `clang++.exe: permission denied`, repair the execution
  permission/security block on `.tmp/emsdk/upstream/bin/clang++.exe`; do not
  install another Emscripten SDK.
- `web-deploy` updates the checked-in `web/dist/` bundle. Regenerate and
  commit it after WebAssembly source changes; Vercel serves that bundle
  directly and does not build Emscripten itself.
- `docs/build-notes.md` is the canonical human-readable build reference; keep
  commands here synchronized with it.

## Verification and commits

- Releases after `v1.0.26-alpha` use the Beta label (`-beta`), not Alpha.
  Keep historical release tags and assets unchanged.
- Run `make -f Makefile.test -j4` from `tracker` after engine changes.
- Before a beta commit, update `docs/USER_MANUAL.md`. Never update in-app help.
- The worktree can contain user changes and deletions. Stage only files that
  belong to the current task; never include unrelated deletions in a commit.
