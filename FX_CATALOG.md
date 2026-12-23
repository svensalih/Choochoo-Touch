# Phrase FX i AMBR 0.2.8 Preview 7d

- GRV styr ett spår och GGR alla spår. Välj 0–31. Ready betyder att groovet kan spelas. Next used går till nästa spelbara plats. Bekräfta endast ett tomt groove om du vill ha ett stopp.
- LST flyttar loopstarten tidigare med negativa värden och senare med positiva. Intervallet är −128 till +127. Lagringen är oförändrad.
- F14 och F24 visar Makeup för Compressor på första respektive andra platsen. Clip risk påminner om risken vid förstärkning upp till 24 dB.

## Samlad ljudkontroll av 7c.1

[Resultat per grupp och kommando](docs/ambr-7c1-fx.csv) · [Testmetod och begränsningar](TESTING.md)

- Alla 38 gruppnamn och 367 poster i tabellen stämde mot motorn. En post är en kombination av grupp och kommando. Flera instrument kan dela samma kommando. I detta prov var 250 olika kommando-ID synliga för minst ett instrument.
- I ett separat ljudprov mättes 302 poster i 30 grupper, med 221 olika kommando-ID. 181 gav en mätbar skillnad mellan två inställningar med stabil upprepning. 110 gav samma ljud, 9 varierade även vid oförändrat värde och 2 gav tystnad. 65 poster ingick endast i katalogkontrollen eller andra prov. Värdena gäller valda testfall. De anger hur många prov som gav utslag, inte hur många effekter som fungerar.
- Alla tolv Sample FX ingick. Tio gav stabilt olika ljud. RNS väljer slumpmässigt och testades också med kontroll av vald slice. LST gav samma ljud vid 0 och 255 när loopstarten var noll. Motorn tolkar 255 som −1. Separata försök med +32 och +64 flyttade loopstarten.
- Rotary på första platsen och Compressor på andra användes i TF-provet. F24 styr då Makeup och kan överstyra vid hög förstärkning. F24 får annan innebörd om effekten byts ut.
- GRV och GGR kontrollerades separat. En tom groove stoppar spåret respektive låten. I ett nytt projekt är groove 0 ifylld.
- Telefonprov av Drive i 7c.1 återstår. Tidigare telefonåterkoppling gäller bland annat Rate i 7c och resonans i 7b.2. Katalogens övriga mätningar saknar individuell lyssningsbedömning i denna genomgång.

## Kommandon

Grupper och kortnamn från originalets fillFXNames och fxGroups. Listan omfattar alla 38 grupper i den testade konfigurationen. Samma kortnamn kan betyda olika saker för olika instrument. I Sample FX är SPL uppspelningsläge, i AY Plus är SPL pulsens låga nivå.

Väljaren använder samma synlighetsregler som originalet, inklusive instrument på tidigare steg, lager, skala och aktiva effekter på spåret. Därför visas bara en del av katalogen för en viss rad. Testet av standardinstrument med Rotary och Compressor hittade 250 olika kommandon. Motorns 302 ID-platser inkluderar även äldre och kontextberoende kommandon.

