# AMBR 0.2.8 Preview 4

SampQOL är freeware med [egen licens](https://github.com/snarebes/SampQOL-OS/blob/main/LICENSE). Offentlig manual använd som funktionsreferens. Ingen programkod, grafik eller binär från SampQOL ingår.

# Licenser för Android 0.1

Granskning av källträdet 16654065, .gitmodules, README, Makefile.common, Makefile.android och paketerade texter. Avser testbygget. Enskilda bank- och projektfiler behöver fortsatt granskning före bred distribution.

| Del | Underlag och beslut |
|---|---|
| Tracker och motor | LICENSE, MIT © 2025 ChipNomad och © 2026 paiheulevrai. Behåll hela texten vid ändring och kopiering. |
| Ableton Link | [LICENSE.md vid 9c90912](https://github.com/Ableton/link/blob/9c9091275e707ab09d09a5a608fcdb84bf0dec85/LICENSE.md) anger GPL-2.0 eller senare och separat väg för proprietär användning. README och tracker/packaging/common/licenses/ABLETON_LINK.txt anger att originalets specialtillstånd inte överförs. Touch har inget verifierat eget avtal och väljer inte GPL-distribution i 0.1. Android använder CCT_DISABLE_LINK, link_backend_stub.cpp och ingen Link/Asio-submodul. Originalets produktspecifika påstående om tillstånd ingår inte i APK. Utred villkor innan återaktivering. |
| SDL 2.32.10 | LICENSE.txt i SDL-arkivet, zlib. Behåll meddelandet och märk ändrad Java-kod. Förkompilerad libSDL2.so från repositoryt. Kontrollera binärens ursprung mot källbygge före släpp. |
| CLAP | [LICENSE vid cd94482](https://github.com/free-audio/clap/blob/cd94482ba5941ae410809b6fbaed3bc851044270/LICENSE), MIT. Headerfiler behövs av clap_host.cpp även vid Androidbygge. |
| chipnomad_lib/external | Lokala licensfiler för ayumi, digisophie, emu76489, gb_apu, aphex, monksynth, open303, signalsmith, miniz och insert_fx innehåller MIT-villkor. chips använder zlib/libpng, ymfm BSD-3-Clause och msfa Apache-2.0. Behåll copyright, villkor och friskrivningar, markera ändringar enligt respektive licens. |
| Övrig DSP | tracker/packaging/portmaster/license/LICENSE.mutable-instruments.md samt common/licenses/BEADS.txt, gb_apu, stb_vorbis.txt och INSERT_FX.txt kompletterar källfilerna. |
| Typsnitt och ljuddata | Behåll common/licenses, OFL-texter, CC0-meddelanden och bankernas separata tillskrivningar och delningsvillkor. Ingen generell MIT-licens för innehåll. |

scripts/touch-apk.sh inkluderar extra texter i assets/notices samt originalets licenskatalog under assets/choochootracker_data. Distribution av 909 tillåts kostnadsfritt enligt samples/909/TR909SET.TXT och förbjuds i vinstsyfte. Behåll hela uppsättningen och textfilen oförändrade. ST-01/st-notes.txt innehåller krediter men inga tydliga distributionsvillkor. För ChocolateAmen hittades ingen tillräcklig licenstext i samplemappen. Båda undantas från Touch-paketet i väntan på klarläggande. Källfilerna ligger kvar. Kontrollera demoprojekt som kan referera till dem.
