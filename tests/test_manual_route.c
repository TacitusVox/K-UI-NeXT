/* SPDX-License-Identifier: GPL-3.0-only */
#include "../src/apps/manual_route.h"
#include <assert.h>

#define HOST "ia800808.us.archive.org"
#define BOOK "Dave_Mirra_Freestyle_BMX_2000_U"
#define READER "/BookReader/BookReaderImages.php?id="
#define PATH "&itemPath=%2F13%2Fitems%2F"
#define MATCH "https://" HOST READER BOOK PATH BOOK "&server=" HOST "&page="
#define PAGE MATCH "n10_w512.jpg"

static void reject(const char *item,unsigned index,const char *url) {
    char prefix[512]=MATCH;
    assert(!kui_manual_route_learn(prefix,sizeof(prefix),item,index,url));
    assert(!prefix[0]);
}

#define SIBLING "ia600808.us.archive.org"
#define PAIR(a,b) "{\"result\":[\"" a "\",\"" b "\"]}"
static void pairs(void) {
    char route[sizeof(MATCH)]=MATCH;
    static const char pair[]=PAIR(HOST,SIBLING),reverse[]=PAIR(SIBLING,HOST);
    static const char other[]="https://" SIBLING READER BOOK PATH BOOK "&server=" SIBLING "&page=";
    for(size_t i=0;i<sizeof(pair)-1;i++)
        assert(!kui_manual_route_alternate(route,BOOK,pair,i));
    assert(kui_manual_route_alternate(route,BOOK,pair,sizeof(pair)-1));
    assert(!strcmp(route,other));
    assert(kui_manual_route_alternate(route,BOOK,pair,sizeof(pair)-1));
    assert(!strcmp(route,MATCH));
    assert(kui_manual_route_alternate(route,BOOK,reverse,sizeof(reverse)-1));
    assert(!strcmp(route,other));
    assert(kui_manual_route_alternate(route,BOOK,reverse,sizeof(reverse)-1));
    assert(!kui_manual_route_alternate(route,"Different",pair,sizeof(pair)-1));
    static const char *bad[]={
        PAIR(HOST,HOST),PAIR("ia600804.us.archive.org",SIBLING),
        PAIR(HOST,"ix600808.us.archive.org"),PAIR(HOST,"ia600808.us.archive.com"),
        PAIR(HOST,"ia60/808.us.archive.org"),PAIR(HOST,"ia60@808.us.archive.org"),
        PAIR(HOST,"ia600808.us.archive.org:443"),PAIR(HOST,"ia.us.archive.org"),
        PAIR(HOST,SIBLING) "x","{\"result\":[\"" HOST "\"]}",
        "{\"result\":[\"" HOST "\",\"" SIBLING "\",\"" HOST "\"]}"
    };
    for(size_t i=0;i<sizeof(bad)/sizeof(bad[0]);i++) {
        assert(!kui_manual_route_alternate(route,BOOK,bad[i],strlen(bad[i])));
        assert(!strcmp(route,MATCH));
    }
}
int main(void) {
    pairs();
    char prefix[sizeof(MATCH)],url[sizeof(PAGE)];
    assert(kui_manual_route_learn(prefix,sizeof(prefix),BOOK,10,PAGE));
    assert(!strcmp(prefix,MATCH));
    assert(kui_manual_route_url(prefix,11,url,sizeof(url)));
    assert(!strcmp(url,MATCH "n11_w512.jpg"));
    assert(kui_manual_route_url(prefix,0,url,sizeof(url)));
    assert(!strcmp(url,MATCH "n0_w512.jpg"));
    assert(!kui_manual_route_url(prefix,10,url,sizeof(url)-1) && !url[0]);
    assert(!kui_manual_route_learn(prefix,sizeof(prefix)-1,BOOK,10,PAGE) && !prefix[0]);

    char other[512];
    static const char second[]="https://ia601500.us.archive.org" READER "A.B-C"
        "&itemPath=%2F2%2Fitems%2FA.B-C&server=ia601500.us.archive.org&page=n0_w512.jpg";
    assert(kui_manual_route_learn(other,sizeof(other),"A.B-C",0,second));
    assert(kui_manual_route_url(other,255,other,sizeof(other)));
    assert(strstr(other,"&page=n255_w512.jpg"));
    assert(!kui_manual_route_url(other,1,url,sizeof(url)));
    assert(!kui_manual_route_url(MATCH,256,url,sizeof(url)) && !url[0]);
    assert(!kui_manual_route_url("https://example.org/?page=",0,url,sizeof(url)));
    assert(!kui_manual_route_url(NULL,0,url,sizeof(url)));
    assert(!kui_manual_route_url(MATCH,0,NULL,sizeof(url)));
    assert(!kui_manual_route_url(MATCH,0,url,0));
    assert(!kui_manual_route_learn(NULL,sizeof(prefix),BOOK,10,PAGE));
    assert(!kui_manual_route_learn(prefix,0,BOOK,10,PAGE));
    reject(NULL,10,PAGE);
    reject(BOOK,10,NULL);
    reject("",10,PAGE);
    reject("Dave",10,PAGE);
    reject(BOOK "Extra",10,PAGE);
    reject(BOOK,11,PAGE);
    reject(BOOK,256,MATCH "n256_w512.jpg");
    reject(BOOK,10,MATCH "n010_w512.jpg");
    reject(BOOK,10,MATCH "n10_w256.jpg");
    reject(BOOK,10,PAGE "&more=1");
    reject(BOOK,10,PAGE "#extra");

    /* Change one field at a time and check that a previous good hint is dropped. */
    static const struct { const char *old,*change; } edits[]={
        {"https://","http://"},{"https://","https://user@"},
        {"ia800808","ia"},{"ia800808","ia8x0808"},{"ia800808","ix800808"},
        {".us.archive.org",".archive.org"},{".us.archive.org",".us.archive.org.example"},
        {".us.archive.org",".us.archive.org:443"},{READER,"/Other.php?id="},
        {"?id=","?x=1&id="},{PATH,"&itemPath=%2F%2Fitems%2F"},
        {PATH,"&itemPath=%2F1a%2Fitems%2F"},{PATH,"&itemPath=/13/items/"},
        {PATH,PATH "x"},{"&server=" HOST,"&server=ia601500.us.archive.org"},
        {"&server=","&server=x&server="},{"&page=","&page=1&page="},
        {"&page=","&PAGE="}
    };
    static const char valid[]=PAGE;
    for(size_t i=0;i<sizeof(edits)/sizeof(edits[0]);i++) {
        const char *at=strstr(valid,edits[i].old);
        assert(at);
        int n=snprintf(other,sizeof(other),"%.*s%s%s",(int)(at-valid),valid,edits[i].change,
                       at+strlen(edits[i].old));
        assert(n>0 && (size_t)n<sizeof(other));
        reject(BOOK,10,other);
    }
    static const char *invalid[]={"", ".", "..", "A/B", "A%2FB", "A B", "A=x", "B&x=1", "B\r\n"};
    for(size_t i=0;i<sizeof(invalid)/sizeof(invalid[0]);i++) {
        snprintf(other,sizeof(other),"https://" HOST READER "%s%s%s&server=" HOST "&page=n10_w512.jpg",
                 invalid[i],PATH,invalid[i]);
        reject(invalid[i],10,other);
    }
    for(size_t i=0;i<sizeof(PAGE)-1;i++) {
        memcpy(other,PAGE,i);
        other[i]=0;
        reject(BOOK,10,other);
    }
    puts("PASS manual routes: exact host, book, folder, page, rewrite, truncation, hint reset and alternate server validation");
    return 0;
}