| Grupp | Kommandon |
|---|---|
| Sequencer FX | ARP ARC PVB PBN PSL PIT FIN PRD VOL VSL RET DEL OFF KIL TIC TBL TBX THO TXH GRV GGR HOP SNG PRO MOD RNN SPD SLE PAN REP RTO NTH BEG END |
| Track FX | RSN DSN SCL CRD TPN EUC |
| AY Classic FX | AYM NOI NOA ERT EAU EVB EBN ESL ENT EPT EPL EPH |
| AY Plus FX | AYM NOI NOA TNN TNP TNF TRT EAU ENN ENP ENF ERT SFT SFN SFP SFF SRT SFM PWM SPL SWT |
| AYSample FX | AYM NOI NOA TNN TNP TNF TRT SFN SFP SFF SMS |
| Braids FX | BMD BTM BCL BCF BRS |
| Sample FX | SPL SLI SPT SST STA SEN SVL SCF SRS SSP RNS LST |
| 2xSCWF FX | SDT SMX SCF SRS |
| BYOWTBL FX | SDT SMX BIA BIB SCF SRS |
| Plaits FX | PMD PHA PTM PMO PAX PCF PRS |
| Plaits-Alt FX | PMD PHA PTM PMO PAX PCF PRS |
| aChChid FX | ASL ATY ADC AAC ATM ACL ACF ARS AEM |
| Bogie FX | DMD DDC DTO DSW DNO DFM DDR DCF DRS |
| MME FX | MMD MWV MIN MAM MFL MFB MSH MCF MRS |
| OPLL FX | FBK OL1 OL2 OAR ODR ORR OSL OMU |
| VRC7 FX | FBK OL1 OL2 OAR ODR ORR OSL OMU |
| OPL2 FX | FBK OL1 OL2 OAR ODR ORR OSL OMU |
| OPL3 FX | FBK OL1 OL2 OL3 OL4 OAR ODR ORR OSL OMU |
| Genesis FX | FBK OL1 OL2 OL3 OL4 OMU LFR LAS LPS LEN |
| Arcade FX | FBK OL1 OL2 OL3 OL4 OMU LFR LAD LPD LAS LPS LEN |
| DX7 FX | FBK OL1 OL2 OL3 OL4 OL5 OL6 |
| Sega PSG FX | CMD CNR |
| GB Pulse FX | CMD CSP CSS CSD CEI CEP CED |
| GB Noise FX | CMD CND CNS CEI CEP CED |
| SID FX | SCP SCT SRN SWV SFI SMR SRG SSY SAT SDE SSU SRL SPR |
| Sintered FX | SMD SDC SMP SMA SMB SMO SMC SCF SRS |
| ADSR / Trigger FX | EAT EDC ESU ERL ESH TDC TCL |
| Modulation FX | M1A M11 M12 M13 M14 M2A M21 M22 M23 M24 M3A M31 M32 M33 M34 M4A M41 M42 M43 M44 MRT MKL |
| MIDI FX | MC1 MC2 MC3 MC4 MLG MLN |
| TF1 | F11 F12 F13 F14 F15 F16 F17 F18 |
| TF2 | F21 F22 F23 F24 F25 F26 F27 F28 |
| MonkSynth FX | MWV MIN MAM MFL MFB MSH MUV MDT MVS MDM MDR MLV EAT EDC ESU ERL |
| SoundFont FX | FPT FCF FRS FAT FHD FDC FSU FRL |
| Audio in FX | SCF SRS |
| Layer FX | L1C L1V L2C L2V L3C L3V |
| DigiSophie FX | DMD DDC DTO DSW DNO DFM DDR DCF DRS |
| Bass808 FX | BWF BSW BSL BDR GLD BCF BRS |
| CLAP FX | CP1 CP2 CP3 CP4 CP5 CP6 CP7 CP8 C09 C10 C11 C12 C13 C14 C15 C16 |

## Tables i Sequencer FX

TBL väljer instrumenttabell, TBX väljer extratabell och TIC anger tabellens hastighet i tick. THO och TXH hoppar i respektive tabell. Värden 0–15 motsvarar de visade raderna 1–16. Tabeleditorn är fortfarande originalets.

## Sample FX

SPL styr uppspelning. 0 spelar framåt, 1 bakåt, 2 loopar, 3 växlar riktning, 4 och 5 använder övertoning vid vändning eller omslag. Looplägen 2–5 kan ändra instrumentets loopläge enligt originalmotorn. SLI väljer slice, RNS väljer slumpmässig slice, SPT styr tonhöjd, SST och STA start, SEN slut, SVL volym, SCF filterfrekvens, SRS resonans, SSP hastighet och LST loopstart.

Värden visas i decimalform. För kommandon som lagrar flera parametrar i samma byte anges det kombinerade värdet. Exempelvis motsvarar 55 delvärdena 3 och 7 för ett kommando med två fyrbitarsfält.
