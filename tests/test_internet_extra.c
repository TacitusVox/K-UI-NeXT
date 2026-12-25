/* SPDX-License-Identifier: GPL-3.0-only */
#include "kui/internet_extra.h"
#include "../src/preview_avc/avc_sources.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static void test_monaco_manual(void) {
    struct kui_games_disc_identity online={.product="T-45006D50", .region="E",
        .title="MONACO GRAND PRIX RACING SIMULATION 2 ON-LINE"};
    char url[256];
    assert(kui_internet_extra_url(&online,KUI_MEDIA_MANUAL,url,sizeof(url)));
    assert(!strcmp(url,"https://dreamcastlive.net/files/manuals/monaco_online_manual.pdf"));
    assert(!kui_internet_extra_url(&online,KUI_MEDIA_MANUAL,url,strlen(KUI_MONACO_ONLINE_PDF)));
    const struct kui_games_disc_identity others[]={
        {.product="T-17701D50",.region="E",.title="Racing Simulation - Monaco Grand Prix"},
        {.product="T-17701N",.region="U",.title="Monaco Grand Prix"},
        {.product="T-17701M",.region="J",.title="Monaco Grand Prix Racing Simulation 2"}
    };
    for(unsigned i=0;i<sizeof(others)/sizeof(others[0]);i++)
        assert(!kui_internet_extra_url(&others[i],KUI_MEDIA_MANUAL,url,sizeof(url)) ||
            strcmp(url,KUI_MONACO_ONLINE_PDF));
}

static void test_revolt_manuals(void) {
    const struct kui_games_disc_identity releases[] = {
        {.product="T-8109N", .region="U", .version="V1.010", .title="RE-VOLT"},
        {.product="T-8101M", .region="J", .version="V1.003", .title="RE-VOLT"},
        {.product="T8107D  50", .region="E", .version="V1.001", .title="REVOLT"}
    };
    assert(!kui_internet_manual_is_us_fallback(NULL));
    for(unsigned i=0; i<3; ++i) {
        const struct kui_games_disc_identity *id = &releases[i];
        char url[384], expected[384];
        assert(kui_internet_manual_pages(id)==12);
        assert(!strcmp(kui_internet_manual_item(id),"Re-Volt_1999_U"));
        assert(kui_internet_manual_is_us_fallback(id)==(i!=0));
        for(unsigned page=0; page<12; ++page) {
            assert(kui_internet_manual_page_url(id,page,url,sizeof(url)));
            snprintf(expected,sizeof(expected),"https://archive.org/download/Re-Volt_1999_U/page/n%u_w512.jpg",page);
            assert(!strcmp(expected,url));
        }
        assert(!kui_internet_manual_page_url(id,12,url,sizeof(url)));
        assert(kui_internet_extra_url(id,KUI_MEDIA_MANUAL,url,sizeof(url)));
        assert(!strcmp(url,"https://archive.org/download/Re-Volt_1999_U/Re-Volt_1999_U.pdf"));
        assert(!kui_internet_extra_url(id,KUI_MEDIA_MANUAL,url,8));
        if(!i) assert(kui_internet_extra_url(id,KUI_MEDIA_PREVIEW,url,sizeof(url)));
        else {
            unsigned candidate=0, start=99;
            assert(!kui_internet_extra_url(id,KUI_MEDIA_PREVIEW,url,sizeof(url)));
            assert(kui_internet_preview_fallback_url(id,&candidate,url,sizeof(url),&start) && !start);
        }
        assert(!strcmp(url,"https://archive.org/download/SegaDreamcastVideoSnaps/Re-Volt%20%28USA%29.ogv"));
    }
}

