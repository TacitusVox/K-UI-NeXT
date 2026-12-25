/* SPDX-License-Identifier: GPL-3.0-only */
#include "kui/internet_extra.h"
#include "kui/internet_cover.h"
#include <stdio.h>
#include <string.h>

struct extra {
    uint32_t release;
    unsigned page_info;
    const char *manual, *pdf, *movie;
};

/* Page sets have at most 256 leaves. Keep source provenance in the
 * existing count word so the extra table does not grow for every game. */
#define US_MANUAL_FLAG (1u << 16)
#define US_MANUAL(n) (US_MANUAL_FLAG | (n))
static const struct extra media[] = {
#include "internet_extra_data.inc"
};

struct preview_alternate {
    uint32_t release;
    const char *source;
    uint8_t slot, start_seconds; /* Priority slots are USA, PAL and shared. */
};
static const struct preview_alternate preview_alternates[] = {
#include "internet_preview_regions.inc"
};

static uint32_t release_hash(const struct kui_games_disc_identity *id) {
    const char *name = id ? kui_internet_cover_name(id) : NULL;
    return kui_media_release_key(name);
}

/* References point at known catalogue rows. Never apply a gameplay
 * equivalence to a manual, an artwork lookup or a game selector. */
struct equivalent { uint32_t release, source; };
#include "media_equivalents.inc"

static uint32_t lookup(const struct equivalent *pairs,size_t count,uint32_t key) {
    size_t low=0;
    while(low<count) {
        size_t mid=low+(count-low)/2;
        if(pairs[mid].release==key) return pairs[mid].source;
        if(pairs[mid].release<key) low=mid+1;
        else count=mid;
    }
    return 0;
}
#define SOURCE(table,key) lookup(table,sizeof(table)/sizeof(*(table)),key)

static uint32_t preview_key(const struct kui_games_disc_identity *id) {
    uint32_t key=release_hash(id);
    uint32_t src=SOURCE(trial_equivalents,key);
    if(!src) src=SOURCE(regional_equivalents,key);
    return src ? src : key;
}

const char *kui_internet_preview_sample(const char *release) {
    uint32_t key=kui_media_release_key(release);
    if(key==UINT32_C(0xb2402ca0)) return "Gameplay screenshot (no video)";
    if(SOURCE(trial_equivalents,key)) return "Online sample: full game footage";
    if(SOURCE(regional_equivalents,key) || key==UINT32_C(0x4e7d45aa))
        return "Online sample: another region";
    return NULL;
}

static const struct extra *find_extra(uint32_t hash) {
    size_t low = 0, high = sizeof(media)/sizeof(*media);
    while(low < high) {
        size_t mid = low + (high-low)/2;
        if(media[mid].release == hash) return media + mid;
        if(media[mid].release < hash) low = mid+1;
        else high = mid;
    }
    return NULL;
}

/* A regional English fallback supplies page scans only. Never import
 * the donor's PDF into a different edition's manual cache. */
static const struct extra *book(uint32_t hash) {
    const struct extra *entry=find_extra(hash);
    if(entry && (entry->manual || entry->pdf)) return entry;
    uint32_t us=SOURCE(manual_equivalents,hash);
    return us ? find_extra(us) : entry;
}

static unsigned page_count(const struct extra *entry) {
    return entry ? entry->page_info & ~US_MANUAL_FLAG : 0;
}

const char *kui_internet_manual_item(const struct kui_games_disc_identity *id) {
    const struct extra *entry=book(release_hash(id));
    return page_count(entry) ? entry->manual : NULL;
}

unsigned kui_internet_manual_pages(const struct kui_games_disc_identity *id) {
    return page_count(book(release_hash(id)));
}

bool kui_internet_manual_is_us_fallback(const struct kui_games_disc_identity *id) {
    uint32_t key=release_hash(id);
    const struct extra *entry=book(key);
    return entry && (entry->release!=key || (entry->page_info & US_MANUAL_FLAG));
}

bool kui_internet_manual_page_url(const struct kui_games_disc_identity *id, unsigned page,
                                  char *url, size_t cap) {
    const struct extra *entry = book(release_hash(id));
    if(!url || !cap || !entry || page >= page_count(entry)) return false;
    int n = snprintf(url, cap, "https://archive.org/download/%s/page/n%u_w512.jpg", entry->manual, page);
    return n >= 0 && (size_t)n < cap;
}

