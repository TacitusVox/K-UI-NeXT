/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef KUI_MANUAL_ROUTE_H
#define KUI_MANUAL_ROUTE_H

#include <stdbool.h>
#include <stdio.h>
#include <string.h>

/* Accept just the BookReader endpoint emitted by the page service. Both
 * copies of the item and host must agree. Return the start of the leaf. */
static const char *kui_manual_route_leaf(const char *url,const char *item) {
    static const char host_end[]=".us.archive.org";
    static const char endpoint[]="/BookReader/BookReaderImages.php?id=";
    static const char path[]="&itemPath=%2F";
    static const char items[]="%2Fitems%2F";
    static const char server[]="&server=";
    static const char page[]="&page=";
    if(!url || strncmp(url,"https://ia",10)) return NULL;
    const char *host=url+8,*p=host+2;
    size_t digits=strspn(p,"0123456789");
    if(!digits || digits>61) return NULL;
    p+=digits;
    if(strncmp(p,host_end,sizeof(host_end)-1)) return NULL;
    p+=sizeof(host_end)-1;
    size_t host_len=(size_t)(p-host);
    if(strncmp(p,endpoint,sizeof(endpoint)-1)) return NULL;
    p+=sizeof(endpoint)-1;

    const char *id=p;
    size_t len=strspn(id,"ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789_.-");
    if(!len || *id=='.' || *id=='-' || *id=='_') return NULL;
    if(item && (strlen(item)!=len || memcmp(id,item,len))) return NULL;
    p+=len;
    if(strncmp(p,path,sizeof(path)-1)) return NULL;
    p+=sizeof(path)-1;
    digits=strspn(p,"0123456789");
    if(!digits) return NULL;
    p+=digits;
    if(strncmp(p,items,sizeof(items)-1)) return NULL;
    p+=sizeof(items)-1;
    if(strncmp(p,id,len)) return NULL;
    p+=len;
    if(strncmp(p,server,sizeof(server)-1)) return NULL;
    p+=sizeof(server)-1;
    if(strncmp(p,host,host_len)) return NULL;
    p+=host_len;
    if(strncmp(p,page,sizeof(page)-1)) return NULL;
    return p+sizeof(page)-1;
}

static const char *kui_manual_route_match(const char *url,const char *item,unsigned index) {
    const char *leaf=kui_manual_route_leaf(url,item);
    char expected[sizeof("n255_w512.jpg")];
    if(item && leaf && index<256u &&
       snprintf(expected,sizeof(expected),"n%u_w512.jpg",index)>0 && !strcmp(leaf,expected)) return leaf;
    return NULL;
}

/* A failed match forgets the previous route. KDM holds at most 256 pages. */
static bool kui_manual_route_learn(char *prefix,size_t cap,const char *item,unsigned index,const char *url) {
    if(!prefix || !cap) return false;
    const char *leaf=kui_manual_route_match(url,item,index);
    if(leaf && (size_t)(leaf-url)<cap) {
        size_t n=(size_t)(leaf-url);
        memmove(prefix,url,n);
        prefix[n]=0;
        return true;
    }
    prefix[0]=0;
    return false;
}

static bool kui_manual_route_url(const char *prefix,unsigned index,char *url,size_t cap) {
    if(!url || !cap) return false;
    const char *end=kui_manual_route_leaf(prefix,NULL);
    if(end && !*end && index<256u) {
        size_t n=(size_t)(end-prefix);
        if(n<cap) {
            memmove(url,prefix,n);
            int written=snprintf(url+n,cap-n,"n%u_w512.jpg",index);
            if(written>0 && (size_t)written<cap-n) return true;
        }
    }
    url[0]=0;
    return false;
}
/* Only accept the exact two-host JSON response for this item. IA uses
 * equal-length server names. A new shape simply falls back to archive.org.
 * Both copies change together and the complete BookReader route is checked
 * again before use. Never infer a mirror from the digits of a server. */
static bool kui_manual_route_alternate(char *prefix,const char *item,const char *pair,size_t size) {
    static const char start[]="{\"result\":[\"";
    const char *end=kui_manual_route_leaf(prefix,item);
    if(!item || !end || *end || !pair) return false;
    char *host=prefix+8;
    size_t n=(size_t)(strchr(host,'/')-host);
    if(size!=sizeof(start)-1+2*n+6 || memcmp(pair,start,sizeof(start)-1)) return false;
    const char *first=pair+sizeof(start)-1;
    if(memcmp(first+n,"\",\"",3) || memcmp(first+2*n+3,"\"]}",3)) return false;
    const char *second=first+n+3;
    const char *other=!memcmp(first,host,n)?second:!memcmp(second,host,n)?first:NULL;
    size_t digits_end=n-(sizeof(".us.archive.org")-1);
    if(!other || !memcmp(other,host,n) || memcmp(other,"ia",2) ||
       memcmp(other+digits_end,".us.archive.org",n-digits_end)) return false;
    for(size_t i=2;i<digits_end;i++) if(other[i]<'0' || other[i]>'9') return false;
    memcpy(host,other,n);
    memcpy(strstr(prefix,"&server=")+8,other,n);
    return true;
}
#endif
