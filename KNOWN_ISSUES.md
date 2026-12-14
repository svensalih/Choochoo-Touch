## 0.2.1

- Start, filhantering, dialoger och avancerade sidor kan fortfarande använda den mindre vyn. De fem flikarna och transporten visas i huvudvyerna. 15 rader kan ge mindre än 48 dp på korta skärmar.
- En befintlig kedja helt utan fraser kräver Chain. Plus i Song gäller lediga celler. Phrase på en tom vald cell skapar också en fras.
- Sample kan lägga till ett instrument om inget sampleinstrument finns. Rec från andra huvudvyer öppnar Sample. Kontrollera källan innan inspelning. Loop väljs inför nästa start.
- Separata testinstallationer har egen privat lagring. Lokalt bygge och Actions kan ha olika testcertifikat.

# Öppna frågor i 0.2

- Första versionen av pekpanelen kräver telefonprov. Den övre redigeringsytan har fortfarande originalets täta rader, hexadecimala värden och flera engelska förkortningar. Alla celler uppnår inte 48 dp. Testa även skärmutskärningar, systemgester och små skärmar.
- Panelen använder originalets redigeringskommandon. Specialfunktioner som tidigare krävde hållna knappar, flervalskombinationer eller rörelsespakar har ännu inte fullständiga egna pekflöden. Kontrollera särskilt undermenyer och filnamnsinmatning. En del skärmar visar enbart grundkommandon. Chain är kvar som egen undersida.
- Notknapparna visar tolv kromatiska toner per oktav. Anpassad stämning, andra skalor, velocityval och bevarande av befintlig stegvolym behöver vidare arbete. Välj en tom rad när du testar.
- Ingångar visas i Androids ordning. Arm 1–4 följer listan, inte permanenta enhetsnummer. Den tidigare observationen Input disconnected på SM-S942B är ännu oförklarad. Pekändringen ändrar inte drivrutinen. Fysisk USB-inspelning, fullständig ljudexport och uppdatering är fortfarande oprövade.
- Tidigare licens- och signeringsbegränsningar gäller även denna version.

# Öppna frågor i 0.1

- ARM64, Android 8+ är det enda byggda målet. Användaren bekräftade senare installation, start och ljud. Offlinefunktion, bakgrundsljud och uppdatering återstår. Inga resultat från emulator eller USB-hårdvara.
- SDL Android ersätter AAudio som standard i prototypen. Latens, CPU-kostnad för kontroll av ljudväg, hårdvarans stereostöd och beteende vid urkoppling måste mätas. En enhet åt gången. Kort utan Android-drivrutin, med för hög strömförbrukning eller utan kompatibelt inspelningsformat kan nekas. Samma produktnamn kan ge tvetydigt återval. Aktiv källa visas tillfälligt.
- Originalgränssnittet har kvar virtuella kontroller, hexadecimala värden, originalets versionssträngar och fullSensor. Link är inaktivt trots att befintliga menyer kan nämna funktionen. Två samplemappar undantas enligt LICENSE_NOTES.md.
- Videoimport och direkt systemljud är utredda men inte införda. Androids befintliga sampleimport kräver WAV. Tidigareläggning av noter behöver en separat schemaläggningslösning.
- Gradle-distributionen kunde inte hämtas via wrappern i den lokala miljön. Det verifierade SDK-skriptet bygger bara store för ARM64. Bygget ger befintliga C++-varningar och Java-varningar om äldre API:er. Ingen permanent signeringsnyckel har installerats.
