/* SPDX-License-Identifier: GPL-3.0-only */
#include "kui/games.h"
#include "kui/internet_cover.h"

#include <assert.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

static void check(const char *product, const char *region, const char *title, const char *box) {
    struct kui_games_disc_identity id = {0};
    snprintf(id.product, sizeof(id.product), "%s", product);
    snprintf(id.region, sizeof(id.region), "%s", region);
    snprintf(id.title, sizeof(id.title), "%s", title);
    const char *actual = kui_internet_cover_name(&id);
    if(box) assert(actual && !strcmp(actual, box));
    else assert(!actual);
}

static void test_disc_variants(void) {
    check("T23205M", "J", "SORAWOMAUTSUBASA", "Blue-Sky-Blue[s] - Sora o Mau Tsubasa (Japan)");
    check("T39803M", "J", "EVE ZERO", "Eve Zero Kanzenban - Ark of the Matter (Japan) (Disc 1)");
    struct kui_games_disc_identity other = {.product="T39803M", .title="EVE ZERO", .region="J", .number=2, .total=2};
    assert(!kui_internet_cover_name(&other));
    check("T20122M", "J", "WELCOME TO PIACARROT 3", "Pia Carrot e Youkoso!! 3 (Japan)");
    check("HDR-0136", "J", "SAKURATAISEN KINEMATRON HANAGUMI", "Sakura Taisen Kinematron Hanagumi Mail (Japan)");
    check("T23205M", "J", "SORAWOMAUTSUBASA DEMO", NULL);
    check("T20122M", "U", "WELCOME TO PIACARROT 3", NULL);
    check("6108041", "J", "CRAZY TAXI 2 DEMO", "Crazy Taxi 2 (Japan) (Taikenban)");
    check("T30006M", "J", "D2", "D2 - D no Shokutaku 2 (Japan)");
    check("T17713D", "E", "SPEED DEVILS ONLINE", "Speed Devils - Online Racing (Europe)");
    check("12502D-50", "E", "CAESARS PALACE 2000", "Caesars Palace 2000 - Millennium Gold Edition (Europe)");
    check("832004550", "E", "DREAMKEY2 B", "Dreamkey Version 2.0 (Europe)");
    check("MK-5100150", "E", "VF3TB", "Virtua Fighter 3tb (Europe)");
    check("MK-5100150", "E", "VF3TB DEMO", NULL);
    check("MK-5100150", "U", "VF3TB", NULL);
    check("T7019D  05", "E", "DINO CRISIS", "Dino Crisis (Europe)");
    check("T-8111D-50", "E", "ECW HARDCORE REVOLUTION", "ECW Hardcore Revolution (Europe)");
    check("T-8111D-58", "E", "ECW HARDCORE REVOLUTION", "ECW Hardcore Revolution (Germany)");
    check("T7005D  50", "E", "PLASMA SWORD", "Plasma Sword - Nightmare of Bilstein (Europe)");
    check("T7005D  50", "E", "STREET FIGHTER ALPHA3 SAIKYO-DOJO", "Street Fighter Alpha 3 (Europe)");
    struct kui_games_disc_identity silver = {.product="T15109D", .title="SILVER", .region="E", .version="V1.001"};
    const char *release=kui_internet_cover_name(&silver);
    assert(release && !strcmp(release,"Silver (Europe) (En,Nl)"));
    strcpy(silver.version,"V1.000");
    assert(!kui_internet_cover_name(&silver));
    silver.version[0]=0;
    assert(!kui_internet_cover_name(&silver));
}

