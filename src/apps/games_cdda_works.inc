/* SPDX-License-Identifier: GPL-3.0-only */
/* Made by docs/evidence/cdda-default-on/table.py; do not edit. The discs whose CD music plays on a console:
 * product, version (1002 is V1.002; 0 is any) and the boot program's bytes. They are offered with CD music On
 * until the user chooses otherwise. The launch keeps all of its own checks. */
static const struct cdda_works_row {char product[11];uint16_t version;uint32_t boot_bytes;} cdda_works_rows[]={
    {"17701D",1216u,1399876u}, /* Monaco Grand Prix Racing Simulation 2 (E) */
    {"17701N",1215u,1399652u}, /* Monaco Grand Prix (U) */
    {"17706D-50",1001u,2064580u}, /* F1 Racing Championship (E) */
    {"6107102",1000u,2013696u}, /* Penpen Trial Version (J) */
    {"6107109",1001u,1342880u}, /* Puyo4 (J) */
    {"6107134",1002u,1089504u}, /* Shutokou Battle (J) */
    {"6107181",1000u,9513816u}, /* Star Gladiator 2 (J) */
    {"6107358",1000u,1536928u}, /* Gigawing (J) */
    {"6107384",1003u,3524664u}, /* Chuchutentou (J) */
    {"6107727",800u,1768480u}, /* Segagt Homologation Special Taikenban (J) */
    {"6107937",1001u,1419392u}, /* Guilty Gear X Sample (J) */
    {"HDR-0004",1001u,1354688u}, /* Godzilla Generations (J) */
    {"HDR-0013",1004u,1219236u}, /* Super Speed Racing (J) */
    {"HDR-0014",1005u,1811552u}, /* Puyopuyo4 (J) */
    {"HDR-0039",1003u,3203032u}, /* Chuchurocket (J) */
    {"HDR-0040",1012u,2346028u}, /* Cyber Troopers Virtual-On Oratorio Tangram (J) */
    {"HDR-0050",1005u,911140u}, /* Yamazaki (J) */
    {"HDR-0052",1031u,772316u}, /* Toy Ranger (J) */
    {"HDR-0054",1006u,1779840u}, /* Segagt Homologation Special (J) */
    {"HDR-0146",1003u,1992228u}, /* Sega Extreme Sports (J) */
    {"MK-51007",1000u,1219876u}, /* Cart Racing (U) */
    {"MK-51010",1001u,1395392u}, /* Rippin' Riders (U) */
    {"MK-5101050",1001u,1396352u}, /* Snow Surfers (E) */
    {"MK-5102050",1021u,748444u}, /* Toy Commander (E) */
    {"MK-51049",1007u,1532256u}, /* Chuchu Rocket (U) */
    {"MK-5104950",1014u,1587424u}, /* Chuchu Rocket (E) */
    {"MK-51050",1001u,1869120u}, /* Maken X (U) */
    {"MK-5105050",1000u,1884160u}, /* Maken X (E) */
    {"MK-51053",1003u,1763040u}, /* Segagt (U) */
    {"MK-5105350",1001u,1956804u}, /* Segagt (E) */
    {"MK-5108150",1001u,1952868u}, /* Sega Extreme Sports (E) */
    {"MK-5109505",1003u,1670980u}, /* Uefa Dream Soccer (E) */
    {"MK-5114950",1050u,972324u}, /* Toy Racer (E) */
    {"MK-57020",1022u,748444u}, /* Toy Commander (U) */
    {"T-17710D50",1004u,1723140u}, /* Pod 2 (E) */
    {"T-17713N",1002u,1758340u}, /* Pod Speedzone (U) */
    {"T-2402M",2000u,1480640u}, /* Guilty Gear X (J) */
    {"T-43401M",1001u,797120u}, /* Jah-Mong (J) */
    {"T-45003D50",1002u,1581356u}, /* Viva Rock Vegas (E) */
    {"T-45006D50",1002u,2092772u}, /* Monaco Grand Prix Racing Simulation 2 On-Line (E) */
    {"T-8101D-50",1010u,1100316u}, /* Trickstyle (E) */
    {"T-8101M",1003u,2940484u}, /* Re-Volt (J) */
    {"T-8102N",1000u,1096412u}, /* Trickstyle (U) */
    {"T-8109N",1010u,2937156u}, /* Re-Volt (U) */
    {"T-8110D-50",1002u,1514304u}, /* Vanishing Point (E) */
    {"T-8110N",1001u,1512224u}, /* Vanishing Point (U) */
    {"T-8112D-50",1001u,1184772u}, /* South Park Rally (E) */
    {"T-8116N",1001u,1182628u}, /* South Park Rally (U) */
    {"T-8120N",1001u,3886244u}, /* Dave Mirra Freestyle Bmx (U) */
    {"T-9701N",1001u,6290273u}, /* Mortal Kombat Gold (U) */
    {"T-9701N",1006u,6326337u}, /* Mortal Kombat Gold (U) */
    {"T-9702D-50",1009u,1888290u}, /* Hydro Thunder (E) */
    {"T-9702N",1002u,1922582u}, /* Hydro Thunder (U) */
    {"T-9702N",1020u,1888290u}, /* Hydro Thunder (U) */
    {"T-9703D-50",1006u,2521060u}, /* NFL Blitz 2000 (E) */
    {"T-9703N",1002u,2525092u}, /* NFL Blitz 2000 (U) */
    {"T-9703N",2000u,2510532u}, /* NFL Blitz 2000 (U) */
    {"T-9706D-50",1001u,3175076u}, /* NBA Showtime - NBA On NBC (E) */
    {"T-9706D-50",1002u,3662048u}, /* 4Wheelthunder (E) */
    {"T-9706N",1003u,3175076u}, /* NBA Showtime - NBA On NBC (U) */
    {"T-9708N",1002u,3661856u}, /* 4Wheelthunder (U) */
    {"T1204M",1002u,9514072u}, /* Star Gladiator 2 (J) */
    {"T1207N",1001u,9514104u}, /* Plasma Sword (U) */
    {"T1208M",1001u,1537280u}, /* Gigawing (J) */
    {"T1209N",1000u,1539136u}, /* Gigawing (U) */
    {"T12501D 50",1002u,751572u}, /* Mdk2 (E) */
    {"T12502N",1100u,750804u}, /* Mdk2 (U) */
    {"T12503N",1000u,11454022u}, /* Incoming (U) */
    {"T13002D",1000u,3531172u}, /* Vigilante 8 Second Offense (E) */
    {"T13002N",1000u,3530372u}, /* Vigilante 8 Second Offense (U) */
    {"T13004N",1000u,1633612u}, /* Cyber Troopers Virtual-On Oratorio Tangram (U) */
    {"T13010D 05",1000u,3812260u}, /* Star Wars:Demolition (E) */
    {"T1402N",1001u,939488u}, /* Mr.Driller (U) */
    {"T1404N",1000u,1375232u}, /* Ms. Pac-Man Maze Madness (U) */
    {"T14306M",1000u,362976u}, /* Kitahe Photo Memories (J) */
    {"T14401M",1004u,1874272u}, /* Maken X (J) */
    {"T15001M",2000u,740128u}, /* Incoming (J) */
    {"T15002M",1001u,901280u}, /* Redline Racer (J) */
    {"T15003M",1001u,4932582u}, /* Expendable (J) */
    {"T15101D-50",1000u,4936198u}, /* Millennium Soldier (E) */
    {"T15103D 50",1030u,2286684u}, /* Penpen (E) */
    {"T15104N",1000u,4936230u}, /* Expendable (U) */
    {"T15105D 50",2u,2399460u}, /* V-Rally 2 Expert Edition (E) */
    {"T15105N",1020u,2287804u}, /* Penpen Triicelon (U) */
    {"T15108D",1001u,108344u}, /* Looney Tunes Space Race (E) */
    {"T15110N",1001u,2401060u}, /* Test Drive V-Rally (U) */
    {"T15113D 50",1004u,2611836u}, /* Unreal Tournament (E) */
    {"T15116N",1000u,108344u}, /* Looney Tunes Space Race (U) */
    {"T15125N",1000u,170208u}, /* Unreal Tournament (U) */
    {"T15126N",1000u,1951812u}, /* Xtreme Sports (U) */
    {"T15128N",1002u,1028672u}, /* Coaster Works (U) */
    {"T16601M",1005u,1026720u}, /* Shin Honkaku Hanafuda (J) */
    {"T16603M",2001u,558756u}, /* Cleopatra Fortune (J) */
    {"T17001M",33u,1969424u}, /* Penpen Triicelon (J) */
    {"T17001M",2000u,2017440u}, /* Penpen Triicelon (J) */
    {"T17701M",1006u,1678946u}, /* Monaco Grand Prix Racing Simulation 2 (J) */
    {"T17702D 50",1004u,3565030u}, /* Speed Devils (E) */
    {"T17702M",1005u,3564678u}, /* Speed Devils (J) */
    {"T17702N",1004u,3564486u}, /* Speed Devils (U) */
    {"T17703D 50",1000u,1033152u}, /* Suzuki Alstare Extreme Racing (E) */
    {"T17703N",1000u,1032768u}, /* Suzuki Alstare Extreme Racing (U) */
    {"T17704D 05",1002u,1855868u}, /* Deep Fighter (E) */
    {"T17704D 09",1002u,1856700u}, /* Deep Fighter (E) */
    {"T17704D 18",1001u,1855868u}, /* Deep Fighter (E) */
    {"T17705N",1002u,1856380u}, /* Deep Fighter (U) */
    {"T17713D 50",1003u,506932u}, /* Speed Devils Online (E) */
    {"T17718N",1002u,506932u}, /* Speed Devils Online (U) */
    {"T18701M",1001u,391680u}, /* Tetsuman Menkyokaiden (J) */
    {"T18805M",1002u,1653248u}, /* Fire Prowrestling D (J) */
    {"T20801M",1005u,1045056u}, /* Tetris 4D (J) */
    {"T2106M",1001u,5502328u}, /* L.O.L. (J) */
    {"T2201M",1002u,1194948u}, /* Marionette Handler (J) */
    {"T2202M",1012u,1806532u}, /* Heisei Majansou (J) */
    {"T2204M",1004u,1650382u}, /* Marionette Handler2 (J) */
    {"T22901D 50",1010u,840576u}, /* Roadsters (E) */
    {"T22901N",1007u,815104u}, /* Roadsters Rc7 (U) */
    {"T22902D 50",1001u,841440u}, /* Kao The Kangaroo (E) */
    {"T22903D 50",1000u,1029796u}, /* Eos (E) */
    {"T22903N",1002u,840320u}, /* Kao The Kangaroo (U) */
    {"T22904D 50",1001u,2290668u}, /* Stunt Gp (E) */
    {"T23003N",1001u,3813220u}, /* Star Wars Demolition (U) */
    {"T27903M",1001u,3483108u}, /* Recode Of Lodoss War (J) */
    {"T3001D  50",1000u,1025636u}, /* Formula 1 World Grand Prix For Dreamcast (E) */
    {"T3001M",1011u,1032644u}, /* F1 World Grand Prix For Dreamcast (J) */
    {"T3001M",2002u,1039236u}, /* F1 World Grand Prix For Dreamcast (J) */
    {"T3001N",1006u,1039524u}, /* F1 World Grand Prix (U) */
    {"T3002M",1002u,1209284u}, /* F1 World Grand Prix Ii For Dreamcast (J) */
    {"T3002M  50",2008u,1210628u}, /* F1 World Grand Prix Ii (E) */
    {"T30801M",1007u,1071264u}, /* Shutokou Battle (J) */
    {"T3101M",1004u,2367844u}, /* The King Of Fighters Dream Match 1999 (J) */
    {"T3101N",1004u,2369764u}, /* The King Of Fighters Dream Match 1999 (U) */
    {"T36501M",1002u,3556324u}, /* Vigilante8 Second Battle (J) */
    {"T36804N",1001u,2510340u}, /* Walt Disney World Quest Magical Racing Tour (U) */
    {"T36809D 50",1000u,2510468u}, /* Walt Disney World Quest Magical Racing Tour (UE) */
    {"T36901M",1002u,1360672u}, /* Cool Boarders Burrrn (J) */
    {"T38702M",1003u,559616u}, /* Bakuretsumuteki Bangaioh (J) */
    {"T38802M",1000u,1725088u}, /* Seventh Cross (J) */
    {"T40201D 50",1001u,1066976u}, /* Tokyo Highway Challenge (E) */
    {"T40202N",1001u,1066880u}, /* Tokyo Xtreme Racer (U) */
    {"T40207D 50",1002u,537376u}, /* Magforce Racing (E) */
    {"T40208N",1001u,535880u}, /* Magforce Racing (U) */
    {"T40214D 50",1000u,849824u}, /* Freestyle Scooter (E) */
    {"T40217N",1001u,564160u}, /* Bangai-O (U) */
    {"T40219N",1000u,849824u}, /* Razor Freestyle Scooter (U) */
    {"T40504D 50",1000u,1476416u}, /* Wetrixplus (E) */
    {"T40509D 50",1000u,515276u}, /* Aqua Gt (E) */
    {"T40602N",1004u,3332420u}, /* Centipede (U) */
    {"T40701D-50",1002u,11448614u}, /* Incoming (E) */
    {"T40902M",1001u,1035136u}, /* Jetcoaster Dream (J) */
    {"T41201M",1003u,2162400u}, /* Jetcoaster Dream2 (J) */
    {"T41202M",1005u,1492928u}, /* Boku No Tennis Jinsei (J) */
    {"T41301N",1000u,1709892u}, /* Seventh Cross Evolution (U) */
    {"T41401D 50",1000u,677220u}, /* Soul Fighter (E) */
    {"T41401N",1000u,675204u}, /* Soul Fighter (U) */
    {"T41405N",1001u,759680u}, /* Arabian Nights - Prince Of Persia (U) */
    {"T41704N",1008u,847492u}, /* Specops Omega Squad (U) */
    {"T42401M",1002u,1113092u}, /* Lakemasterspro Dreamcast Plus (J) */
    {"T43301M",1002u,1718240u}, /* Zusar Vasar (J) */
    {"T44303N",1001u,1819524u}, /* Reelfishingwild (U) */
    {"T44903D 50",1002u,1135424u}, /* Coaster Works (E) */
    {"T45002D-05",1001u,169120u}, /* Rogue Spear (E) */
    {"T45004D 50",1002u,1004180u}, /* Spec Ops2: Omega Squad (E) */
    {"T46901M",1001u,938788u}, /* Seimataisen (J) */
    {"T7005D  50",1001u,9518936u}, /* Plasma Sword (E) */
    {"T7008D  50",1000u,1551232u}, /* Giga Wing (E) */
    {"T7011D  50",1001u,564160u}, /* Bangai-O (E) */
    {"T7020D",1001u,998816u}, /* Mr.Driller (E) */
    {"T8107D  50",1001u,2940068u}, /* Revolt (E) */
    {"T8111N",1001u,1475872u}, /* Wetrixplus (U) */
    {"T8120D  50",1001u,3843492u}, /* Dave Mirra Freestyle Bmx (E) */
    {"T9105M",1003u,1816900u}, /* Fisheyeswild (J) */
    {"T9501N",1000u,1639040u}, /* Airforce Delta (U) */
    {"T9501N-50",1003u,1864896u}, /* Deadly Skies (E) */
    {"T9502M",1002u,1641376u}, /* Airforce Delta (J) */
    {"T9701D",1006u,6327873u}, /* Mortal Kombat Gold (E) */
    {"T9712N",1001u,1955320u}, /* NFL Blitz 2001 (U) */
    /* Windows CE */
    {"T40301N 00",0u,1253376u}, /* Armada (U) */
    {"T-8117N",0u,1830912u}, /* Bust-A-Move 4 (U) */
    {"T40601N",0u,1110016u}, /* Worms Armageddon (U) */
    {"T22904N",0u,1828864u}, /* Worms World Party (U) */
    {"T42301M",0u,1830912u}, /* Puzzle Bobble 4 (J) */
    {"HDR-0061",0u,1632256u}, /* Virtua Cop 2 (J) */
    {"T41902N",0u,1116160u}, /* Railroad Tycoon II (U) */
    {"T41903N",0u,1705984u}, /* 4x4 Evolution (U) */
    {"T-8113N",0u,1288192u}, /* Ducati World (U): its first race */
    {"T1205N",0u,1206272u}, /* Resident Evil 2 (U) */
};
/* Discs whose game asks for more memory than a reader with Background loading leaves. They are offered with
 * Background loading Off, and so without CD music. */
static const struct cdda_works_row whole_memory_rows[]={
    {"T1402M",1002u,936608u}, /* Mr.Driller (J) */
};