static void test_regional_manuals(void) {
    static const struct {
        struct kui_games_disc_identity id;
        const char *item;
        unsigned pages;
        bool imported;
    } cases[] = {
        {{.product="T14305M", .region="J", .title="NASUBI NO HEYA"},
         "denpa-shonenteki-nasubi-manual-disc", 28, false},
        {{.product="MK-5114950", .region="E", .title="TOY RACER"},
         "Toy_Racer_2000_E-Fr", 16, false},
        {{.product="MK-5109505", .region="E", .title="UEFA Dream Soccer (Europe) (En,Fr,De,Es)"},
         "UEFA_Dream_Soccer_2000_E-Fr", 16, false},
        {{.product="MK-5109509", .region="E", .title="UEFA DREAM SOCCER"},
         "UEFA_Dream_Soccer_2000_E-Fr", 16, false},
        {{.product="MK-5109518", .region="E", .title="UEFA DREAM SOCCER"},
         "UEFA_Dream_Soccer_2000_E-Fr", 16, false},
        {{.product="T3002M  50", .region="E", .title="F1 WORLD GRAND PRIX II"},
         "F1_World_Grand_Prix_II_2000_E-Fr", 15, false},
        {{.product="17706D-50", .region="E", .title="F1 RACING CHAMPIONSHIP"},
         "f1racing_dcmanpt", 8, false},
        {{.product="T20105M", .region="J", .title="KANON"},
         "ilovepdf-merged-2_202106", 12, false},
        {{.product="T8120D  50", .region="E", .title="DAVE MIRRA FREESTYLE BMX"},
         "Dave_Mirra_Freestyle_BMX_2000_U", 17, true},
        {{.product="T17703D 50", .region="E", .title="SUZUKI ALSTARE EXTREME RACING"},
         "Suzuki_Alstare_Extreme_Racing_1999_U", 17, true},
        {{.product="MK-51010", .region="U", .title="RIPPIN' RIDERS"},
         "Rippin_Riders_Snowboarding_1999_U", 12, false},
        {{.product="T22901D 50", .region="E", .title="Roadsters (Europe) (En,Fr,De,Es,It,Nl)"},
         "Roadsters_2000_U", 9, true},
        {{.product="MK-5108150", .region="E", .title="SEGA EXTREME SPORTS"},
         "Xtreme_Sports_2000_U", 10, true},
        {{.product="MK-5101050", .region="E", .title="SNOW SURFERS"},
         "Rippin_Riders_Snowboarding_1999_U", 12, true},
        {{.product="T45004D 50", .region="E", .title="SPEC OPS2: OMEGA SQUAD"},
         "Spec-Ops_II_Omega_Squad_2000_U", 12, true},
        {{.product="T13010D 05", .region="E", .title="STAR WARS:DEMOLITION"},
         "Star_Wars_Demolition_2000_U_color", 12, true},
        {{.product="T13002D", .region="E", .title="VIGILANTE 8 SECOND OFFENSE"},
         "Vigilante_8_2nd_Offense_1999_U", 14, true},
        {{.product="T40214D 50", .region="E", .title="FREESTYLE SCOOTER"},
         "Razor_Freestyle_Scooter_2001_U", 12, true},
        {{.product="T23002N", .region="U", .title="STAR WARS EPISODE ONE JEDI POWER BATTLES"},
         "Star_Wars_Ede_I_Jedi_Power_Battles_2000_U_color", 9, false},
        {{.product="HDR-0052", .region="J", .title="TOY RANGER"},
         "Toy_Commander_1999_U", 12, true},
        {{.product="T-9702D-50", .region="E", .title="HYDRO THUNDER"},
         "Hydro_Thunder_1999_U_color", 14, true},
        {{.product="T40207D 50", .region="E", .title="MAGFORCE RACING"},
         "MagForce_Racing_2000_U", 13, true},
        {{.product="T15103D 50", .region="E", .title="PENPEN"},
         "Pen_Pen_Trilcelon_1999_U_color", 16, true},
        {{.product="T17702D 50", .region="E", .title="SPEED DEVILS"},
         "Speed_Devils_1999_U", 15, true},
        {{.product="T17702M", .region="J", .title="SPEED DEVILS"},
         "Speed_Devils_1999_U", 15, true},
        {{.product="MK-5102050", .region="E", .title="TOY COMMANDER"},
         "Toy_Commander_1999_U", 12, true},
    };
    char url[384];
    for (unsigned i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i) {
        const struct kui_games_disc_identity *id = &cases[i].id;
        assert(kui_internet_manual_pages(id) == cases[i].pages);
        assert(!strcmp(kui_internet_manual_item(id), cases[i].item));
        assert(kui_internet_manual_is_us_fallback(id) == cases[i].imported);
        assert(kui_internet_manual_page_url(id, cases[i].pages - 1, url, sizeof(url)));
        assert(!kui_internet_manual_page_url(id, cases[i].pages, url, sizeof(url)));
    }
    /* US print copies remain available separately from the in-menu books. */
    struct kui_games_disc_identity game = {.product="MK-51010", .region="U", .title="RIPPIN' RIDERS"};
    assert(kui_internet_extra_url(&game, KUI_MEDIA_MANUAL, url, sizeof(url)));
    assert(strstr(url, "/rippin_riders.pdf"));
    game = (struct kui_games_disc_identity){.product="T23002N", .region="U",
                                            .title="STAR WARS EPISODE ONE JEDI POWER BATTLES"};
    assert(kui_internet_extra_url(&game, KUI_MEDIA_MANUAL, url, sizeof(url)));
    assert(!strcmp(url, "https://archive.org/download/Star_Wars_Ede_I_Jedi_Power_Battles_2000_U_color/"
                        "Star_Wars_Episode_I_Jedi_Power_Battles_2000_U_color.pdf"));
    /* The Japanese trial and Toy Racer have no equivalent US book. */
    game = (struct kui_games_disc_identity){.product="6107174", .region="J",
                                            .title="Cool Boarders Burrrn! (Japan) (Taikenban)"};
    assert(!kui_internet_manual_is_us_fallback(&game));
    game = (struct kui_games_disc_identity){.product="MK-5114950", .region="E", .title="TOY RACER"};
    assert(!kui_internet_manual_is_us_fallback(&game));
    /* Spain has its own edition without the multilingual release tag. */
    game = (struct kui_games_disc_identity){.product="MK-5109506", .region="E", .title="UEFA DREAM SOCCER"};
    assert(!kui_internet_manual_pages(&game));
}