static void test_viva_rock_vegas(void) {
    struct kui_games_disc_identity id = {
        .product="T-45003D50", .region="E", .title="VIVA ROCK VEGAS", .version="V1.002"
    };
    const char *name=kui_internet_cover_name(&id);
    assert(name && !strcmp(name,"Flintstones, The - Viva Rock Vegas (Europe) (En,Fr,De,Es,It) (Proto)"));
    char url[128];
    uint32_t bytes, crc;
    assert(!kui_internet_cover_small_url(&id,url,sizeof(url)) && !url[0]);
    assert(!kui_internet_cover_small_pin(&id,&bytes,&crc));
    assert(!kui_internet_cover_small_matches(&id,297455,0));
    assert(kui_internet_cover_url(&id,url,sizeof(url)));
    assert(!strcmp(url,"https://images.launchbox-app.com/8375773f-5b8d-42e5-9f3c-1e120424d019.png"));
    assert(!kui_internet_cover_url(&id,url,strlen(url)) && !url[0]);
    strcpy(id.region,"JUE");
    assert(!kui_internet_cover_name(&id));
    strcpy(id.region,"E");
    strcpy(id.title,"VIVA ROCK VEGAS DEMO");
    assert(!kui_internet_cover_name(&id));
    strcpy(id.title,"VIVA ROCK VEGAS");
    strcpy(id.version,"V1.001");
    assert(!kui_internet_cover_name(&id));
    id.version[0]=0;
    assert(!kui_internet_cover_name(&id));
    strcpy(id.version,"V1.002");
    id.product[0]=0;
    assert(!kui_internet_cover_name(&id));
}

