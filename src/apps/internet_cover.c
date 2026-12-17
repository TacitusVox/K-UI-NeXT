/* SPDX-License-Identifier: GPL-3.0-only */
#include "kui/internet_cover.h"
#include "kui/games.h"

#include <stdint.h>
#include <string.h>

struct cover_release {
    const char *name;
    uint8_t markets, title_length, retail;
};
/* IP.BIN reserves ten bytes for the product. Storing the bytes inline
 * eliminates a pointer and a separate aligned string on the SH-4.
 * A full-width product has no terminator. Always use a bounded compare. */
struct cover_serial {
#if defined(__GNUC__) && __GNUC__ >= 8
    char key[10] __attribute__((nonstring));
#else
    char key[10];
#endif
    uint16_t release;
};
#include "internet_cover_catalog.inc"

struct small_cover {
    uint16_t release;
    const char *item, *stem; /* NULL uses the jewel-case collection or the release name. */
};
struct cover_tile {
    uint16_t release, bytes;
    uint32_t crc;
};
#include "internet_cover_small.inc"

#define COUNT(a) (sizeof(a) / sizeof((a)[0]))

static char ascii_key(char c) {
    if(c >= 'A' && c <= 'Z') return (char)(c + ('a' - 'A'));
    if((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9')) return c;
    return 0;
}

static bool normalize(const char *s, size_t n, char *dest, size_t cap) {
    size_t used = 0;
    for(size_t i = 0; i < n; ++i) {
        if((unsigned char)s[i] >= 128) return false;
        char c = ascii_key(s[i]);
        if(c) {
            if(used + 1 >= cap) return false;
            dest[used++] = c;
        }
    }
    dest[used] = 0;
    return used != 0;
}

static bool title_matches(const struct cover_release *item, const char *key) {
    if(!key[0]) return false;
    const char *s = item->name;
    size_t n = item->title_length;
    char title[sizeof(((struct kui_games_disc_identity *)0)->title)];
    if(normalize(s, n, title, sizeof(title)) && !strcmp(key, title)) return true;
    /* Catalogs file leading articles as ", The", ", An" or ", A". */
    static const char *const endings[] = {", The", ", An", ", A"};
    for(size_t i = 0; i < COUNT(endings); ++i) {
        size_t end = strlen(endings[i]);
        if(end >= n || memcmp(s + n - end, endings[i], end)) continue;
        size_t article = end - 2;
        for(size_t j = 0; j < article; ++j) title[j] = ascii_key(endings[i][2+j]);
        return normalize(s, n - end, title + article, sizeof(title) - article)
               && !strcmp(key, title);
    }
    return false;
}

static unsigned market_mask(const char *region) {
    unsigned mask = 0;
    for(; *region; ++region) {
        switch(ascii_key(*region)) {
        case 'j': mask |= 1; break;
        case 'u': mask |= 2; break;
        case 'e': mask |= 4; break;
        default: break;
        }
    }
    return mask;
}

static int serial_compare(size_t i, const char *key) {
    return strncmp(cover_serials[i].key, key, sizeof(cover_serials[i].key));
}

static size_t first_serial(const char *key) {
    if(strlen(key) > sizeof(cover_serials[0].key)) return COUNT(cover_serials);
    size_t lo = 0, hi = COUNT(cover_serials);
    while(lo < hi) {
        size_t mid = lo + (hi - lo) / 2;
        if(serial_compare(mid, key) < 0) lo = mid + 1;
        else hi = mid;
    }
    return lo;
}

/* Printed product numbers and boot fields can disagree. Require the measured
 * title and market from the disc too (docs/library-compat-*.md and the
 * CD audio corpus). Neither a filename nor a partial serial is evidence. */
struct boot_product {
    const char *product, *title, *catalog_product;
    unsigned market;
};
static const struct boot_product boot_products[] = {
    {"t23205m",   "sorawomautsubasa",                   "t23204m",    1},
    {"t39803m",   "evezero",                            "t39802m",    1},
    {"t20122m",   "welcometopiacarrot3",                "t20110m",    1},
    {"12502d50",  "caesarspalace2000",                  "t12502d61",  4},
    {"832004550", "dreamkey2b",                         "832004546",  4},
    {"mk5100150", "vf3tb",                              "mk5100153",  4},
    {"6108041",   "crazytaxi2demo",                     "67302830",   1},
    {"t30006m",   "d2",                                 "t30004m",    1},
    {"t17713d",   "speeddevilsonline",                  "t17713d50",  4},
    {"t1711n",    "evolution2",                         "t17711n",    2},
    {"t11010n",   "sierrasportsmaximumpool",            "t11002n",    2},
    {"t12509n",   "superrunabout",                      "t12511n",    2},
    {"mk0100",    "f355challenge",                      "t8119n",     2},
    {"t17714d50", "disneysdonaldduckgoinquacker",        "t17719n",    2},
    {"t8118d50",  "f355challenge",                      "t8118d05",   4},
    /* Re-Volt's PAL boot code ends in 50, the box in 05. Pin that
     * release instead of trusting a title shared by all three markets. */
    {"t8107d50",  "revolt",                             "t8107d05",   4},
    {"t17714d50", "disneysdonaldduckquackattack",        "t17714d05",  4},
    {"t9504d",    "espninternationaltrackandfield",      "t9504d76",   4},
    {"t36812d50", "powerstone2pal",                     "t36812d61",  4},
    {"t7002d50",  "marvelvscapcom",                     "t7002d51",   4},
    {"t8102d50",  "quarterbackclub2000",                "t8102d05",   4},
    {"t40505d50", "railroadtycooniidreamcastedition",    "t40505d05",  4},
    {"9d080050",  "rush2049",                           "t9709d50",   4},
    {"t17715d",   "grandia2",                           "t17715d50",  4},
    {"t23001d50", "starwarsepisode1racer",              "t13006d50",  4},
    {"t23002d",   "starwarsepisodeonejedipowerbattles", "t13007d05",  4},
    {"t3002m50",  "f1worldgrandprixii",                 "t3002d50",   4},
    {"17701d",    "monacograndprixracingsimulation2",   "t17701d50",  4},
    {"t13002d",   "vigilante8secondoffense",            "t13002d50",  4},
    {"t17704d05", "deepfighter",                        "t17704d61a", 4},
    {"t17704d09", "deepfighter",                        "t17704d09a", 4},
    {"t17704d18", "deepfighter",                        "t17704d18a", 4},
    {"t8104d58",  "shadowman",                          "t8104d05",   4},
    {"36802d80",  "fightingforce2",                     "t36802d05",  4},
    {"36802d18",  "fightingforce2",                     "t36802d18",  6}, /* UE disc */
    {"t40502d93", "grandtheftauto2",                    "t40502d61",  4},
    {"t36805d61", "thenomadsoul",                       "t36805d60",  4},
    /* Dorimaga GD Vol. 1 boots as "DREAMCAST MAGAGINE GD VOL1". */
    {"6107140",   "dreamcastmagaginegdvol1",            "6107164",    1},
    {"t44406m",   "cardofdestiny",                      "t44405m",    1},
    /* The Windows CE disc says TAIL. Keep the printed spelling too. */
    {"t37905m",   "fragrancetail",                      "t37904m",    1},
    {"t37905m",   "fragrancetale",                      "t37904m",    1},
    {"t19706m",   "yumenotsubasa",                      "t19705m",    1}
};

/* The same printed serial can identify a game and a bonus disc. Match the
 * exact title inside that serial's candidate set, including the local name. */
static const struct {
    const char *product, *title, *catalog_title;
} japanese_titles[] = {
    {"hdr0136", "sakurataisenkinematronhanagumi", "sakurataisenkinematronhanagumimail"},
    {"hdr0002", "vf3tb", "virtuafighter3tb"},
    {"hdr0129", "pso", "phantasystaronline"},
    {"t19705m", "yumenotsubasa", "yumenotsubasafateofheart"},
    {"t30001m", "realsound", "realsoundkazenoregret"},
    {"t30001m", "realsoundd2shock", "d2shock"},
    {"hdr0191", "sakurawars4", "sakurataisen4koiseyootome"},
    {"hdr0191", "sakurawars3dramadownloaddisc", "sakurataisen3pariswamoeteirukadramadownloaddisc"},
    {"hdr0184", "sakurawars4previewdisc", "sakurataisen4koiseyootomepreviewdisc"}
};

/* The two Seaman discs share a catalogue product, while the Atelier
 * discs share a boot product. The boot titles in library-compat-world.md
 * identify the individual discs even without a reliable disc number. */
static const struct {
    const char *product, *title, *catalog_product, *disc;
} japanese_named_discs[] = {
    {"t39403m", "christmasseamanmessagekit", "t39403m", "(Message Disc)"},
    {"t39404m", "christmasseamanpresentdisk", "t39403m", "(Present Disc)"},
    {"t44701m", "ateliermarieandelie", "t44701m", "(Game Disc)"},
    {"t44701m", "ateliermarieandelieomake", "t44701m", "(Omake Disc)"}
};

/* The covers differ between Discs 1 and 2 of these specific Japanese
 * releases, even though the boot title and product are the same. */
static const struct {
    const char *product, *title;
} japanese_pairs[] = {
    {"t13305m", "kidousenshigundamgihrennoyabozeonnokeifu"},
    {"t13306m", "mobilesuitgundamtheearthfederationvstheprincipalityofzeonanddx"},
    {"t20109m", "welcometopiacarrot25"}
};

/* The game and Passport share both title and product. Disc number alone
 * does not identify these sets reliably on unnumbered or repacked images. */
static const struct {
    const char *product, *title, *game, *passport;
    unsigned market;
} shenmue_sets[] = {
    {"mk51059",   "shenmue",   "V1.003", "V1.004", 2},
    {"mk5105950", "shenmue",   "V1.001", "V1.000", 4},
    {"hdr0016",   "shenmue",   "V1.007", "V1.010", 1},
    {"hdr0016",   "shenmue",   "V1.007", "V1.014", 1},
    {"hdr0156",   "usshenmue", "V1.001", "V1.001", 1}
};

/* Supplemental PAL sources have no Libretro box. Keep them outside
 * the generated table and its title-only fallback. */
static const struct cover_release dreamon4 = {"Dreamon Volume 4 (Europe) (En,Fr,De,Es)", 4, 16, 0};
static const struct cover_release viva = {
    "Flintstones, The - Viva Rock Vegas (Europe) (En,Fr,De,Es,It) (Proto)", 4, 34, 0
};

static const struct cover_release *find_release(const struct kui_games_disc_identity *id) {
    if(!id || !memchr(id->product, 0, sizeof(id->product)) ||
       !memchr(id->title, 0, sizeof(id->title)) ||
       !memchr(id->region, 0, sizeof(id->region))) return NULL;

    unsigned markets = market_mask(id->region);
    char key[sizeof(id->title)], serial[sizeof(id->product)];
    if(!normalize(id->title, strlen(id->title), key, sizeof(key))) key[0] = 0;
    if(normalize(id->product, strlen(id->product), serial, sizeof(serial))) {
        if(!strcmp(serial, "832001150"))
            return markets == dreamon4.markets && !strcmp(key, "dreamon4") ? &dreamon4 : NULL;
        /* Corpus 457, September 2001 white label. The Dreamcast title
         * screen for this revision reads "PRESS START BUTTON". */
        if(!strcmp(serial, "t45003d50"))
            return markets == viva.markets && !strcmp(key, "vivarockvegas") &&
                !memcmp(id->version, "V1.002", sizeof(id->version)) ? &viva : NULL;
        /* Sakura Wars 3's bundled preview shares the retail Sakura Wars 2
         * serial. There is no matching release for this bonus disc. */
        if(!strcmp(serial, "hdr0082") && !strcmp(key, "sakurawars2sakurawars3previewdisc"))
            return NULL;
        /* The US retail IP title is "PSO". Its serial is also listed for
         * the Sonic Adventure 2 trial. The bare serial is a US alias. */
        bool bare_pso_serial = !strcmp(serial, "51100");
        bool pso = !strcmp(key, "pso") && (bare_pso_serial || !strcmp(serial, "mk51100"));
        if(pso && bare_pso_serial && markets != 2u) return NULL;
        const char *serial_title = pso ? "phantasystaronline" : key;
        const char *catalog_product = serial;
        for(size_t i = 0; i < COUNT(boot_products); ++i) {
            const struct boot_product *alias = &boot_products[i];
            if(strcmp(alias->product, serial)) continue;
            /* T17714D50 has separate US and European boot titles. Check
             * the complete tuple before rejecting a reused product. */
            catalog_product = NULL;
            if(markets != alias->market || strcmp(alias->title, key)) continue;
            catalog_product = alias->catalog_product;
            break;
        }
        /* The only indexed Eve Zero cover is the first disc. */
        if(id->number>1 && !strcmp(serial,"t39803m")) return NULL;
        const char *disc = NULL;
        /* These PAL headers share a product or a title with another
         * release. Override only a confirmed tuple. In particular,
         * T7005D 50 is also the printed code for Street Fighter Alpha 3.
         * The three V1.000 editions of Silver stay ambiguous. */
        if(markets == 4u) {
            if(!strcmp(serial,"t7005d50") && !strcmp(key,"plasmasword"))
                catalog_product = "t7003d50";
            if(!strcmp(serial,"t7019d05") && !strcmp(key,"dinocrisis"))
                catalog_product = "t7019d";
            if(!strcmp(serial,"t15109d") && !strcmp(key,"silver") &&
               !memcmp(id->version,"V1.001",sizeof(id->version)))
                catalog_product = "t15109d91";
            if(!strcmp(key,"ecwhardcorerevolution")) {
                if(!strcmp(serial,"t8111d50")) catalog_product = "t8116d59";
                if(!strcmp(serial,"t8111d58")) {
                    catalog_product = "t8116d05";
                    disc = "(Germany)";
                }
            }
        }
        for(size_t i = 0; i < COUNT(japanese_named_discs); ++i) {
            if(strcmp(serial, japanese_named_discs[i].product)) continue;
            catalog_product = NULL;
            if(markets != 1u || strcmp(key, japanese_named_discs[i].title)) continue;
            catalog_product = japanese_named_discs[i].catalog_product;
            disc = japanese_named_discs[i].disc;
            break;
        }
        if(!catalog_product) return NULL;
        if(markets == 1u) {
            for(size_t i = 0; i < COUNT(japanese_titles); ++i)
                if(!strcmp(catalog_product, japanese_titles[i].product) &&
                   !strcmp(key, japanese_titles[i].title)) serial_title = japanese_titles[i].catalog_title;
            if(id->total == 2 && (id->number == 1 || id->number == 2)) {
                for(size_t i = 0; i < COUNT(japanese_pairs); ++i)
                    if(!strcmp(serial, japanese_pairs[i].product) && !strcmp(key, japanese_pairs[i].title))
                        disc = id->number == 1 ? "(Disc 1)" : "(Disc 2)";
            }
        }
        bool shenmue = false, revision = false;
        for(size_t i = 0; i < COUNT(shenmue_sets); ++i) {
            if(markets != shenmue_sets[i].market || strcmp(serial, shenmue_sets[i].product) ||
               strcmp(key, shenmue_sets[i].title)) continue;
            shenmue = true;
            if(id->total == 4 && id->number >= 1 && id->number <= 4 &&
               !memcmp(id->version, id->number == 4 ? shenmue_sets[i].passport : shenmue_sets[i].game, 7))
                revision = true;
        }
        if(shenmue && !revision) return NULL;
        const struct cover_release *match = NULL, *named = NULL;
        unsigned matches = 0, named_matches = 0;
        for(size_t i = first_serial(catalog_product);
            i < COUNT(cover_serials) && !serial_compare(i, catalog_product); ++i) {
            const struct cover_release *item = &cover_releases[cover_serials[i].release];
            if(markets && !(item->markets & markets)) continue;
            match = item;
            ++matches;
            bool exact;
            if(shenmue) exact = (strstr(item->name, "(Shenmue Passport)") != NULL) == (id->number == 4);
            else if(disc) exact = strstr(item->name, disc) != NULL;
            else exact = title_matches(item, serial_title);
            if(exact) {
                named = item;
                ++named_matches;
            }
        }
        if(shenmue || disc || serial_title != key || matches > 1) return named_matches == 1 ? named : NULL;
        if(matches == 1) return match;
    }
    if(!key[0]) return NULL;

    const struct cover_release *match = NULL;
    for(size_t i = 0; i < COUNT(cover_releases); ++i) {
        const struct cover_release *item = &cover_releases[i];
        if(!item->retail || (markets && !(item->markets & markets)) || !title_matches(item, key))
            continue;
        if(match) return NULL;
        match = item;
    }
    return match;
}

const char *kui_internet_cover_name(const struct kui_games_disc_identity *id) {
    const struct cover_release *match = find_release(id);
    return match ? match->name : NULL;
}

static bool image_url(char *url, size_t cap, const char *prefix, const char *folder,
        const char *name, const char *suffix) {
    static const char hex[] = "0123456789ABCDEF";
    if(!url || !cap) return false;
    url[0] = 0;
    size_t prefix_size = strlen(prefix), folder_size = strlen(folder), end_size = strlen(suffix) + 1;
    if(!name || prefix_size + folder_size + 1 + end_size > cap) return false;
    memcpy(url, prefix, prefix_size);
    memcpy(url + prefix_size, folder, folder_size);
    size_t used = prefix_size + folder_size;
    url[used++] = '/';
    for(; *name; ++name) {
        unsigned char c = (unsigned char)*name;
        bool plain = ascii_key((char)c) || strchr("-._~", c);
        size_t len = plain ? 1 : 3;
        if(cap - used < len + end_size) {
            url[0] = 0;
            return false;
        }
        if(plain) url[used++] = (char)c;
        else {
            url[used++] = '%';
            url[used++] = hex[c >> 4];
            url[used++] = hex[c & 15];
        }
    }
    memcpy(url + used, suffix, end_size);
    return true;
}

bool kui_internet_cover_url(const struct kui_games_disc_identity *id, char *url, size_t cap) {
    const struct cover_release *match = find_release(id);
    if(match == &dreamon4)
        return image_url(url, cap, "https://cdn.thegamesdb.net/images/thumb/boxart/", "front", "136290-1", ".jpg");
    if(match == &viva)
        return image_url(url, cap, "https://", "images.launchbox-app.com",
                         "8375773f-5b8d-42e5-9f3c-1e120424d019", ".png");
    return image_url(url, cap,
        "https://raw.githubusercontent.com/libretro-thumbnails/Sega_-_Dreamcast/",
        KUI_BOXART_REV "/Named_Boxarts", match ? match->name : NULL, ".png");
}

static const struct small_cover *find_small(const struct cover_release *match) {
    /* Supplemental art has no index in the generated Libretro array. */
    if(!match || match == &dreamon4 || match == &viva) return NULL;
    unsigned release = (unsigned)(match - cover_releases);
    size_t lo = 0, hi = COUNT(small_covers);
    while(lo < hi) {
        size_t mid = lo + (hi - lo) / 2;
        if(small_covers[mid].release < release) lo = mid + 1;
        else hi = mid;
    }
    if(lo == COUNT(small_covers) || small_covers[lo].release != release) return NULL;
    return &small_covers[lo];
}

bool kui_internet_cover_small_url(const struct kui_games_disc_identity *id, char *url, size_t cap) {
    if(!url || !cap) return false;
    url[0] = 0;
    const struct cover_release *match = find_release(id);
    const struct small_cover *cover = find_small(match);
    if(!cover) return false;
    return image_url(url, cap, "https://archive.org/download/",
        cover->item ? cover->item : KUI_JEWEL_CASE_ITEM,
        cover->stem ? cover->stem : match->name, "_thumb.jpg");
}

static const struct cover_tile *find_tile(const struct small_cover *cover) {
    if(cover) for(size_t i=0;i<COUNT(cover_tiles);++i)
        if(cover_tiles[i].release==cover->release) return &cover_tiles[i];
    return NULL;
}
bool kui_internet_cover_small_pin(const struct kui_games_disc_identity *id,uint32_t *bytes,uint32_t *crc) {
    const struct cover_tile *tile=find_tile(find_small(find_release(id)));
    if(!tile) return false;
    *bytes=tile->bytes;
    *crc=tile->crc;
    return true;
}
bool kui_internet_cover_small_matches(const struct kui_games_disc_identity *id,uint32_t bytes,uint32_t crc) {
    const struct small_cover *cover=find_small(find_release(id));
    if(!cover || !bytes || bytes>128u*1024u) return false;
    const struct cover_tile *tile=find_tile(cover);
    return !tile || (tile->bytes==bytes && tile->crc==crc);
}

bool kui_internet_still_url(const struct kui_games_disc_identity *id,char *url,size_t cap) {
    const char *name=kui_internet_cover_name(id);
    /* The Japanese game has a different HUD and courses from Suzuki Alstare.
     * Pinned 512x384 canyon race, Libretro blob c4d05f0a47312f7bbd2c367c1acbd7ef624c006a. */
    return image_url(url,cap,"https://raw.githubusercontent.com/libretro-thumbnails/Sega_-_Dreamcast/",
        KUI_BOXART_REV "/Named_Snaps",name && !strcmp(name,"Redline Racer (Japan)") ? name : NULL,".png");
}