static void test_avc_sources(void) {
    static const struct {
        struct kui_games_disc_identity id;
        const char *path;
    } cases[] = {
        {{.product="T2202M", .region="J", .title="HEISEI MAJANSOU"},
         "sega-dreamcast-video-snaps/Heisei%20Mahjong%20Shou%20%28Japan%29.mp4"},
        {{.product="T18701M", .region="J", .title="TETSUMAN MENKYOKAIDEN"},
         "sega-dreamcast-video-snaps/"
         "Nihon%20Pro%20Mahjong%20Renmei%20Kounin%20-%20Tetsuman%20Menkyokaiden%20%28Japan%29.mp4"},
        {{.product="T-43401M", .region="J", .title="JAH-MONG"},
         "sega-dreamcast-video-snaps/Jahmong%20%28Japan%29.mp4"},
        {{.product="HDR-0091", .region="J", .title="PROYAKYU TEAM DE ASOBOU NET"},
         "sega-dreamcast-video-snaps/"
         "Pro%20Yakyuu%20Team%20de%20Asobou%20Net%21%20%28Japan%29.mp4"},
        {{.product="T2102M", .region="J", .title="PANZER FRONT"},
         "sega-dreamcast-video-snaps/Panzer%20Front%20%28Japan%29.mp4"},
        {{.product="T17718N", .region="U", .title="SPEED DEVILS ONLINE"},
         "sega-dreamcastsnaps/Speed%20Devils%20-%20Online%20Racing%20%28US%29.mp4"},
        {{.product="T41802M", .region="J", .title="BOKU DORAEMON"},
         "twitter-1420510855242735617/1420510855242735617.mp4"},
    };
    char url[384], expected[384];
    assert(!kui_internet_avc_index(NULL));
    for(unsigned i = 0; i < sizeof(cases)/sizeof(*cases); ++i) {
        const struct kui_games_disc_identity *id = &cases[i].id;
        unsigned candidate = 0, start = 0;
        assert(!kui_internet_extra_url(id, KUI_MEDIA_PREVIEW, url, sizeof(url)));
        assert(!kui_internet_preview_fallback_url(id, &candidate, url, sizeof(url), &start));
        int n = snprintf(expected, sizeof(expected), "https://archive.org/download/%s", cases[i].path);
        assert(n > 0 && (size_t)n < sizeof(expected));
        assert(kui_internet_avc_index(id) == i + 1);
        assert(!strcmp(kui_avc_urls[i], expected));
        struct kui_games_disc_identity other = *id;
        strcpy(other.region, "E");
        assert(!kui_internet_avc_index(&other));
    }
    /* Preserve distinct games and their existing sources. */
    struct kui_games_disc_identity other = {.product="HDR-0027", .region="J", .title="PROYAKYU TEAM DE ASOBOU"};
    assert(!kui_internet_avc_index(&other));
    other = (struct kui_games_disc_identity){.product="T17702M", .region="J", .title="SPEED DEVILS"};
    assert(!kui_internet_avc_index(&other));
    assert(kui_internet_manual_pages(&cases[5].id) == 19);

    /* The two regions share a clip, not disc identities. Don't infer
     * similar titles, trials or alternate editions from a partial name. */
    static const struct {
        struct kui_games_disc_identity id;
        unsigned source;
        const char *path;
    } expanded[] = {
        {{.product="T6807M", .region="J", .title="AERO DANCING I"}, 9,
         "sega-dreamcast-video-snaps/Aero%20Dancing%20I%20%28Japan%29.mp4"},
        {{.product="T41003M", .region="J", .title="NEPPACHI II"}, 63,
         "sega-dreamcast-video-snaps/Neppachi%20II%20%40VPACHI%20-%20CR%20Harenchi%20Gakuen%20%28Japan%29.mp4"},
        {{.product="T8113N", .region="U", .title="DUCATI WORLD - RACING CHALLENGE"}, 65,
         "sega-dreamcastsnaps/Ducati%20World%20-%20Racing%20Challenge%20%28US%29.mp4"},
        {{.product="T8121D05", .region="E", .title="DUCATI WORLD"}, 65,
         "sega-dreamcastsnaps/Ducati%20World%20-%20Racing%20Challenge%20%28US%29.mp4"},
        {{.product="HDR-0015", .region="J", .title="ATSUMARE! GURU GURU ONSEN"}, 70,
         "sega-dreamcast-snap-videos/Sega%20Dreamcast/Video/Atsumare%21%20Guru%20Guru%20Onsen"
         "%20v1.008%20%281999%29%28Sega%29%28NTSC%29%28JP%29%5B%21%5D.mp4"},
        {{.product="HDR-0121", .region="J", .title="ATSUMARE! GURU GURU ONSEN BB"}, 0, NULL},
        {{.product="6107132", .region="J", .title="MORITA NO SAIKYOU REVERSI"}, 30,
         "sega-dreamcast-video-snaps/Morita%20no%20Saikyo%20Reversi%20%28Japan%29.mp4"},
    };
    for(unsigned i = 0; i < sizeof(expanded)/sizeof(*expanded); ++i) {
        const struct kui_games_disc_identity *id = &expanded[i].id;
        assert(kui_internet_avc_index(id) == expanded[i].source);
        if(!expanded[i].source) continue;
        int n = snprintf(expected, sizeof(expected), "https://archive.org/download/%s", expanded[i].path);
        assert(n > 0 && (size_t)n < sizeof(expected));
        assert(!strcmp(expected, kui_avc_urls[expanded[i].source-1]));
    }
}

