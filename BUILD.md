<a id="step-51"></a>

# AMBR 0.3.0 Preview 51 · Step Editor och Evolve

Packa upp **AMBR-0.3.0-Preview-51.zip** och öppna APK-filen på en ARM64-telefon med Android 8 eller senare. Tillåt installation från filhanteraren om Android frågar. Välj arbetsmapp i AMBR och öppna en projektkopia. Välj **Save As** innan du sparar nya timingvärden i Beats. Preview 50 kan inte läsa CCT 46. Testpaketet `se.svensalih.choochootouch.touch030p51` installeras bredvid Preview 50 och har versionskod 136, mål-API 36 och en tillfällig testsignatur.

Arbetsflödet **AMBR APK** använder artefaktnamnet **AMBR-0.3.0-preview51-arm64** vid ett bygge i GitHub Actions. Separata testbyggen får olika nycklar. Behåll samma APK per enhet och säkerhetskopiera egna projekt och samplingar före eventuell avinstallation.

För nytt lokalt bygge, använd källkoden för Preview 51 och initiera `chipnomad_lib/external/clap`. Använd JDK 17, Android SDK 36, Build Tools 35.0.0, NDK 27.2.12479018 och SDL 2.32.10 enligt [.github/workflows/android.yml](.github/workflows/android.yml). Sätt ANDROID_HOME och använd följande kommandon från projektroten på Linux med en separat byggkatalog.

```sh
export ANDROID_NDK_ROOT="$ANDROID_HOME/ndk/27.2.12479018"
export AMBR_BUILD_DIR="$(mktemp -d)"
export TMPDIR="$AMBR_BUILD_DIR"
make -C tracker -f Makefile.android android BUILD_BASE="$AMBR_BUILD_DIR" COMMON_CFLAGS="-std=c++17 -Wall -Os -g0 -DTEST"
bash scripts/touch-apk.sh
cp "$AMBR_BUILD_DIR/se.svensalih.choochootouch.touch030p51.apk" AMBR-0.3.0-Preview-51.apk
zip -9 AMBR-0.3.0-Preview-51.zip AMBR-0.3.0-Preview-51.apk
```

Kontrollsummor för den lokala ZIP-filen och APK:n i den. Om du bygger själv får du andra kontrollsummor.

- APK SHA-256 `c21f1f3794a45f8b005002f5ac0f07b8a83f341dfe5ca71c3cd98840b7be220d`
- ZIP SHA-256 `377785aef0f5aacdd9f8739c6a160c55d9f5d591b83d298ffafaf392c304cfd4`

