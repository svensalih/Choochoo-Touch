# Öppna frågor i 0.1

- ARM64, Android 8+ är det enda byggda målet. Installation, start, offlinefunktion, bakgrundsljud och uppdatering på telefon återstår. Inga resultat från emulator eller USB-hårdvara.
- SDL Android ersätter AAudio som standard i prototypen. Latens, CPU-kostnad för kontroll av ljudväg, hårdvarans stereostöd och beteende vid urkoppling måste mätas. En enhet åt gången. Kort utan Android-drivrutin, med för hög strömförbrukning eller utan kompatibelt inspelningsformat kan nekas. Samma produktnamn kan ge tvetydigt återval. Aktiv källa visas tillfälligt.
- Originalgränssnittet har kvar virtuella kontroller, hexadecimala värden, originalets versionssträngar och fullSensor. Link är inaktivt trots att befintliga menyer kan nämna funktionen. Två samplemappar undantas enligt LICENSE_NOTES.md.
- Videoimport och direkt systemljud är utredda men inte införda. Androids befintliga sampleimport kräver WAV. Tidigareläggning av noter behöver en separat schemaläggningslösning.
- Gradle-distributionen kunde inte hämtas via wrappern i den lokala miljön. Det verifierade SDK-skriptet bygger bara store för ARM64. Bygget ger befintliga C++-varningar och Java-varningar om äldre API:er. Ingen permanent signeringsnyckel har installerats.