static void test_sampler_and_japanese_previews(void) {
#define CULTURE_JV "https://filedn.eu/lGIV3VPPAjx7ayc4hqhxCLu/games/Dreamcast/videos/"
    static const struct {
        struct kui_games_disc_identity id;
        unsigned source;
        const char *expected;
    } cases[] = {
        {{.product="T-45003D50", .region="E", .title="VIVA ROCK VEGAS", .version="V1.002"}, 203,
         "https://archive.org/download/sega-dreamcast-video-snaps/"
         "Flintstones%2C%20The%20-%20Viva%20Rock%20Vegas%20%28Europe%29%20%28Proto%29.mp4"},
        {{.product="T-45003D50", .region="E", .title="VIVA ROCK VEGAS", .version="V1.001"}, 0, NULL},
        {{.product="8320011 50", .region="E", .title="DREAMON 4"}, 71,
         "https://archive.org/download/shenmue-ii-movie-demo-sega-dreamcast-pal-gameplay-dreamon-collection/"
         "Sega%20Preview%20Trailer%20Movie%20Demo%20Sega%20Dreamcast%20PAL%20Gameplay%20%28Dreamon%20Collection%29.mp4"},
        {{.product="T41201M", .region="J", .title="JETCOASTER DREAM2"}, 72,
         CULTURE_JV "Jet%20Coaster%20Dream%202.mp4"},
        {{.product="T14306M", .region="J", .title="KITAHE PHOTO MEMORIES"}, 73,
         CULTURE_JV "Kita%20e.%20Photo%20Memories.mp4"},
        {{.product="T14305M", .region="J", .title="NASUBI NO HEYA"}, 74,
         CULTURE_JV "Denpa%20Shonenteki%20Kenshouseikatsu%20Soft%20Nasubi%20no%20Heya.mp4"},
        {{.product="T42201M", .region="J", .title="RAYBLADE"}, 75,
         CULTURE_JV "Seireiki%20Rayblade.mp4"},
        {{.product="T38801M", .region="J", .title="SENGOKU TURB"}, 76,
         CULTURE_JV "Sengoku%20Turb.mp4"},
        {{.product="6107140", .region="J", .title="DREAMCAST MAGAGINE GD VOL1"}, 76,
         CULTURE_JV "Sengoku%20Turb.mp4"},
        {{.product="T38805M", .region="J", .title="SENGOKUTURB FID"}, 77,
         CULTURE_JV "Sengoku%20Turb%20-%20Fanfan%20I%20Love%20me%20Dunce-doublentendre.mp4"},
        {{.product="T14303M", .region="J", .title="SUPER PRODUCERS"}, 78,
         CULTURE_JV "Super%20Producers%20-%20Mezase%20Show%20Biz%20Kai.mp4"},
        {{.product="T6809M", .region="J", .title="AERO DANCING I - JIKAI-SAKU MADE MATEMASEN"}, 80,
         CULTURE_JV "Aero%20Dancing%20i%20Jikai%20Saku%20Made%20Matemasen.mp4"},
        {{.product="T8105N", .region="U", .title="SOUTH PARK CHEF'S LUV SHACK"}, 147,
         CULTURE_JV "South%20Park%20-%20Chef%27s%20Luv%20Shack.mp4"},
        {{.product="T8105D 50", .region="E", .title="SOUTH PARK CHEF'S LUV SHACK"}, 147,
         CULTURE_JV "South%20Park%20-%20Chef%27s%20Luv%20Shack.mp4"},
        /* Explicit full-game sample. Unreviewed discs stay separate. */
        {{.product="6107103", .region="J", .title="SENGOKU TURB"}, 76,
         CULTURE_JV "Sengoku%20Turb.mp4"},
        {{.product="6107747", .region="J", .title="RAYBLADE"}, 0, NULL},
        {{.product="6107140", .region="J", .title="DREAMCAST MAGAGINE GD VOL10"}, 0, NULL},
        {{.product="8320011 50", .region="E", .title="DREAMON 14"}, 0, NULL},
    };
#undef CULTURE_JV
    char url[384];
    for(unsigned i = 0; i < sizeof(cases)/sizeof(*cases); ++i) {
        const struct kui_games_disc_identity *id = &cases[i].id;
        unsigned attempt = 0, start = 0;
        assert(!kui_internet_extra_url(id, KUI_MEDIA_PREVIEW, url, sizeof(url)));
        assert(!kui_internet_preview_fallback_url(id, &attempt, url, sizeof(url), &start));
        assert(kui_internet_avc_index(id) == cases[i].source);
        if(!cases[i].source) continue;
        assert(!strcmp(kui_avc_urls[cases[i].source-1], cases[i].expected));
    }

    /* The Japanese trial has one US gameplay alternate, no manual alias. */
    const struct kui_games_disc_identity trial = {
        .product="6107174", .region="J", .title="COOL BOARDERS BURRRN"
    };
    static const char riders[] = "https://archive.org/download/SegaDreamcastVideoSnaps/"
                                 "Rippin%27%20Riders%20%28USA%29.ogv";
    unsigned attempt = 0, start = 1;
    assert(!kui_internet_manual_pages(&trial));
    assert(!kui_internet_extra_url(&trial, KUI_MEDIA_PREVIEW, url, sizeof(url)));
    assert(!kui_internet_avc_index(&trial));
    assert(!kui_internet_preview_fallback_url(&trial, &attempt, url, sizeof(riders)-1, &start));
    attempt = 0;
    assert(kui_internet_preview_fallback_url(&trial, &attempt, url, sizeof(riders), &start));
    assert(start == 0 && !strcmp(url, riders));
    assert(!kui_internet_preview_fallback_url(&trial, &attempt, url, sizeof(url), &start));
}