static bool encode_url(const char *prefix, const char *name, const char *separator,
                       const char *suffix, char *url, size_t cap) {
    static const char hex[] = "0123456789ABCDEF";
    size_t pos = strlen(prefix);
    if(cap <= pos) return false;
    memcpy(url, prefix, pos);
    for(const unsigned char *p = (const unsigned char *)name; *p; ++p) {
        unsigned ch = *p;
        if((ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') ||
           (ch >= '0' && ch <= '9') || strchr("-._~", (int)ch) ||
           (const char *)p == separator) {
            if(cap-pos <= 1) return false;
            url[pos++] = (char)ch;
        } else {
            if(cap-pos <= 3) return false;
            url[pos++] = '%'; url[pos++] = hex[ch>>4]; url[pos++] = hex[ch&15];
        }
    }
    size_t tail = strlen(suffix) + 1;
    if(cap-pos < tail) return false;
    memcpy(url+pos, suffix, tail);
    return true;
}

static bool video_url(const char *name, char *url, size_t cap) {
    static const char snaps[] = "https://archive.org/download/SegaDreamcastVideoSnaps/";
    static const char archive[] = "https://archive.org/download/";
    const char *prefix = snaps, *separator = NULL;
    const char *suffix = ".ogv";
    if(*name == '/') {
        /* A curated source names one Archive item and one Ogg file in it. */
        ++name;
        separator = strchr(name, '/');
        if(!separator || separator == name || *name == '.' || !separator[1] ||
           separator[1] == '.' || strchr(separator + 1, '/')) return false;
        size_t n = strlen(separator + 1);
        if(n <= 4 || strcmp(separator + 1 + n - 4, ".ogv")) return false;
        prefix = archive;
        suffix = "";
    }
    return encode_url(prefix, name, separator, suffix, url, cap);
}

bool kui_internet_preview_fallback_url(const struct kui_games_disc_identity *id, unsigned *attempt,
                                      char *url, size_t cap, unsigned *start_seconds) {
    if(!attempt || !url || !cap || !start_seconds || *attempt >= 3) return false;
    uint32_t hash = preview_key(id);
    /* The table contains only populated slots, ordered by release and slot.
     * Find the first remaining match, preserving the old retry sequence. */
    size_t count = sizeof(preview_alternates)/sizeof(*preview_alternates);
    size_t low = 0, high = count;
    while(low < high) {
        size_t mid = low + (high-low)/2;
        const struct preview_alternate *alt = preview_alternates + mid;
        if(alt->release < hash || (alt->release == hash && alt->slot < *attempt))
            low = mid+1;
        else high = mid;
    }
    if(low < count && preview_alternates[low].release == hash) {
        const struct preview_alternate *alt = preview_alternates + low;
        *attempt = alt->slot+1;
        if(!video_url(alt->source,url,cap)) return false;
        *start_seconds = alt->start_seconds;
        return true;
    }
    return false;
}

/* Regional releases can use the same original. Its one-based source ID
 * selects a verified page containing the URL, prefix hash and packet data. */
#include "../preview_avc/avc_routes.h"

unsigned kui_internet_avc_index(const struct kui_games_disc_identity *id) {
    uint32_t hash = preview_key(id);
    size_t low = 0, high = sizeof(avc_releases)/sizeof(*avc_releases);
    while(low < high) {
        size_t mid = low + (high - low)/2;
        if(avc_releases[mid].release == hash) return avc_releases[mid].source + 1u;
        if(avc_releases[mid].release < hash) low = mid + 1;
        else high = mid;
    }
    return 0;
}

bool kui_internet_extra_url(const struct kui_games_disc_identity *id, enum kui_media_kind kind,
                            char *url, size_t cap) {
    const struct extra *entry = find_extra(kind==KUI_MEDIA_PREVIEW ? preview_key(id) : release_hash(id));
    if(!url || !cap || !entry) return false;
    if(kind == KUI_MEDIA_PREVIEW && entry->movie)
        return video_url(entry->movie, url, cap);
    /* Racing Simulation 2 - Monaco Grand Prix On-Line (Europe) only.
     * The stand-alone US, European and Japanese releases use other books. */
    if(kind == KUI_MEDIA_MANUAL && entry->release == UINT32_C(0x00eb65d2)) {
        if(cap < sizeof(KUI_MONACO_ONLINE_PDF)) return false;
        memcpy(url, KUI_MONACO_ONLINE_PDF, sizeof(KUI_MONACO_ONLINE_PDF));
        return true;
    }
    if(kind == KUI_MEDIA_MANUAL && entry->pdf) {
        /* Only the generator's verified Archive copies carry a leading /. */
        const char *base = entry->pdf[0] == '/' ? "https://archive.org/download" :
            "https://www.digitpress.com/library/manuals/dreamcast/";
        int n = snprintf(url, cap, "%s%s", base, entry->pdf);
        return n >= 0 && (size_t)n < cap;
    }
    return false;
}