[Telefonprov](docs/AMBR-Preview-51-Testlista.html) · [Verifiering](TESTING.md#step-51)

<a id="pattern-50"></a>

# AMBR 0.3.0 Preview 50 · Human i Autofill

Packa upp **AMBR-0.3.0-Preview-50.zip** och öppna APK-filen på en ARM64-telefon med Android 8 eller senare. Tillåt installation från filhanteraren om Android frågar. Välj arbetsmapp i AMBR och öppna en projektkopia. Testpaketet `se.svensalih.choochootouch.touch030p50` installeras bredvid Preview 49 och har versionskod 135, mål-API 36 och en tillfällig testsignatur.

Arbetsflödet **AMBR APK** använder artefaktnamnet **AMBR-0.3.0-preview50-arm64** vid ett bygge i GitHub Actions. Separata testbyggen får olika nycklar. Behåll samma APK per enhet och säkerhetskopiera egna projekt och samplingar före eventuell avinstallation.

För nytt lokalt bygge, använd källkoden för Preview 50 och initiera `chipnomad_lib/external/clap`. Använd JDK 17, Android SDK 36, Build Tools 35.0.0, NDK 27.2.12479018 och SDL 2.32.10 enligt [.github/workflows/android.yml](.github/workflows/android.yml). Sätt ANDROID_HOME och använd följande kommandon från projektroten på Linux med en separat byggkatalog.

```sh
export ANDROID_NDK_ROOT="$ANDROID_HOME/ndk/27.2.12479018"
export AMBR_BUILD_DIR="$(mktemp -d)"
export TMPDIR="$AMBR_BUILD_DIR"
make -C tracker -f Makefile.android android BUILD_BASE="$AMBR_BUILD_DIR" COMMON_CFLAGS="-std=c++17 -Wall -Os -g0 -DTEST"
bash scripts/touch-apk.sh
cp "$AMBR_BUILD_DIR/se.svensalih.choochootouch.touch030p50.apk" AMBR-0.3.0-Preview-50.apk
zip -9 AMBR-0.3.0-Preview-50.zip AMBR-0.3.0-Preview-50.apk
```

Kontrollsummor för den lokala ZIP-filen och APK:n i den. Om du bygger själv får du andra kontrollsummor.

- APK SHA-256 `628ad05772e1fb734f741220c2d5d6eb4a337c9ef8d5216c5bb91d4d9fb77908`
- ZIP SHA-256 `38cb1d45322aa1eaeb7dcb6d70fe443cc9651605f8be6bf515c9f50aec1c0b76`

[Telefonprov](docs/AMBR-Preview-50-Testlista.html) · [Verifiering](TESTING.md#pattern-50)

<a id="pattern-49"></a>

# AMBR 0.3.0 Preview 49 · Swing i Autofill

Packa upp **AMBR-0.3.0-Preview-49.zip** och öppna APK-filen på en ARM64-telefon med Android 8 eller senare. Tillåt installation från filhanteraren om Android frågar. Välj arbetsmapp i AMBR och öppna en projektkopia. Testpaketet `se.svensalih.choochootouch.touch030p49` installeras bredvid Preview 48 och har versionskod 134, mål-API 36 och en tillfällig testsignatur.

Arbetsflödet **AMBR APK** använder artefaktnamnet **AMBR-0.3.0-preview49-arm64** vid ett bygge i GitHub Actions. Separata testbyggen får olika nycklar. Behåll samma APK per enhet och säkerhetskopiera egna projekt och samplingar före eventuell avinstallation.

För nytt lokalt bygge, använd källkoden för Preview 49 och initiera `chipnomad_lib/external/clap`. Använd JDK 17, Android SDK 36, Build Tools 35.0.0, NDK 27.2.12479018 och SDL 2.32.10 enligt [.github/workflows/android.yml](.github/workflows/android.yml). Sätt ANDROID_HOME och använd följande kommandon från projektroten på Linux med plats i delat minne.

```sh
export ANDROID_NDK_ROOT="$ANDROID_HOME/ndk/27.2.12479018"
export AMBR_BUILD_DIR="$(mktemp -d /dev/shm/ambr49.XXXXXXXX)"
export TMPDIR="$AMBR_BUILD_DIR"
make -C tracker -f Makefile.android android BUILD_BASE="$AMBR_BUILD_DIR" COMMON_CFLAGS="-std=c++17 -Wall -Os -g0 -DTEST"
bash scripts/touch-apk.sh
cp "$AMBR_BUILD_DIR/se.svensalih.choochootouch.touch030p49.apk" AMBR-0.3.0-Preview-49.apk
zip -9 AMBR-0.3.0-Preview-49.zip AMBR-0.3.0-Preview-49.apk
```

Kontrollsummor för den lokala ZIP-filen och APK:n i den. Om du bygger själv får du andra kontrollsummor.

- APK SHA-256 `cbf714c24444d6d5228e7101eb438421f833aaff28246b36eae6e175e48d4fb0`
- ZIP SHA-256 `fa01c1c45507bf8c80b2e07168ff4c4910787516b54d7dd117a96808a36411e0`

[Telefonprov](docs/AMBR-Preview-49-Testlista.html) · [Verifiering](TESTING.md#pattern-49)

<a id="pattern-48"></a>

# AMBR 0.3.0 Preview 48 · Groove och Timing i Pattern

Packa upp **AMBR-0.3.0-Preview-48.zip** och öppna APK-filen på en ARM64-telefon med Android 8 eller senare. Tillåt installation från filhanteraren om Android frågar. Välj arbetsmapp i AMBR och öppna en projektkopia. Testpaketet `se.svensalih.choochootouch.touch030p48` installeras bredvid Preview 47 och har versionskod 133, mål-API 36 och en tillfällig testsignatur.

Arbetsflödet **AMBR APK** använder artefaktnamnet **AMBR-0.3.0-preview48-arm64** vid ett bygge i GitHub Actions. Separata testbyggen får olika nycklar. Behåll samma APK per enhet och säkerhetskopiera egna projekt och samplingar före eventuell avinstallation.

För nytt lokalt bygge, använd källkoden för Preview 48 och initiera `chipnomad_lib/external/clap`. Använd JDK 17, Android SDK 36, Build Tools 35.0.0, NDK 27.2.12479018 och SDL 2.32.10 enligt [.github/workflows/android.yml](.github/workflows/android.yml). Sätt ANDROID_HOME och använd följande kommandon från projektroten på Linux med plats i delat minne.

```sh
export ANDROID_NDK_ROOT="$ANDROID_HOME/ndk/27.2.12479018"
export AMBR_BUILD_DIR="$(mktemp -d /dev/shm/ambr48.XXXXXXXX)"
export TMPDIR="$AMBR_BUILD_DIR"
make -C tracker -f Makefile.android android BUILD_BASE="$AMBR_BUILD_DIR" COMMON_CFLAGS="-std=c++17 -Wall -Os -g0 -DTEST"
bash scripts/touch-apk.sh
cp "$AMBR_BUILD_DIR/se.svensalih.choochootouch.touch030p48.apk" AMBR-0.3.0-Preview-48.apk
zip -9 AMBR-0.3.0-Preview-48.zip AMBR-0.3.0-Preview-48.apk
```

Kontrollsummor för den lokala ZIP-filen och APK:n i den. Om du bygger själv får du andra kontrollsummor.

- APK SHA-256 `6580b7c10d88d4f06834294227adf0f5517a1174dbad48a018930047d687e220`
- ZIP SHA-256 `40a468629ead187227cc8a17426431a8b1245acdf0c99f9c7f93bf1c8bd846a9`

[Telefonprov](docs/AMBR-Preview-48-Testlista.html) · [Verifiering](TESTING.md#pattern-48)

<a id="pattern-47"></a>

# AMBR 0.3.0 Preview 47 · Accent och dynamik i Pattern

Packa upp **AMBR-0.3.0-Preview-47.zip** och öppna APK-filen på en ARM64-telefon med Android 8 eller senare. Tillåt installation från filhanteraren om Android frågar. Välj arbetsmapp i AMBR och öppna en projektkopia. Testpaketet `se.svensalih.choochootouch.touch030p47` installeras bredvid Preview 46 och har versionskod 132, mål-API 36 och en tillfällig testsignatur.

Arbetsflödet **AMBR APK** använder artefaktnamnet **AMBR-0.3.0-preview47-arm64** vid ett bygge i GitHub Actions. Separata testbyggen får olika nycklar. Behåll samma APK per enhet och säkerhetskopiera egna projekt och samplingar före eventuell avinstallation.

För nytt lokalt bygge, använd källkoden för Preview 47 och initiera `chipnomad_lib/external/clap`. Använd JDK 17, Android SDK 36, Build Tools 35.0.0, NDK 27.2.12479018 och SDL 2.32.10 enligt [.github/workflows/android.yml](.github/workflows/android.yml). Sätt ANDROID_HOME och använd följande kommandon från projektroten på Linux med plats i delat minne.

```sh
export ANDROID_NDK_ROOT="$ANDROID_HOME/ndk/27.2.12479018"
export AMBR_BUILD_DIR="$(mktemp -d /dev/shm/ambr47.XXXXXXXX)"
export TMPDIR="$AMBR_BUILD_DIR"
make -C tracker -f Makefile.android android BUILD_BASE="$AMBR_BUILD_DIR" COMMON_CFLAGS="-std=c++17 -Wall -Os -g0 -DTEST"
bash scripts/touch-apk.sh
cp "$AMBR_BUILD_DIR/se.svensalih.choochootouch.touch030p47.apk" AMBR-0.3.0-Preview-47.apk
zip -9 AMBR-0.3.0-Preview-47.zip AMBR-0.3.0-Preview-47.apk
```

Kontrollsummor för den lokala ZIP-filen och APK:n i den. Om du bygger själv får du andra kontrollsummor.

- APK SHA-256 `9d8968eb43e733cc418475734611aa6504cca7b3232c1f3e898dbc54b234c89d`
- ZIP SHA-256 `e89f64185fa3d45b7b4cb77e6b22dfde704662fb24a4410e8319c08d580574e4`

[Telefonprov](docs/AMBR-Preview-47-Testlista.html) · [Verifiering](TESTING.md#pattern-47)

<a id="pattern-46"></a>

# AMBR 0.3.0 Preview 46 · Shift, Grid och Euclidean

Hämta artefakten **AMBR-0.3.0-preview46-arm64** från GitHub Actions under **AMBR APK** för grenen `ambr-backup/0.3.0-preview46`. Logga in på GitHub om det behövs. Packa upp ZIP-filen och öppna APK:n på en ARM64-telefon med Android 8 eller senare. Tillåt installation från filhanteraren om Android frågar. Välj arbetsmapp och prova på en projektkopia.

Testpaketet `se.svensalih.choochootouch.touch030p46` har versionskod 131 och mål-API 36. Det installeras bredvid Preview 45. Varje testbygge får en tillfällig signatur. Håll dig till samma bygge för varje telefon och säkerhetskopiera egna projekt och samplingar innan du avinstallerar en testversion.

För nytt lokalt bygge, hämta grenen och initiera `chipnomad_lib/external/clap`. Använd JDK 17, Android SDK 36, Build Tools 35.0.0, NDK 27.2.12479018 och SDL 2.32.10 enligt [.github/workflows/android.yml](.github/workflows/android.yml). Sätt ANDROID_HOME och använd följande kommandon från projektroten på Linux med plats i delat minne.

```sh
export ANDROID_NDK_ROOT="$ANDROID_HOME/ndk/27.2.12479018"
export AMBR_BUILD_DIR="$(mktemp -d /dev/shm/ambr46.XXXXXXXX)"
export TMPDIR="$AMBR_BUILD_DIR"
make -C tracker -f Makefile.android android BUILD_BASE="$AMBR_BUILD_DIR" COMMON_CFLAGS="-std=c++17 -Wall -Os -g0 -DTEST"
bash scripts/touch-apk.sh
cp "$AMBR_BUILD_DIR/se.svensalih.choochootouch.touch030p46.apk" AMBR-0.3.0-Preview-46.apk
zip -9 AMBR-0.3.0-Preview-46.zip AMBR-0.3.0-Preview-46.apk
```

Kontrollsummor för det lokala testbygget. Signaturen och därmed kontrollsummorna blir andra i GitHub Actions.

- APK SHA-256 `f00b4d42701d879128c341c45575c90d5c8f76c11542e677b78acd1ff7abb677`
- ZIP SHA-256 `d365bf72428a9e4001b1a5ad16c08362b2f0f06ab2ba6f4ec1ce94103051e7f4`

[Telefonprov](docs/AMBR-Preview-46-Testlista.html) · [Verifiering](TESTING.md#pattern-46)

<a id="pattern-45"></a>

# AMBR 0.3.0 Preview 45 · Pattern i Autofill

Packa upp **AMBR-0.3.0-Preview-45.zip** och öppna **AMBR-0.3.0-Preview-45.apk** på en ARM64-telefon med Android 8 eller senare. Tillåt installation från filhanteraren om Android frågar. Välj arbetsmapp i AMBR 0.3.0-preview45. Behåll Preview 44 och använd **Save As** för en egen kopia när du provar ett befintligt projekt.

Testpaket `se.svensalih.choochootouch.touch030p45`, versionskod 130 och mål-API 36. Den lokala APK:n är signerad med en tillfällig testnyckel. Byggen med andra testnycklar kan inte installeras ovanpå samma paket. Säkerhetskopiera egna projekt och samplingar före en eventuell avinstallation.

**Återställ från källkod.** Packa upp den separata filen `AMBR-Preview45-Android-Source.zip` i en tom katalog. Kontrollera att även den dolda katalogen `.tmp/SDL2-2.32.10/SDL2` följer med. Arkivet innehåller även CLAP under `chipnomad_lib/external/clap`. Vid utcheckning direkt från Git behöver du hämta CLAP och SDL enligt arbetsflödet. Ableton Link och Asio används inte för Android. Git-historik, SDK, NDK, JDK, personliga projekt och signeringsnycklar ingår inte i källkodsarkivet.

Kontrollera att `javac -version` visar JDK 17 och att både `java` och `javac` finns i PATH.

Lokalt bygge med NDK 27.2.12479018, Android SDK 36, Build Tools 35.0.0, JDK 17 och SDL 2.32.10. Följ förberedelserna i [.github/workflows/android.yml](.github/workflows/android.yml). Sätt `ANDROID_HOME` till SDK-katalogen. Följande variant lägger tillfälliga objekt och paketering i RAM på Linux. Flytta den färdiga APK:n till beständig lagring före omstart.

```sh
export ANDROID_NDK_ROOT="$ANDROID_HOME/ndk/27.2.12479018"
export AMBR_BUILD_DIR="$(mktemp -d /dev/shm/ambr45.XXXXXXXX)"
export TMPDIR="$AMBR_BUILD_DIR"
make -C tracker -f Makefile.android android BUILD_BASE="$AMBR_BUILD_DIR" COMMON_CFLAGS="-std=c++17 -Wall -Os -g0 -DTEST"
bash scripts/touch-apk.sh
cp "$AMBR_BUILD_DIR/se.svensalih.choochootouch.touch030p45.apk" AMBR-0.3.0-Preview-45.apk
zip -9 AMBR-0.3.0-Preview-45.zip AMBR-0.3.0-Preview-45.apk
```

Utan `AMBR_BUILD_DIR` använder skriptet den ordinarie katalogen `tracker/build`. Arbetsflödet kallar artefakten `AMBR-0.3.0-preview45-arm64`. Följande kontrollsummor gäller det lokala, testsignerade bygget.

- APK SHA-256 `1dfbdaa23ddef6b96876c21f75cc4968c9384514a43f757da4f454a469755d7a`
- ZIP SHA-256 `25222657884e15fc827b10d3f32fa49984c7c100adbe729f8af469927fe4c799`

<a id="reference-44"></a>

# AMBR 0.3.0 Preview 44 · Between och With

Packa upp **AMBR-0.3.0-Preview-44.zip** och öppna **AMBR-0.3.0-Preview-44.apk** på en ARM64-telefon med Android 8 eller senare. Tillåt installation från filhanteraren om Android frågar. Välj arbetsmapp i AMBR 0.3.0-preview44. Behåll Preview 43 och använd **Save As** för en egen kopia när du provar ett befintligt projekt.

Testpaket `se.svensalih.choochootouch.touch030p44`, versionskod 129 och mål-API 36. Den lokala APK:n är signerad med en tillfällig testnyckel. Byggen med andra testnycklar kan inte installeras ovanpå samma paket. Säkerhetskopiera egna projekt och samplingar före en eventuell avinstallation.

Kontrollera att `javac -version` visar JDK 17 och att både `java` och `javac` finns i PATH.

Lokalt bygge med NDK 27.2.12479018, Android SDK 36, Build Tools 35.0.0, JDK 17 och SDL 2.32.10. Följ förberedelserna i [.github/workflows/android.yml](.github/workflows/android.yml). Sätt `ANDROID_HOME` till SDK-katalogen. Följande variant lägger tillfälliga objekt och paketering i RAM på Linux. Flytta den färdiga APK:n till beständig lagring före omstart.

```sh
export ANDROID_NDK_ROOT="$ANDROID_HOME/ndk/27.2.12479018"
export AMBR_BUILD_DIR="$(mktemp -d /dev/shm/ambr44.XXXXXXXX)"
export TMPDIR="$AMBR_BUILD_DIR"
make -C tracker -f Makefile.android android BUILD_BASE="$AMBR_BUILD_DIR" COMMON_CFLAGS="-std=c++17 -Wall -Os -g0 -DTEST"
bash scripts/touch-apk.sh
cp "$AMBR_BUILD_DIR/se.svensalih.choochootouch.touch030p44.apk" AMBR-0.3.0-Preview-44.apk
zip -9 AMBR-0.3.0-Preview-44.zip AMBR-0.3.0-Preview-44.apk
```

Utan `AMBR_BUILD_DIR` använder skriptet den ordinarie katalogen `tracker/build`. Arbetsflödet kallar artefakten `AMBR-0.3.0-preview44-arm64`. Följande kontrollsummor gäller det lokala, testsignerade bygget.

- APK SHA-256 `a6d64557d863244ec0d47e84eab682ba80559b78e44c2380294bf01aaedfb04b`
- ZIP SHA-256 `c6b02288359b15d420b76c64f3184392bf428c272fc6bf8e06e91e65ffd7cf25`

<a id="suggest-43"></a>

# AMBR 0.3.0 Preview 43 · Rytmförslag

Packa upp **AMBR-0.3.0-Preview-43.zip** och öppna **AMBR-0.3.0-Preview-43.apk** på en ARM64-telefon med Android 8 eller senare. Tillåt installation från filhanteraren om Android frågar. Välj arbetsmapp i AMBR 0.3.0-preview43. Behåll Preview 42 och använd **Save As** för en egen kopia när du provar ett befintligt projekt.

Testpaket `se.svensalih.choochootouch.touch030p43`, versionskod 128 och mål-API 36. Den lokala APK:n är signerad med en tillfällig testnyckel. Byggen med andra testnycklar kan inte installeras ovanpå samma paket. Säkerhetskopiera egna projekt och samplingar före en eventuell avinstallation.

Kontrollera att `javac -version` visar JDK 17 och att både `java` och `javac` finns i PATH.

Lokalt bygge med NDK 27.2.12479018, Android SDK 36, Build Tools 35.0.0, JDK 17 och SDL 2.32.10. Följ förberedelserna i [.github/workflows/android.yml](.github/workflows/android.yml). Sätt `ANDROID_HOME` till SDK-katalogen. Följande variant lägger tillfälliga objekt och paketering i RAM på Linux. Flytta den färdiga APK:n till beständig lagring före omstart.

```sh
export ANDROID_NDK_ROOT="$ANDROID_HOME/ndk/27.2.12479018"
export AMBR_BUILD_DIR="$(mktemp -d /dev/shm/ambr43.XXXXXXXX)"
export TMPDIR="$AMBR_BUILD_DIR"
make -C tracker -f Makefile.android android BUILD_BASE="$AMBR_BUILD_DIR" COMMON_CFLAGS="-std=c++17 -Wall -Os -g0 -DTEST"
bash scripts/touch-apk.sh
cp "$AMBR_BUILD_DIR/se.svensalih.choochootouch.touch030p43.apk" AMBR-0.3.0-Preview-43.apk
zip -9 AMBR-0.3.0-Preview-43.zip AMBR-0.3.0-Preview-43.apk
```

Utan `AMBR_BUILD_DIR` använder skriptet den ordinarie katalogen `tracker/build`. Arbetsflödet kallar artefakten `AMBR-0.3.0-preview43-arm64`. Följande kontrollsummor gäller det lokala, testsignerade bygget.

- APK SHA-256 `3a9b7bcde0f850dfed2a5cf56d34bbc3cf918d5822eb5595abfbc6466ddb371b`
- ZIP SHA-256 `8e077b260396a62509aeda3d64e5d6731bbc7f9b3fdfa098be3eb63c271d5bf4`

<a id="connect-live-42"></a>

# AMBR 0.3.0 Preview 42 · Connect

Packa upp **AMBR-0.3.0-Preview-42.zip** och öppna **AMBR-0.3.0-Preview-42.apk** på en ARM64-telefon med Android 8 eller senare. Tillåt vid behov installation från filhanteraren. Öppna AMBR 0.3.0-preview42 och välj arbetsmapp. Behåll Preview 41. Använd **Save As** innan du provar Connect på äldre låtar. Preview 41 kan inte öppna CCT 45.

Paket `se.svensalih.choochootouch.touch030p42`, kod 127, mål-API 36 och tillfällig testsignatur. Välj ett bygge för telefonen. Olika testcertifikat kan hindra direkt uppdatering av samma paket. Säkerhetskopiera egna projekt och samplingar innan en eventuell avinstallation.

Lokalt bygge med NDK 27.2.12479018, Android SDK 36, Build Tools 35.0.0, JDK 17 och SDL 2.32.10. Följ förberedelserna i [.github/workflows/android.yml](.github/workflows/android.yml). Sätt `ANDROID_HOME` till SDK-katalogen. Följande variant lägger tillfälliga objekt och paketering i RAM på Linux. Flytta den färdiga APK:n till beständig lagring före omstart.

```sh
export ANDROID_NDK_ROOT="$ANDROID_HOME/ndk/27.2.12479018"
export AMBR_BUILD_DIR="$(mktemp -d /dev/shm/ambr42.XXXXXXXX)"
export TMPDIR="$AMBR_BUILD_DIR"
make -C tracker -f Makefile.android android BUILD_BASE="$AMBR_BUILD_DIR" COMMON_CFLAGS="-std=c++17 -Wall -Os -g0 -DTEST"
bash scripts/touch-apk.sh
cp "$AMBR_BUILD_DIR/se.svensalih.choochootouch.touch030p42.apk" AMBR-0.3.0-Preview-42.apk
zip -9 AMBR-0.3.0-Preview-42.zip AMBR-0.3.0-Preview-42.apk
```

Utan `AMBR_BUILD_DIR` använder skriptet den ordinarie katalogen `tracker/build`. Arbetsflödet kallar artefakten `AMBR-0.3.0-preview42-arm64`. Följande kontrollsummor gäller det lokala, testsignerade bygget.

- APK SHA-256 `d6e95a29fc746575eb4a7789a58613d9ff0e61c61fbf785d70c3109c0f0ccf93`
- ZIP SHA-256 `5a80a4f6c6b9565711672c0470c005543edb605f15eaa1d52f1e525824298d29`

[Guide](docs/AMBR_EVOLVE.md#connect-live-42) · [Telefonprov](docs/AMBR-Preview-42-Testlista.html) · [Automatiska prov](TESTING.md#connect-live-42)

<a id="accent-live-41"></a>

# AMBR 0.3.0 Preview 41 · Accent

Packa upp **AMBR-0.3.0-Preview-41.zip** och öppna **AMBR-0.3.0-Preview-41.apk** på en ARM64-telefon med Android 8 eller senare. Tillåt vid behov installation från filhanteraren. Öppna AMBR 0.3.0-preview41 och välj arbetsmapp. Behåll Preview 40 om du vill. Spara en kopia med **Save As** innan du testar Accent på äldre projekt. Preview 40 kan inte läsa CCT 44.

Paket `se.svensalih.choochootouch.touch030p41`, kod 126, mål-API 36 och tillfällig testsignatur. Säkerhetskopiera projekt och ljud innan du avinstallerar ett tidigare testbygge. Certifikatet kan skilja sig mellan körningar.

Lokalt ARM64-bygge med NDK 27.2.12479018, flaggorna från Makefile.android och `-g0`. Objekt och paketering i RAM på grund av begränsad arbetsdisk. En lokal kopia av `scripts/touch-apk.sh` pekade på byggkatalogen där. Ordinarie GitHub Actions har artefaktnamnet `AMBR-0.3.0-preview41-arm64`. Ingen körning av arbetsflödet behövdes för den lokala leveransen.

APK SHA-256 `3e3342ec449ae6f88da980c269673933d065ea7118ffc7808d45c31526d8b70c`

ZIP SHA-256 `8d450534cb023fbd60681e7ae96ab340ba1f12b58672f277d1a2c7872a01967b`

[Guide](docs/AMBR_EVOLVE.md#accent-live-41) · [Telefonprov](docs/AMBR-Preview-41-Testlista.html) · [Automatiska prov](TESTING.md#accent-live-41)

<a id="euclid-40"></a>

# AMBR 0.3.0 Preview 40 · Euclidean Rhythm

Packa upp **AMBR-0.3.0-Preview-40.zip** på en ARM64-telefon med Android 8 eller senare. Öppna **AMBR-0.3.0-Preview-40.apk** och tillåt vid behov installation från filhanteraren. Öppna AMBR 0.3.0-preview40 och välj arbetsmapp. Använd **Save As** för en kopia innan du sparar med Euclid. Preview 39 kan ligga kvar men saknar stöd för CCT 43.

Paket `se.svensalih.choochootouch.touch030p40`, versionskod 125, tillfällig testsignatur. Säkerhetskopiera projekt och ljud före avinstallation. Olika testbyggen kan ha olika certifikat.

Standardkommandona under Preview 38 gäller. Det lokala bygget använde JDK 17, SDK 36, Build Tools 35.0.0, NDK 27.2.12479018 och SDL 2.32.10. Separata objekt med Makefile.android-flaggorna och utan felsökningsdata lagrades i arbetsminnet. En lokal kopia av scripts/touch-apk.sh använde den byggkatalogen. Arbetsflödet för GitHub Actions har artefaktnamnet AMBR-0.3.0-preview40-arm64. ZIP med APK, testlista och SHA256SUMS.txt är kontrollerad lokalt.

APK SHA-256 `7fd038e88124f7ff3924e076f202b6c223188958d32242d44d8843d674488096`

ZIP SHA-256 `54ea7d0e625cab3fb1df3c6df9100c4fac848d016f5321edc431ba2d53df74d0`

[Guide](docs/AMBR_EVOLVE.md#euclid-40) · [Testlista](docs/AMBR-Preview-40-Testlista.html) · [Verifiering](TESTING.md#euclid-40)

<a id="fill-steps-39"></a>

# AMBR 0.3.0 Preview 39 · Steps i Evolve

Packa upp **AMBR-0.3.0-Preview-39.zip**. Öppna **AMBR-0.3.0-Preview-39.apk** på en ARM64-telefon med Android 8 eller senare. Tillåt vid behov installation från filhanteraren. Öppna AMBR 0.3.0-preview39 och välj din arbetsmapp. Preview 38a kan ligga kvar. Gör en kopia med Save As innan du ändrar ett äldre projekt.

Testpaketet `se.svensalih.choochootouch.touch030p39` har versionskod 124 och tillfällig testsignatur. Byggen från olika körningar kan ha olika certifikat. Säkerhetskopiera projekt och ljud utanför appen innan du avinstallerar ett testbygge.

Standardkommandona under Preview 38 nedan gäller. Det lokala bygget använde JDK 17, SDK 36, Build Tools 35.0.0, NDK 27.2.12479018 och SDL 2.32.10. NDK kompilerade objekten separat med Makefile.android-flaggorna och utan felsökningsdata i en tillfällig katalog i arbetsminnet. En lokal kopia av scripts/touch-apk.sh läste biblioteket därifrån. GitHub Actions har artefaktnamnet AMBR-0.3.0-preview39-arm64.

APK SHA-256 `582a0a4853397862af20370faa1554dc83ed89bf03597c71dd9d949c58b45b29`

ZIP SHA-256 `19ab0002f6b73aa7a62621ba3473c4f8bc7a4764b7b27bed3ef03d8278f1cd3e`

[Guide](docs/AMBR_EVOLVE.md#fill-steps-39) · [Testlista](docs/AMBR-Preview-39-Testlista.html) · [Verifiering](TESTING.md#fill-steps-39)

# AMBR 0.3.0 Preview 38a · Step Editor

Packa upp **AMBR-0.3.0-Preview-38a.zip** och öppna **AMBR-0.3.0-Preview-38a.apk** på en ARM64-telefon med Android 8 eller senare. Tillåt installation från filhanteraren om Android frågar. Välj AMBR 0.3.0-preview38a och ange arbetsmappen. Använd Save As på ett befintligt projekt innan du provar. Preview 38 kan ligga kvar.

Det lokala testpaketet `se.svensalih.choochootouch.touch030p38a` har versionskod 123 och tillfällig testsignatur. Det är en separat installation. Spara alltid projekt utanför appen före en avinstallation. Bygginstruktionerna för 38 nedan gäller även här med det nya suffixet. Android-flödet använder artefaktnamnet AMBR-0.3.0-preview38a-arm64. Det verifierade bygget kördes lokalt med separata NDK-objekt i arbetsminnet och en tillfällig sökväg för byggresultatet i touch-apk.sh. SDK 36, Build Tools 35.0.0, NDK 27.2.12479018 och JDK 17 användes.

APK SHA-256 `e4481cd618631c09f5a691d5fba3224ef2a615b195793853dc281cd8677944fe`

ZIP SHA-256 `2b9454971d32ce661c13d4f1cd2be073bf682603a0b52d77b7b7070dd95f5021`

[Checklista för telefon](docs/AMBR-Preview-38a-Testlista.html) · [Verifiering](TESTING.md#step-38a) · [Begränsningar](KNOWN_ISSUES.md)

# AMBR 0.3.0 Preview 38 · Step Editor

**Lokalt testbygge.** Öppna AMBR-0.3.0-Preview-38.zip, packa upp den och installera AMBR-0.3.0-Preview-38.apk på en ARM64-telefon med Android 8 eller senare. Tillåt installation från filhanteraren om Android frågar. Välj AMBR 0.3.0-preview38. Preview 37 kan ligga kvar. Välj din samplingsmapp och spara under ett nytt namn innan du provar på ett befintligt projekt.

[Spelguide](docs/AMBR_EVOLVE.md#step-38) · [Testlista](docs/AMBR-Preview-38-Testlista.html) · [Verifiering](TESTING.md#step-38)

Paketet heter `se.svensalih.choochootouch.touch030p38`. Versionskoden är 122. APK-filen har en tillfällig testsignatur. Ett nytt bygge med annan signatur kan inte installeras över samma paket. Säkerhetskopiera projekten utanför appen innan en eventuell avinstallation.

Standardbygge från projektroten med JDK 17, Android SDK 36, Build Tools 35.0.0, NDK 27.2.12479018, CLAP-submodulen och SDL2 enligt [Android-flödet](.github/workflows/android.yml). Sätt ANDROID_HOME till SDK-katalogen.

```bash
make -C tracker -f Makefile.android android ANDROID_NDK_ROOT="$ANDROID_HOME/ndk/27.2.12479018"
bash scripts/touch-apk.sh
```

Byggresultatet hamnar normalt i tracker/build. Den lokala verifieringen kompilerade separata objekt med Android-flaggorna i en tillfällig katalog på grund av begränsat diskutrymme. Paketeringen använde samma skript med korrigerad sökväg till biblioteket. apksigner verifierade v2 och v3. zipalign kontrollerade 16 KiB-justeringen. ZIP innehåller även den fristående testlistan och kontrollsummor för APK och HTML.

APK SHA-256 `099f2870fad4857ca17bc1ec1e6f300c39180dcda983c37ff1dd20b9406fcff0`

ZIP SHA-256 `78f4d544d08b1b44aac3eee8d1a2caced17ff98aeec58a6fd086320041fd9190`

# AMBR 0.3.0 Preview 37 · Print to Phrase

**Lokalt testbygge.** Öppna AMBR-0.3.0-Preview-37.zip, packa upp den och installera AMBR-0.3.0-Preview-37.apk på en ARM64-telefon med Android 8 eller senare. Tillåt installation från filhanteraren om Android frågar. Välj AMBR 0.3.0-preview37. Preview 36a kan ligga kvar. Välj din samplingsmapp och spara under ett nytt namn innan du provar på ett befintligt projekt.

[Spelguide](docs/AMBR_EVOLVE.md#print-37) · [Testlista](docs/AMBR-Preview-37-Testlista.html) · [Verifiering](TESTING.md#print-37)

Paketet heter `se.svensalih.choochootouch.touch030p37`. Versionskoden är 121. APK-filen har en tillfällig testsignatur. Ett nytt bygge med annan signatur kan inte installeras över samma paket. Säkerhetskopiera projekten utanför appen innan en eventuell avinstallation.

Standardbygge från projektroten med JDK 17, Android SDK 36, Build Tools 35.0.0, NDK 27.2.12479018, CLAP-submodulen och SDL2 enligt [Android-flödet](.github/workflows/android.yml). Sätt ANDROID_HOME till SDK-katalogen.

```bash
make -C tracker -f Makefile.android android ANDROID_NDK_ROOT="$ANDROID_HOME/ndk/27.2.12479018"
bash scripts/touch-apk.sh
```

Byggresultatet hamnar normalt i tracker/build. Den lokala verifieringen kompilerade separata objekt med Android-flaggorna i en tillfällig katalog på grund av begränsat diskutrymme. Paketeringen använde samma skript med korrigerad sökväg till biblioteket. apksigner verifierade v2 och v3. zipalign kontrollerade 16 KiB-justeringen. ZIP innehåller även den fristående testlistan och kontrollsummor för APK och HTML.

APK SHA-256 `d4242903afddceb25461ef28c0c04ce0158665efea6be883e4c3317852ca97ce`

ZIP SHA-256 `7d1da94984e47fbf377ef6df8c7b4e409f0b70386202a318c9a5d11c11ef2ba0`

# AMBR 0.3.0 Preview 36a · Evolve

[Hämta ZIP från GitHub, 25 MB](https://github.com/svensalih/Choochoo-Touch/raw/refs/heads/ambr-preview36a-zip/AMBR-0.3.0-Preview-36a.zip) · [Kontrollsummor](https://github.com/svensalih/Choochoo-Touch/blob/ambr-preview36a-zip/SHA256SUMS) · [Testresultat](TESTING.md#preview-36a) · [Spelguide](docs/AMBR_EVOLVE.md#evolve-36a)

1. Packa upp ZIP-filen på en ARM64-telefon med Android 8 eller senare. Öppna **AMBR-0.3.0-Preview-36a.apk** och tillåt installation från filhanteraren om Android frågar. Preview 36 kan ligga kvar.
2. Starta **AMBR 0.3.0-preview36a** och välj din samplingsmapp. Börja med ett nytt projekt eller välj **Save As** och ett nytt namn i ett befintligt projekt. Samma projektformat som i Preview 36. Projekt med Scale kräver stöd för CCT 42.
3. Öppna **AMBR-Preview-36a-Testlista.html** i webbläsaren. Prov 01–04 jämför Cancel och Apply med en egen sampling. Resten kan vänta.

Den direkta ZIP-filen innehåller ett lokalt ARM64-testbygge från [2e523a88](https://github.com/svensalih/Choochoo-Touch/commit/2e523a88a71b5eb26a7c573aa8ea4f8a35cb3ba7) med paketnamn `se.svensalih.choochootouch.touch030p36a` och versionskod 120. För att få plats byggdes de enskilda objektfilerna med NDK 27.2.12479018 i en tillfällig katalog. Paketeringen använde scripts/touch-apk.sh med anpassad byggsökväg. [GitHub Actions](https://github.com/svensalih/Choochoo-Touch/actions/runs/52090624192) bygger samma kod separat med en annan tillfällig testsignatur. Använd APK-filen från ZIP-paketet genom hela provet. Säkerhetskopiera egna projekt och samplingar utanför appen före en eventuell avinstallation.

APK SHA-256 `6ddf80efd5e8a352e529f84989af8da5d0cc9a9b86850a7d05f5b51afba2fed3`.

ZIP SHA-256 `72c810f658e22e84c3c30d1a81a835aa4277e3b5b2214c77840e815b4b0346af`.

# AMBR 0.3.0 Preview 36 · Scale

[Hämta ZIP från GitHub, cirka 25 MB](https://github.com/svensalih/Choochoo-Touch/raw/refs/heads/ambr-preview36-zip/AMBR-0.3.0-Preview-36.zip) · [SHA-256](https://github.com/svensalih/Choochoo-Touch/blob/ambr-preview36-zip/SHA256SUMS) · [Testresultat](TESTING.md#preview-36)

1. Packa upp ZIP-filen på en ARM64-telefon med Android 8 eller senare. Öppna **AMBR-0.3.0-Preview-36.apk**. Tillåt installation från filhanteraren om Android frågar. Du kan behålla Preview 35.
2. Starta **AMBR 0.3.0-preview36** och välj din samplingsmapp. Använd **Save As** och välj ett nytt namn innan du provar Scale i ett äldre projekt. Projekt med aktiv Scale sparas i CCT 42 som Preview 35 inte kan läsa.
3. Öppna **AMBR-Preview-36-Testlista.html** i webbläsaren. Börja med en kort, stämd sampling. Jämför Near och Wide under uppspelning. [Spelguide](docs/AMBR_EVOLVE.md#scale-36)

ZIP-filen innehåller ett lokalt ARM64-testbygge från [aed2d418](https://github.com/svensalih/Choochoo-Touch/commit/aed2d4188f713aece0e0f32a7c1775ef831ac2d7) med paketnamn `se.svensalih.choochootouch.touch030p36` och versionskod 119. Bygget använde en tillfällig byggkatalog och separata objektfiler. [GitHub Actions](https://github.com/svensalih/Choochoo-Touch/actions/runs/52037185121) bygger samma källkod separat. De två byggena har olika tillfälliga testsignaturer. Håll dig till ZIP-filen. Säkerhetskopiera projekt och ljud utanför appen innan du avinstallerar ett bygge för att byta signatur.

APK SHA-256 `759cbd492bffce55b6aa9e3d7fea6672b699415eab23746caa16e999c489afad`.

ZIP SHA-256 `577f0771fa9d6b6b81387acfdca924d3c8126a8a0be5571b7e725e54ad99e1d9`.

# AMBR 0.3.0 Preview 35 · Mutation

[Hämta ZIP från GitHub, cirka 25 MB](https://github.com/svensalih/Choochoo-Touch/raw/refs/heads/ambr-preview35-zip/AMBR-0.3.0-Preview-35.zip) · [SHA-256](https://github.com/svensalih/Choochoo-Touch/blob/ambr-preview35-zip/SHA256SUMS) · [Testresultat](TESTING.md#preview-35)

1. Packa upp ZIP-filen på en ARM64-telefon med Android 8 eller senare. Öppna **AMBR-0.3.0-Preview-35.apk** och tillåt installation från filhanteraren om Android frågar. Preview 34 kan ligga kvar.
2. Starta **AMBR 0.3.0-preview35** och välj din samplingsmapp. Använd **Save As** och välj ett nytt namn innan du sparar ett äldre projekt med Mutation. Preview 34 kan inte läsa CCT 41.
3. Öppna **AMBR-Preview-35-Testlista.html** i webbläsaren. Prov 01–04 tar dig genom första bytet med tre egna chops. [Spelguide](docs/AMBR_EVOLVE.md#mutation-35)

ZIP-filen innehåller ett lokalt ARM64-testbygge från [626bb1a3](https://github.com/svensalih/Choochoo-Touch/commit/626bb1a30adc9d6c7041254bae437126e999f977) med paketnamn `se.svensalih.choochootouch.touch030p35` och versionskod 118. Den lokala byggningen använder separata objektfiler och temporär byggkatalog. [GitHub Actions](https://github.com/svensalih/Choochoo-Touch/actions/runs/52030493060) bygger samma källkod separat. Båda använder tillfälliga testsignaturer. Välj ett av byggena. Säkerhetskopiera projekt och ljud utanför appen innan du avinstallerar ett bygge för att byta signatur.

APK SHA-256 `2eefb49c2caeab6451ee93798ccc71467130dc91a5397e1112e02621bfcf1dc3`.

ZIP SHA-256 `c020085cfc615e094c986d467ae128d715be6bcf8b5cc7b8612efe75214f10ec`.

# AMBR 0.3.0 Preview 34 · Existing

[Hämta ZIP från GitHub, cirka 25 MB](https://github.com/svensalih/Choochoo-Touch/raw/refs/heads/ambr-preview34-zip/AMBR-0.3.0-Preview-34.zip) · [SHA-256](https://github.com/svensalih/Choochoo-Touch/blob/ambr-preview34-zip/SHA256SUMS) · [Testresultat](TESTING.md#preview-34)

1. Packa upp ZIP-filen på en ARM64-telefon med Android 8 eller senare. Öppna **AMBR-0.3.0-Preview-34.apk**. Tillåt installation från filhanteraren om Android frågar. Preview 33 kan ligga kvar.
2. Starta **AMBR 0.3.0-preview34**. Ge den separata appen åtkomst till dina ljud. Behåll originalprojektet med **Save As** och välj ett nytt namn för kopian. Preview 33 kan inte öppna CCT 40 som används när Existing sparas.
3. Öppna **AMBR-Preview-34-Testlista.html** i webbläsaren. Prov 01–04 jämför Repeat och Existing med tre egna chops. [Spelguide](docs/AMBR_EVOLVE.md#existing-34)

ZIP-filen innehåller ett lokalt ARM64-testbygge från [282d6bad](https://github.com/svensalih/Choochoo-Touch/commit/282d6bade5bec598a240664e38ddb10ed5747fbf) med paketnamn `se.svensalih.choochootouch.touch030p34` och versionskod 117. Den lokala byggningen använder separata objektfiler och temporär byggkatalog. [GitHub Actions](https://github.com/svensalih/Choochoo-Touch/actions/runs/52025615101) bygger samma källkod separat. Båda använder tillfälliga testsignaturer. Välj ett av byggena. Säkerhetskopiera projekt och ljud utanför appen innan du avinstallerar ett bygge för att byta signatur.

APK SHA-256 `d37a180998f91b21eeb68cc97fbb1d279d12577b57485c4ae5eadb1592e9e0dd`.

ZIP SHA-256 `2a0df152f89990bc90d906b1c0fb643066731d6f75bbe0a6a9d1ddf21636e782`.

# AMBR 0.3.0 Preview 33 · Fill, Repeat och Ghost Notes

[Hämta ZIP från GitHub, cirka 25 MB](https://github.com/svensalih/Choochoo-Touch/raw/refs/heads/ambr-preview33-zip/AMBR-0.3.0-Preview-33.zip) · [SHA-256](https://github.com/svensalih/Choochoo-Touch/blob/ambr-preview33-zip/SHA256SUMS) · [Testresultat](TESTING.md#preview-33)

1. Packa upp ZIP-filen på en ARM64-telefon med Android 8 eller senare. Öppna **AMBR-0.3.0-Preview-33.apk**. Tillåt installation från filhanteraren om Android frågar. Preview 32 kan ligga kvar.
2. Starta **AMBR 0.3.0-preview33**. Ge den separata appen tillgång till din samplingsmapp. Använd **Save As** och välj ett nytt namn innan du sparar Fill i ett äldre projekt. Preview 32 kan inte öppna CCT 39.
3. Öppna **AMBR-Preview-33-Testlista.html** i webbläsaren. Prov 01–04 tar dig från fyra korta slag till åtta. [Guide till Fill och Ghost Notes](docs/AMBR_EVOLVE.md#fill-33)

ZIP-filen innehåller ett lokalt testbygge av [242d0182](https://github.com/svensalih/Choochoo-Touch/commit/242d01821d297ef1badf30b094118b784bdc4401) för ARM64 med paketnamn `se.svensalih.choochootouch.touch030p33` och versionskod 116. [GitHub Actions](https://github.com/svensalih/Choochoo-Touch/actions/runs/52019046512) bygger samma kod separat. Testbyggena har olika tillfälliga signaturer. Byt inte mellan dem utan att först spara projekt och ljud på en plats som finns kvar vid avinstallation.

APK SHA-256 `66038e99ee99afb9dca4bdacae03fd6380e78bd0d0419f179c6cb2a534c0895a`.

ZIP SHA-256 `b201f1e04a275877cf07005a2c57672b5cc1e030acb34b9c67490ba664da44c8`.

# AMBR 0.3.0 Preview 32 · Evolve Activity

[Hämta ZIP från GitHub, 25 MB](https://github.com/svensalih/Choochoo-Touch/raw/refs/heads/ambr-preview32-zip/AMBR-0.3.0-Preview-32.zip) · [SHA-256](https://github.com/svensalih/Choochoo-Touch/blob/ambr-preview32-zip/SHA256SUMS) · [Verifiering](TESTING.md#preview-32)

1. Packa upp ZIP-filen på en ARM64-telefon med Android 8 eller senare. Öppna **AMBR-0.3.0-Preview-32.apk** och tillåt installation från filhanteraren om Android frågar. 31g kan ligga kvar.
2. Starta **AMBR 0.3.0-preview32** och välj din samplingsmapp. Använd **Save As** för att spara en kopia av ett äldre projekt innan du provar. Build, nya urval och skydd kräver CCT 38. 31g kan inte öppna det formatet.
3. Öppna **AMBR-Preview-32-Testlista.html** i webbläsaren. Börja med prov 01–04 för att höra Thin, Build och Protect på åtta slag. [Guide till alla sex urvalen](docs/AMBR_EVOLVE.md#activity-32).

ZIP-filen innehåller ett lokalt ARM64-testbygge från [7af1c6e9](https://github.com/svensalih/Choochoo-Touch/commit/7af1c6e99e086bcf873e15ab3032814245f6dc67) med paketnamn `se.svensalih.choochootouch.touch030p32` och versionskod 115. Se byggstegen för Preview 28 längre ned. [GitHub Actions](https://github.com/svensalih/Choochoo-Touch/actions/runs/52013470111) har också skapat [AMBR-0.3.0-preview32-arm64](https://github.com/svensalih/Choochoo-Touch/actions/runs/52013470111/artifacts/17936489227). De två byggena har olika tillfälliga signaturer. Välj en källa och behåll den under provningen.

APK SHA-256 `25dfcafc169acfce26101f0fdb88905cdb8ccaafbf18a5777b19934225023d37`.

ZIP SHA-256 `e7c203ee420804f28706c93add35c0ed7976c1874415449eaea533abc84fc86d`.

# AMBR 0.3.0 Preview 31g

[Hämta ZIP från GitHub, 25 MB](https://github.com/svensalih/Choochoo-Touch/raw/refs/heads/ambr-preview31g-zip/AMBR-0.3.0-Preview-31g.zip) · [SHA-256](https://github.com/svensalih/Choochoo-Touch/blob/ambr-preview31g-zip/SHA256SUMS) · [Verifiering](TESTING.md#preview-31g)

1. Packa upp APK och svensk testlista på en ARM64-telefon med Android 8 eller senare. Öppna APK-filen och tillåt installation från filhanteraren om Android frågar. 31f kan ligga kvar.
2. Starta **AMBR 0.3.0-preview31g**, välj din samplingsmapp och spara en projektkopia med **Save As**.
3. Öppna checklistan i webbläsaren för de åtta telefonproven. Börja med prov 01–04 och [guiden till Beat 1](docs/AMBR_EVOLVE.md#beat-marker).

ZIP-filen innehåller ett lokalt ARM64-testbygge från [c1d097ce](https://github.com/svensalih/Choochoo-Touch/commit/c1d097ce72106d9bbece4842722079e40695cd67), paket `se.svensalih.choochootouch.touch030p31g`, versionskod 114, NDK 27.2, JDK 17, -Os och -g0. Se även byggstegen för Preview 28 längre ned. [GitHub Actions](https://github.com/svensalih/Choochoo-Touch/actions/runs/52007657953) bygger `AMBR-0.3.0-preview31g-arm64` separat. Båda använder tillfälliga nycklar. Android tillåter bara uppdatering av samma paket med samma signatur, så välj en av dessa två källor.

APK SHA-256 `aaec2f4452dd4330b421dfd1ce33610f8b77a248b6b010842db044352d0390c3`.

ZIP SHA-256 `9f4aa20754adcacb74322b65c89b99d8bea6559d9d51dfd765ed860de5ce4e45`.

# AMBR 0.3.0 Preview 31f

[Hämta ZIP från GitHub, 25 MB](https://github.com/svensalih/Choochoo-Touch/raw/refs/heads/ambr-preview31f-zip/AMBR-0.3.0-Preview-31f.zip) · [SHA-256](https://github.com/svensalih/Choochoo-Touch/blob/ambr-preview31f-zip/SHA256SUMS) · [Verifiering](TESTING.md#preview-31f)

1. Packa upp APK och svensk testlista på en ARM64-telefon med Android 8 eller senare. Öppna APK-filen och tillåt installation från filhanteraren om Android frågar. 31e kan ligga kvar.
2. Starta **AMBR 0.3.0-preview31f**, välj din samplingsmapp och spara en projektkopia med **Save As**.
3. Öppna checklistan i webbläsaren för de tolv telefonproven. Börja med prov 01–06 och [guiden till Harmony](docs/AMBR_EVOLVE.md#harmony).

ZIP-filen innehåller ett lokalt ARM64-testbygge från [e4664950](https://github.com/svensalih/Choochoo-Touch/commit/e4664950cd17202a4fb80296ead00a8dceb80561), paket `se.svensalih.choochootouch.touch030p31f`, versionskod 113, NDK 27.2, JDK 17, -Os och -g0. Se även byggstegen för Preview 28 längre ned. [GitHub Actions](https://github.com/svensalih/Choochoo-Touch/actions/runs/52003492377) bygger `AMBR-0.3.0-preview31f-arm64` separat. Båda använder tillfälliga nycklar. Android tillåter bara uppdatering av samma paket med samma signatur, så välj en av dessa två källor.

APK SHA-256 `bb6c0a6c057d6dc650dbdc4bf95d9955191537b6949c3c044db41f6488c8a9b8`.

ZIP SHA-256 `c17e6536eb42fb61ce6a65efca22b2b5cad0cee2470d65fddd4e587456ecc01c`.

# AMBR 0.3.0 Preview 31e

[Hämta ZIP från GitHub, 25 MB](https://github.com/svensalih/Choochoo-Touch/raw/refs/heads/ambr-preview31e-zip/AMBR-0.3.0-Preview-31e.zip) · [SHA-256](https://github.com/svensalih/Choochoo-Touch/blob/ambr-preview31e-zip/SHA256SUMS) · [Verifiering](TESTING.md#preview-31e)

1. Packa upp APK och svensk testlista på en ARM64-telefon med Android 8 eller senare. Öppna APK-filen och tillåt installation från filhanteraren om Android frågar. 31d kan ligga kvar.
2. Starta **AMBR 0.3.0-preview31e**, välj din samplingsmapp och spara en projektkopia med **Save As**.
3. Öppna checklistan i webbläsaren för de tolv telefonproven. Börja med prov 01–06 och [guiden till Beat Chop](docs/AMBR_EVOLVE.md#beat-chop).

ZIP-filen innehåller ett lokalt ARM64-testbygge från [1afbed63](https://github.com/svensalih/Choochoo-Touch/commit/1afbed635f122f5c80d9125d2a2878d0d483661e), paket `se.svensalih.choochootouch.touch030p31e`, versionskod 112, NDK 27.2, JDK 17, -Os och -g0. Se även byggstegen för Preview 28 längre ned. [GitHub Actions](https://github.com/svensalih/Choochoo-Touch/actions/runs/51998123787) bygger `AMBR-0.3.0-preview31e-arm64` separat. Båda använder tillfälliga nycklar. Android tillåter bara uppdatering av samma paket med samma signatur, så välj en av dessa två källor.

APK SHA-256 `500956ad56959bf85d94decb487b737d25f1ff79567689900b704f68c91b0e84`.

ZIP SHA-256 `c2d8240cd801b212c3bc9c02a6422cb1fdd22ae7dd80681fd779d73639d6ca38`.

# AMBR 0.3.0 Preview 31d

[Hämta ZIP från GitHub, 25 MB](https://github.com/svensalih/Choochoo-Touch/raw/refs/heads/ambr-preview31d-zip/AMBR-0.3.0-Preview-31d.zip) · [SHA-256](https://github.com/svensalih/Choochoo-Touch/blob/ambr-preview31d-zip/SHA256SUMS) · [Verifiering](TESTING.md#preview-31d)

1. Packa upp APK och svensk testlista på en ARM64-telefon med Android 8 eller senare. Öppna APK-filen och tillåt installation från filhanteraren om Android frågar. 31c kan ligga kvar.
2. Starta **AMBR 0.3.0-preview31d**, välj din samplingsmapp och spara en projektkopia med **Save As**. Den nya raden i ett sparat samplingsinstrument är valfri. Öppna och spara kopian i 31d för att behålla fältet.
3. Öppna checklistan i webbläsaren för de tolv telefonproven. Börja med [Sample info](docs/AMBR_EVOLVE.md#sample-info).

ZIP-filen innehåller ett lokalt ARM64-testbygge från [528ac3c5](https://github.com/svensalih/Choochoo-Touch/commit/528ac3c5221c2a0855e1368c2263e4adcff8e6ca), paket `se.svensalih.choochootouch.touch030p31d`, versionskod 111, NDK 27.2, JDK 17, -Os och -g0. Se även byggstegen för Preview 28 längre ned. [GitHub Actions](https://github.com/svensalih/Choochoo-Touch/actions/runs/51994436713) bygger `AMBR-0.3.0-preview31d-arm64` separat. Båda använder tillfälliga nycklar. Android tillåter bara uppdatering av samma paket med samma signatur, så välj en av dessa två källor.

APK SHA-256 `7d205b2c9239e8933040a5074a9cb2bc92a6d511450950820a4c7652e98b8324`.

# AMBR 0.3.0 Preview 31c

[Hämta ZIP från GitHub, 25 MB](https://github.com/svensalih/Choochoo-Touch/raw/refs/heads/ambr-preview31c-zip/AMBR-0.3.0-Preview-31c.zip) · [SHA-256](https://github.com/svensalih/Choochoo-Touch/blob/ambr-preview31c-zip/SHA256SUMS) · [Verifiering](TESTING.md#preview-31c)

1. Packa upp APK-filen och den svenska checklistan på en ARM64-telefon med Android 8 eller senare. Öppna APK-filen från filhanteraren och tillåt installation från den om telefonen frågar. Behåll 31b.
2. Starta **AMBR 0.3.0-preview31c**, välj samplingsmapp och använd **Save As** för att arbeta i en projektkopia. Aktiva Beat-projekt använder fortfarande CCT 37.
3. Öppna HTML-filen i webbläsaren. Börja med prov 01–05. [Beat-guiden](docs/AMBR_EVOLVE.md#beat-selection) förklarar hur du korrigerar förslaget.

ZIP-filen innehåller ett lokalt testbygge från [b8805c18](https://github.com/svensalih/Choochoo-Touch/commit/b8805c18a2772cd60524f216a6fec974711c8f77) med NDK 27.2, JDK 17, -Os, -g0, versionskod 110 och paket `se.svensalih.choochootouch.touch030p31c`. Samma byggsteg som för Preview 28 nedan. [GitHub Actions](https://github.com/svensalih/Choochoo-Touch/actions/runs/51988359810) bygger separat `AMBR-0.3.0-preview31c-arm64`. Båda använder tillfälliga testnycklar. Håll dig till samma hämtning för 31c eftersom Android kräver samma signatur vid uppdatering av samma paket.

APK SHA-256 `263cc38fe6b4d0b218f2cb00a54ec164e15b68fb52b8ba3c34992b7fdfe476f9`.

# AMBR 0.3.0 Preview 31b

[Hämta ZIP från GitHub](https://github.com/svensalih/Choochoo-Touch/raw/refs/heads/ambr-preview31b-zip/AMBR-0.3.0-Preview-31b.zip) · [SHA-256](https://github.com/svensalih/Choochoo-Touch/blob/ambr-preview31b-zip/SHA256SUMS). Packa upp APK och svensk testlista. Öppna APK i filhanteraren på Android 8 eller senare med ARM64. Tillåt installation från filhanteraren om telefonen frågar. Behåll Preview 31a. Välj din samplingsmapp i det nya testpaketet och gör Save As på en kopia av ditt projekt.

Lokalt ARM64-testbygge med NDK 27.2, -Os, -g0, versionskod 109 och paket `se.svensalih.choochootouch.touch030p31b`. Samma byggsteg som för Preview 28 nedan. GitHub Actions bygger separat `AMBR-0.3.0-preview31b-arm64` med eget löpnummer och tillfällig signering. Använd samma distributionskälla på telefonen. En testnyckel från ett annat bygge kan inte uppdatera en redan installerad APK med samma paketnamn.

APK SHA-256 `89579ef685d14a6e453f1c8f58fd2d4b9fdd5b70112164280adc81508d705c0c`. Aktiva Beat-projekt sparas som CCT 37. [Beat-guiden](docs/AMBR_EVOLVE.md#beat-selection) innehåller ett kort första prov.

# AMBR 0.3.0 Preview 31a

[Hämta ZIP från GitHub](https://github.com/svensalih/Choochoo-Touch/raw/refs/heads/ambr-preview31a-zip/AMBR-0.3.0-Preview-31a.zip) · [SHA-256](https://github.com/svensalih/Choochoo-Touch/blob/ambr-preview31a-zip/SHA256SUMS). Packa upp APK och svensk testlista. Öppna APK i filhanteraren på Android 8 eller senare med ARM64. Tillåt installation från filhanteraren om telefonen frågar. Behåll Preview 31. Välj din samplingsmapp i det nya testpaketet och gör Save As på en kopia av ditt projekt.

Lokalt ARM64-testbygge med NDK 27.2, -Os, -g0, versionskod 108 och paket `se.svensalih.choochootouch.touch030p31a`. Samma byggsteg som för Preview 28 nedan. GitHub Actions bygger separat `AMBR-0.3.0-preview31a-arm64` med eget löpnummer och tillfällig signering. Använd samma distributionskälla på telefonen. En testnyckel från ett annat bygge kan inte uppdatera en redan installerad APK med samma paketnamn.

# AMBR 0.3.0 Preview 31

[Hämta ZIP från GitHub](https://github.com/svensalih/Choochoo-Touch/raw/refs/heads/ambr-preview31-zip/AMBR-0.3.0-Preview-31.zip) · [SHA-256](https://github.com/svensalih/Choochoo-Touch/blob/ambr-preview31-zip/SHA256SUMS). Packa upp APK och svensk testlista. Öppna APK i filhanteraren på Android 8 eller senare med ARM64. Tillåt installation från filhanteraren om telefonen frågar. Behåll Preview 30b. Välj din samplingsmapp i det nya testpaketet och gör Save As på en kopia av ditt projekt.

Lokalt ARM64-testbygge med NDK 27.2, -Os, -g0, versionskod 107 och paket `se.svensalih.choochootouch.touch030p31`. Samma byggsteg som för Preview 28 nedan. GitHub Actions bygger separat `AMBR-0.3.0-preview31-arm64` med tillfällig signering. Använd samma distributionskälla på telefonen. En testnyckel från ett annat bygge kan inte uppdatera en redan installerad APK med samma paketnamn.

# AMBR 0.3.0 Preview 30b

[Hämta ZIP från GitHub](https://github.com/svensalih/Choochoo-Touch/raw/refs/heads/ambr-preview30b-zip/AMBR-0.3.0-Preview-30b.zip) · [SHA-256](https://github.com/svensalih/Choochoo-Touch/blob/ambr-preview30b-zip/SHA256SUMS). Packa upp APK och svensk testlista. Öppna APK i filhanteraren på Android 8 eller senare med ARM64. Tillåt installation från filhanteraren om telefonen frågar. Behåll Preview 30a. Välj din samplingsmapp i det nya testpaketet och gör Save As på en kopia av ditt projekt.

Lokalt ARM64-testbygge med NDK 27.2, -Os, -g0, versionskod 106 och paket `se.svensalih.choochootouch.touch030p30b`. Samma byggsteg som för Preview 28 nedan. GitHub Actions bygger separat `AMBR-0.3.0-preview30b-arm64` med eget löpnummer och tillfällig signering. Använd samma distributionskälla på telefonen. En testnyckel från ett annat bygge kan inte uppdatera en redan installerad APK med samma paketnamn.

# AMBR 0.3.0 Preview 30a

[Hämta ZIP från GitHub](https://github.com/svensalih/Choochoo-Touch/raw/refs/heads/ambr-preview30a-zip/AMBR-0.3.0-Preview-30a.zip) · [SHA-256](https://github.com/svensalih/Choochoo-Touch/blob/ambr-preview30a-zip/SHA256SUMS). Packa upp APK och svensk testlista. Öppna APK i filhanteraren på Android 8 eller senare med ARM64. Tillåt installation från filhanteraren om telefonen frågar. Behåll Preview 30. Välj din samplingsmapp i det nya testpaketet och gör Save As på en kopia av ditt projekt.

Lokalt ARM64-testbygge med NDK 27.2, -Os, -g0, versionskod 105 och paket `se.svensalih.choochootouch.touch030p30a`. Samma byggsteg som för Preview 28 nedan. GitHub Actions bygger separat `AMBR-0.3.0-preview30a-arm64` med eget löpnummer och tillfällig signering. Använd samma distributionskälla på telefonen. En testnyckel från ett annat bygge kan inte uppdatera en redan installerad APK med samma paketnamn.

# AMBR 0.3.0 Preview 30

[Hämta ZIP från GitHub](https://github.com/svensalih/Choochoo-Touch/raw/refs/heads/ambr-preview30-zip/AMBR-0.3.0-Preview-30.zip). Packa upp APK och svensk testlista på en ARM64-telefon med Android 8 eller senare. Öppna APK i filhanteraren. Tillåt vid behov installation därifrån. Välj din samplingsmapp i AMBR. Preview 29 kan ligga kvar. Gör en kopia med Save As. Projekt med nya Pitch-rörelser eller projekttonart kräver Preview 30. Det lokala bygget använder NDK 27.2 med -Os och -g0.

Testpaket `se.svensalih.choochootouch.touch030p30`, lokal versionskod 104. Bygginstruktionerna för Preview 28 nedan gäller även denna version. ZIP-grenen innehåller lokalt testbygge och [kontrollsummor](https://github.com/svensalih/Choochoo-Touch/blob/ambr-preview30-zip/SHA256SUMS). GitHub Actions skapar också `AMBR-0.3.0-preview30-arm64` med eget löpnummer och tillfälligt certifikat. Blanda inte dessa båda byggen på samma enhet.

# AMBR 0.3.0 Preview 29

[Hämta ZIP från GitHub](https://github.com/svensalih/Choochoo-Touch/raw/refs/heads/ambr-preview29-zip/AMBR-0.3.0-Preview-29.zip). Packa upp APK och svensk testlista på en ARM64-telefon med Android 8 eller senare. Öppna APK i filhanteraren. Tillåt vid behov installation därifrån. Välj din samplingsmapp i AMBR. Preview 28 kan ligga kvar. Gör en kopia med Save As.

Testpaket `se.svensalih.choochootouch.touch030p29`, lokal versionskod 103. Bygginstruktionerna för Preview 28 nedan gäller även denna version. ZIP-grenen innehåller lokalt testbygge och [kontrollsummor](https://github.com/svensalih/Choochoo-Touch/blob/ambr-preview29-zip/SHA256SUMS). GitHub Actions skapar också `AMBR-0.3.0-preview29-arm64` med eget löpnummer och tillfälligt certifikat. Blanda inte dessa båda byggen på samma enhet.

# AMBR 0.3.0 Preview 28

[Hämta ZIP från GitHub](https://github.com/svensalih/Choochoo-Touch/raw/refs/heads/ambr-preview28-zip/AMBR-0.3.0-Preview-28.zip). Android 8 eller senare på ARM64. Packa upp APK och krysslista. Tillåt vid behov installation från filhanteraren. Testpaket `se.svensalih.choochootouch.touch030p28`, version `0.3.0-preview28`, lokal versionskod 102. Preview 27 kan ligga kvar. Välj din samplingsmapp och använd Save As innan du ändrar ett äldre projekt. Med nya Timing-lägen eller fasta kopior av deras tidsförskjutningar kräver projektet Preview 28 eller senare.

Paketet på grenen `ambr-preview28-zip` byggdes lokalt med JDK 17, Android 36, Build Tools 35.0.0 och NDK 27.2.12479018. Från projektroten med SDK i ANDROID_HOME och SDL2 enligt [Androidjobbet](.github/workflows/android.yml), kör `make -C tracker -f Makefile.android android ANDROID_NDK_ROOT="$ANDROID_HOME/ndk/27.2.12479018"` följt av `bash scripts/touch-apk.sh`. GitHub Actions har artefaktnamnet `AMBR-0.3.0-preview28-arm64`. Testcertifikaten är tillfälliga och kan skilja sig mellan byggen.

[Kontrollsummor för Preview 28](https://github.com/svensalih/Choochoo-Touch/blob/ambr-preview28-zip/SHA256SUMS) publiceras tillsammans med ZIP-filen. Kontrollera APK-filen efter uppackning med `apksigner verify --verbose AMBR-0.3.0-Preview-28.apk` och `zipalign -c -P 16 4 AMBR-0.3.0-Preview-28.apk`. Versionen i GitHub Actions har ett eget löpnummer och kan ha ett annat testcertifikat.

# AMBR 0.3.0 Preview 27

[Hämta ZIP från GitHub](https://github.com/svensalih/Choochoo-Touch/raw/refs/heads/ambr-preview27-zip/AMBR-0.3.0-Preview-27.zip). Android 8 eller senare på ARM64. Packa upp APK och krysslista. Tillåt vid behov installation från filhanteraren. Testpaket `se.svensalih.choochootouch.touch030p27`, version `0.3.0-preview27`, lokal versionskod 101. Preview 26 kan ligga kvar. Välj din samplingsmapp och använd Save As innan du ändrar ett äldre projekt. Med nya Velocity-lägen kräver projektet Preview 27 eller senare.

Paketet på grenen `ambr-preview27-zip` byggdes lokalt med JDK 17, Android 36, Build Tools 35.0.0 och NDK 27.2.12479018. Från projektroten med SDK i ANDROID_HOME och SDL2 enligt [Androidjobbet](.github/workflows/android.yml), kör `make -C tracker -f Makefile.android android ANDROID_NDK_ROOT="$ANDROID_HOME/ndk/27.2.12479018"` följt av `bash scripts/touch-apk.sh`. GitHub Actions har artefaktnamnet `AMBR-0.3.0-preview27-arm64`. Testcertifikaten är tillfälliga och kan skilja sig mellan byggen.

Godkänt efter uppackning av ZIP med 24 945 379 byte. Signering v2/v3, paketnamn, version, ARM64, zipalign 16 KiB, båda bibliotekens laddningssegment och bytejämförelse med byggda bibliotek kontrollerades. Nedladdad GitHub-fil är byteidentisk med lokal ZIP.

| Fil | SHA-256 |
| --- | --- |
| AMBR-0.3.0-Preview-27.zip | `baf94f8b124e0f516ee8b5c14b18d11c34f59708399e9902f3bf1acbb795dae5` |
| AMBR-0.3.0-Preview-27.apk | `07b6221043400cb529f4b31eff95bb40de86950738a52e36a472fe982dc26b81` |

# AMBR 0.3.0 Preview 26

[Hämta ZIP från GitHub](https://github.com/svensalih/Choochoo-Touch/raw/refs/heads/ambr-preview26-zip/AMBR-0.3.0-Preview-26.zip). Android 8 eller senare på ARM64. Packa upp APK och krysslista. Tillåt vid behov installation från filhanteraren. Testpaket `se.svensalih.choochootouch.touch030p26`, version `0.3.0-preview26`, versionskod 100. Preview 25a kan ligga kvar. Välj din samplingsmapp och använd Save As innan du ändrar ett äldre projekt.

Paketet på grenen `ambr-preview26-zip` byggdes lokalt med JDK 17, Android 36, Build Tools 35.0.0 och NDK 27.2.12479018. Från projektroten med SDK i ANDROID_HOME och SDL2 enligt [Androidjobbet](.github/workflows/android.yml), kör `make -C tracker -f Makefile.android android ANDROID_NDK_ROOT="$ANDROID_HOME/ndk/27.2.12479018"` följt av `bash scripts/touch-apk.sh`. GitHub Actions har artefaktnamnet `AMBR-0.3.0-preview26-arm64`. Testcertifikaten är tillfälliga och kan skilja sig mellan byggen.

Godkänt efter uppackning av ZIP med 24 942 550 byte. Signering v2/v3, paketnamn, version, ARM64, zipalign 16 KiB, båda bibliotekens laddningssegment och bytejämförelse med byggda bibliotek kontrollerades. Nedladdad GitHub-fil är byteidentisk med lokal ZIP.

| Fil | SHA-256 |
| --- | --- |
| AMBR-0.3.0-Preview-26.zip | `e57b2964cec298555f84d6a1e75a4a3d40f3e8763087b45516c7c793a3190418` |
| AMBR-0.3.0-Preview-26.apk | `e2cf852c06164a9195f32d4ac3f38de75018dfcc861b973e2a29222283edc3b6` |

# AMBR 0.3.0 Preview 25a

Android 8 eller senare på ARM64. Testpaket `se.svensalih.choochootouch.touch030p25a`, version `0.3.0-preview25a`, lokal versionskod 99. Kan installeras bredvid Preview 25. Uppackad ZIP innehåller APK-filen och en krysslista som kan öppnas i webbläsaren.

Packa upp båda filerna. Öppna APK-filen och tillåt vid behov installation från filhanteraren. Välj din samplingsmapp. Börja med **Save As** för gamla projekt. Filer med separat styrnivå för Interaction kräver Preview 25a eller senare. Testcertifikat är tillfälliga.

Lokalt ARM64-bygge med Makefile.android, NDK 27.2.12479018 och scripts/touch-apk.sh. Kontroller efter uppackning godkände innehåll, signering v2/v3, paketnamn, version, ARM64, zipalign 16 KiB, segmenten i båda biblioteken och bytejämförelse med appbiblioteket. [GitHub Actions](.github/workflows/android.yml) använder artefaktnamnet `AMBR-0.3.0-preview25a-arm64` för källgrenen. Denna ZIP byggdes lokalt. [Hämta ZIP från GitHub](https://github.com/svensalih/Choochoo-Touch/raw/refs/heads/ambr-preview25a-zip/AMBR-0.3.0-Preview-25a.zip). Filen på den separata grenen `ambr-preview25a-zip` kontrollerades genom nedladdning och bytejämförelse.

ZIP-filen väger 24 925 405 byte.

| Fil | SHA-256 |
| --- | --- |
| AMBR-0.3.0-Preview-25a.zip | `b1b4d5a71a3754915060359ff65a5931a99519725dab48736ad5fc409ca656d4` |
| AMBR-0.3.0-Preview-25a.apk | `8f00c6aaa82ae3fec18905ea41d9774cf5d891d4e67ecbb97332620ce2d51755` |

# AMBR 0.3.0 Preview 25

Android 8 eller senare på ARM64. Paket `se.svensalih.choochootouch.touch030p25`, version `0.3.0-preview25`, lokal versionskod 98. [Androidjobbet](.github/workflows/android.yml) använder artefaktnamnet `AMBR-0.3.0-preview25-arm64` och körnumret som versionskod.

Packa upp `AMBR-0.3.0-Preview-25.zip`, öppna APK-filen och tillåt vid behov installation från filhanteraren. Välj din samplingsmapp. Preview 24 kan ligga kvar. Testbyggen på olika maskiner har separata testcertifikat. Säkerhetskopiera före eventuell ominstallation. Börja med **Save As** för gamla projekt eftersom CCT 30 kräver Preview 25. [Krysslistan](TESTING.md) följer också med i ZIP-filen.

## Verifierat lokalt

ZIP-filen är 24 924 630 byte med APK och interaktiv krysslista. Efter uppackning godkändes signering v2/v3, paketnamn, version, ARM64, zipalign 16 KiB, båda bibliotekens laddningssegment och bytejämförelse med det färdiga appbiblioteket. Byggt med Makefile.android och scripts/touch-apk.sh. Ingen installationskontroll på telefon.

| Fil | SHA-256 |
| --- | --- |
| AMBR-0.3.0-Preview-25.zip | `467dc9a5512fb30d56156a45642925ee1a4f00a0f2be49fd88bd8202ed17d5f1` |
| AMBR-0.3.0-Preview-25.apk | `da59ee4646455d5e490d4cca93a07ad98c20242f34b44629dc92dc442a2eaa43` |

# AMBR 0.3.0 Preview 24

Android 8 eller senare på ARM64. Testpaket `se.svensalih.choochootouch.touch030p24`, version `0.3.0-preview24`, versionskod 97. GitHub Actions bygger `AMBR-0.3.0-preview24-arm64` från `codex/ambr-030-preview24` enligt [android.yml](.github/workflows/android.yml). Samma SDK, NDK och paketering som i Preview 23.

Packa upp ZIP-filen och öppna APK-filen. Tillåt vid behov installation från filhanteraren. Välj din samplingsmapp. Preview 23 kan ligga kvar. Välj antingen det lokala bygget eller GitHub-bygget eftersom testcertifikaten skiljer sig. Säkerhetskopiera före eventuell ominstallation. Börja med **Save As** för gamla projekt. CCT 29 kräver Preview 24.

### Resultat för 826d9093

[GitHub Actions](https://github.com/svensalih/Choochoo-Touch/actions/runs/51715202995) byggde [APK för ARM64](https://github.com/svensalih/Choochoo-Touch/actions/runs/51715202995/artifacts/17820477849) från [826d9093](https://github.com/svensalih/Choochoo-Touch/commit/826d90933b46e09bce0e3ab762ddcc51f54820f3). Hämtning av artefakten kräver normalt inloggning.

Den lokala ZIP-filen `AMBR-0.3.0-Preview-24.zip` väger 24 918 349 byte inklusive APK och krysslista. SHA-256 för ZIP-filen är `c3634734d1a810bf149b5744a2f618c7a44caf78e9ffa4e73a373aae3ac34b93`. Efter uppackning godkändes signaturerna v2 och v3, paketnamn, version, ARM64, zipalign på 16 KiB och laddningssegmenten för båda biblioteken. Appens bibliotek var identiskt med det lokala ARM64-bygget. Lokala testbyggen och GitHub-byggen använder separata tillfälliga testcertifikat.

# AMBR 0.3.0 Preview 23

Android 8 eller senare på ARM64. Testpaket `se.svensalih.choochootouch.touch030p23`, version `0.3.0-preview23`, lokal versionskod 96. GitHub Actions bygger `AMBR-0.3.0-preview23-arm64` från `codex/ambr-030-preview23`. Samma byggsteg som för Preview 22.

Packa upp ZIP-filen och öppna APK-filen. Tillåt installation från filhanteraren om Android frågar. Välj samplingsmapp. Preview 22 kan ligga kvar. Välj antingen det lokala bygget eller GitHub-bygget eftersom testcertifikaten skiljer sig. Säkerhetskopiera före eventuell ominstallation. Börja med **Save As** för gamla projekt.

[GitHub Actions](https://github.com/svensalih/Choochoo-Touch/actions/runs/51691591624) byggde [APK för ARM64](https://github.com/svensalih/Choochoo-Touch/actions/runs/51691591624/artifacts/17811580857) från `aa5b7885`. GitHub kräver normalt inloggning för hämtning.

Den lokala ZIP-filen `AMBR-0.3.0-Preview-23.zip` väger 24 914 476 byte inklusive APK och krysslista. SHA-256 för ZIP-filen är `ecae035de8031aec47eb7041d87924d16abb110d0dca99f74b2e27434818d608`. Efter uppackning godkändes signaturerna v2 och v3, paketnamn, version, ARM64, zipalign på 16 KiB och laddningssegmenten för båda biblioteken. Appens bibliotek var identiskt med det lokala ARM64-bygget.

# AMBR 0.3.0 Preview 22

Android 8 eller senare på ARM64. Testpaket `se.svensalih.choochootouch.touch030p22`, version `0.3.0-preview22`, versionskod 95. Samma byggsteg som Preview 21. GitHub Actions använder grenen `codex/ambr-030-preview22` och artefaktnamnet `AMBR-0.3.0-preview22-arm64`.

Packa upp ZIP-filen och öppna APK-filen. Tillåt installation från filhanteraren om Android frågar. Välj din samplingsmapp. Preview 21 kan ligga kvar. Gör en arbetskopia med **Save As**. Den lokala APK-filen och GitHub-bygget har separata testcertifikat. Välj en källa och säkerhetskopiera projekt före eventuell ominstallation.

[GitHub Actions](https://github.com/svensalih/Choochoo-Touch/actions/runs/51685861775) byggde [APK för ARM64](https://github.com/svensalih/Choochoo-Touch/actions/runs/51685861775/artifacts/17808988464) från `b1e8d4e8`. GitHub-artefakten kräver normalt inloggning och innehåller APK-filen. Den lokala ZIP-filen innehåller även krysslistan.

Den lokala filen `AMBR-0.3.0-Preview-22.zip` väger 24 909 681 byte med APK och krysslista. Efter uppackning godkändes signaturerna v2 och v3, paketnamn, version, ARM64, zipalign på 16 KiB och laddningssegmenten för båda biblioteken. Biblioteket `libchipnomad.so` överensstämde byte för byte med det lokala ARM64-bygget.

# AMBR 0.3.0 Preview 21

Android 8 eller senare på ARM64. Testpaket `se.svensalih.choochootouch.touch030p21`, version `0.3.0-preview21`, versionskod 94. Bygg på samma sätt som Preview 20. GitHub Actions skapar artefakten `AMBR-0.3.0-preview21-arm64` på grenen `codex/ambr-030-preview21`.

Packa upp ZIP-filen och öppna APK-filen. Tillåt installation från filhanteraren om Android frågar. Välj din samplingsmapp. Preview 20 kan ligga kvar. Gör en arbetskopia med **Save As** innan du sparar Pitch. Testbyggen får egna testcertifikat, så välj en installationskälla och säkerhetskopiera projekt innan eventuell ominstallation.

[GitHub Actions](https://github.com/svensalih/Choochoo-Touch/actions/runs/51680317583) byggde [APK för ARM64](https://github.com/svensalih/Choochoo-Touch/actions/runs/51680317583/artifacts/17806926499) från `9f8607c5`. GitHub-artefakten kräver normalt inloggning och har ett eget testcertifikat.

Den lokala filen `AMBR-0.3.0-Preview-21.zip` väger 24 907 821 byte inklusive APK och krysslista. Efter uppackning godkändes paketnamn, version, ARM64, zipalign på 16 KiB, båda bibliotekens laddningssegment och signaturer v2/v3. Kontroll av ljudmotorn i APK-filen mot det lokala ARM64-bygget visade samma innehåll byte för byte.

| Lokal fil | SHA-256 |
| --- | --- |
| APK | `14d1aae0e27df7692f04a44228882b4f247e65a4ecb9a49aaf843ec271ce36c4` |
| ZIP | `0e0756be560a61f07a8b10fe425886280159ef71890a7d0cbd3f5347bb6882c7` |

# AMBR 0.3.0 Preview 20

Android 8 eller senare på ARM64. Paket `se.svensalih.choochootouch.touch030p20`, version `0.3.0-preview20`, versionskod 93 vid lokal byggning. Se byggstegen för Preview 10. Actions-artefakten heter `AMBR-0.3.0-preview20-arm64`.

Packa upp ZIP och öppna APK-filen. Preview 19a kan ligga kvar. Välj din samplingsmapp. Använd **Save As** för att behålla det äldre projektet. De lokala och GitHub-byggda testversionerna har olika certifikat. Använd en och samma installationskälla för Preview 20.

Den lokala filen `AMBR-0.3.0-Preview-20.zip` väger 24 904 815 byte och innehåller APK-filen och en krysslista för sex telefonprov. Paketnamn, version, ARM64, zipalign för 16 KiB, båda bibliotekens laddningssegment och signaturerna v2/v3 verifierades efter uppackning. Den inbyggda ljudmotorn jämfördes byte för byte med den lokala ARM64-byggnaden.

| Lokal fil | SHA-256 |
| --- | --- |
| APK | `3a05db7739f96d469de5b3ddafcb33946ba8a343a0d95d6ed4c7bd7324056d14` |
| ZIP | `bde6a657a33c171d5dcd719a4710e71d14fba47fc15c4ad9ee6f5967f3abf164` |

[GitHub Actions](https://github.com/svensalih/Choochoo-Touch/actions/runs/51670211124) byggde [APK för ARM64](https://github.com/svensalih/Choochoo-Touch/actions/runs/51670211124/artifacts/17803075567) från `33eca896`. GitHub-artefakten kräver normalt inloggning och har ett eget testcertifikat.

# AMBR 0.3.0 Preview 19a

Android 8 eller senare, ARM64. Testpaket `se.svensalih.choochootouch.touch030p19a`, version `0.3.0-preview19a`, lokal versionskod 92. Följ byggstegen för Preview 10. Actions-artefakten heter `AMBR-0.3.0-preview19a-arm64`.

Packa upp ZIP och öppna APK-filen. Preview 19 kan ligga kvar. Välj den befintliga samplingsmappen. Använd Save As för ett projekt du vill jämföra i båda versionerna. Testpaketen använder tillfälliga certifikat. Använd samma installationskälla och gör en säkerhetskopia innan du tar bort en äldre installation.

Det lokala paketet `AMBR-0.3.0-Preview-19a.zip` väger 24 903 496 byte och innehåller APK-filen och en krysslista med sex telefonprov. Efter uppackning godkändes ZIP-kontroll, APK-signatur v2 och v3, paketnamn, version, ARM64, zipalign för 16 KiB och 16 KiB för båda bibliotekens laddningssegment. Biblioteket libchipnomad.so och krysslistan jämfördes byte för byte med originalen.

| Lokal fil | SHA-256 |
| --- | --- |
| APK | `d30b65918018abba28b5608f014137f42cced1619fe0f5131fbde167ed659493` |
| ZIP | `20dc2b99ee04b6b3ffb66d874bde47946e6cd6520b14189dc5777a2281105468` |

[GitHub Actions](https://github.com/svensalih/Choochoo-Touch/actions/runs/51664401301) byggde [APK för ARM64](https://github.com/svensalih/Choochoo-Touch/actions/runs/51664401301/artifacts/17800336308) från `7d679a55`. GitHub-artefakten kräver normalt inloggning och har ett eget testcertifikat.

# AMBR 0.3.0 Preview 19

Separat testversion för Android 8 eller senare på ARM64. Paket `se.svensalih.choochootouch.touch030p19`, version `0.3.0-preview19`, lokal versionskod 91. Följ byggstegen för Preview 10. Actions-artefakten heter `AMBR-0.3.0-preview19-arm64`.

Packa upp ZIP och öppna APK-filen. Preview 18 kan ligga kvar. Välj din vanliga mapp med samplingar. Använd samma installationskälla vid ominstallation av Preview 19 eftersom testcertifikaten kan skilja sig. Sample Start kan bara provlyssnas i Evolve i den här versionen.

Lokala paketet `AMBR-0.3.0-Preview-19.zip` innehåller en APK och en svensk testlista med sex kryssrutor. Storleken är 24 903 499 byte. Efter uppackning godkändes ZIP-kontroll, APK-signatur v2 och v3, zipalign för 16 KiB, båda bibliotekens laddningssegment, versionsuppgifter, paketnamn och arkitektur. Biblioteket libchipnomad.so och testlistan motsvarar byggresultatet respektive den fristående listan byte för byte.

| Lokal fil | SHA-256 |
| --- | --- |
| APK | `6dd300a31a6a1730abf81a033fddb766a01dd1d68546a2766ce78ccee0a555b0` |
| ZIP | `d8e131ca44cd8ae53d1932bf5b22cc9bd47b75dec0ebb44c26e8a1a455db5a92` |

[GitHub Actions](https://github.com/svensalih/Choochoo-Touch/actions/runs/51651925635) byggde [APK för ARM64](https://github.com/svensalih/Choochoo-Touch/actions/runs/51651925635/artifacts/17795018687) från `f7f100d0`. Den artefakten innehåller enbart APK-filen och kan kräva GitHub-inloggning.

# AMBR 0.3.0 Preview 18

Android 8 eller senare, ARM64. Paket `se.svensalih.choochootouch.touch030p18`, version `0.3.0-preview18`, lokal versionskod 90. Följ stegen för Preview 10. Actions-artefakten heter `AMBR-0.3.0-preview18-arm64`.

Packa upp ZIP och öppna APK-filen. Preview 17 kan ligga kvar. Välj samma mapp med samplingar. Spara nya försök under annat namn med **Save As**. Projektformatet är oförändrat sedan Preview 17. Projekt med sparade vilande slag eller finjusteringar kräver minst Preview 17. Håll dig till samma installationskälla för denna version eftersom testcertifikaten kan skilja sig.

Det lokala paketet `AMBR-0.3.0-Preview-18.zip` innehåller APK-filen och en svensk testlista för telefon. Storleken är 24 902 078 byte. Efter uppackning godkändes signaturerna v2 och v3, zipalign med 16 KiB, båda bibliotekens laddningssegment, versionsnummer, paketnamn och arkitektur. Biblioteket libchipnomad.so och den medföljande testlistan jämfördes byte för byte med byggresultatet respektive den fristående listan.

| Lokal fil | SHA-256 |
| --- | --- |
| APK | `ed81df5c3f03bce42d9347c28009b242a636dfa288dc909268dd2bab90996694` |
| ZIP | `f64324e33576dcc833a86c4f0f54a211bf5c6b1d890c68e1e29c4d467ebd05eb` |

[GitHub Actions](https://github.com/svensalih/Choochoo-Touch/actions/runs/51616403573) byggde [APK för ARM64](https://github.com/svensalih/Choochoo-Touch/actions/runs/51616403573/artifacts/17780516847) från `b0dc615b`. Den artefakten innehåller enbart APK-filen. GitHub kan kräva inloggning.

# AMBR 0.3.0 Preview 17

Android 8 eller senare, ARM64. Paket `se.svensalih.choochootouch.touch030p17`, version `0.3.0-preview17`, lokal versionskod 89. Följ byggstegen för Preview 10. Actions-artefakten heter `AMBR-0.3.0-preview17-arm64`.

Packa upp ZIP och öppna APK-filen. Preview 16 kan ligga kvar. Välj samma mapp med samplingar. Använd **Save As** under nytt namn för att behålla det äldre projektet. Projekt med sparade finjusteringar eller vilande slag kräver Preview 17 eller senare. Välj en installationskälla per version eftersom testcertifikaten kan skilja sig.

Det lokala paketet `AMBR-0.3.0-Preview-17.zip` är 24 899 424 byte med APK och svensk testlista. APK-filens SHA-256 är `3f2754972bde9ce8147a9f294926a6d61ab17a0bafce82d35eec406acb36736a`. ZIP-filens SHA-256 är `cb342717ef88a5d7a305438c51fa010a07e1c2358e97869d2b99e344bb320619`. Efter uppackning godkändes APK-filens v2- och v3-signaturer, zipalign med 16 KiB, båda bibliotekens laddningssegment, paketnamn, version och arkitektur. Det inbyggda libchipnomad.so jämfördes med ARM64-bygget. Testlistan är identisk med den fristående filen.

[GitHub Actions](https://github.com/svensalih/Choochoo-Touch/actions/runs/51612004808) byggde [APK för ARM64](https://github.com/svensalih/Choochoo-Touch/actions/runs/51612004808/artifacts/17779315834) från `25fcd253`. GitHub kan kräva inloggning. Actions-artefakten innehåller enbart APK-filen.

# AMBR 0.3.0 Preview 16

Android 8 eller senare, ARM64. Paket `se.svensalih.choochootouch.touch030p16`, version `0.3.0-preview16`, lokal versionskod 88. Följ byggstegen för Preview 10. Actions-artefakten heter `AMBR-0.3.0-preview16-arm64`.

Packa upp ZIP och öppna APK-filen. Preview 15 kan ligga kvar. Välj samma mapp med samplingar. Spara med **Save As** under nytt namn så att originalfilen går att öppna i äldre versioner. Fryst Evolve kräver Preview 16 eller senare. Välj en installationskälla per version eftersom testcertifikaten kan skilja sig.

Det lokala paketet `AMBR-0.3.0-Preview-16.zip` är 24 893 974 byte med APK och svensk testlista. APK-filens SHA-256 är `b13b979227314a57eba4b650ff223426fc5cc89a0daab36700051bdabb6dc144`. ZIP-filens SHA-256 är `7f3e94ce9ddc71c1f3d8c48da3fb884a914a54c207bdb40d04cef274115a6ad8`. APK-filens v2- och v3-signaturer, zipalign med 16 KiB, båda bibliotekens laddningssegment, paketnamn, version och arkitektur godkändes. Det inbyggda libchipnomad.so jämfördes med det rena ARM64-bygget.

[GitHub Actions](https://github.com/svensalih/Choochoo-Touch/actions/runs/51606397590) byggde [APK för ARM64](https://github.com/svensalih/Choochoo-Touch/actions/runs/51606397590/artifacts/17776931043) från `3de7805d`. GitHub kan kräva inloggning. Actions-artefakten innehåller enbart APK-filen.

# AMBR 0.3.0 Preview 15

Android 8 eller senare, ARM64. Paket `se.svensalih.choochootouch.touch030p15`, version `0.3.0-preview15`, lokal versionskod 87. Följ byggstegen för Preview 10. Actions-artefakten heter `AMBR-0.3.0-preview15-arm64`.

Packa upp ZIP och öppna APK-filen. Preview 14 kan ligga kvar. Välj samma mapp med samplingar. Använd Save As för testkopian, eftersom Follow Velocity kräver CCT 23 och Preview 15 eller senare. Välj en installationskälla per version eftersom testcertifikaten kan skilja sig.

Det lokala paketet `AMBR-0.3.0-Preview-15.zip` är 24 892 838 byte med APK och svensk testlista. APK-filens SHA-256 är `7dd8a342d0e0787102fcbf3efafd6a87973960c833a961fa2cd9d75e19434005`. Efter uppackning godkändes v2- och v3-signaturerna samt zipalign med 16 KiB. Båda bibliotekens laddningssegment har 16 KiB justering. Versionsnamn, versionskod, arkitektur, etikett, paketnamn samt kopiorna av libchipnomad.so och testlistan kontrollerades.

[GitHub Actions](https://github.com/svensalih/Choochoo-Touch/actions/runs/51601365062) byggde [APK för ARM64](https://github.com/svensalih/Choochoo-Touch/actions/runs/51601365062/artifacts/17774971223) från `0f83b685`. GitHub kan kräva inloggning. Actions-artefakten innehåller enbart APK-filen.

# AMBR 0.3.0 Preview 14

Android 8 eller senare, ARM64. Paket `se.svensalih.choochootouch.touch030p14`, version `0.3.0-preview14`, lokal versionskod 86. Följ byggstegen för Preview 10. Actions-artefakten heter `AMBR-0.3.0-preview14-arm64`.

Packa upp ZIP och öppna APK-filen. Preview 13a kan ligga kvar. Välj samma mapp med samplingar och använd Save As innan du sparar med Activity. Det nya formatet CCT 22 kräver Preview 14 eller senare. Håll dig till samma installationskälla för denna version eftersom lokala testcertifikat och Actions-certifikat kan skilja sig.

Det lokala paketet `AMBR-0.3.0-Preview-14.zip` är 24 889 892 byte med APK och svensk testlista. APK-filens SHA-256 är `43a790ab8cda7108f679a9e934082106a4321264308fd83e43d07093ac054dc4`. Efter uppackning godkändes v2- och v3-signaturerna samt zipalign med 16 KiB. Båda bibliotekens laddningssegment har 16 KiB justering. Versionsnamn, versionskod, arkitektur, etikett, paketnamn samt kopiorna av libchipnomad.so och testlistan kontrollerades.

[GitHub Actions](https://github.com/svensalih/Choochoo-Touch/actions/runs/51578048498) byggde [APK för ARM64](https://github.com/svensalih/Choochoo-Touch/actions/runs/51578048498/artifacts/17764958577) från `665fd69c`. GitHub kan kräva inloggning. Actions-artefakten innehåller enbart APK-filen.

# AMBR 0.3.0 Preview 13a

Android 8 eller senare, ARM64. Paket `se.svensalih.choochootouch.touch030p13a`, version `0.3.0-preview13a`, lokal versionskod 85. Följ byggstegen för Preview 10. Actions-artefakten heter `AMBR-0.3.0-preview13a-arm64`. Packa upp ZIP och öppna APK-filen. Preview 13 kan ligga kvar. Välj samma mapp med samplingar och använd Save As för testkopian. Välj en installationskälla per version eftersom testcertifikaten kan skilja sig.

Det lokala paketet `AMBR-0.3.0-Preview-13a.zip` är 24 887 645 byte och innehåller APK-filen och en avprickningsbar testlista. APK-filens SHA-256 är `073c00ca5a3435e63e1e75964648008660f5a81b6c52eb166b38fa0522fb3d9d`. Efter uppackning godkändes v2- och v3-signaturerna samt zipalign med 16 KiB. Båda ARM64-bibliotekens laddningssegment har 16 KiB justering. Versionsnamn, versionskod, arkitektur, etikett, paketnamn samt kopiorna av libchipnomad.so och testlistan kontrollerades.

[GitHub Actions](https://github.com/svensalih/Choochoo-Touch/actions/runs/51567269222) byggde [APK för ARM64](https://github.com/svensalih/Choochoo-Touch/actions/runs/51567269222/artifacts/17760386992) från `f568978e`. GitHub kan kräva inloggning. Actions-artefakten innehåller APK-filen.

# AMBR 0.3.0 Preview 13

Android 8 eller senare, ARM64. Paket `se.svensalih.choochootouch.touch030p13`, version `0.3.0-preview13`, versionskod 84. Följ samma byggsteg som för Preview 10. Actions-artefakten heter `AMBR-0.3.0-preview13-arm64`. Packa upp ZIP och öppna APK-filen. Preview 12a kan ligga kvar. Välj samma mapp med samplingar och spara projektet under nytt namn med Save As. Välj en installationskälla per version eftersom lokalt bygge och Actions kan använda olika testcertifikat.

Lokalt paket `AMBR-0.3.0-Preview-13.zip` innehåller den signerade APK-filen och den svenska testlistan. ZIP-filen är 24 887 787 byte. APK-filens SHA-256 är `7d2fcf3ae29c838e7eabd04fd2d8e31bd5673b71ff012d01f444c2d51962d018`. Efter uppackning verifierades v2- och v3-signaturerna, paketnamn, version, zipalign för 16 KiB, båda ARM64-bibliotekens ELF-segment och att libchipnomad.so samt testlistan matchar originalen byte för byte.

[GitHub Actions](https://github.com/svensalih/Choochoo-Touch/actions/runs/51564050528) byggde [APK för ARM64](https://github.com/svensalih/Choochoo-Touch/actions/runs/51564050528/artifacts/17758643043) från `84f77049`. GitHub kan kräva inloggning. Actions-artefakten innehåller APK-filen.

# AMBR 0.3.0 Preview 12a

Android 8 eller senare, ARM64. Paket `se.svensalih.choochootouch.touch030p12a`, version `0.3.0-preview12a`, lokal versionskod 83. Följ byggstegen för Preview 10. Packa upp ZIP och öppna APK-filen. Preview 12 kan ligga kvar. Välj samma mapp med samplingar och använd Save As. Välj en installationskälla per version eftersom lokalt bygge och Actions kan använda olika testcertifikat.

Den lokala filen `AMBR-0.3.0-Preview-12a.zip` väger 24 885 272 byte och innehåller APK-filen och den svenska testlistan. APK-filens SHA-256 är `ca65856308135baa5905c54b1eda6e88732578ab4786ace212f451393fae1b7b`. Efter uppackning kontrollerades v2- och v3-signaturerna, zipalign på 16 KiB, båda ARM64-bibliotekens ELF-segment samt att testlistan och libchipnomad.so matchar originalen byte för byte.

[GitHub Actions](https://github.com/svensalih/Choochoo-Touch/actions/runs/51558171768) byggde [APK för ARM64](https://github.com/svensalih/Choochoo-Touch/actions/runs/51558171768/artifacts/17755179457) från `8c457a49`. GitHub kan kräva inloggning. Artefakten innehåller APK-filen. Den svenska testlistan följer med den lokala ZIP-filen.

# AMBR 0.3.0 Preview 12

Android 8 eller senare, ARM64. Paket `se.svensalih.choochootouch.touch030p12`, version `0.3.0-preview12`, lokal versionskod 82. Följ byggstegen för Preview 10. Öppna lokal APK eller packa upp Actions-artefakten `AMBR-0.3.0-preview12-arm64`. Preview 11 kan ligga kvar. Välj samma mapp med samplingar och använd Save As. Behåll samma installationskälla för denna förhandsversion eftersom testcertifikaten kan vara olika.

[GitHub Actions](https://github.com/svensalih/Choochoo-Touch/actions/runs/51547659370) byggde [APK för ARM64](https://github.com/svensalih/Choochoo-Touch/actions/runs/51547659370/artifacts/17751628692) från `9fe03ef2`. GitHub kan kräva inloggning. Den lokala `AMBR-0.3.0-Preview-12.apk` har SHA-256 `1b6abdc607f253630f3a4993675083c727241571f86a1f0f0f73b560f8a7c480`. Programpaket, ARM64-bibliotek, v2- och v3-signaturer och zipalign för 16 KiB har kontrollerats. Den lokala `AMBR-0.3.0-Preview-12.zip` på 24 885 423 byte innehåller APK-filen och den svenska testlistan. Båda jämfördes byte för byte efter uppackning.

# AMBR 0.3.0 Preview 11

Android 8 eller senare, ARM64. Paket `se.svensalih.choochootouch.touch030p11`, version `0.3.0-preview11`, lokal versionskod 81. Följ byggstegen för Preview 10. Öppna den lokala APK-filen direkt eller packa upp Actions-artefakten `AMBR-0.3.0-preview11-arm64` först. Preview 10a kan ligga kvar. Välj samma mapp med samplingar och spara en projektkopia med Save As. Lokalt bygge och Actions kan ha olika testcertifikat, så använd samma installationskälla för denna version.

[GitHub Actions](https://github.com/svensalih/Choochoo-Touch/actions/runs/51497643076) byggde [APK för ARM64](https://github.com/svensalih/Choochoo-Touch/actions/runs/51497643076/artifacts/17731274302) från `9c2d62eb`. GitHub kan kräva inloggning. Den lokala `AMBR-0.3.0-Preview-11.apk` har SHA-256 `40a0a6f0f05b85dd7010bee28f02bb064d7451418410b116d2b551e4dd3abfd3`. Signatur v2 och v3, zipalign för 16 KiB, programpaket och ARM64-bibliotek kontrollerades. Lokala `AMBR-0.3.0-Preview-11.zip` på 24 880 612 byte innehåller samma APK och den svenska testlistan. Båda filerna jämfördes byte för byte efter uppackning.

# AMBR 0.3.0 Preview 10a

Android 8 eller senare, ARM64. Paket `se.svensalih.choochootouch.touch030p10a`, version `0.3.0-preview10a`, lokal versionskod 80. Följ byggstegen för Preview 10. Öppna den lokala APK-filen direkt eller packa upp Actions-artefakten `AMBR-0.3.0-preview10a-arm64` först. Preview 10 kan ligga kvar. Välj mappen med dina samplingar och använd Save As. Välj samma installationskälla för denna förhandsversion eftersom lokalt bygge och Actions har olika testcertifikat.

[GitHub Actions](https://github.com/svensalih/Choochoo-Touch/actions/runs/51491735833) byggde [APK för ARM64](https://github.com/svensalih/Choochoo-Touch/actions/runs/51491735833/artifacts/17728959050) för `966437f7`. GitHub kan kräva inloggning. Den lokala filen `AMBR-0.3.0-Preview-10a.apk` har SHA-256 `8759e07ede5107a0c0806fd8898370a9fdbbbfd72747711a609a4603e1144b4e`. Signatur v2 och v3, zipalign för 16 KiB, programpaket och ARM64-bibliotek kontrollerades. Den lokala ZIP-filen på 24 876 690 byte innehåller samma APK och den svenska testlistan.

# AMBR 0.3.0 Preview 10

Android 8 eller senare, ARM64. Paket `se.svensalih.choochootouch.touch030p10`, version `0.3.0-preview10`, lokal versionskod 79. GitHub Actions använder körningens nummer. Följ samma byggsteg som för Preview 9. Öppna den lokala APK-filen direkt eller packa upp Actions-artefakten `AMBR-0.3.0-preview10-arm64` först. Tillåt installation från filhanteraren om Android frågar. Preview 9 kan ligga kvar. Välj projektmappen med dess samplingar och spara en projektkopia. Håll dig till samma källa för Preview 10 eftersom lokalt bygge och Actions har olika testcertifikat.

[GitHub Actions](https://github.com/svensalih/Choochoo-Touch/actions/runs/51488439796) byggde [APK för ARM64](https://github.com/svensalih/Choochoo-Touch/actions/runs/51488439796/artifacts/17728881611) från `2cea6068`. GitHub kan kräva inloggning. Den lokala filen `AMBR-0.3.0-Preview-10.apk` har SHA-256 `5690e8c8135334cdcd68cd49bbf1eed144a5a43d1ca6d29a214864a9a1f7a5ed`. APK-signatur v2 och v3, zipalign för 16 KiB, programpaket och de inbyggda ARM64-biblioteken kontrollerades. Den lokala ZIP-filen innehåller samma APK och den svenska testlistan.

# AMBR 0.3.0 Preview 9

Android 8 eller senare, ARM64. Paket `se.svensalih.choochootouch.touch030p9`, version `0.3.0-preview9`. Lokal versionskod 78. GitHub Actions använder körningens nummer. Samma byggsteg som för Preview 8. Öppna den lokala APK-filen direkt eller packa upp Actions-artefakten `AMBR-0.3.0-preview9-arm64` först. Tillåt installation från filhanteraren om Android frågar. Behåll Preview 8 och öppna en kopia av projektet med dess samplingar. För samma förhandsversion bör du hålla dig till en källa eftersom de lokala och automatiska byggena använder olika testcertifikat.

[GitHub Actions](https://github.com/svensalih/Choochoo-Touch/actions/runs/51481338018) har laddat upp [Preview 9 för ARM64](https://github.com/svensalih/Choochoo-Touch/actions/runs/51481338018/artifacts/17725448031) från `535cbc16`. GitHub kan kräva inloggning. Den lokala filen `AMBR-0.3.0-Preview-9.apk` har SHA-256 `cce1a1a35952832f51ec3ed0bb223d30c0dce75d6f2a06e5f5afa30388927e06`. Den lokala ZIP-filen innehåller samma APK och den svenska testlistan med ett interaktivt exempel på hur styrkorna samverkar.

# AMBR 0.3.0 Preview 8

Android 8 eller senare, ARM64. Paket `se.svensalih.choochootouch.touch030p8`, version `0.3.0-preview8`. Lokal versionskod 77. GitHub Actions använder körningens nummer. Samma byggsteg som för Preview 7. Installera APK-filen direkt eller packa upp Actions-artefakten `AMBR-0.3.0-preview8-arm64` först. Tillåt installation från filhanteraren om Android frågar. Behåll Preview 7 och öppna en kopia av projektet med tillhörande samplingar. Håll dig till samma källa för Preview 8 eftersom de lokala och automatiska byggena använder olika testcertifikat.

[GitHub Actions](https://github.com/svensalih/Choochoo-Touch/actions/runs/51475724893) har laddat upp [Preview 8 för ARM64](https://github.com/svensalih/Choochoo-Touch/actions/runs/51475724893/artifacts/17722752964) från `c4716a02`. GitHub kan kräva inloggning. Den lokala filen `AMBR-0.3.0-Preview-8.apk` har SHA-256 `d1968158c3e94e26827cd5f92a81fcf6a577de9fee52118383a5fa339085388a`. Den lokala ZIP-filen innehåller samma APK och den svenska testlistan med ett interaktivt exempel på återhämtning.

# AMBR 0.3.0 Preview 7

Android 8 eller senare, ARM64. Testpaket `se.svensalih.choochootouch.touch030p7`, kod 76, version `0.3.0-preview7`. Öppna den lokala APK-filen direkt eller packa upp Actions-artefakten `AMBR-0.3.0-preview7-arm64` och öppna APK-filen. Tillåt installation från filhanteraren om Android frågar. Behåll Preview 6. Använd en separat kopia av projektet och dess samplingar.

Samma byggsteg som för Preview 6. Den lokala filen och Actions använder olika testcertifikat. Håll dig till en källa för samma förhandsversion.

[GitHub Actions](https://github.com/svensalih/Choochoo-Touch/actions/runs/51470688625) har laddat upp [Preview 7 för ARM64](https://github.com/svensalih/Choochoo-Touch/actions/runs/51470688625/artifacts/17721107507) från `f148b3cf`. GitHub kan kräva inloggning. Den lokalt byggda filen `AMBR-0.3.0-Preview-7.apk` har SHA-256 `746c3b5f14d64098980e1394209ef27877345e1bf22c7a997ac0b2e1d0844e7e`. Den lokala ZIP-filen innehåller samma APK och en interaktiv testlista på svenska.

# AMBR 0.3.0 Preview 6

Android 8 eller senare, ARM64. Testpaket `se.svensalih.choochootouch.touch030p6`, kod 75, version `0.3.0-preview6`. Installera den lokala APK-filen direkt eller packa upp Actions-artefakten `AMBR-0.3.0-preview6-arm64` och öppna APK-filen i Androids filhanterare. Tillåt installation från filhanteraren om Android frågar. Behåll Preview 5 och använd en ny mapp med en kopia av projektet och dess ljudfiler.

Byggstegen för Linux längre ned gäller även Preview 6. Lokalt bygge och Actions får olika tillfälliga testcertifikat. Välj en av källorna. Säkerhetskopiera egna projekt och samplingar innan en eventuell avinstallation.

[GitHub Actions](https://github.com/svensalih/Choochoo-Touch/actions/runs/51465058794) har laddat upp [Preview 6 för ARM64](https://github.com/svensalih/Choochoo-Touch/actions/runs/51465058794/artifacts/17718940883) från `ce537fac`. GitHub kan kräva inloggning. Den separat byggda lokala filen `AMBR-0.3.0-Preview-6.apk` har SHA-256 `179d19f4f5b02c54f789534f11815643ba59c43f5c6532f42affdeb926a333d7`.

# AMBR 0.3.0 Preview 5

Android 8 eller senare, ARM64. Paket `se.svensalih.choochootouch.touch030p5`, kod 74, version `0.3.0-preview5`. Öppna den lokala APK-filen direkt eller packa upp Actions-artefakten `AMBR-0.3.0-preview5-arm64` och öppna APK-filen i filhanteraren. Tillåt installation från filhanteraren om Android frågar. Behåll Preview 4 och använd en ny arbetsmapp med en kopia av låten och ljudfilerna.

Byggstegen för Linux längre ned gäller även Preview 5. Lokalt bygge och Actions får olika tillfälliga testcertifikat. Välj en av källorna. Säkerhetskopiera projekt och ljud utanför appen innan du avinstallerar ett testbygge.

[GitHub Actions](https://github.com/svensalih/Choochoo-Touch/actions/runs/51460049426) har laddat upp [Preview 5 för ARM64](https://github.com/svensalih/Choochoo-Touch/actions/runs/51460049426/artifacts/17717240261) från `916563e7`. Inloggning kan krävas. Den separat byggda lokala filen `AMBR-0.3.0-Preview-5.apk` har SHA-256 `3b2b83246a445434f315c1262052386d5036055fb2a36853620dde5cbc3ef62a`.

# AMBR 0.3.0 Preview 4

ARM64, Android 8 eller senare. Testpaket `se.svensalih.choochootouch.touch030p4`, kod 73, version `0.3.0-preview4`. Installera den lokala APK-filen direkt eller packa upp Actions-artefakten `AMBR-0.3.0-preview4-arm64` och öppna APK-filen i Androids filhanterare. Tillåt installation från filhanteraren om Android frågar. Behåll Preview 3. Spara projekten i en ny mapp och använd kopior.

Lokala paket och Actions har tillfälliga testcertifikat. Håll dig till en nedladdningskälla. Säkerhetskopiera egna projekt och samplingar utanför appen före en eventuell avinstallation. Bygginstruktionerna nedan gäller även denna version.

[GitHub Actions](https://github.com/svensalih/Choochoo-Touch/actions/runs/51448289294) byggde och laddade upp [Preview 4 för ARM64](https://github.com/svensalih/Choochoo-Touch/actions/runs/51448289294/artifacts/17711653186) från `345b9e20`. GitHub kan kräva inloggning. Kontrollsumman SHA-256 för den separat byggda lokala filen `AMBR-0.3.0-Preview-4.apk` är `7fda2528ef0dbc2a8cad57450493fcee67a7a457af39dd85e7d04c844295e918`.

# AMBR 0.3.0 Preview 3

Android 8+, ARM64. Testpaket `se.svensalih.choochootouch.touch030p3`, kod 72. Öppna APK-filen i telefonens filhanterare. Preview 2 kan ligga kvar. Använd en separat mapp och kopior av egna projekt. Behåll samma APK-källa eftersom testcertifikaten varierar. Linuxbygget följer stegen nedan.

# AMBR 0.3.0 Preview 2

ARM64, Android 8 eller senare. Testpaket `se.svensalih.choochootouch.touch030p2`, kod 71. Det kan installeras bredvid Preview 1. Använd antingen den lokala APK-filen eller APK-filen från Actions. Testcertifikat är tillfälliga och olika mellan byggen. Använd en separat mapp eller appens privata lagring och kopior av egna låtar. Projekt som använder Cycle behöver Preview 2.

Öppna APK-filen i Androids filhanterare och tillåt installation från den appen om Android frågar. Testa först med ett nytt projekt. För byggsteg se instruktionerna nedan. Kör värdtester med `make -C tracker -f Makefile.test -j4` från projektroten.

# AMBR 0.3.0 Preview 1

ARM64, Android 8 eller senare. Testpaket se.svensalih.choochootouch.touch030p1, kod 70. Kan installeras bredvid 7h. Välj APK från en källa och behåll det bygget. Lokalt bygge och Actions får var sitt tillfälligt testcertifikat. Exportera projekt och ljud innan eventuell avinstallation.

Installera via Androids filhanterare. Tillåt installation från den valda appen vid behov. Välj privat lagring eller en ny arbetsmapp. Använd kopior av egna låtar och samplingar. Projekt med andra längder än 16 kräver den nya appen. Bygginstruktionerna för Linux och CI nedan gäller även denna version. Kör make -C tracker -f Makefile.test -j4 från rotkatalogen så att provens relativa sökvägar blir rätt.

# Bygg och installera AMBR

## Installation av 0.2.8-preview7h

Testversionen kan ligga bredvid 0.2.8-preview7g, 0.2.8-preview7f, 0.2.8-preview7e, 0.2.8-preview7d, 0.2.8-preview7c.1, 0.2.8-preview7c, 0.2.8-preview7b.2, 0.2.8-preview7b.1, 0.2.8-preview7b, 0.2.8-preview7a, 0.2.8-preview6p, 0.2.8-preview6o, 0.2.8-preview6n.2, 0.2.8-preview6n.1, 0.2.8-preview6n, 0.2.8-preview6m, 0.2.8-preview6k1, 0.2.8-preview6k, 0.2.8-preview6j, 0.2.8-preview6i, 0.2.8-preview6h, 0.2.8-preview6g, 0.2.8-preview6f, 0.2.8-preview6e, 0.2.8-preview6d, 0.2.8-preview6c, 0.2.8-preview6b, 0.2.8-preview6a, 0.2.8-preview6, 0.2.8-preview5, 0.2.8-preview4, 0.2.8-preview3, 0.2.8-preview2, 0.2.8-preview1, 0.2.7.12e, 0.2.7.12d, 0.2.7.12c, 0.2.7.12b, 0.2.7.12a, 0.2.7.12, 0.2.7.11b, 0.2.7.11a, 0.2.7.11, 0.2.7.10, 0.2.7.9, 0.2.7.8, 0.2.7.7, 0.2.7.6, 0.2.7.5, 0.2.7.4, 0.2.7.3, 0.2.7.2, 0.2.7.1f, 0.2.7.1d, 0.2.7.1c, 0.2.7.1b, 0.2.7.1a, 0.2.7.1, 0.2.7, 0.2.6, 0.2.5, 0.2.4, 0.2.3, 0.2.2, 0.2.1, 0.2.0, 0.1 (suffix .test) och originalet. Välj AMBR 0.2.8-preview7h i startmenyn. Privat lagring delas inte mellan apparna. Börja med ett nytt testprojekt. Använd kopior av befintliga projekt och WAV-filer i en separat mapp. Inställningar från en äldre delad mapp kan återställa tidigare färger.

Testpaketet kräver Android 8.0 eller senare och ARM64. Öppna APK-filen via telefonens filhanterare. Tillåt vid behov installation från just den appen och stäng sedan av tillståndet. Alternativt anslut med USB-felsökning och kör `adb install tracker/build/se.svensalih.choochootouch.touch028p7h.apk`. Välj en separat arbetsmapp eller använd privat lagring. Behåll originalappen.

Test-ID är `se.svensalih.choochootouch.touch028p7h`. Varje automatiskt testbygge får en ny tillfällig nyckel. Exportera dina projekt och samples före avinstallation. Android raderar privat lagring vid avinstallation. En ny test-APK med annat certifikat kan inte uppdatera en tidigare installation.

Från 6h läser Makefile.android och scripts/touch-apk.sh versionName från tracker/platforms/android/app/build.gradle. Bygg om den inbyggda koden vid versionsbyte så att startskärmen uppdateras. Synkronisera också testpaketets suffix, versionskod, appnamn och Actions-artefakt.

## Linux och CI

Använd JDK 17, Android SDK med ANDROID_HOME och sdkmanager på PATH, GNU Make, g++, curl, tar och zip. Kör från roten i en ren utcheckning.

```bash
git submodule update --init chipnomad_lib/external/clap
sdkmanager "platforms;android-36" "build-tools;35.0.0" "ndk;27.2.12479018"
mkdir -p .tmp
curl -fsSL https://www.libsdl.org/release/SDL2-2.32.10.tar.gz -o .tmp/sdl.tar.gz
echo "5f5993c530f084535c65a6879e9b26ad441169b3e25d789d83287040a9ca5165  .tmp/sdl.tar.gz" | sha256sum -c -
tar xzf .tmp/sdl.tar.gz -C .tmp
mv .tmp/SDL2-2.32.10/{include,SDL2}
bash scripts/test-touch-input.sh
make -C tracker -f Makefile.android android ANDROID_NDK_ROOT="$ANDROID_HOME/ndk/27.2.12479018"
bash scripts/touch-apk.sh
make -C tracker -f Makefile.test -j4
```

Android.yml kör motsvarande steg vid push, pull request och manuell start. Hämta zip från Actions → AMBR APK → körning → Artifacts → AMBR-0.2.8-preview7h-arm64 och packa upp. Kontrollera även teststeget efter uppladdningen. Lokalt ligger APK under tracker/build. Skriptet använder aapt2, javac, d8, zipalign och apksigner direkt för store-resurserna. Vid ändrade manifest, varianter eller beroenden behöver skript och Gradle hållas synkroniserade. Gradle är inte verifierat för 0.2.

## Flytt och uppdateringsprov

Behåll den äldre appen och arbetsmappen. Använd en separat kopia av projektet vid flytt. AMBR bäddar in laddat samplingsljud i CCT. För äldre projekt med externa referenser behöver motsvarande ljudfiler också finnas tillgängliga. Använd om möjligt en egen, vald mapp för projektkopiorna. Kontrollera instrument och uppspelning i den nya appen innan du tar bort någon äldre version.

För prov av uppdateringsvägen krävs två byggen med samma paketnamn, samma certifikat och stigande versionCode. Jämför certifikatens SHA-256 och paketuppgifterna. Installera första bygget, spara ett projekt med inspelning och uppdatera med adb install -r. Bekräfta att det sparade projektet och inspelningen finns kvar. Byte från ett tidigare separat testpaket kräver kopiering.

## Uppdateringsbar distribution

Använd ett beständigt separat PKCS12-nyckelpar för `se.svensalih.choochootouch`. Skapa det en gång på en betrodd dator utanför projektet med exempelvis följande kommando. Ange ett starkt lösenord interaktivt.

```bash
keytool -genkeypair -storetype PKCS12 -keystore "$HOME/choochootouch.p12" -alias touch -keyalg RSA -keysize 4096 -validity 15000
```

Spara två krypterade säkerhetskopior, lösenord i lösenordshanterare och certifikatets SHA-256 separat. Lägg filens base64-innehåll i GitHub Actions secret TOUCH_KEYSTORE_B64. Använd TOUCH_KEY_ALIAS för alias och TOUCH_KEYSTORE_PASSWORD och TOUCH_KEY_PASSWORD för lösenorden (samma för PKCS12). Base64 är inte kryptering. Använd aldrig testnyckeln för distribution.

Granska arbetsflödet och skydda main innan hemligheter läggs in. Efter sammanslagning, starta manuellt från main med release aktiverat. Saknad nyckel stoppar körningen. GITHUB_RUN_NUMBER ger versionCode. Kontrollera att det ökar även om arbetsflödet byter namn eller flyttas. Verifiera med `apksigner verify --verbose --print-certs` och jämför med sparat certifikat. Testa sedan `adb install -r` med nytt versionsnummer. Publicera ingen uppdatering förrän projektöverlevnad verifierats.