int main(void) {
    test_sampler_and_japanese_previews();
    test_avc_sources();
    test_revolt_manuals();
    test_monaco_manual();
    test_regional_manuals();
    struct kui_games_disc_identity game = {.product="MK-51035", .title="CRAZY_TAXI", .region="U"};
    char url[384];
    assert(kui_internet_manual_pages(&game) == 13);
    assert(!kui_internet_manual_is_us_fallback(&game));
    assert(kui_internet_manual_page_url(&game, 0, url, sizeof(url)));
    assert(!strcmp(url,"https://archive.org/download/Crazy_Taxi_2000_U/page/n0_w512.jpg"));
    assert(kui_internet_manual_page_url(&game, 12, url, sizeof(url)));
    assert(!kui_internet_manual_page_url(&game, 13, url, sizeof(url)));
    assert(!kui_internet_manual_page_url(&game, 0, url, 8));
    assert(kui_internet_extra_url(&game, KUI_MEDIA_MANUAL, url, sizeof(url)));
    assert(strstr(url, "/dreamcast/crazy_taxi.pdf"));
    assert(kui_internet_extra_url(&game, KUI_MEDIA_PREVIEW, url, sizeof(url)));
    assert(!strcmp(url,"https://archive.org/download/SegaDreamcastVideoSnaps/Crazy%20Taxi%20%28USA%29.ogv"));
    assert(!kui_internet_extra_url(&game, KUI_MEDIA_PREVIEW, url, 12));
    strcpy(game.region,"E");
    assert(kui_internet_manual_pages(&game) != 13);
    assert(!kui_internet_extra_url(&game, KUI_MEDIA_MANUAL, url, sizeof(url)));
    /* The provider serves the cover again at n18 with a successful HTTP response. */
    game = (struct kui_games_disc_identity){.product="MK-51061", .title="QUAKE III ARENA", .region="U"};
    assert(kui_internet_manual_pages(&game) == 18);
    assert(kui_internet_manual_page_url(&game, 17, url, sizeof(url)));
    assert(strstr(url, "/Quake_III_Arena_2000_U_color/page/n17_w512.jpg"));
    assert(!kui_internet_manual_page_url(&game, 18, url, sizeof(url)));
    game = (struct kui_games_disc_identity){.product="MK-51019", .title="SEGA RALLY 2", .region="U"};
    assert(kui_internet_manual_pages(&game) == 14);
    assert(kui_internet_manual_page_url(&game, 13, url, sizeof(url)));
    assert(!kui_internet_manual_page_url(&game, 14, url, sizeof(url)));
    assert(strstr(url, "/Sega_Rally_2_Championship_1999_U/page/n13_w512.jpg"));
    assert(kui_internet_extra_url(&game, KUI_MEDIA_MANUAL, url, sizeof(url)));
    assert(strstr(url, "sega_rally_2.pdf"));
    game = (struct kui_games_disc_identity){.product="T41902N", .region="U", .title="RAILROAD TYCOON II DREAMCAST EDITION"};
    assert(kui_internet_manual_pages(&game) == 16);
    assert(kui_internet_manual_page_url(&game, 15, url, sizeof(url)));
    assert(strstr(url, "/Railroad_Tycoon_II_Gold_Edition_2000_U/page/n15_w512.jpg"));
    assert(!kui_internet_manual_page_url(&game, 16, url, sizeof(url)));
    game = (struct kui_games_disc_identity){.product="MK-51059", .region="U", .title="SHENMUE",
                                            .version="V1.004", .number=4, .total=4};
    assert(kui_internet_manual_pages(&game) == 10);
    assert(kui_internet_manual_page_url(&game, 9, url, sizeof(url)));
    assert(strstr(url, "/Shenmue_Passport_2000_U/page/n9_w512.jpg"));
    assert(!kui_internet_manual_page_url(&game, 10, url, sizeof(url)));
    game.number = 1;
    assert(!kui_internet_manual_pages(&game));
    strcpy(game.version, "V1.003");
    assert(kui_internet_manual_page_url(&game, 0, url, sizeof(url)));
    assert(strstr(url, "/Shenmue_2000_U_color/"));
    /* Separate Japanese SKUs use the same base title. Only the matched
     * limited edition can fetch the collected 70-page colour manual. */
    game = (struct kui_games_disc_identity){.product="T-3601M", .title="DEAD OR ALIVE 2", .region="J"};
    assert(kui_internet_manual_pages(&game) == 70);
    assert(kui_internet_manual_page_url(&game, 69, url, sizeof(url)));
    assert(strstr(url, "Dead_Or_Alive_2_Limited_Edition"));
    strcpy(game.product,"T-3602M");
    assert(kui_internet_manual_pages(&game)==17 && kui_internet_manual_is_us_fallback(&game));
    assert(kui_internet_manual_page_url(&game,16,url,sizeof(url)));
    assert(strstr(url, "/Dead_Or_Alive_2_2000_U_w_pages_1314/"));
    assert(!kui_internet_manual_page_url(&game,17,url,sizeof(url)));
    game = (struct kui_games_disc_identity){.product="T-14302M", .region="J"};
    assert(kui_internet_manual_pages(&game) == 28);
    assert(!kui_internet_manual_pages(NULL));
    assert(!kui_internet_extra_url(NULL, KUI_MEDIA_PREVIEW, url, sizeof(url)));
    game = (struct kui_games_disc_identity){.product="T41601N", .title="ELEMENTAL GIMMICK GEAR", .region="U"};
    assert(kui_internet_extra_url(&game, KUI_MEDIA_PREVIEW, url, sizeof(url)));
    assert(strstr(url, "/EGG%20-%20Elemental%20Gimmick%20Gear%20%28USA%29.ogv"));
    assert(kui_internet_manual_pages(&game) == 15);
    assert(kui_internet_manual_page_url(&game, 14, url, sizeof(url)));
    assert(!kui_internet_manual_page_url(&game, 15, url, sizeof(url)));
    game = (struct kui_games_disc_identity){.product="T41902N", .title="RAILROAD TYCOON II DREAMCAST EDITION", .region="U"};
    assert(kui_internet_extra_url(&game, KUI_MEDIA_PREVIEW, url, sizeof(url)));
    assert(strstr(url, "/Railroad%20Tycoon%20II%20-%20Gold%20Edition%20%28USA%29.ogv"));
    game = (struct kui_games_disc_identity){.title="ELEMENTAL GIMMICK GEAR", .region="J"};
    assert(!kui_internet_extra_url(&game, KUI_MEDIA_PREVIEW, url, sizeof(url)));
    unsigned candidate=0, start=99;
    assert(kui_internet_preview_fallback_url(&game,&candidate,url,sizeof(url),&start));
    assert(start==0);
    assert(strstr(url,"/EGG%20-%20Elemental%20Gimmick%20Gear%20%28USA%29.ogv"));
    assert(!kui_internet_preview_fallback_url(&game,&candidate,url,sizeof(url),&start));
    assert(kui_internet_manual_pages(&game)==28);
    for(const char *market="JUE"; *market; ++market) {
        game=(struct kui_games_disc_identity){.title="SEGA RALLY 2"};
        game.region[0]=*market;
        candidate=0;
        assert(kui_internet_preview_fallback_url(&game,&candidate,url,sizeof(url),&start));
        assert(!strcmp(url,"https://archive.org/download/011564/011564.ogv"));
        assert(!kui_internet_preview_fallback_url(&game,&candidate,url,sizeof(url),&start));
    }
    game=(struct kui_games_disc_identity){.product="T12509N",.title="SUPER RUNABOUT",.region="U"};
    candidate=0;
    assert(kui_internet_preview_fallback_url(&game,&candidate,url,sizeof(url),&start));
    assert(start==18 && !strcmp(url,"https://archive.org/download/016860/016860.ogv"));
    assert(!kui_internet_preview_fallback_url(&game,&candidate,url,sizeof(url),&start));
    game=(struct kui_games_disc_identity){.product="MK-51059",.title="SHENMUE",.region="U",
                                          .version="V1.004",.number=4,.total=4};
    candidate=0;
    assert(!kui_internet_preview_fallback_url(&game,&candidate,url,sizeof(url),&start));
    game=(struct kui_games_disc_identity){.product="51034",.title="DREAMCAST GENERATOR",.region="U"};
    candidate=0;
    assert(kui_internet_preview_fallback_url(&game,&candidate,url,sizeof(url),&start));
    assert(start==95 && !strcmp(url,
        "https://archive.org/download/mc_demoderby_dreamcast_generator_s4twV5tH_11142014_800/"
        "mc_demoderby_dreamcast_generator_s4twV5tH_11142014_800.ogv"));
    assert(!kui_internet_preview_fallback_url(&game,&candidate,url,sizeof(url),&start));
    game=(struct kui_games_disc_identity){.product="T20105M",.title="KANON",.region="J"};
    candidate=0;
    assert(kui_internet_preview_fallback_url(&game,&candidate,url,sizeof(url),&start));
    assert(start==3 && !strcmp(url,"https://archive.org/download/Kanon_2000_NEC_Interchannel_JP.mpg/"
                                   "Kanon_2000_NEC_Interchannel_JP.ogv"));
    assert(!kui_internet_preview_fallback_url(&game,&candidate,url,sizeof(url),&start));
    puts("Internet manual and preview release selection passed");
    return 0;
}
