/* SPDX-License-Identifier: GPL-3.0-only */
struct route_budget_object { void *ptr; size_t n; };
static struct route_budget_object live_buffers[1024];
static size_t limit_bytes, peak_bytes, live_bytes, first_short, first_request, refused_bytes;
static bool tracking;
void *__real_malloc(size_t);
void *__real_calloc(size_t,size_t);
void __real_free(void *);
static bool would_exceed(size_t n){
    if(!tracking || (n<=limit_bytes && live_bytes<=limit_bytes-n))return false;
    if(!first_request){first_short=live_bytes;first_request=n;}
    refused_bytes+=n;
    return true;
}
static void *track_object(void *ptr,size_t n){
    if(!tracking || !ptr)return ptr;
    for(unsigned i=0;i<1024;i++) if(!live_buffers[i].ptr){
        live_buffers[i]=(struct route_budget_object){ptr,n};
        live_bytes+=n;
        if(live_bytes>peak_bytes)peak_bytes=live_bytes;
        return ptr;
    }
    abort();
}
void *__wrap_malloc(size_t n){
    return would_exceed(n)?NULL:track_object(__real_malloc(n),n);
}
void *__wrap_calloc(size_t n,size_t size){
    assert(!size || n<=SIZE_MAX/size);
    return would_exceed(n*size)?NULL:track_object(__real_calloc(n,size),n*size);
}
void __wrap_free(void *p){
    if(p) for(unsigned i=0;i<1024;i++)if(live_buffers[i].ptr==p){
       assert(live_bytes>=live_buffers[i].n);live_bytes-=live_buffers[i].n;
       live_buffers[i].ptr=NULL;break;
    }
    __real_free(p);
}