int main(void) {
    test_disc_variants();
    test_viva_rock_vegas();
    check("MK-51035", "U", "CRAZY_TAXI", "Crazy Taxi (USA)");
    check("MK-51035", "E", "", "Crazy Taxi (Europe)");
    check("T-40301N", "JUE", "", "Armada (USA)");
    check("T3602M", "J", "DOA2", "Dead or Alive 2 (Japan)");
    check("T-3601M", "J", "DOA2", "Dead or Alive 2 (Japan) (Shokai Genteiban)");
    check("610-7913", "J", "Dead or Alive 2", "Dead or Alive 2 (Japan) (Taikenban)");
    check("MK-51052", "U", "", "Skies of Arcadia (USA)");
    check("51052-1", "U", "", "Skies of Arcadia (USA)");
    check("T-1204N", "U", "disc 2", "Resident Evil - Code - Veronica (USA)");
    check("MK-51184", "E", "", "Shenmue II (Europe) (En,Fr,De,Es)");
    /* PSO and its bundled Sonic Adventure 2 trial share a catalog serial. */
    check("MK-51100", "U", "PSO", "Phantasy Star Online (USA)");
    check("51100", "U", "PSO", "Phantasy Star Online (USA)");
    check("MK-51100", "U", "Sonic Adventure 2 - The Trial", "Sonic Adventure 2 - The Trial (USA, Japan) (En,Ja)");
    check("MK-51100", "U", "PHANTASY STAR ONLINE", "Phantasy Star Online (USA)");
    check("MK-51100", "U", "", NULL);
    check("MK-51100", "U", "PSO VER. 2", NULL);
    check("MK-51193", "U", "PSO VER. 2", "Phantasy Star Online Ver. 2 (USA)");
    check("MK-5110050", "E", "PSO", "Phantasy Star Online (Europe) (En,Ja,Fr,De,Es) (Rev 1)");
    check("MK-51100", "E", "PSO", "Phantasy Star Online (Europe) (En,Ja,Fr,De,Es) (Rev 1)");
    check("MK-51100", "J", "PSO", NULL);
    check("MK-51100", "JUE", "PSO", NULL);
    check("51100", "E", "PSO", NULL);
    check("51100", "JUE", "PSO", NULL);
    check("51100", "", "PSO", NULL);
    check("", "U", "PSO", NULL);
    check("UNKNOWN", "U", "PSO", NULL);
    /* Real US retail IP fields from the scan. Printed product numbers differ. */
    check("T1711N", "U", "EVOLUTION2", "Evolution 2 - Far Off Promise (USA)");
    check("T11010N", "U", "SIERRA SPORTS MAXIMUM POOL", "Maximum Pool (USA)");
    check("T12509N", "U", "SUPER RUNABOUT", "Super Runabout - San Francisco Edition (USA)");
    check("T12509N", "J", "SUPER RUNABOUT", NULL);
    check("T11010N", "JUE", "SIERRA SPORTS MAXIMUM POOL", NULL);
    check("T1711N", "U", "EVOLUTION", NULL);
    check("MK-0100", "U", "F355 CHALLENGE", "F355 Challenge - Passione Rossa (USA)");
    check("T8118D  50", "E", "F355 CHALLENGE", "F355 Challenge - Passione Rossa (Europe) (En,Fr,De,Es,It)");
    check("T17714D50", "U", "DISNEY S DONALD DUCK GOIN QUACKER", "Disney's Donald Duck - Goin' Quackers (USA)");
    check("T17714D50", "E", "DISNEY S DONALD DUCK GOIN QUACKER", NULL);
    /* CD audio corpus 961-964. The demo is a distinct disc. Do not
     * silently pick another market's retail cover on a conflicting ID. */
    check("6100003 50", "E", "RE-VOLT DEMO", NULL);
    check("T8107D  50", "E", "REVOLT", "Re-Volt (Europe) (En,Fr,De,Es,It)");
    check("T8107D  05", "E", "RE-VOLT", "Re-Volt (Europe) (En,Fr,De,Es,It)");
    check("T-8101M", "J", "RE-VOLT", "Re-Volt (Japan)");
    check("T-8109N", "U", "RE-VOLT", "Re-Volt (USA)");
    check("T8107D  50", "E", "RE-VOLT DEMO", NULL);
    check("T8107D  50", "J", "RE-VOLT", NULL);
    check("T8107D  50", "U", "RE-VOLT", NULL);
    check("T8107D  50", "JUE", "RE-VOLT", NULL);
    /* Corpus 268 has a distinct boot product and the literal MAGAGINE typo. */
    check("6107140", "J", "DREAMCAST MAGAGINE GD VOL1", "Dorimaga GD Vol. 1 (Japan)");
    check("6107140", "J", "DREAMCAST MAGAGINE GD VOL10", NULL);
    check("6107140", "J", "DREAMCAST MAGAZINE GD VOL1", NULL);
    check("6107140", "J", "", NULL);
    check("6107140", "E", "DREAMCAST MAGAGINE GD VOL1", NULL);
    check("6107140", "JUE", "DREAMCAST MAGAGINE GD VOL1", NULL);
    check("6107141", "J", "DREAMCAST MAGAGINE GD VOL1", NULL);
    check("8320011 50", "E", "DREAMON 4", "Dreamon Volume 4 (Europe) (En,Fr,De,Es)");
    check("8320011 50", "E", "DREAMON 14", NULL);
    check("8320011 50", "E", "DREAMON COLLECTION 4", NULL);
    check("8320011 50", "E", "", NULL);
    check("8320011 50", "JUE", "DREAMON 4", NULL);
    check("8320011 50", "U", "DREAMON 4", NULL);
    check("8320011 50", "", "DREAMON 4", NULL);
    check("8320043 50", "E", "DREAMON 4", NULL);
    check("", "E", "DREAMON 4", NULL);
    /* Other exact PAL boot-title pairs in docs/library-compat-world.md. */
    check("T17714D50", "E", "DISNEY S DONALD DUCK QUACK ATTACK",
          "Disney's Donald Duck - Quack Attack (Europe) (En,Fr,De,Es,It)");
    check("T17714D50", "U", "DISNEY S DONALD DUCK QUACK ATTACK", NULL);
    check("T9504D", "E", "ESPN INTERNATIONAL TRACK AND FIELD",
          "ESPN International Track _ Field (Europe) (En,Fr,De)");
    check("T36812D 50", "E", "POWER STONE 2 PAL", "Power Stone 2 (Europe)");
    check("T36812D 50", "E", "POWER STONE", NULL);
    check("T7002D 50", "E", "MARVEL VS.CAPCOM", "Marvel vs. Capcom - Clash of Super Heroes (Europe)");
    check("T7002D 50", "E", "MARVEL VS CAPCOM 2", NULL);
    check("T8102D  50", "E", "QUARTERBACK CLUB 2000", "NFL Quarterback Club 2000 (Europe)");
    check("T40505D 50", "E", "RAILROAD TYCOON II DREAMCAST EDITION",
          "Railroad Tycoon II (Europe) (En,Fr,De)");
    check("9D-0800-50", "E", "RUSH 2049", "San Francisco Rush 2049 (Europe) (En,Fr,De,Es,It,Nl)");
    check("T17715D", "E", "GRANDIA2", "Grandia II (Europe)");
    check("T17715D", "JUE", "GRANDIA2", NULL);
    check("T17715D", "E", "GRANDIA2 DEMO", NULL);
    check("T23001D 50", "E", "STAR WARS: EPISODE 1 RACER", "Star Wars - Episode I - Racer (Europe)");
    check("T23002D", "E", "STAR WARS EPISODE ONE JEDI POWER BATTLES",
          "Star Wars - Episode I - Jedi Power Battles (Europe)");
    check("T3002M  50", "E", "F1 WORLD GRAND PRIX II", "F1 World Grand Prix II for Dreamcast (Europe) (En,Fr,De,Es,It)");
    check("17701D", "E", "MONACO GRAND PRIX RACING SIMULATION 2",
          "Racing Simulation - Monaco Grand Prix (Europe) (En,Fr,De,Es,It)");
    check("T13002D", "E", "VIGILANTE 8 SECOND OFFENSE", "Vigilante 8 - 2nd Offense (Europe)");
    check("T17704D 05", "E", "DEEP FIGHTER", "Deep Fighter (Europe) (En,It) (Disc 1)");
    check("T17704D 09", "E", "DEEP FIGHTER", "Deep Fighter (France) (Disc 1)");
    check("T17704D 18", "E", "DEEP FIGHTER", "Deep Fighter (Germany) (Disc 1)");
    check("T8104D  58", "E", "SHADOWMAN", "Shadow Man (Europe) (En,Fr,Es,It)");
    check("36802D 80", "E", "FIGHTING FORCE 2", "Fighting Force 2 (Europe) (En,Fr)");
    check("36802D 18", "UE", "FIGHTING FORCE 2", "Fighting Force 2 (Germany)");
    check("T40502D 93", "E", "GRAND THEFT AUTO 2", "Grand Theft Auto 2 (Europe) (En,Fr,De,Es,It)");
    check("T36805D 61", "E", "THE NOMAD SOUL", "Nomad Soul, The (Europe) (En,Fr,De,Es,It)");
    check("T44406M", "J", "CARDOFDESTINY", "Card of Destiny - Hikari to Yami no Tougousha (Japan)");
    check("T19706M", "J", "YUME NO TSUBASA", "Yume no Tsubasa - Fate of Heart (Japan)");
    check("T19706M", "J", "MEMORIES OFF 2ND", NULL);
    check("T19705M", "J", "MEMORIES OFF 2ND -PROMOTION DISC-", "Memories Off 2nd - Promotion Disc (Japan)");
    check("T37905M", "J", "FRAGRANCE TAIL", "Fragrance Tale (Japan)");
    check("T37905M", "J", "FRAGRANCE TALE", "Fragrance Tale (Japan)");
    check("T37905M", "J", "FRAGRANCE TAIL DEMO", NULL);
    check("T37905M", "JUE", "FRAGRANCE TAIL", NULL);
    check("T30001M", "J", "REALSOUND", "Real Sound - Kaze no Regret (Japan) (Disc 2)");
    check("T30001M", "J", "REALSOUND(D2-SHOCK!-)", "D2 Shock (Japan)");
    check("T30001M", "J", "REALSOUND(D2)", NULL);
    check("T30001M", "J", "", NULL);
    check("T30001M", "JUE", "REALSOUND", NULL);
    check("HDR-0082", "J", "SAKURA WARS 2", "Sakura Taisen 2 - Kimi, Shinitamou Koto Nakare (Japan) (Disc 1)");
    check("HDR-0082", "J", "SAKURA WARS2 / SAKURA WARS3 PREVIEWDISC", NULL);
    check("HDR-0129", "J", "PSO", "Phantasy Star Online (Japan) (En,Ja,Fr,De,Es)");
    check("HDR-0129", "J", "", NULL);
    check("HDR-0002", "J", "VF3tb", "Virtua Fighter 3tb (Japan)");
    check("HDR-0002", "J", "PROJECT BERKLEY", "Project Berkley (Japan)");
    /* Actual catalogue spellings and shared products on retail IP records. */
    check("MK-51025", "U", "NHL 2K", "NHL 2K (USA)");
    check("MK-5102550", "E", "NHL 2K", "NHL 2K (Europe)");
    check("MK-51062", "U", "NFL2K1", "NFL 2K1 (USA)");
    check("MK-51010", "U", "RIPPIN' RIDERS", "Rippin' Riders (USA)");
    check("T36813D 05", "E", "102 DALMATIANS", "102 Dalmatians - Puppies to the Rescue (UK)");
    check("T36813D 50", "E", "102 DALMATIANS", "Disney's 102 Dalmatians - Puppies to the Rescue (Europe) (Fr,De,Es,It)");
    check("T36814D 05", "E", "CHICKEN RUN", "Chicken Run (UK)");
    check("T36814D 87", "E", "CHICKEN RUN", "Chicken Run (Europe) (Fr,De,Es,It)");
    check("T9704D  05", "E", "READY 2 RUMBLE BOXING", "Ready 2 Rumble Boxing (UK)");
    check("HDR-0184", "J", "SAKURA TAISEN ONLINE TEITO NO NAGAI HIBI", "Sakura Taisen Online - Teito no Nagai Hibi (Japan)");
    check("HDR-0184", "J", "SAKURA WARS 4 PREVIEW DISC", "Sakura Taisen 4 - Koi Seyo Otome - Preview Disc (Japan)");
    check("HDR-0184", "J", "SAKURA WARS 4", NULL);
    check("HDR-0191", "J", "SAKURA WARS 4", "Sakura Taisen 4 - Koi Seyo Otome (Japan)");
    check("HDR-0191", "J", "SAKURA WARS 4 PREVIEW DISC", NULL);
    check("HDR-0191", "J", "", NULL);
    check("HDR-0191", "J", "SAKURA WARS 3 DRAMA DOWNLOAD DISC",
          "Sakura Taisen 3 - Paris wa Moeteiru ka - Drama Download Disc (Japan)");
    /* The boot title selects a named disc, including the alternate Seaman
     * product. Crossed titles, unknown discs and other regions stay unmatched. */
    check("T39403M", "J", "CHRISTMAS SEAMAN MESSAGEKIT",
          "Christmas Seaman - Omoi o Tsutaeru Mou Hitotsu no Houhou (Japan) (Message Disc)");
    check("T-39404M", "J", "CHRISTMAS SEAMAN PRESENTDISK",
          "Christmas Seaman - Omoi o Tsutaeru Mou Hitotsu no Houhou (Japan) (Present Disc)");
    check("T39403M", "J", "CHRISTMAS SEAMAN PRESENTDISK", NULL);
    check("T39404M", "J", "CHRISTMAS SEAMAN MESSAGEKIT", NULL);
    check("T39404M", "U", "CHRISTMAS SEAMAN PRESENTDISK", NULL);
    check("T39403M", "", "CHRISTMAS SEAMAN MESSAGEKIT", NULL);
    check("T44701M", "J", "ATELIER MARIE AND ELIE",
          "Marie _ Elie no Atelier - Salburg no Renkinjutsushi 1 _ 2 (Japan) (Game Disc)");
    check("T44701M", "J", "ATELIER MARIE AND ELIE OMAKE",
          "Marie _ Elie no Atelier - Salburg no Renkinjutsushi 1 _ 2 (Japan) (Omake Disc)");
    check("T44701M", "JU", "ATELIER MARIE AND ELIE", NULL);
    check("T44701M", "J", "ATELIER MARIE AND ELIE BONUS", NULL);
    check("T44701M", "J", "", NULL);
    check("T40901M", "J", "GOLF_SHIYOUYO", "Golf Shiyou yo (Japan) (Rev A)");
    check("T38703M", "J", "EVOLUTION2", "Shinki Sekai Evolution 2 - Tooi Yakusoku (Japan)");
    struct kui_games_disc_identity pair = {
        .product="T13305M", .title="KIDOUSENSHI GUNDAM GIHREN NO YABO ZEON NO KEIFU", .region="J", .total=2
    };
    assert(!kui_internet_cover_name(&pair));
    pair.number=1;
    assert(strstr(kui_internet_cover_name(&pair), "(Earth Federation Disc)"));
    pair.number=2;
    assert(strstr(kui_internet_cover_name(&pair), "(Zeon Disc)"));
    strcpy(pair.product, "T13306M");
    assert(!kui_internet_cover_name(&pair));
    strcpy(pair.title, "MOBILE SUIT GUNDAM THE EARTH FEDERATION VS. THE PRINCIPALITY OF ZEON AND DX");
    assert(strstr(kui_internet_cover_name(&pair), "(Disc 2)"));
    strcpy(pair.product, "T20109M");
    strcpy(pair.title, "WELCOME TO PIACARROT2.5");
    assert(strstr(kui_internet_cover_name(&pair), "(Disc 2)"));
    pair.total=3;
    assert(!kui_internet_cover_name(&pair));
    struct kui_games_disc_identity shenmue = {
        .title="SHENMUE", .product="MK-51059", .version="V1.003", .region="U", .total=4
    };
    for(shenmue.number=1; shenmue.number<=3; ++shenmue.number)
        assert(!strcmp(kui_internet_cover_name(&shenmue), "Shenmue (USA)"));
    assert(!kui_internet_cover_name(&shenmue)); /* Disc four with the game version. */
    strcpy(shenmue.version,"V1.004");
    assert(!strcmp(kui_internet_cover_name(&shenmue), "Shenmue (USA) (Shenmue Passport)"));
    shenmue.number=1;
    assert(!kui_internet_cover_name(&shenmue)); /* Game disc with the Passport version. */
    shenmue.number=shenmue.total=0;
    assert(!kui_internet_cover_name(&shenmue)); /* A filename or an unnumbered rip is insufficient. */
    shenmue = (struct kui_games_disc_identity){
        .title="SHENMUE", .product="MK-5105950", .version="V1.001", .region="E", .total=4, .number=3
    };
    assert(!strcmp(kui_internet_cover_name(&shenmue), "Shenmue (Europe) (En,Fr,De,Es)"));
    shenmue.number=4;
    assert(!kui_internet_cover_name(&shenmue));
    strcpy(shenmue.version, "V1.000");
    assert(!strcmp(kui_internet_cover_name(&shenmue), "Shenmue (Europe) (En,Fr,De,Es) (Shenmue Passport)"));
    shenmue = (struct kui_games_disc_identity){
        .title="US SHENMUE", .product="HDR-0156", .version="V1.001", .region="J", .total=4, .number=2
    };
    assert(!strcmp(kui_internet_cover_name(&shenmue), "US Shenmue (Japan) (En,Ja) (Disc 1)"));
    shenmue.number=4;
    assert(!strcmp(kui_internet_cover_name(&shenmue), "US Shenmue (Japan) (En,Ja) (Shenmue Passport)"));
    shenmue = (struct kui_games_disc_identity){
        .title="SHENMUE", .product="HDR-0016", .version="V1.007", .region="J", .total=4, .number=1
    };
    assert(!strcmp(kui_internet_cover_name(&shenmue), "Shenmue - Ichishou Yokosuka (Japan)"));
    shenmue.number=4;
    assert(!kui_internet_cover_name(&shenmue));
    strcpy(shenmue.version, "V1.010");
    assert(!strcmp(kui_internet_cover_name(&shenmue), "Shenmue - Ichishou Yokosuka (Japan) (Shenmue Passport) (Rev C)"));
    strcpy(shenmue.version, "V1.014");
    assert(!strcmp(kui_internet_cover_name(&shenmue), "Shenmue - Ichishou Yokosuka (Japan) (Shenmue Passport) (Rev C)"));
    shenmue.number=1;
    assert(!kui_internet_cover_name(&shenmue));
    check("MK-51020", "U", "TOY COMMANDER", "Toy Commander (USA) (En,Fr,De,Es)");
    check("", "U", "THE HOUSE OF THE DEAD 2", "House of the Dead 2, The (USA)");
    check("", "U", "house of the dead 2, the", "House of the Dead 2, The (USA)");
    check("", "U", "ELEMENTAL_GIMMICK_GEAR", "Elemental Gimmick Gear (USA)");
    check("", "J", "Crazy Taxi", "Crazy Taxi (Japan)");
    check("", "", "Crazy Taxi", NULL);
    check("", "JUE", "Crazy Taxi", NULL);
    check("", "E", "Record of Lodoss War", NULL);
    check("", "J", "Crazy Taxi 2 Demo", NULL);
    check("T-40301N", "J", "", NULL);
    check("", "", "", NULL);
    check("", "U", "No such Dreamcast title", NULL);
    struct kui_games_disc_identity id = {.product="T-36805N",.region="U"};
    char url[768];
    assert(kui_internet_cover_url(&id, url, sizeof(url)));
    assert(strstr(url, "https://raw.githubusercontent.com/") == url);
    assert(strstr(url, "/Named_Boxarts/Sword%20of%20the%20Berserk%20-%20Guts%27%20Rage%20%28USA%29.png"));
    size_t length = strlen(url);
    assert(kui_internet_cover_url(&id, url, length+1));
    assert(!kui_internet_cover_url(&id, url, length) && !url[0]);
    assert(!kui_internet_cover_url(&id, url, 1) && !url[0]);
    assert(!kui_internet_cover_url(NULL, url, sizeof(url)) && !url[0]);
    assert(!kui_internet_cover_url(&id, NULL, 0));
    id = (struct kui_games_disc_identity){.product="6107140", .region="J", .title="DREAMCAST MAGAGINE GD VOL1"};
    assert(kui_internet_cover_url(&id, url, sizeof(url)));
    assert(strstr(url, "/Named_Boxarts/Dorimaga%20GD%20Vol.%201%20%28Japan%29.png"));
    id = (struct kui_games_disc_identity){.product="MK-51035", .region="U"};
    assert(kui_internet_cover_small_url(&id, url, sizeof(url)));
    assert(!strcmp(url, "https://archive.org/download/CrazyTaxi-CompleteScans/"
                        "Crazy%20Taxi%20-%20Cover%20Front_thumb.jpg"));
    length = strlen(url);
    assert(kui_internet_cover_small_url(&id, url, length+1));
    assert(!kui_internet_cover_small_url(&id, url, length) && !url[0]);
    assert(kui_internet_cover_small_matches(&id, 23900, 0));
    assert(!kui_internet_cover_small_matches(&id, 0, 0));
    assert(!kui_internet_cover_small_matches(&id, 131073, 0));
    snprintf(id.region, sizeof(id.region), "E");
    assert(!kui_internet_cover_small_url(&id, url, sizeof(url)) && !url[0]);
    assert(kui_internet_cover_url(&id, url, sizeof(url)) && strstr(url, "%28Europe%29"));
    id = (struct kui_games_disc_identity){.title="THE HOUSE OF THE DEAD 2", .region="U"};
    assert(kui_internet_cover_small_url(&id, url, sizeof(url)) && strstr(url, "/__ia_thumb.jpg"));
    uint32_t bytes,crc;
    assert(kui_internet_cover_small_pin(&id,&bytes,&crc) && bytes==21946 && crc==UINT32_C(0x98908bea));
    assert(kui_internet_cover_small_matches(&id, 21946, UINT32_C(0x98908bea)));
    assert(!kui_internet_cover_small_matches(&id, 21946, UINT32_C(0x98908beb)));
    assert(!kui_internet_cover_small_matches(&id, 21945, UINT32_C(0x98908bea)));
    assert(!kui_internet_cover_small_url(NULL, url, sizeof(url)) && !url[0]);
    assert(!kui_internet_cover_small_url(&id, NULL, 0));
    id = (struct kui_games_disc_identity){.product="T15002M", .region="J", .title="REDLINE RACER"};
    assert(kui_internet_still_url(&id,url,sizeof(url)));
    assert(strstr(url,"/Named_Snaps/Redline%20Racer%20%28Japan%29.png"));
    assert(!kui_internet_still_url(&id,url,strlen(url)) && !url[0]);
    assert(kui_internet_cover_url(&id,url,sizeof(url)) && strstr(url,"/Named_Boxarts/"));
    id = (struct kui_games_disc_identity){.product="T17703N", .region="U", .title="SUZUKI ALSTARE EXTREME RACING"};
    assert(!kui_internet_still_url(&id,url,sizeof(url)) && !url[0]);
    id = (struct kui_games_disc_identity){.product="8320011 50", .region="E", .title="DREAMON 4"};
    /* This 390 x 300 JPEG uses the normal cover decoder. */
    assert(!kui_internet_cover_small_url(&id,url,sizeof(url)) && !url[0]);
    assert(!kui_internet_cover_small_pin(&id,&bytes,&crc));
    assert(kui_internet_cover_url(&id,url,sizeof(url)));
    assert(!strcmp(url,"https://cdn.thegamesdb.net/images/thumb/boxart/front/136290-1.jpg"));
    assert(!kui_internet_cover_url(&id,url,strlen(url)) && !url[0]);
    memset(id.product, 'X', sizeof(id.product));
    assert(!kui_internet_cover_name(&id));
    puts("Direct covers: regional matching, smaller source selection, fallback and tile identity passed.");
}
