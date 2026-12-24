# 0 "src/loader/vmu_native_passive.c"
# 1 "/tmp/claude-0/-home-user-K-UI-NeXT/ab916df9-0d73-5544-8f98-7ed71687a0dd/scratchpad/sci3-cdda/wt//"
# 0 "<built-in>"
# 0 "<command-line>"
# 1 "src/loader/vmu_native_passive.c"




# 1 "include/kui/toy_test_build.h" 1
# 6 "src/loader/vmu_native_passive.c" 2

# 1 "include/kui/vmu_native_passive.h" 1



# 1 "include/kui/vmu_native_heap.h" 1



# 1 "/home/user/K-UI-NeXT/.deps/sh-elf/lib/gcc/sh-elf/15.2.0/include/stdbool.h" 1 3 4
# 5 "include/kui/vmu_native_heap.h" 2
# 1 "/home/user/K-UI-NeXT/.deps/sh-elf/lib/gcc/sh-elf/15.2.0/include/stddef.h" 1 3 4
# 160 "/home/user/K-UI-NeXT/.deps/sh-elf/lib/gcc/sh-elf/15.2.0/include/stddef.h" 3 4

# 160 "/home/user/K-UI-NeXT/.deps/sh-elf/lib/gcc/sh-elf/15.2.0/include/stddef.h" 3 4
typedef int ptrdiff_t;
# 229 "/home/user/K-UI-NeXT/.deps/sh-elf/lib/gcc/sh-elf/15.2.0/include/stddef.h" 3 4
typedef unsigned int size_t;
# 344 "/home/user/K-UI-NeXT/.deps/sh-elf/lib/gcc/sh-elf/15.2.0/include/stddef.h" 3 4
typedef long int wchar_t;
# 440 "/home/user/K-UI-NeXT/.deps/sh-elf/lib/gcc/sh-elf/15.2.0/include/stddef.h" 3 4
typedef struct {
  long long __max_align_ll __attribute__((__aligned__(__alignof__(long long))));
  long double __max_align_ld __attribute__((__aligned__(__alignof__(long double))));
# 451 "/home/user/K-UI-NeXT/.deps/sh-elf/lib/gcc/sh-elf/15.2.0/include/stddef.h" 3 4
} max_align_t;
# 6 "include/kui/vmu_native_heap.h" 2
# 1 "/home/user/K-UI-NeXT/.deps/sh-elf/lib/gcc/sh-elf/15.2.0/include/stdint.h" 1 3 4
# 14 "/home/user/K-UI-NeXT/.deps/sh-elf/lib/gcc/sh-elf/15.2.0/include/stdint.h" 3 4
# 1 "/home/user/K-UI-NeXT/.deps/sh-elf/lib/gcc/sh-elf/15.2.0/include/stdint-gcc.h" 1 3 4
# 34 "/home/user/K-UI-NeXT/.deps/sh-elf/lib/gcc/sh-elf/15.2.0/include/stdint-gcc.h" 3 4
typedef signed char int8_t;


typedef short int int16_t;


typedef long int int32_t;


typedef long long int int64_t;


typedef unsigned char uint8_t;


typedef short unsigned int uint16_t;


typedef long unsigned int uint32_t;


typedef long long unsigned int uint64_t;




typedef signed char int_least8_t;
typedef short int int_least16_t;
typedef long int int_least32_t;
typedef long long int int_least64_t;
typedef unsigned char uint_least8_t;
typedef short unsigned int uint_least16_t;
typedef long unsigned int uint_least32_t;
typedef long long unsigned int uint_least64_t;



typedef int int_fast8_t;
typedef int int_fast16_t;
typedef int int_fast32_t;
typedef long long int int_fast64_t;
typedef unsigned int uint_fast8_t;
typedef unsigned int uint_fast16_t;
typedef unsigned int uint_fast32_t;
typedef long long unsigned int uint_fast64_t;




typedef int intptr_t;


typedef unsigned int uintptr_t;




typedef long long int intmax_t;
typedef long long unsigned int uintmax_t;
# 15 "/home/user/K-UI-NeXT/.deps/sh-elf/lib/gcc/sh-elf/15.2.0/include/stdint.h" 2 3 4
# 7 "include/kui/vmu_native_heap.h" 2
# 97 "include/kui/vmu_native_heap.h"

# 97 "include/kui/vmu_native_heap.h"
enum kui_vmu_native_heap_result {
    KUI_VMU_NATIVE_HEAP_NONE=0, KUI_VMU_NATIVE_HEAP_FOUND=1,
    KUI_VMU_NATIVE_HEAP_INVALID=-1, KUI_VMU_NATIVE_HEAP_AMBIGUOUS=-2
};





struct kui_vmu_native_heap {
    uint32_t version,bytes,family,layout,image_bytes,load;
    uint32_t initializer,initializer_slot,initializer_target,allocate,release;
    uint32_t dispatch_cell,dispatch_table,sentinel,cursor_cell;
    uint32_t begin_cell,bytes_cell,begin_copy_cell;
};



# 114 "include/kui/vmu_native_heap.h" 3 4
_Bool 
# 114 "include/kui/vmu_native_heap.h"
    kui_vmu_native_heap_metadata_valid(const struct kui_vmu_native_heap *);
enum kui_vmu_native_heap_result kui_vmu_native_heap_discover(
    const void *,size_t,uint32_t,struct kui_vmu_native_heap *);
struct kui_vmu_native_heap_call {uint32_t load,call,return_pr,entry_begin,entry_bytes;};
# 128 "include/kui/vmu_native_heap.h"
static inline 
# 128 "include/kui/vmu_native_heap.h" 3 4
             _Bool 
# 128 "include/kui/vmu_native_heap.h"
                  kui_vmu_native_heap_call_is_tail(const struct kui_vmu_native_heap *heap,
    const struct kui_vmu_native_heap_call *call) {
    return 1 &&
        (heap->family==1u || heap->family==3u ||
         ((heap->family)==5u)) &&
        heap->initializer_slot && !((call->load|call->call)&1u) &&
        heap->image_bytes>=6u && heap->image_bytes<=0xffffffffUL 
# 134 "include/kui/vmu_native_heap.h"
                                                             -heap->load &&
        call->load>=heap->load && call->load-heap->load<=heap->image_bytes-2u &&
        call->call>=heap->load && call->call-heap->load<=heap->image_bytes-6u &&
        call->return_pr==call->call+4u &&
        (call->call<call->load || call->call-call->load>16u);
}








# 147 "include/kui/vmu_native_heap.h" 3 4
_Bool 
# 147 "include/kui/vmu_native_heap.h"
    kui_vmu_native_heap_call_discover(const void *,size_t,
    const struct kui_vmu_native_heap *,struct kui_vmu_native_heap_call *);
# 268 "include/kui/vmu_native_heap.h"
struct kui_vmu_native_heap_preclear {uint32_t slot,target,return_pr,begin,bytes;};
int kui_vmu_native_heap_preclear_plan(const void *,size_t,const uint8_t sha256[32],
    const struct kui_vmu_native_heap *,const struct kui_vmu_native_heap_call *,
    struct kui_vmu_native_heap_preclear *);
# 285 "include/kui/vmu_native_heap.h"
struct kui_vmu_native_heap_fixed_hook {uint32_t slot,target;};

# 286 "include/kui/vmu_native_heap.h" 3 4
_Bool 
# 286 "include/kui/vmu_native_heap.h"
    kui_vmu_native_heap_fixed_plan(const void *image,size_t n,const uint8_t sha256[32],
    const struct kui_vmu_native_heap *,struct kui_vmu_native_heap_call *,
    struct kui_vmu_native_heap_fixed_hook *hook);








# 296 "include/kui/vmu_native_heap.h" 3 4
_Bool 
# 296 "include/kui/vmu_native_heap.h"
    kui_vmu_native_heap_arena_plan(const void *image,size_t n,const uint8_t sha256[32],uint32_t load,
    struct kui_vmu_native_heap *owner,struct kui_vmu_native_heap_call *call,
    struct kui_vmu_native_heap_fixed_hook *hook);





typedef 
# 304 "include/kui/vmu_native_heap.h" 3 4
       _Bool 
# 304 "include/kui/vmu_native_heap.h"
            (*kui_vmu_native_heap_read)(void *,uint32_t,uint32_t *);
struct kui_vmu_native_heap_lease {
    uint32_t version,bytes,phase,initializations;
    struct kui_vmu_native_heap owner;
    uint32_t begin,heap_bytes,lease_bytes,header,payload,units,remaining;
};




# 313 "include/kui/vmu_native_heap.h" 3 4
_Bool 
# 313 "include/kui/vmu_native_heap.h"
    kui_vmu_native_heap_arena_lease(const struct kui_vmu_native_heap *owner,uint32_t begin,
    uint32_t bytes,uint32_t lease_bytes,struct kui_vmu_native_heap_lease *);






# 320 "include/kui/vmu_native_heap.h" 3 4
_Bool 
# 320 "include/kui/vmu_native_heap.h"
    kui_vmu_native_heap_fresh(const struct kui_vmu_native_heap *,
    kui_vmu_native_heap_read,void *,uint32_t begin,uint32_t heap_bytes,
    uint32_t initializations,uint32_t lease_bytes,struct kui_vmu_native_heap_lease *);

# 323 "include/kui/vmu_native_heap.h" 3 4
_Bool 
# 323 "include/kui/vmu_native_heap.h"
    kui_vmu_native_heap_preallocate(const struct kui_vmu_native_heap_lease *,
    kui_vmu_native_heap_read,void *,uint32_t initializations);

# 325 "include/kui/vmu_native_heap.h" 3 4
_Bool 
# 325 "include/kui/vmu_native_heap.h"
    kui_vmu_native_heap_postallocate(struct kui_vmu_native_heap_lease *,
    kui_vmu_native_heap_read,void *,uint32_t initializations,uint32_t actual_payload);
# 344 "include/kui/vmu_native_heap.h"

# 344 "include/kui/vmu_native_heap.h" 3 4
_Bool 
# 344 "include/kui/vmu_native_heap.h"
    kui_vmu_native_heap_bottom_fresh(const struct kui_vmu_native_heap *,
    kui_vmu_native_heap_read,void *,uint32_t begin,uint32_t heap_bytes,
    uint32_t initializations,uint32_t lease_bytes,struct kui_vmu_native_heap_lease *);

# 347 "include/kui/vmu_native_heap.h" 3 4
_Bool 
# 347 "include/kui/vmu_native_heap.h"
    kui_vmu_native_heap_bottom_placeholder(struct kui_vmu_native_heap_lease *,
    kui_vmu_native_heap_read,void *,uint32_t initializations,uint32_t actual_placeholder);

# 349 "include/kui/vmu_native_heap.h" 3 4
_Bool 
# 349 "include/kui/vmu_native_heap.h"
    kui_vmu_native_heap_bottom_allocated(struct kui_vmu_native_heap_lease *,
    kui_vmu_native_heap_read,void *,uint32_t initializations,uint32_t actual_payload);

# 351 "include/kui/vmu_native_heap.h" 3 4
_Bool 
# 351 "include/kui/vmu_native_heap.h"
    kui_vmu_native_heap_bottom_ready(const struct kui_vmu_native_heap_lease *,
    kui_vmu_native_heap_read,void *,uint32_t initializations);





# 357 "include/kui/vmu_native_heap.h" 3 4
_Bool 
# 357 "include/kui/vmu_native_heap.h"
    kui_vmu_native_heap_bottom_code_valid(const struct kui_vmu_native_heap *,
    kui_vmu_native_heap_read,void *);
# 370 "include/kui/vmu_native_heap.h"

# 370 "include/kui/vmu_native_heap.h" 3 4
_Bool 
# 370 "include/kui/vmu_native_heap.h"
    kui_vmu_native_heap_lease_identity_valid(const struct kui_vmu_native_heap_lease *,
    kui_vmu_native_heap_read,void *,uint32_t initializations);

# 372 "include/kui/vmu_native_heap.h" 3 4
_Bool 
# 372 "include/kui/vmu_native_heap.h"
    kui_vmu_native_heap_lease_valid(const struct kui_vmu_native_heap_lease *,
    kui_vmu_native_heap_read,void *,uint32_t initializations);
# 382 "include/kui/vmu_native_heap.h"

# 382 "include/kui/vmu_native_heap.h" 3 4
_Bool 
# 382 "include/kui/vmu_native_heap.h"
    kui_vmu_native_heap_lease_valid_with_release(const struct kui_vmu_native_heap_lease *,
    kui_vmu_native_heap_read,void *,uint32_t initializations,uint32_t payload,
    uint32_t *release_bytes);
# 5 "include/kui/vmu_native_passive.h" 2
# 1 "include/kui/vmu_native_runtime.h" 1



# 1 "include/kui/vmu_native_discovery.h" 1




# 1 "/home/user/K-UI-NeXT/.deps/sh-elf/lib/gcc/sh-elf/15.2.0/include/stddef.h" 1 3 4
# 6 "include/kui/vmu_native_discovery.h" 2
# 44 "include/kui/vmu_native_discovery.h"
static inline 
# 44 "include/kui/vmu_native_discovery.h" 3 4
             _Bool 
# 44 "include/kui/vmu_native_discovery.h"
                  kui_vmu_native_early_server(uint32_t family) {
    return family-2u<2u;
}
static inline 
# 47 "include/kui/vmu_native_discovery.h" 3 4
             _Bool 
# 47 "include/kui/vmu_native_discovery.h"
                  kui_vmu_native_family_valid(uint32_t family) {

    return family-1u<5u;





}







static inline 
# 63 "include/kui/vmu_native_discovery.h" 3 4
             _Bool 
# 63 "include/kui/vmu_native_discovery.h"
                  kui_vmu_native_pd109(uint32_t family) {
    return family==4u || family==5u;
}
static inline 
# 66 "include/kui/vmu_native_discovery.h" 3 4
             _Bool 
# 66 "include/kui/vmu_native_discovery.h"
                  kui_vmu_native_pd107(uint32_t family) {
    return family==5u;
}







static inline 
# 76 "include/kui/vmu_native_discovery.h" 3 4
             _Bool 
# 76 "include/kui/vmu_native_discovery.h"
                  kui_vmu_native_caller_level_server(uint32_t family) {
    return kui_vmu_native_pd109(family) || kui_vmu_native_early_server(family);
}

static inline uint32_t kui_vmu_native_manager_shift(uint32_t family) {
    return kui_vmu_native_pd109(family)?8u:0u;
}
static inline 
# 83 "include/kui/vmu_native_discovery.h" 3 4
             _Bool 
# 83 "include/kui/vmu_native_discovery.h"
                  kui_vmu_native_has_gun(uint32_t family) {
    return !kui_vmu_native_pd109(family);
}

static inline 
# 87 "include/kui/vmu_native_discovery.h" 3 4
             _Bool 
# 87 "include/kui/vmu_native_discovery.h"
                  kui_vmu_native_cached_lock(uint32_t family) {
    return family==2u || kui_vmu_native_pd109(family);
}
# 105 "include/kui/vmu_native_discovery.h"
static inline 
# 105 "include/kui/vmu_native_discovery.h" 3 4
             _Bool 
# 105 "include/kui/vmu_native_discovery.h"
                  kui_vmu_native_deferred_maple_startup(uint32_t family,uint32_t heap_call,uint32_t maple_call) {
    return family==3u && maple_call>heap_call && maple_call-heap_call==44u;
}

static inline uint32_t kui_vmu_native_server_span(uint32_t family) {
    return kui_vmu_native_pd109(family)?0x38u:
        kui_vmu_native_early_server(family)?0x3au:0x4au;
}






enum kui_vmu_native_discovery_result {
    KUI_VMU_NATIVE_NOT_FOUND=0, KUI_VMU_NATIVE_RESOLVED=1,
    KUI_VMU_NATIVE_INVALID=-1, KUI_VMU_NATIVE_AMBIGUOUS=-2,
    KUI_VMU_NATIVE_INCOMPLETE=-3
};



struct kui_vmu_native_discovery {
    uint32_t version,bytes,family,image_bytes,load_address,requirements;
    uint32_t submit,resume,initializer,manager_cell,manager_initial,lock_cell;
    uint32_t completion_slot,completion_call,consumer,gate,ready,gate_register;
    uint8_t image_sha256[32];
};



static inline uint32_t kui_vmu_native_lock_pointer(const struct kui_vmu_native_discovery *d) {
    return kui_vmu_native_cached_lock(d->family)?d->lock_cell+4u:
        ((d->lock_cell&0x1fffffffUL)+4u)|0xa0000000UL;
}



enum kui_vmu_native_discovery_result kui_vmu_native_discover(
    const void *image,size_t bytes,uint32_t load,struct kui_vmu_native_discovery *out);
struct kui_sha256_prefix;


enum kui_vmu_native_discovery_result kui_vmu_native_discover_prefixed(
    const void *image,size_t bytes,uint32_t load,struct kui_vmu_native_discovery *out,
    const struct kui_sha256_prefix *source);
# 169 "include/kui/vmu_native_discovery.h"

# 169 "include/kui/vmu_native_discovery.h" 3 4
_Bool 
# 169 "include/kui/vmu_native_discovery.h"
    kui_vmu_native_discovery_cache_valid(const struct kui_vmu_native_discovery *,
    const void *image,size_t bytes,uint32_t load);
# 181 "include/kui/vmu_native_discovery.h"
struct kui_native_split_start {
    uint32_t bytes,start,heap,maple;
    uint8_t sha256[32];
};
const struct kui_native_split_start *kui_native_split_start(const struct kui_vmu_native_discovery *);






# 191 "include/kui/vmu_native_discovery.h" 3 4
_Bool 
# 191 "include/kui/vmu_native_discovery.h"
    kui_vmu_native_early_p2_calls_valid(const void *image,size_t bytes,
    const struct kui_vmu_native_discovery *,uint32_t heap_call,uint32_t maple_call);




# 196 "include/kui/vmu_native_discovery.h" 3 4
_Bool 
# 196 "include/kui/vmu_native_discovery.h"
    kui_vmu_native_early_p2_layout_call_valid(const void *image,size_t bytes,
    const struct kui_vmu_native_discovery *,uint32_t maple_call);
# 206 "include/kui/vmu_native_discovery.h"

# 206 "include/kui/vmu_native_discovery.h" 3 4
_Bool 
# 206 "include/kui/vmu_native_discovery.h"
    kui_vmu_native_early_p2_form2_call(const void *image,size_t bytes,
    const struct kui_vmu_native_discovery *,uint32_t out[6]);
# 5 "include/kui/vmu_native_runtime.h" 2
# 17 "include/kui/vmu_native_runtime.h"
enum kui_vmu_native_rx_layout {
    KUI_VMU_NATIVE_RX_UNIFORM48=0,
    KUI_VMU_NATIVE_RX_EXPLICIT48=1
};

enum kui_vmu_native_runtime_phase {
    KUI_VMU_NATIVE_BEFORE_SUBMIT=0,


    KUI_VMU_NATIVE_BEFORE_CONSUMER=1
};
enum kui_vmu_native_runtime_result {
    KUI_VMU_NATIVE_RUNTIME_VALID=0,
    KUI_VMU_NATIVE_RUNTIME_INVALID=-1,
    KUI_VMU_NATIVE_RUNTIME_READ=-2,
    KUI_VMU_NATIVE_RUNTIME_POINTER=-3,
    KUI_VMU_NATIVE_RUNTIME_STATE=-4,
    KUI_VMU_NATIVE_RUNTIME_CONFLICT=-5,
    KUI_VMU_NATIVE_RUNTIME_CONTEXT=-6
};





struct kui_vmu_native_runtime_config {
    uint32_t version,bytes;
    uint32_t lease_address,lease_bytes,lease_header_bytes,required_lease_bytes;
    uint32_t gun_flag,timer1_callback,timer2_callback;




    uint32_t rx_layout,rx_base,rx_slots[48u];
};
struct kui_vmu_native_runtime_boundary {
    uint32_t phase,worker_sr,inherited_sr,inherited_pr;
    uint32_t sdk_source_physical,dma_source_physical,dma_bytes;
};
struct kui_vmu_native_runtime_snapshot {
    uint32_t manager,lock,tx_base,rx_base,bank;
    uint32_t sdk_source_physical,dma_source_physical;
    uint32_t lease_guard_physical,lease_guard_bytes;
    uint32_t rx_slots_nonzero;
};



typedef 
# 65 "include/kui/vmu_native_runtime.h" 3 4
       _Bool 
# 65 "include/kui/vmu_native_runtime.h"
            (*kui_vmu_native_runtime_read)(void *context,uint32_t address,
    unsigned width,uint32_t *value);







# 73 "include/kui/vmu_native_runtime.h" 3 4
_Bool 
# 73 "include/kui/vmu_native_runtime.h"
    kui_vmu_native_timer_callback_owned(const struct kui_vmu_native_discovery *,uint32_t);
# 85 "include/kui/vmu_native_runtime.h"
enum kui_vmu_native_runtime_result kui_vmu_native_runtime_check(
    const struct kui_vmu_native_discovery *driver,
    const struct kui_vmu_native_runtime_config *config,
    const struct kui_vmu_native_runtime_boundary *boundary,
    kui_vmu_native_runtime_read read,void *context,
    struct kui_vmu_native_runtime_snapshot *snapshot);
# 6 "include/kui/vmu_native_passive.h" 2
# 1 "include/kui/vmu_native_layout.h" 1
# 29 "include/kui/vmu_native_layout.h"
struct kui_vmu_native_layout {
    uint32_t version,bytes,initializer,initializer_wrapper,initializer_call;
    uint32_t tx_base,rx_layout,rx_base,rx_slots[48u];
    uint32_t gun_flag,timer1_callback,timer2_callback;
    uint32_t inputs,input_array,index_array,indices[24u];
    uint32_t input_values[24u];
};

# 36 "include/kui/vmu_native_layout.h" 3 4
_Bool 
# 36 "include/kui/vmu_native_layout.h"
    kui_vmu_native_layout_discover(const void *image,size_t bytes,
    const struct kui_vmu_native_discovery *,struct kui_vmu_native_layout *);






# 43 "include/kui/vmu_native_layout.h" 3 4
_Bool 
# 43 "include/kui/vmu_native_layout.h"
    kui_vmu_native_discover_layout(const void *image,size_t bytes,uint32_t load,
    struct kui_vmu_native_discovery *,struct kui_vmu_native_layout *);


# 46 "include/kui/vmu_native_layout.h" 3 4
_Bool 
# 46 "include/kui/vmu_native_layout.h"
    kui_vmu_native_discover_layout_prefixed(const void *image,size_t bytes,uint32_t load,
    struct kui_vmu_native_discovery *,struct kui_vmu_native_layout *,
    const struct kui_sha256_prefix *source);
# 118 "include/kui/vmu_native_layout.h"

# 118 "include/kui/vmu_native_layout.h" 3 4
_Bool 
# 118 "include/kui/vmu_native_layout.h"
    kui_vmu_native_layout_bind(const struct kui_vmu_native_layout *,
    const struct kui_vmu_native_discovery *,kui_vmu_native_runtime_read,void *,
    struct kui_vmu_native_runtime_config *);
enum kui_vmu_native_layout_bind_code {
    KUI_VMU_LAYOUT_BIND_OK=0,KUI_VMU_LAYOUT_BIND_ARGUMENT=1,
    KUI_VMU_LAYOUT_BIND_SCHEMA=2,KUI_VMU_LAYOUT_BIND_SPAN=3,
    KUI_VMU_LAYOUT_BIND_ARRAY_LOCATION=4,KUI_VMU_LAYOUT_BIND_ARRAY_CONFLICT=5,
    KUI_VMU_LAYOUT_BIND_INDEX=6,KUI_VMU_LAYOUT_BIND_INPUT_READ=7,
    KUI_VMU_LAYOUT_BIND_INPUT_VALUE=8,KUI_VMU_LAYOUT_BIND_BUFFER_SPAN=9,
    KUI_VMU_LAYOUT_BIND_BUFFER_CONFLICT=10,KUI_VMU_LAYOUT_BIND_SLOT_PROVENANCE=11,
    KUI_VMU_LAYOUT_BIND_MANAGER_READ=12,KUI_VMU_LAYOUT_BIND_MANAGER_VALUE=13,
    KUI_VMU_LAYOUT_BIND_TX_READ=14,KUI_VMU_LAYOUT_BIND_TX_VALUE=15,
    KUI_VMU_LAYOUT_BIND_RX_READ=16,KUI_VMU_LAYOUT_BIND_RX_VALUE=17,
    KUI_VMU_LAYOUT_BIND_SLOT_READ=18,KUI_VMU_LAYOUT_BIND_SLOT_VALUE=19,
    KUI_VMU_LAYOUT_BIND_INPUT_CHANGED=20
};



struct kui_vmu_native_layout_diagnostic {uint32_t code,address,value,expected;};

# 138 "include/kui/vmu_native_layout.h" 3 4
_Bool 
# 138 "include/kui/vmu_native_layout.h"
    kui_vmu_native_layout_bind_checked(const struct kui_vmu_native_layout *,
    const struct kui_vmu_native_discovery *,kui_vmu_native_runtime_read,void *,
    struct kui_vmu_native_runtime_config *,struct kui_vmu_native_layout_diagnostic *);
# 7 "include/kui/vmu_native_passive.h" 2
# 1 "include/kui/native_session.h" 1




# 1 "/home/user/K-UI-NeXT/.deps/sh-elf/lib/gcc/sh-elf/15.2.0/include/stddef.h" 1 3 4
# 6 "include/kui/native_session.h" 2
# 35 "include/kui/native_session.h"
int kui_native_session_descriptor_find(const void *module,size_t bytes,size_t *offset);

# 36 "include/kui/native_session.h" 3 4
_Bool 
# 36 "include/kui/native_session.h"
    kui_native_session_wire_valid(const void *wire,size_t bytes,
# 36 "include/kui/native_session.h" 3 4
                                                                _Bool 
# 36 "include/kui/native_session.h"
                                                                     configured);
uint32_t kui_native_session_crc(const void *wire);
# 8 "include/kui/vmu_native_passive.h" 2





# 1 "include/kui/toy_suite_report_wire.h" 1
# 20 "include/kui/toy_suite_report_wire.h"
# 1 "/home/user/K-UI-NeXT/.deps/sh-elf/lib/gcc/sh-elf/15.2.0/include/stddef.h" 1 3 4
# 21 "include/kui/toy_suite_report_wire.h" 2



struct kui_toy_report_wire {
    uint32_t magic[2],version,bytes,test,lba[2],placeholder_crc[2];
    uint8_t cid[16];
    uint32_t high_capacity,reserved,crc32;
};
_Static_assert(sizeof(struct kui_toy_report_wire)==64,"Toy report wire size");
_Static_assert(
# 30 "include/kui/toy_suite_report_wire.h" 3 4
              __builtin_offsetof (
# 30 "include/kui/toy_suite_report_wire.h"
              struct kui_toy_report_wire
# 30 "include/kui/toy_suite_report_wire.h" 3 4
              , 
# 30 "include/kui/toy_suite_report_wire.h"
              test
# 30 "include/kui/toy_suite_report_wire.h" 3 4
              )
# 30 "include/kui/toy_suite_report_wire.h"
                                                       ==16,"Toy report test offset");
_Static_assert(
# 31 "include/kui/toy_suite_report_wire.h" 3 4
              __builtin_offsetof (
# 31 "include/kui/toy_suite_report_wire.h"
              struct kui_toy_report_wire
# 31 "include/kui/toy_suite_report_wire.h" 3 4
              , 
# 31 "include/kui/toy_suite_report_wire.h"
              lba
# 31 "include/kui/toy_suite_report_wire.h" 3 4
              )
# 31 "include/kui/toy_suite_report_wire.h"
                                                      ==20,"Toy report LBA offset");
_Static_assert(
# 32 "include/kui/toy_suite_report_wire.h" 3 4
              __builtin_offsetof (
# 32 "include/kui/toy_suite_report_wire.h"
              struct kui_toy_report_wire
# 32 "include/kui/toy_suite_report_wire.h" 3 4
              , 
# 32 "include/kui/toy_suite_report_wire.h"
              placeholder_crc
# 32 "include/kui/toy_suite_report_wire.h" 3 4
              )
# 32 "include/kui/toy_suite_report_wire.h"
                                                                  ==28,
    "Toy report placeholder CRC offset");
_Static_assert(
# 34 "include/kui/toy_suite_report_wire.h" 3 4
              __builtin_offsetof (
# 34 "include/kui/toy_suite_report_wire.h"
              struct kui_toy_report_wire
# 34 "include/kui/toy_suite_report_wire.h" 3 4
              , 
# 34 "include/kui/toy_suite_report_wire.h"
              cid
# 34 "include/kui/toy_suite_report_wire.h" 3 4
              )
# 34 "include/kui/toy_suite_report_wire.h"
                                                      ==36,"Toy report CID offset");
_Static_assert(
# 35 "include/kui/toy_suite_report_wire.h" 3 4
              __builtin_offsetof (
# 35 "include/kui/toy_suite_report_wire.h"
              struct kui_toy_report_wire
# 35 "include/kui/toy_suite_report_wire.h" 3 4
              , 
# 35 "include/kui/toy_suite_report_wire.h"
              high_capacity
# 35 "include/kui/toy_suite_report_wire.h" 3 4
              )
# 35 "include/kui/toy_suite_report_wire.h"
                                                                ==52,"Toy report HC offset");
_Static_assert(
# 36 "include/kui/toy_suite_report_wire.h" 3 4
              __builtin_offsetof (
# 36 "include/kui/toy_suite_report_wire.h"
              struct kui_toy_report_wire
# 36 "include/kui/toy_suite_report_wire.h" 3 4
              , 
# 36 "include/kui/toy_suite_report_wire.h"
              reserved
# 36 "include/kui/toy_suite_report_wire.h" 3 4
              )
# 36 "include/kui/toy_suite_report_wire.h"
                                                           ==56,"Toy report reserved offset");
_Static_assert(
# 37 "include/kui/toy_suite_report_wire.h" 3 4
              __builtin_offsetof (
# 37 "include/kui/toy_suite_report_wire.h"
              struct kui_toy_report_wire
# 37 "include/kui/toy_suite_report_wire.h" 3 4
              , 
# 37 "include/kui/toy_suite_report_wire.h"
              crc32
# 37 "include/kui/toy_suite_report_wire.h" 3 4
              )
# 37 "include/kui/toy_suite_report_wire.h"
                                                        ==60,"Toy report CRC offset");
# 14 "include/kui/vmu_native_passive.h" 2


# 1 "include/kui/vmu_durable.h" 1



# 1 "include/kui/vmu_emulation.h" 1




# 1 "/home/user/K-UI-NeXT/.deps/sh-elf/lib/gcc/sh-elf/15.2.0/include/stddef.h" 1 3 4
# 6 "include/kui/vmu_emulation.h" 2
# 15 "include/kui/vmu_emulation.h"
enum kui_vmu_emulation_io_result {
    KUI_VMU_EMU_IO_OK = 0,
    KUI_VMU_EMU_IO_BUSY = 1,
    KUI_VMU_EMU_IO_ERROR = -1
};

struct kui_vmu_emulation_io {
    void *context;
    int (*read_block)(void *context, uint16_t block, uint8_t data[512]);





    int (*commit_block)(void *context, uint16_t block, const uint8_t data[512]);
};




typedef struct kui_vmu_emulation {
    struct kui_vmu_emulation_io io;
    uint8_t staged[512];
    uint16_t staged_block;
    uint16_t committed_block;
    uint16_t read_block;
    uint8_t address;
    uint8_t phases;
    uint8_t active;
    uint8_t committed_valid;
    uint8_t read_valid;
    uint8_t commit_attempted;
    uint8_t killed;
    uint8_t initialized;
} kui_vmu_emulation_t;


int kui_vmu_emulation_init(kui_vmu_emulation_t *state, uint8_t address,
                           const struct kui_vmu_emulation_io *io);


void kui_vmu_emulation_reset(kui_vmu_emulation_t *state);
# 72 "include/kui/vmu_emulation.h"
int kui_vmu_emulation_handle(kui_vmu_emulation_t *state,
                            const uint8_t *request, size_t request_bytes,
                            uint8_t *response, size_t response_capacity,
                            size_t *response_bytes);
# 5 "include/kui/vmu_durable.h" 2
# 1 "include/kui/vmu_store.h" 1



# 1 "/home/user/K-UI-NeXT/.deps/sh-elf/lib/gcc/sh-elf/15.2.0/include/stddef.h" 1 3 4
# 5 "include/kui/vmu_store.h" 2
# 13 "include/kui/vmu_store.h"
enum kui_vmu_store_result {
    KUI_VMU_STORE_OK = 0,
    KUI_VMU_STORE_ARGUMENT = -1,
    KUI_VMU_STORE_MAPPING = -2,
    KUI_VMU_STORE_IO = -3,
    KUI_VMU_STORE_CORRUPT = -4,
    KUI_VMU_STORE_BLOCKED = -5,
    KUI_VMU_STORE_IDENTITY = -6
};
struct kui_vmu_store_extent { uint64_t first_lba; uint32_t sectors; };





struct kui_vmu_store_io {
    void *context;
    int (*read_sector)(void *context,uint64_t lba,void *sector);
    int (*write_sector)(void *context,uint64_t lba,const void *sector);
    int (*sync)(void *context);
};
# 42 "include/kui/vmu_store.h"
struct kui_vmu_store_config {
    uint64_t card_sectors;
    uint8_t image_id[16];
    const struct kui_vmu_store_extent *image_extents;
    size_t image_extent_count;
    const struct kui_vmu_store_extent *journal_extents;
    size_t journal_extent_count;
};



struct kui_vmu_store {
    struct kui_vmu_store_io io;
    struct kui_vmu_store_extent image[16u];
    struct kui_vmu_store_extent journal[16u];
    size_t image_count,journal_count;
    uint64_t card_sectors,sequence;
    uint32_t mapping_crc;
    uint8_t image_id[16];
    uint8_t data[512u];
    uint8_t marker[512u];
    unsigned ready;
};






int kui_vmu_store_open(struct kui_vmu_store *store,
    const struct kui_vmu_store_io *io,const struct kui_vmu_store_config *config);
int kui_vmu_store_read(struct kui_vmu_store *store,unsigned block,void *sector);






int kui_vmu_store_write(struct kui_vmu_store *store,unsigned block,
    const void *sector);
int kui_vmu_store_sync(struct kui_vmu_store *store);




int kui_vmu_store_checkpoint(struct kui_vmu_store *store);
# 6 "include/kui/vmu_durable.h" 2
# 1 "include/kui/vmu_sd_lease.h" 1




struct kui_loader_sd;
enum kui_vmu_sd_lease_result {
    KUI_VMU_SD_LEASE_OK=0,
    KUI_VMU_SD_LEASE_BUSY=1,
    KUI_VMU_SD_LEASE_FAULT=-1
};
# 27 "include/kui/vmu_sd_lease.h"
typedef int (*kui_vmu_sd_transaction)(void *context,struct kui_loader_sd *loan);
# 39 "include/kui/vmu_sd_lease.h"
int kui_vmu_observe_sd_lease(kui_vmu_sd_transaction,void *context);
# 7 "include/kui/vmu_durable.h" 2





struct kui_vmu_durable_extent {uint32_t lba,blocks;};





struct kui_vmu_durable_handoff {
    uint32_t magic,version,bytes,clean_checkpoint;
    uint64_t card_sectors;
    uint32_t high_capacity,base_count,journal_count;
    uint8_t cid[16],image_id[16];
    struct kui_vmu_durable_extent base[16],journal[2];
    uint32_t block_crc[256];
    uint8_t base_sha256[32];
    uint32_t seal;
};
_Static_assert(sizeof(struct kui_vmu_durable_handoff)==1272u,
    "Durable compact handoff ABI");
int kui_vmu_durable_handoff_seal(struct kui_vmu_durable_handoff *);
int kui_vmu_durable_handoff_validate(const struct kui_vmu_durable_handoff *);

enum kui_vmu_durable_result {
    KUI_VMU_DURABLE_HANDLED=1,KUI_VMU_DURABLE_REFUSED=0,
    KUI_VMU_DURABLE_ARGUMENT=-1,KUI_VMU_DURABLE_CAPACITY=-2,
    KUI_VMU_DURABLE_INTERNAL=-3
};
enum kui_vmu_durable_sd_result {
    KUI_VMU_DURABLE_SD_OK=0,KUI_VMU_DURABLE_SD_CONTEXT=1,
    KUI_VMU_DURABLE_SD_IDENTITY=2,KUI_VMU_DURABLE_SD_READ=3,
    KUI_VMU_DURABLE_SD_CRC=4,KUI_VMU_DURABLE_SD_STORE=5,
    KUI_VMU_DURABLE_SD_BUSY=6,KUI_VMU_DURABLE_SD_LEASE=7,
    KUI_VMU_DURABLE_SD_MARKER=8,KUI_VMU_DURABLE_SD_MAPPING=9
};






struct kui_vmu_durable {
    const struct kui_vmu_durable *self;
    struct kui_vmu_durable_handoff handoff;
    struct kui_vmu_store_extent maps[18];
    struct kui_vmu_store store;
    kui_vmu_emulation_t protocol;
    int (*lease)(kui_vmu_sd_transaction,void *);
    kui_vmu_sd_transaction transaction_entry;
    _Alignas(32) uint8_t bounce[512];
    uint32_t started,ready,faulted,bound,handling,inflight,invoked,verified,bound_candidate;
    uint32_t operation,block,pending_crc;
    uint32_t requests,write_phases,commits,reads,refused,commit_attempts,last_block;
    uint32_t sd_reads,sd_busy,sd_faults,cid_checks,last_lba,crc_expected,crc_actual;
    int sd_last_result,last_sd_result,last_store_result,last_lease_result;
};
_Static_assert(sizeof(struct kui_vmu_durable)<=4608u,"Durable worker RAM bound");





int kui_vmu_durable_init_address(struct kui_vmu_durable *,uint8_t address,
    const struct kui_vmu_durable_handoff *,
    int (*lease)(kui_vmu_sd_transaction,void *),kui_vmu_sd_transaction transaction_entry);
int kui_vmu_durable_init(struct kui_vmu_durable *,const struct kui_vmu_durable_handoff *,
    int (*lease)(kui_vmu_sd_transaction,void *),kui_vmu_sd_transaction transaction_entry);



int kui_vmu_durable_transaction(void *context,struct kui_loader_sd *loan);


int kui_vmu_durable_admit(struct kui_vmu_durable *,uint32_t header,uint32_t payload0,uint32_t payload1);






int kui_vmu_durable_handle(struct kui_vmu_durable *,const uint8_t *,size_t,
    uint8_t *,size_t,size_t *);
# 17 "include/kui/vmu_native_passive.h" 2
# 1 "include/kui/vmu_native_exit.h" 1




# 1 "/home/user/K-UI-NeXT/.deps/sh-elf/lib/gcc/sh-elf/15.2.0/include/stddef.h" 1 3 4
# 6 "include/kui/vmu_native_exit.h" 2

# 1 "include/kui/vmu_native_patch.h" 1




# 1 "/home/user/K-UI-NeXT/.deps/sh-elf/lib/gcc/sh-elf/15.2.0/include/stddef.h" 1 3 4
# 6 "include/kui/vmu_native_patch.h" 2
# 26 "include/kui/vmu_native_patch.h"

# 26 "include/kui/vmu_native_patch.h" 3 4
_Bool 
# 26 "include/kui/vmu_native_patch.h"
    kui_vmu_native_patch_no_interior(const void *,size_t,uint32_t load,
    uint32_t begin,uint32_t bytes);
struct kui_vmu_native_patch_window {uint32_t begin,bytes;};





# 33 "include/kui/vmu_native_patch.h" 3 4
_Bool 
# 33 "include/kui/vmu_native_patch.h"
    kui_vmu_native_patch_encode(uint32_t address,uint32_t target,uint16_t out[6]);
# 42 "include/kui/vmu_native_patch.h"

# 42 "include/kui/vmu_native_patch.h" 3 4
_Bool 
# 42 "include/kui/vmu_native_patch.h"
    kui_vmu_native_patch_encode_head(uint32_t address,uint16_t out[4]);


# 44 "include/kui/vmu_native_patch.h" 3 4
_Bool 
# 44 "include/kui/vmu_native_patch.h"
    kui_vmu_native_patch_no_interiors(const void *,size_t,uint32_t load,
    const struct kui_vmu_native_patch_window *,size_t count);
# 8 "include/kui/vmu_native_exit.h" 2
# 97 "include/kui/vmu_native_exit.h"
struct kui_vmu_native_exit {
    uint32_t version,bytes,family,load,image_bytes,count;






    uint32_t entries[4u];
    uint32_t bios_vector_literal;



    union {
        uint32_t exec_thunk;
        struct {uint32_t table;} terminal_dispatch;
    };
    uint32_t cleanup;
};


static inline 
# 118 "include/kui/vmu_native_exit.h" 3 4
             _Bool 
# 118 "include/kui/vmu_native_exit.h"
                  kui_vmu_native_exit_shape_valid(const struct kui_vmu_native_exit *e) {
    if(!e || e->version!=2u || e->bytes!=sizeof(*e)) return 
# 119 "include/kui/vmu_native_exit.h" 3 4
                                                                                    0
# 119 "include/kui/vmu_native_exit.h"
                                                                                         ;
# 131 "include/kui/vmu_native_exit.h"
    enum { THIRD=1u,THUNK=2u,FOURTH=4u,PAIRED=512u,COMPACT=1024u,
        PVRPAIR=2048u,THUNK106=4096u,PAIR48=8192u,THUNK112=16384u


        ,PAIR18=32768u

        };





    static const uint16_t kui_vmu_native_exit_shape_words[]={
        ((uint16_t)((3u)|((FOURTH)<<3)|((FOURTH)<<6)|(0u))),
        ((uint16_t)((3u)|((FOURTH)<<3)|((FOURTH)<<6)|(0u))),
        ((uint16_t)((3u)|((FOURTH)<<3)|((FOURTH)<<6)|(0u))),
        ((uint16_t)((2u)|((THIRD|THUNK|FOURTH)<<3)|((THIRD|THUNK|FOURTH)<<6)|(0u))),
        ((uint16_t)((3u)|((THIRD|THUNK|FOURTH)<<3)|((FOURTH)<<6)|(0u))),
        ((uint16_t)((4u)|((FOURTH)<<3)|((0u)<<6)|(0u))),
        ((uint16_t)((2u)|((THIRD|THUNK|FOURTH)<<3)|((THIRD|THUNK|FOURTH)<<6)|(PAIRED))),
        ((uint16_t)((3u)|((THIRD|FOURTH)<<3)|((FOURTH)<<6)|(PAIRED|COMPACT))),
        ((uint16_t)((3u)|((THIRD|THUNK|FOURTH)<<3)|((THUNK|FOURTH)<<6)|(0u))),
        ((uint16_t)((3u)|((THIRD|THUNK|FOURTH)<<3)|((THUNK|FOURTH)<<6)|(PAIRED))),
        ((uint16_t)((3u)|((THIRD|THUNK|FOURTH)<<3)|((THUNK|FOURTH)<<6)|(PAIRED)))

        ,((uint16_t)((2u)|((THIRD|THUNK|FOURTH)<<3)|((THIRD|THUNK|FOURTH)<<6)|(PVRPAIR))),
        ((uint16_t)((3u)|((THIRD|THUNK|FOURTH)<<3)|((FOURTH)<<6)|(PVRPAIR|THUNK106))),
        ((uint16_t)((3u)|((THIRD|THUNK|FOURTH)<<3)|((FOURTH)<<6)|(PAIRED|THUNK106))),
        ((uint16_t)((4u)|((THIRD|THUNK|FOURTH)<<3)|((0u)<<6)|(PVRPAIR|COMPACT))),
        ((uint16_t)((3u)|((THIRD|THUNK|FOURTH)<<3)|((FOURTH)<<6)|(PAIR48|THUNK106))),
        ((uint16_t)((3u)|((THIRD|THUNK|FOURTH)<<3)|((FOURTH)<<6)|(PVRPAIR|THUNK112))),
        ((uint16_t)((3u)|((THIRD|THUNK|FOURTH)<<3)|((FOURTH)<<6)|(PAIR48|COMPACT))),
        ((uint16_t)((3u)|((THIRD|THUNK|FOURTH)<<3)|((THUNK|FOURTH)<<6)|(PAIR48))),
        ((uint16_t)((4u)|((THIRD|THUNK|FOURTH)<<3)|((THUNK)<<6)|(PAIR48)))

        ,((uint16_t)((2u)|((THIRD|THUNK|FOURTH)<<3)|((THIRD|THUNK|FOURTH)<<6)|(PAIR18)))

        ,((uint16_t)((4u)|((THIRD|THUNK|FOURTH)<<3)|((0u)<<6)|(PAIR48|COMPACT)))
# 181 "include/kui/vmu_native_exit.h"
    };

    uint32_t family=e->family-1u;
    if(family>=sizeof(kui_vmu_native_exit_shape_words)/sizeof(kui_vmu_native_exit_shape_words[0])) return 
# 184 "include/kui/vmu_native_exit.h" 3 4
                                                                                                         0
# 184 "include/kui/vmu_native_exit.h"
                                                                                                              ;
    uint32_t shape=kui_vmu_native_exit_shape_words[family];



    if(e->count!=(shape&7u)) return 
# 189 "include/kui/vmu_native_exit.h" 3 4
                                   0
# 189 "include/kui/vmu_native_exit.h"
                                        ;
    uint32_t zero=(!e->entries[2])|((!e->exec_thunk)<<1)|((!e->entries[3])<<2);
    if((zero&((shape>>3)&7u))!=((shape>>6)&7u)) return 
# 191 "include/kui/vmu_native_exit.h" 3 4
                                                      0
# 191 "include/kui/vmu_native_exit.h"
                                                           ;
    if((shape&PAIRED) && (!e->entries[0] || e->entries[1]!=e->entries[0]+8u)) return 
# 192 "include/kui/vmu_native_exit.h" 3 4
                                                                                    0
# 192 "include/kui/vmu_native_exit.h"
                                                                                         ;

    if((shape&PVRPAIR) && (!e->entries[0] || e->entries[1]!=e->entries[0]+54u)) return 
# 194 "include/kui/vmu_native_exit.h" 3 4
                                                                                      0
# 194 "include/kui/vmu_native_exit.h"
                                                                                           ;
    if((shape&PAIR48) && (!e->entries[0] || e->entries[1]!=e->entries[0]+48u)) return 
# 195 "include/kui/vmu_native_exit.h" 3 4
                                                                                     0
# 195 "include/kui/vmu_native_exit.h"
                                                                                          ;
    if((shape&THUNK106) && e->exec_thunk!=e->entries[2]+106u) return 
# 196 "include/kui/vmu_native_exit.h" 3 4
                                                                    0
# 196 "include/kui/vmu_native_exit.h"
                                                                         ;
    if((shape&THUNK112) && e->exec_thunk!=e->entries[2]+112u) return 
# 197 "include/kui/vmu_native_exit.h" 3 4
                                                                    0
# 197 "include/kui/vmu_native_exit.h"
                                                                         ;

    if((shape&PAIR18) && (!e->entries[0] || e->entries[1]!=e->entries[0]+18u)) return 
# 199 "include/kui/vmu_native_exit.h" 3 4
                                                                                     0
# 199 "include/kui/vmu_native_exit.h"
                                                                                          ;


    return !(shape&COMPACT) || e->exec_thunk==e->entries[2]+76u;
}


static inline uint32_t kui_vmu_native_exit_window(const struct kui_vmu_native_exit *e,unsigned i) {
    return (e->family==7u ||
        e->family==8u ||
        e->family==10u ||
        e->family==11u

        || e->family==14u







        ) && !i?8u:12u;
}
# 230 "include/kui/vmu_native_exit.h"
static inline 
# 230 "include/kui/vmu_native_exit.h" 3 4
             _Bool 
# 230 "include/kui/vmu_native_exit.h"
                  kui_vmu_native_exit_hooked(const struct kui_vmu_native_exit *e,unsigned i) {
    return i>=2u || (i==0u && kui_vmu_native_exit_window(e,0u)!=8u);
}
# 257 "include/kui/vmu_native_exit.h"

# 257 "include/kui/vmu_native_exit.h" 3 4
_Bool 
# 257 "include/kui/vmu_native_exit.h"
    kui_vmu_native_exit_discover(const void *image,size_t bytes,uint32_t load,
    struct kui_vmu_native_exit *out);




# 262 "include/kui/vmu_native_exit.h" 3 4
_Bool 
# 262 "include/kui/vmu_native_exit.h"
    kui_vmu_native_exit_literal_pool_valid(const void *,size_t,const struct kui_vmu_native_exit *);






# 268 "include/kui/vmu_native_exit.h" 3 4
_Bool 
# 268 "include/kui/vmu_native_exit.h"
    kui_vmu_native_exit_discover_guarded(const void *image,size_t bytes,uint32_t load,
    const struct kui_vmu_native_patch_window *additional,size_t count,
    struct kui_vmu_native_exit *out);
# 18 "include/kui/vmu_native_passive.h" 2
# 32 "include/kui/vmu_native_passive.h"
enum kui_vmu_native_diagnostics {
    KUI_VMU_NATIVE_DIAGNOSTICS_NORMAL = 0,
    KUI_VMU_NATIVE_DIAGNOSTICS_PROFILE = 1,
    KUI_VMU_NATIVE_DIAGNOSTICS_HOOKS_ONLY = 2,
    KUI_VMU_NATIVE_DIAGNOSTICS_RAW_CHAIN = 3,
    KUI_VMU_NATIVE_DIAGNOSTICS_EVOLUTION_TRACE = 4,
    KUI_VMU_NATIVE_DIAGNOSTICS_READER_ONLY = 5
};
# 76 "include/kui/vmu_native_passive.h"
struct kui_vmu_native_passive_exports {
    uint32_t magic,version,bytes,arm,submit_hook,complete_hook,terminal;
    uint32_t bss_begin,bss_end,stack_bottom,stack_top,memory_end;
    uint32_t resume_cell,consumer_cell;

    uint32_t release_hook,release_resume_cell;




    uint32_t sd_transaction,runtime_fault_hook,allocation_failure_hook,trace_exports;

};

_Static_assert(sizeof(struct kui_vmu_native_passive_exports)==80u,"Persistent worker exports ABI");



struct kui_vmu_native_passive_config {
    uint32_t version,bytes,tx_base;
    struct kui_vmu_native_discovery driver;
    struct kui_vmu_native_heap_lease lease;
    struct kui_vmu_native_layout layout;
    struct kui_vmu_native_runtime_config runtime;
    uint32_t display[14];

    struct kui_vmu_durable_handoff durable;
    uint32_t sd_lease,low_terminal,low_heap_hook;
    struct kui_vmu_native_exit exits;
    uint32_t diagnostics;

    struct kui_toy_report_wire toy_report;







};




_Static_assert(sizeof(struct kui_vmu_native_passive_config)==2368u,"Toy report worker config ABI");





struct kui_vmu_native_passive_frame {
    uint32_t gbr,macl,mach,pr,r14,r13,r12,r11,r10,r9,r8,r7,r6,r5,r4,r3,r2,sr,r1;
};
_Static_assert(sizeof(struct kui_vmu_native_passive_frame)==76u,"Passive frame ABI");
int kui_vmu_native_passive_arm(const struct kui_vmu_native_passive_config *,void *unused);
# 140 "include/kui/vmu_native_passive.h"
void kui_vmu_native_passive_submit(const struct kui_vmu_native_passive_frame *);
void kui_vmu_native_passive_complete(const struct kui_vmu_native_passive_frame *);
void kui_vmu_native_passive_terminal(void) __attribute__((noreturn));



void kui_vmu_native_runtime_fault_hook(uint32_t,uint32_t,uint32_t,uint32_t) __attribute__((noreturn));
void kui_vmu_native_allocation_failure_hook(void) __attribute__((noreturn));
void kui_vmu_native_runtime_fault(uint32_t,uint32_t,uint32_t,uint32_t) __attribute__((noreturn));
# 8 "src/loader/vmu_native_passive.c" 2



# 1 "include/kui/vmu_native_background.h" 1





# 1 "include/kui/native_readahead_layout.h" 1
# 205 "include/kui/native_readahead_layout.h"
_Static_assert(0x13000UL==0x13000UL &&
    0x47000UL==(0?0x37000UL:0x47000UL),
    "Test 103's front page lies in front of the header at 0x13000 of the 0x47000 lease (CART: 0x37000)");
# 216 "include/kui/native_readahead_layout.h"
_Static_assert(0x13000UL +0x6900UL==0x19900UL,
    "Auxiliary initialized bytes stop before its private stack");
_Static_assert(0x13000UL +0x7000UL==0x1a000UL &&
    0x1a000UL==0x1a000UL,
    "Auxiliary stack and cache are adjacent disjoint spans");
_Static_assert(0x1a000UL +0x2d000UL==0x47000UL,
    "The complete cache ends at the exact compact lease boundary");
# 7 "include/kui/vmu_native_background.h" 2
# 1 "include/kui/native_dual_reader.h" 1






# 1 "include/kui/native_isolation.h" 1
# 8 "include/kui/native_dual_reader.h" 2







# 1 "include/kui/retail_image.h" 1



# 1 "include/kui/game_image.h" 1




# 1 "/home/user/K-UI-NeXT/.deps/sh-elf/lib/gcc/sh-elf/15.2.0/include/stddef.h" 1 3 4
# 6 "include/kui/game_image.h" 2


# 1 "include/kui/zso.h" 1



# 1 "/home/user/K-UI-NeXT/.deps/sh-elf/lib/gcc/sh-elf/15.2.0/include/stddef.h" 1 3 4
# 5 "include/kui/zso.h" 2
# 17 "include/kui/zso.h"
enum kui_zso_codec { KUI_ZSO_LZ4 = 0, KUI_ZSO_LZO1X = 1 };







enum kui_zso_result {
    KUI_ZSO_OK, KUI_ZSO_INVALID, KUI_ZSO_UNSUPPORTED,
    KUI_ZSO_IO, KUI_ZSO_CANCELLED, KUI_ZSO_RANGE
};




struct kui_zso_info {
    uint32_t file_bytes, total_bytes, block_count, index_bytes;
    uint8_t shift, codec;
};





typedef enum kui_zso_result (*kui_zso_read_fn)(void *context, uint32_t offset,
                                            void *out, size_t size);


enum kui_zso_result kui_zso_header_parse(const uint8_t header[24u],
                                       uint64_t file_bytes, struct kui_zso_info *info);




enum kui_zso_result kui_zso_header_parse_codec(const uint8_t header[24u],
    uint64_t file_bytes, enum kui_zso_codec codec, struct kui_zso_info *info);


enum kui_zso_result kui_zso_validate_index(const struct kui_zso_info *info,
                                          kui_zso_read_fn read, void *context);





enum kui_zso_result kui_zso_read_block(const struct kui_zso_info *info,
                                     uint32_t block, kui_zso_read_fn read,
                                     void *context, uint8_t out[2048u]);
const char *kui_zso_result_name(enum kui_zso_result result);
# 9 "include/kui/game_image.h" 2
# 26 "include/kui/game_image.h"
enum kui_game_result {
    KUI_GAME_OK, KUI_GAME_INVALID, KUI_GAME_SYNTAX, KUI_GAME_UNSUPPORTED,
    KUI_GAME_NOT_FOUND, KUI_GAME_IO, KUI_GAME_CANCELLED, KUI_GAME_FILE_SIZE,
    KUI_GAME_OVERLAP, KUI_GAME_RANGE, KUI_GAME_GAP, KUI_GAME_AUDIO,
    KUI_GAME_MODE
};







struct kui_game_file_ops {
    void *ctx;
    enum kui_game_result (*stat)(void *ctx, const char *name, uint64_t *bytes);
    enum kui_game_result (*read)(void *ctx, const char *name, uint64_t offset,
                                 void *out, size_t size);
};

struct kui_game_image_track {
    uint32_t start_lba, end_lba;
    unsigned number, control;
    unsigned sector_bytes;
    unsigned sector_mode;
    unsigned data_offset;
    uint64_t file_bytes;
    uint64_t file_offset;
    char name[128u];
};

enum kui_game_image_format {
    KUI_GAME_IMAGE_GDI, KUI_GAME_IMAGE_ISO, KUI_GAME_IMAGE_CUE,
    KUI_GAME_IMAGE_CDI, KUI_GAME_IMAGE_RAW, KUI_GAME_IMAGE_ZSO
};

struct kui_game_image {
    struct kui_game_file_ops files;
    unsigned count;
    enum kui_game_image_format format;
    uint32_t data_lba;
    
# 67 "include/kui/game_image.h" 3 4
   _Bool 
# 67 "include/kui/game_image.h"
        scrambled;
    
# 68 "include/kui/game_image.h" 3 4
   _Bool 
# 68 "include/kui/game_image.h"
        cd_image;



    
# 72 "include/kui/game_image.h" 3 4
   _Bool 
# 72 "include/kui/game_image.h"
        compressed;
    struct kui_zso_info zso;
    struct kui_game_image_track tracks[99u];
};


enum kui_game_audio_class {
    KUI_GAME_AUDIO_NONE, KUI_GAME_AUDIO_GD_LOW_DENSITY_ONLY,
    KUI_GAME_AUDIO_GD_HIGH_DENSITY, KUI_GAME_AUDIO_CD,
    KUI_GAME_AUDIO_UNKNOWN
};

struct kui_game_audio_info {
    enum kui_game_audio_class classification;
    unsigned audio_tracks;
    unsigned candidate_tracks;
    unsigned warning_tracks;
};

enum kui_game_sector_format { KUI_GAME_SECTOR_RAW, KUI_GAME_SECTOR_MODE1 };





enum kui_game_result kui_game_image_open(const void *gdi, size_t size,
    const struct kui_game_file_ops *files, struct kui_game_image *out);




enum kui_game_result kui_game_gdi_layout(const void *gdi,size_t size,struct kui_game_image *out);







enum kui_game_result kui_game_image_open_named(const char *name,
    const struct kui_game_file_ops *files, struct kui_game_image *out);


enum kui_game_result kui_game_image_open_named_codec(const char *name,
    const struct kui_game_file_ops *files, enum kui_zso_codec codec,
    struct kui_game_image *out);



# 120 "include/kui/game_image.h" 3 4
_Bool 
# 120 "include/kui/game_image.h"
    kui_game_image_name_supported(const char *name);
const char *kui_game_image_format_name(enum kui_game_image_format format);
# 131 "include/kui/game_image.h"
enum kui_game_result kui_game_image_audio_info(const struct kui_game_image *image,
    struct kui_game_audio_info *out);




enum kui_game_result kui_game_image_check(const struct kui_game_image *image,
    uint32_t lba, uint32_t count, enum kui_game_sector_format format);
# 151 "include/kui/game_image.h"
enum kui_game_result kui_game_image_read(const struct kui_game_image *image,
    uint32_t lba, uint32_t count, enum kui_game_sector_format format,
    void *out, size_t size);

const char *kui_game_result_name(enum kui_game_result result);
# 5 "include/kui/retail_image.h" 2
# 1 "include/kui/gd_service.h" 1
# 13 "include/kui/gd_service.h"
enum kui_gd_function {
    KUI_GD_REQUEST = 0, KUI_GD_CHECK = 1, KUI_GD_EXEC = 2,
    KUI_GD_INIT = 3, KUI_GD_DRIVE = 4, KUI_GD_DMA_CALLBACK = 5,
    KUI_GD_DMA_TRANSFER = 6, KUI_GD_DMA_CHECK = 7, KUI_GD_ABORT = 8,
    KUI_GD_RESET = 9, KUI_GD_DATATYPE = 10, KUI_GD_PIO_CALLBACK = 11,
    KUI_GD_PIO_TRANSFER = 12, KUI_GD_PIO_CHECK = 13
};
enum kui_gd_command {
    KUI_GD_PIOREAD = 16, KUI_GD_DMAREAD = 17, KUI_GD_GETTOC2 = 19,
    KUI_GD_COMMAND_INIT = 24, KUI_GD_NOP = 29, KUI_GD_STOP = 33
};
enum kui_gd_status {
    KUI_GD_FAILED = -1, KUI_GD_NOT_FOUND = 0,
    KUI_GD_PROCESSING = 1, KUI_GD_COMPLETED = 2
};


enum kui_gd_error {
    KUI_GD_ERROR_NONE, KUI_GD_ERROR_IO, KUI_GD_ERROR_CANCELLED,
    KUI_GD_ERROR_MEMORY, KUI_GD_ERROR_UNAVAILABLE
};
struct kui_gd_track {
    uint32_t number, control, start_lba, end_lba;
};
struct kui_gd_ops {
    void *context;



    uint8_t *(*map)(void *, uint32_t address, uint32_t bytes, int writing);


    int (*check)(void *, uint32_t lba, uint32_t count, uint32_t sector_bytes);
    int (*read)(void *, uint32_t lba, uint32_t count, uint32_t sector_bytes,
                void *output);
};
struct kui_gd_service {
    struct kui_gd_ops ops;
    struct kui_gd_track tracks[99u];
    uint32_t track_count, guest_begin, guest_end;
    uint32_t sector_part, track_type, sector_bytes;
    uint32_t token, command, lba, count, destination, area, request_bytes;
    uint32_t completed_bytes, error, pending, executing, initialized;
    int32_t status;
};




int kui_gd_service_init(struct kui_gd_service *, const struct kui_gd_track *,
    uint32_t count, const struct kui_gd_ops *, uint32_t guest_begin,
    uint32_t guest_end);
# 82 "include/kui/gd_service.h"
int32_t kui_gd_service_dispatch(struct kui_gd_service *, uint32_t r4,
    uint32_t r5, uint32_t r6, uint32_t r7);
# 6 "include/kui/retail_image.h" 2
# 1 "include/kui/storage.h" 1






enum kui_storage_transport {
    KUI_STORAGE_SCIF = 0,
    KUI_STORAGE_SCI = 1,
    KUI_STORAGE_IDE = 2,
    KUI_STORAGE_AUTO = 3
};
# 7 "include/kui/retail_image.h" 2
# 1 "/home/user/K-UI-NeXT/.deps/sh-elf/lib/gcc/sh-elf/15.2.0/include/stddef.h" 1 3 4
# 8 "include/kui/retail_image.h" 2
# 44 "include/kui/retail_image.h"
enum kui_retail_reader { KUI_RETAIL_READER_STANDARD, KUI_RETAIL_READER_ASYNC,
    KUI_RETAIL_READER_ASYNC_EAGER };
# 54 "include/kui/retail_image.h"
# 1 "include/kui/native_map_capacity.h" 1
# 22 "include/kui/native_map_capacity.h"
# 1 "/home/user/K-UI-NeXT/.deps/sh-elf/lib/gcc/sh-elf/15.2.0/include/stddef.h" 1 3 4
# 23 "include/kui/native_map_capacity.h" 2

# 1 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/string.h" 1 3
# 10 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/string.h" 3
# 1 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/_ansi.h" 1 3
# 10 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/_ansi.h" 3
# 1 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/newlib.h" 1 3
# 10 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/newlib.h" 3
# 1 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/_newlib_version.h" 1 3
# 11 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/newlib.h" 2 3
# 11 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/_ansi.h" 2 3
# 1 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/sys/config.h" 1 3



# 1 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/machine/ieeefp.h" 1 3
# 5 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/sys/config.h" 2 3
# 1 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/sys/features.h" 1 3
# 6 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/sys/config.h" 2 3
# 12 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/_ansi.h" 2 3
# 11 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/string.h" 2 3
# 1 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/sys/reent.h" 1 3
# 13 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/sys/reent.h" 3
# 1 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/_ansi.h" 1 3
# 14 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/sys/reent.h" 2 3
# 1 "/home/user/K-UI-NeXT/.deps/sh-elf/lib/gcc/sh-elf/15.2.0/include/stddef.h" 1 3 4
# 15 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/sys/reent.h" 2 3
# 1 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/sys/cdefs.h" 1 3
# 45 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/sys/cdefs.h" 3
# 1 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/machine/_default_types.h" 1 3
# 41 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/machine/_default_types.h" 3

# 41 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/machine/_default_types.h" 3
typedef signed char __int8_t;

typedef unsigned char __uint8_t;
# 55 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/machine/_default_types.h" 3
typedef short int __int16_t;

typedef short unsigned int __uint16_t;
# 77 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/machine/_default_types.h" 3
typedef long int __int32_t;

typedef long unsigned int __uint32_t;
# 103 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/machine/_default_types.h" 3
typedef long long int __int64_t;

typedef long long unsigned int __uint64_t;
# 134 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/machine/_default_types.h" 3
typedef signed char __int_least8_t;

typedef unsigned char __uint_least8_t;
# 160 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/machine/_default_types.h" 3
typedef short int __int_least16_t;

typedef short unsigned int __uint_least16_t;
# 182 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/machine/_default_types.h" 3
typedef long int __int_least32_t;

typedef long unsigned int __uint_least32_t;
# 200 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/machine/_default_types.h" 3
typedef long long int __int_least64_t;

typedef long long unsigned int __uint_least64_t;
# 214 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/machine/_default_types.h" 3
typedef long long int __intmax_t;







typedef long long unsigned int __uintmax_t;







typedef int __intptr_t;

typedef unsigned int __uintptr_t;
# 46 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/sys/cdefs.h" 2 3

# 1 "/home/user/K-UI-NeXT/.deps/sh-elf/lib/gcc/sh-elf/15.2.0/include/stddef.h" 1 3 4
# 48 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/sys/cdefs.h" 2 3
# 16 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/sys/reent.h" 2 3
# 1 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/sys/_types.h" 1 3
# 24 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/sys/_types.h" 3
# 1 "/home/user/K-UI-NeXT/.deps/sh-elf/lib/gcc/sh-elf/15.2.0/include/stddef.h" 1 3 4
# 374 "/home/user/K-UI-NeXT/.deps/sh-elf/lib/gcc/sh-elf/15.2.0/include/stddef.h" 3 4
typedef unsigned int wint_t;
# 25 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/sys/_types.h" 2 3


# 1 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/machine/_types.h" 1 3
# 28 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/sys/_types.h" 2 3


typedef long __blkcnt_t;



typedef long __blksize_t;



typedef __uint64_t __fsblkcnt_t;



typedef __uint32_t __fsfilcnt_t;



typedef long _off_t;





typedef int __pid_t;



typedef short __dev_t;



typedef unsigned short __uid_t;


typedef unsigned short __gid_t;



typedef __uint32_t __id_t;





typedef unsigned long __ino_t;
# 90 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/sys/_types.h" 3
typedef __uint32_t __mode_t;





__extension__ typedef long long _off64_t;





typedef _off_t __off_t;


typedef _off64_t __loff_t;


typedef long __key_t;







typedef long _fpos_t;
# 131 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/sys/_types.h" 3
typedef unsigned int __size_t;
# 147 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/sys/_types.h" 3
typedef signed int _ssize_t;
# 158 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/sys/_types.h" 3
typedef _ssize_t __ssize_t;



typedef struct
{
  int __count;
  union
  {
    wint_t __wch;
    unsigned char __wchb[4];
  } __value;
} _mbstate_t;




typedef void *_iconv_t;






typedef unsigned long __clock_t;






typedef __int_least64_t __time_t;





typedef unsigned long __clockid_t;


typedef long __daddr_t;



typedef unsigned long __timer_t;


typedef __uint8_t __sa_family_t;



typedef __uint32_t __socklen_t;


typedef int __nl_item;
typedef unsigned short __nlink_t;
typedef long __suseconds_t;
typedef unsigned long __useconds_t;







typedef __builtin_va_list __va_list;
# 17 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/sys/reent.h" 2 3






typedef unsigned long __ULong;
# 35 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/sys/reent.h" 3
# 1 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/sys/lock.h" 1 3
# 23 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/sys/lock.h" 3




typedef struct {
    void* owner;
    int nest;
    volatile int lock;
} __newlib_recursive_lock_t;



typedef volatile int __newlib_lock_t;


typedef unsigned long int _COND_T;
typedef __newlib_lock_t _LOCK_T;
typedef __newlib_recursive_lock_t _LOCK_RECURSIVE_T;
# 55 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/sys/lock.h" 3
void __newlib_lock_init(__newlib_lock_t*);
void __newlib_lock_close(__newlib_lock_t*);
void __newlib_lock_acquire(__newlib_lock_t*);
int __newlib_lock_try_acquire(__newlib_lock_t*);
void __newlib_lock_release(__newlib_lock_t*);

void __newlib_lock_init_recursive(__newlib_recursive_lock_t*);
void __newlib_lock_close_recursive(__newlib_recursive_lock_t*);
void __newlib_lock_acquire_recursive(__newlib_recursive_lock_t*);
int __newlib_lock_try_acquire_recursive(__newlib_recursive_lock_t*);
void __newlib_lock_release_recursive(__newlib_recursive_lock_t*);




# 36 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/sys/reent.h" 2 3
typedef _LOCK_RECURSIVE_T _flock_t;







struct _reent;

struct __locale_t;






struct _Bigint
{
  struct _Bigint *_next;
  int _k, _maxwds, _sign, _wds;
  __ULong _x[1];
};


struct __tm
{
  int __tm_sec;
  int __tm_min;
  int __tm_hour;
  int __tm_mday;
  int __tm_mon;
  int __tm_year;
  int __tm_wday;
  int __tm_yday;
  int __tm_isdst;
};







struct _on_exit_args {
 void * _fnargs[32];
 void * _dso_handle[32];

 __ULong _fntypes;


 __ULong _is_cxa;
};
# 99 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/sys/reent.h" 3
struct _atexit {
 struct _atexit *_next;
 int _ind;

 void (*_fns[32])(void);
        struct _on_exit_args _on_exit_args;
};
# 116 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/sys/reent.h" 3
struct __sbuf {
 unsigned char *_base;
 int _size;
};
# 153 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/sys/reent.h" 3
struct __sFILE {
  unsigned char *_p;
  int _r;
  int _w;
  short _flags;
  short _file;
  struct __sbuf _bf;
  int _lbfsize;






  void * _cookie;

  int (*_read) (struct _reent *, void *,
        char *, int);
  int (*_write) (struct _reent *, void *,
         const char *,
         int);
  _fpos_t (*_seek) (struct _reent *, void *, _fpos_t, int);
  int (*_close) (struct _reent *, void *);


  struct __sbuf _ub;
  unsigned char *_up;
  int _ur;


  unsigned char _ubuf[3];
  unsigned char _nbuf[1];


  struct __sbuf _lb;


  int _blksize;
  _off_t _offset;


  struct _reent *_data;



  _flock_t _lock;

  _mbstate_t _mbstate;
  int _flags2;
};
# 270 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/sys/reent.h" 3
typedef struct __sFILE __FILE;



extern __FILE __sf[3];

struct _glue
{
  struct _glue *_next;
  int _niobs;
  __FILE *_iobs;
};

extern struct _glue __sglue;
# 306 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/sys/reent.h" 3
struct _rand48 {
  unsigned short _seed[3];
  unsigned short _mult[3];
  unsigned short _add;




};
# 580 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/sys/reent.h" 3
struct _reent
{
  int _errno;




  __FILE *_stdin, *_stdout, *_stderr;

  int _inc;
  char _emergency[25];




  struct __locale_t *_locale;





  void (*__cleanup) (struct _reent *);


  struct _Bigint *_result;
  int _result_k;
  struct _Bigint *_p5s;
  struct _Bigint **_freelist;


  int _cvtlen;
  char *_cvtbuf;

  union
    {
      struct
        {



          char * _strtok_last;
          char _asctime_buf[26];
          struct __tm _localtime_buf;
          int _gamma_signgam;
          __extension__ unsigned long long _rand_next;
          struct _rand48 _r48;
          _mbstate_t _mblen_state;
          _mbstate_t _mbtowc_state;
          _mbstate_t _wctomb_state;
          char _l64a_buf[8];
          char _signal_buf[24];
          int _getdate_err;
          _mbstate_t _mbrlen_state;
          _mbstate_t _mbrtowc_state;
          _mbstate_t _mbsrtowcs_state;
          _mbstate_t _wcrtomb_state;
          _mbstate_t _wcsrtombs_state;
   int _h_errno;
# 653 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/sys/reent.h" 3
        } _reent;







    } _new;







  void (**_sig_func)(int);
};
# 805 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/sys/reent.h" 3
extern struct _reent *_impure_ptr ;





extern struct _reent _impure_data ;
# 925 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/sys/reent.h" 3
extern struct _atexit *__atexit;
extern struct _atexit __atexit0;

extern void (*__stdio_exit_handler) (void);

void _reclaim_reent (struct _reent *);

extern int _fwalk_sglue (struct _reent *, int (*)(struct _reent *, __FILE *),
    struct _glue *);
# 12 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/string.h" 2 3





# 1 "/home/user/K-UI-NeXT/.deps/sh-elf/lib/gcc/sh-elf/15.2.0/include/stddef.h" 1 3 4
# 18 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/string.h" 2 3
# 27 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/string.h" 3


void * memchr (const void *, int, size_t);
int memcmp (const void *, const void *, size_t);
void * memcpy (void *restrict, const void *restrict, size_t);
void * memmove (void *, const void *, size_t);
void * memset (void *, int, size_t);
char *strcat (char *restrict, const char *restrict);
char *strchr (const char *, int);
int strcmp (const char *, const char *);
int strcoll (const char *, const char *);
char *strcpy (char *restrict, const char *restrict);
size_t strcspn (const char *, const char *);
char *strerror (int);
size_t strlen (const char *);
char *strncat (char *restrict, const char *restrict, size_t);
int strncmp (const char *, const char *, size_t);
char *strncpy (char *restrict, const char *restrict, size_t);
char *strpbrk (const char *, const char *);
char *strrchr (const char *, int);
size_t strspn (const char *, const char *);
char *strstr (const char *, const char *);

char *strtok (char *restrict, const char *restrict);

size_t strxfrm (char *restrict, const char *restrict, size_t);
# 88 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/string.h" 3
char *_strdup_r (struct _reent *, const char *);



char *_strndup_r (struct _reent *, const char *, size_t);
# 114 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/string.h" 3
char * _strerror_r (struct _reent *, int, int, int *);
# 177 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/string.h" 3
# 1 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/sys/string.h" 1 3
# 178 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/string.h" 2 3


# 25 "include/kui/native_map_capacity.h" 2


# 26 "include/kui/native_map_capacity.h"
static inline unsigned kui_native_map_capacity(const void *module,size_t bytes) {
    static const uint8_t empty[16]={0};
    if(!module || bytes<0x160 +16)return 0;
    const uint8_t *record=(const uint8_t *)module+0x160;
    if(!memcmp(record,empty,sizeof(empty)))return 64;
    const unsigned slots=record[12];





    static const uint8_t version[4]={1,0,0,0};
    if(memcmp(record,"KUINMP01",8u) || memcmp(record+8u,version,sizeof(version)) ||
       record[13] || record[14] || record[15])return 0;
    return slots==160 || slots==128 ? slots : 0;
}
# 55 "include/kui/retail_image.h" 2
# 88 "include/kui/retail_image.h"
_Static_assert(160 == 160 &&
    160u == 160,
    "The native map record must match both decoder admission and resident capacity");
# 104 "include/kui/retail_image.h"
struct kui_retail_track {
    uint32_t start_lba, end_lba;
    uint16_t first_extent;
    uint8_t extent_count;
    uint8_t control;
};







static inline uint32_t kui_retail_track_control(const struct kui_retail_track *t) {
    return t->control & 4u;
}
static inline uint32_t kui_retail_track_first_extent(const struct kui_retail_track *t) {
    return t->first_extent & 255u;
}
static inline uint32_t kui_retail_track_file_offset(const struct kui_retail_track *t) {
    return (t->first_extent >> 8) | ((t->control & 0x08u) << 5);
}
static inline uint32_t kui_retail_track_sector_bytes(const struct kui_retail_track *t) {
    return (t->control & 0x80u) ? 2048u :
        (t->control & 0x20u) ? 2336u :
        (t->control & 0x10u) ? 2448u : 2352u;
}
static inline uint32_t kui_retail_track_header_bytes(const struct kui_retail_track *t) {
    return (t->control & 0x80u) ? 0u :
        (t->control & 0x20u) ? 8u :
        (t->control & 0x40u) ? 24u : 16u;
}



struct kui_retail_extent { uint32_t file_block, card_lba, blocks; };
union kui_retail_slot {
    struct kui_retail_track track;
    struct kui_retail_extent extent;
};
_Static_assert(sizeof(union kui_retail_slot) == 12u, "retail map slot size");
_Static_assert(99u <= 99u, "GD track numbers");
struct kui_retail_manifest {
    uint64_t card_sectors, partition_start, partition_end;
    uint32_t track_count, extent_count, session_lba, boot_lba, boot_bytes;
    uint32_t storage_transport;
    uint32_t reader;
    uint32_t flags;



    uint32_t boot_crc32, ip_crc32, gdi_crc32;
    char title[128], product[16], bootfile[24], region[16];
    union kui_retail_slot slots[160u];
};
# 167 "include/kui/retail_image.h"
enum kui_game_result kui_retail_manifest_validate(const struct kui_retail_manifest *);
enum kui_game_result kui_retail_manifest_encode(const struct kui_retail_manifest *,
    uint8_t out[4096u]);





enum kui_game_result kui_retail_manifest_encode_capacity(const struct kui_retail_manifest *,
    uint8_t out[4096u], uint32_t async_slots);
enum kui_game_result kui_retail_manifest_decode(
    const uint8_t wire[4096u], struct kui_retail_manifest *);
uint32_t kui_retail_crc32(uint32_t previous, const void *, size_t);





typedef int (*kui_retail_read_block)(void *, uint32_t, uint8_t[512]);
# 197 "include/kui/retail_image.h"
typedef int (*kui_retail_read_run)(void *, uint32_t lba, uint32_t available,
                                  uint8_t[512]);
struct kui_retail_image {
    const struct kui_retail_manifest *manifest;
    kui_retail_read_block read_block;
    kui_retail_read_run read_run;
    void *context;
    uint32_t blocks_read, cached_lba, cache_valid;


    _Alignas(32) uint8_t block[512];
};
_Static_assert(
# 209 "include/kui/retail_image.h" 3 4
              __builtin_offsetof (
# 209 "include/kui/retail_image.h"
              struct kui_retail_image
# 209 "include/kui/retail_image.h" 3 4
              , 
# 209 "include/kui/retail_image.h"
              block
# 209 "include/kui/retail_image.h" 3 4
              ) 
# 209 "include/kui/retail_image.h"
                                                       % 32u == 0,
               "retail sector must begin on its own cache line");
enum kui_game_result kui_retail_image_init(struct kui_retail_image *,
    const struct kui_retail_manifest *, kui_retail_read_block, void *);
enum kui_game_result kui_retail_image_check(const struct kui_retail_manifest *,
    uint32_t lba, uint32_t count, enum kui_game_sector_format);



enum kui_game_result kui_retail_image_check_validated(const struct kui_retail_manifest *,
    uint32_t lba, uint32_t count, enum kui_game_sector_format);
# 231 "include/kui/retail_image.h"
enum kui_game_result kui_retail_image_read(struct kui_retail_image *,
    uint32_t lba, uint32_t count, enum kui_game_sector_format, void *, size_t);





enum kui_game_result kui_retail_image_read_part(struct kui_retail_image *,
    uint32_t lba, uint32_t skip, uint32_t bytes, enum kui_game_sector_format, void *out);







enum kui_retail_header {
    KUI_RETAIL_HEADER_OK, KUI_RETAIL_HEADER_SYNC, KUI_RETAIL_HEADER_MODE,
    KUI_RETAIL_HEADER_ADDRESS
};
enum kui_retail_header kui_retail_sector_header(const uint8_t raw[2352u],
    uint32_t lba);
# 16 "include/kui/native_dual_reader.h" 2


# 1 "/home/user/K-UI-NeXT/.deps/sh-elf/lib/gcc/sh-elf/15.2.0/include/stddef.h" 1 3 4
# 19 "include/kui/native_dual_reader.h" 2
# 44 "include/kui/native_dual_reader.h"
struct kui_native_dual_capability {
    uint32_t magic0,magic1,version,bytes,new_reader,legacy_reader,lease_bytes,flags;
};
_Static_assert(sizeof(struct kui_native_dual_capability)==32u,
    "Dual reader capability wire ABI");
static inline uint32_t kui_native_dual_u32(const volatile uint8_t *p) {
    return (uint32_t)p[0]|(uint32_t)p[1]<<8|(uint32_t)p[2]<<16|(uint32_t)p[3]<<24;
}
static inline 
# 52 "include/kui/native_dual_reader.h" 3 4
             _Bool 
# 52 "include/kui/native_dual_reader.h"
                  kui_native_dual_descriptor_valid(const volatile void *data,size_t bytes) {
    const volatile uint8_t *p=data;
    return p && bytes>=32u &&
        kui_native_dual_u32(p)==0x3152444bUL &&
        kui_native_dual_u32(p+4u)==0x4c415544UL &&
        kui_native_dual_u32(p+8u)==1u &&
        kui_native_dual_u32(p+12u)==32u &&
        kui_native_dual_u32(p+16u)==KUI_RETAIL_READER_ASYNC &&
        kui_native_dual_u32(p+20u)==KUI_RETAIL_READER_ASYNC_EAGER &&

        kui_native_dual_u32(p+24u)==0x47000UL &&
# 71 "include/kui/native_dual_reader.h"
        kui_native_dual_u32(p+28u)==0u;



}


static inline int kui_native_dual_descriptor_find(const void *data,size_t bytes,size_t *offset) {
    const volatile uint8_t *p=data;size_t found=0u;
# 79 "include/kui/native_dual_reader.h" 3 4
                                                  _Bool 
# 79 "include/kui/native_dual_reader.h"
                                                       have=
# 79 "include/kui/native_dual_reader.h" 3 4
                                                            0
# 79 "include/kui/native_dual_reader.h"
                                                                 ;
    if(!p || bytes<8u)return 0;
    for(size_t i=0u;i<=bytes-8u;i++) {
        if(kui_native_dual_u32(p+i)!=0x3152444bUL ||
           kui_native_dual_u32(p+i+4u)!=0x4c415544UL)continue;
        if(!kui_native_dual_descriptor_valid(p+i,bytes-i))continue;
        if(have)return -1;
        have=
# 86 "include/kui/native_dual_reader.h" 3 4
            1
# 86 "include/kui/native_dual_reader.h"
                ;found=i;
    }
    if(have && offset)*offset=found;
    return have?1:0;
}
# 124 "include/kui/native_dual_reader.h"
static inline 
# 124 "include/kui/native_dual_reader.h" 3 4
             _Bool 
# 124 "include/kui/native_dual_reader.h"
                  kui_native_reader_uses_sdk(uint32_t reader) {
    return reader==KUI_RETAIL_READER_ASYNC;
}
static inline 
# 127 "include/kui/native_dual_reader.h" 3 4
             _Bool 
# 127 "include/kui/native_dual_reader.h"
                  kui_native_dual_reader_valid(uint32_t reader,uint32_t transport) {
    return transport==KUI_STORAGE_SCI &&
        (kui_native_reader_uses_sdk(reader) || reader==KUI_RETAIL_READER_ASYNC_EAGER);
}
# 8 "include/kui/vmu_native_background.h" 2
# 78 "include/kui/vmu_native_background.h"
_Static_assert((0x11880UL & 31u) == 0 &&
    0x11880UL ==
        (0x11000UL + 2172UL + 31u) / 32u * 32u &&
    0x11880UL + 0x760UL + 32u ==
        0x13000UL - 0x1000UL,
    "The enlarged map is followed by the cache-line aligned reader region and one spare line before the auxiliary's front page");
# 108 "include/kui/vmu_native_background.h"
_Static_assert(0x11000UL==0x11000UL &&
    0x47000UL==(0?0x37000UL:0x47000UL),
    "Test 103's compact Background keeps a 68 KiB worker inside its complete 284 KiB lease (CART: 220 KiB)");






_Static_assert((0x1a000UL - 0x11000UL) % 16384UL == 4096UL &&
    0x11880UL + 0x760UL <=
        0x11000UL + 4096UL,
    "Test 103's map and shared state lie on the cache lines its spec worked out");
# 129 "include/kui/vmu_native_background.h"
_Static_assert(0x47000UL==0x47000UL,
    "Both dual low engines own the advertised complete lease");


_Static_assert(0x11000UL +2172UL<=
    0x11880UL,"Background map excludes its vector region");
_Static_assert(0x11880UL +0x760UL<=
    0x47000UL,"Background state fits the existing allocation tail");


_Static_assert(0x11880UL +0x760UL<=
    0x13000UL,"Read-ahead auxiliary excludes the retained reader region");


_Static_assert(0x13000UL +0x7000UL==0x1a000UL &&
    0x19900UL +0x700UL==0x1a000UL,
    "Read-ahead auxiliary owns its complete private stack");





_Static_assert(0x1a000UL<=0x1a000UL &&
    0x1a000UL +0x2d000UL==0x47000UL &&
    0x2d000UL==360u*512u,
    "Read-ahead data arena is disjoint and ends at the selected lease boundary");





static inline 
# 160 "include/kui/vmu_native_background.h" 3 4
             _Bool 
# 160 "include/kui/vmu_native_background.h"
                  kui_vmu_native_background_stage_map_address(uint32_t address) {
    return !(address&3u) && address>=0x8ce00000UL &&
        address<=0x8cfe0000UL -2172UL;
}
static inline 
# 164 "include/kui/vmu_native_background.h" 3 4
             _Bool 
# 164 "include/kui/vmu_native_background.h"
                  kui_vmu_native_background_stage_region_address(uint32_t address) {
    return !(address&31u) && address>=0x8ce00000UL &&
        address<=0x8cfe0000UL -0x760UL;
}




static inline 
# 172 "include/kui/vmu_native_background.h" 3 4
             _Bool 
# 172 "include/kui/vmu_native_background.h"
                  kui_vmu_native_background_map_address(uint32_t lease,uint32_t address) {
    uint32_t area=lease&0xe0000000UL,physical=lease&0x1fffffffUL;
    return (area==0u || area==0x80000000UL || area==0xa0000000UL) &&
        !(lease&31u) && physical>=0x0c010020UL &&
        physical<=0x0d000000UL -0x47000UL &&
        address==(physical|0x80000000UL)+0x11000UL;
}
static inline 
# 179 "include/kui/vmu_native_background.h" 3 4
             _Bool 
# 179 "include/kui/vmu_native_background.h"
                  kui_vmu_native_background_region_address(uint32_t lease,uint32_t address) {
    return kui_vmu_native_background_map_address(lease,
        address-(0x11880UL -0x11000UL));
}

struct kui_retail_manifest;



int kui_vmu_native_background_manifest_bind(const struct kui_retail_manifest *temporary,
                                          const struct kui_retail_manifest *owned);
# 12 "src/loader/vmu_native_passive.c" 2
# 21 "src/loader/vmu_native_passive.c"
# 1 "src/loader/native_return_hardware.h" 1







struct kui_native_return_controller_workspace {
    _Alignas(32) volatile uint32_t tx[8];
    _Alignas(32) volatile uint32_t rx[256];
};





int kui_native_return_controller(uint32_t *buttons);


int kui_native_return_controller_in(struct kui_native_return_controller_workspace *workspace,
    uint32_t *buttons);





# 26 "src/loader/native_return_hardware.h" 3 4
_Bool 
# 26 "src/loader/native_return_hardware.h"
    kui_native_return_quiesce(void);



void kui_native_return_enter(void) __attribute__((noreturn));
# 22 "src/loader/vmu_native_passive.c" 2
# 45 "src/loader/vmu_native_passive.c"
# 1 "src/loader/retail_display.h" 1




struct retail_display_state { uint32_t regs[14]; };
void retail_display_capture(struct retail_display_state *);





void retail_display_restore(const struct retail_display_state *);



void retail_display_line(const char *);
void retail_display_hex(const char *, uint32_t);
void retail_display_values(const char *legend, const uint32_t *values, unsigned count);
void retail_display_progress(uint32_t, uint32_t);
# 31 "src/loader/retail_display.h"
void retail_display_pause(uint32_t frames);
# 46 "src/loader/vmu_native_passive.c" 2


# 1 "include/kui/vmu_readonly.h" 1
# 13 "include/kui/vmu_readonly.h"
enum kui_vmu_readonly_result {
    KUI_VMU_READONLY_HANDLED = 1,
    KUI_VMU_READONLY_REFUSED = 0,
    KUI_VMU_READONLY_ARGUMENT = -1,
    KUI_VMU_READONLY_CAPACITY = -2,
    KUI_VMU_READONLY_INTERNAL = -3
};






struct kui_vmu_readonly {
    kui_vmu_emulation_t protocol;
    uint32_t requests, reads, refused, commit_attempts;
    uint8_t ready, faulted;
    int (*reader)(void *,uint16_t,uint8_t[512]);
    void *reader_context;
};

_Static_assert(sizeof(struct kui_vmu_readonly)<=2048u,
    "Read-only blank-card state exceeds its owned memory budget");


int kui_vmu_readonly_init(struct kui_vmu_readonly *state);

int kui_vmu_readonly_init_address(struct kui_vmu_readonly *state,uint8_t address);




int kui_vmu_readonly_init_reader(struct kui_vmu_readonly *state,
    int (*read_block)(void *,uint16_t,uint8_t[512]),void *context);
# 57 "include/kui/vmu_readonly.h"
int kui_vmu_readonly_handle(struct kui_vmu_readonly *state,
    const uint8_t *request, size_t request_bytes,
    uint8_t *response, size_t response_capacity, size_t *response_bytes);
# 49 "src/loader/vmu_native_passive.c" 2
# 1 "include/kui/vmu_readonly_overlay.h" 1



# 1 "/home/user/K-UI-NeXT/.deps/sh-elf/lib/gcc/sh-elf/15.2.0/include/stddef.h" 1 3 4
# 5 "include/kui/vmu_readonly_overlay.h" 2
# 27 "include/kui/vmu_readonly_overlay.h"
struct kui_vmu_readonly_overlay_frame {
    uint32_t header, payload0, payload1;
    uint32_t rx_physical, rx_capacity;
    uint8_t *rx_bytes;



    const uint8_t *write_payload;
};

typedef int (*kui_vmu_readonly_overlay_handler)(void *, const uint8_t *, size_t,
    uint8_t *, size_t, size_t *);
typedef int (*kui_vmu_readonly_overlay_admit)(void *, uint32_t, uint32_t, uint32_t);

enum kui_vmu_readonly_overlay_result {
    KUI_VMU_OVERLAY_OK = 0,
    KUI_VMU_OVERLAY_ARGUMENT = -1,
    KUI_VMU_OVERLAY_STATE = -2,
    KUI_VMU_OVERLAY_SPAN = -3,
    KUI_VMU_OVERLAY_OVERLAP = -4,
    KUI_VMU_OVERLAY_REQUEST = -5,
    KUI_VMU_OVERLAY_PARENT = -6,
    KUI_VMU_OVERLAY_CONFLICT = -7,
    KUI_VMU_OVERLAY_HANDLER = -8
};

enum kui_vmu_readonly_overlay_flag {
    KUI_VMU_OVERLAY_BAD_ARGUMENT = 1u,
    KUI_VMU_OVERLAY_BAD_STATE = 2u,
    KUI_VMU_OVERLAY_BAD_SPAN = 4u,
    KUI_VMU_OVERLAY_BAD_OVERLAP = 8u,
    KUI_VMU_OVERLAY_BAD_REQUEST = 16u,
    KUI_VMU_OVERLAY_BAD_PARENT_COUNT = 32u,
    KUI_VMU_OVERLAY_BAD_PARENT_REPLY = 64u,
    KUI_VMU_OVERLAY_PHYSICAL_CONFLICT = 128u,
    KUI_VMU_OVERLAY_BAD_HANDLER = 256u
};

struct kui_vmu_readonly_overlay_stats {
    uint32_t prepared, completed, advertisements, replies, backend_calls;
    uint32_t devinfo, allinfo, media, reads, failures, flags;
    uint32_t last_request, last_reply, last_rx;
};



struct kui_vmu_readonly_overlay_pending_frame {
    uint32_t header, payload0, payload1;
    uint32_t rx_physical, rx_capacity;
    uint8_t *rx_bytes;
};





struct kui_vmu_readonly_overlay {
    struct kui_vmu_readonly_overlay_stats stats;
    kui_vmu_readonly_overlay_handler handler;
    kui_vmu_readonly_overlay_admit admit;
    void *context;
    uint32_t magic, admitted, pending, address;
    uint32_t frame_count, parent_index, target_count;
    struct kui_vmu_readonly_overlay_pending_frame frames[32u];
    uint16_t reply_bytes[32u];
    uint32_t staged[1u][524u / 4u];
};

_Static_assert(sizeof(struct kui_vmu_readonly_overlay) <= 20u * 1024u,
    "Read-only overlay requires bounded private BSS");



int kui_vmu_readonly_overlay_init_address(struct kui_vmu_readonly_overlay *, uint8_t address,
    kui_vmu_readonly_overlay_handler, void *context);
int kui_vmu_readonly_overlay_init_backend_address(struct kui_vmu_readonly_overlay *, uint8_t address,
    kui_vmu_readonly_overlay_handler, kui_vmu_readonly_overlay_admit, void *context);
int kui_vmu_readonly_overlay_init(struct kui_vmu_readonly_overlay *,
    kui_vmu_readonly_overlay_handler, void *context);
# 119 "include/kui/vmu_readonly_overlay.h"
int kui_vmu_readonly_overlay_init_backend(struct kui_vmu_readonly_overlay *,
    kui_vmu_readonly_overlay_handler, kui_vmu_readonly_overlay_admit, void *context);
# 136 "include/kui/vmu_readonly_overlay.h"
int kui_vmu_readonly_overlay_prepare(struct kui_vmu_readonly_overlay *,
    const struct kui_vmu_readonly_overlay_frame *, size_t frame_count,
    uint32_t source_physical, uint32_t source_bytes,
    uint32_t protected_physical, uint32_t protected_bytes);
# 153 "include/kui/vmu_readonly_overlay.h"
int kui_vmu_readonly_overlay_complete(struct kui_vmu_readonly_overlay *);
# 164 "include/kui/vmu_readonly_overlay.h"
int kui_vmu_readonly_overlay_complete_absent(struct kui_vmu_readonly_overlay *);
# 50 "src/loader/vmu_native_passive.c" 2
# 1 "include/kui/vmu_native_lifetime.h" 1
# 19 "include/kui/vmu_native_lifetime.h"

# 19 "include/kui/vmu_native_lifetime.h" 3 4
_Bool 
# 19 "include/kui/vmu_native_lifetime.h"
    kui_vmu_native_lifetime_release_safe(
    const struct kui_vmu_native_heap_lease *lease,
    kui_vmu_native_heap_read read,void *context,
    uint32_t initializations,uint32_t payload);
struct kui_vmu_native_lifetime_range {uint32_t begin,bytes;};







# 30 "include/kui/vmu_native_lifetime.h" 3 4
_Bool 
# 30 "include/kui/vmu_native_lifetime.h"
    kui_vmu_native_lifetime_release_safe_ranges(
    const struct kui_vmu_native_heap_lease *lease,
    kui_vmu_native_heap_read read,void *context,
    uint32_t initializations,uint32_t payload,
    const struct kui_vmu_native_lifetime_range *ranges,size_t count);
# 44 "include/kui/vmu_native_lifetime.h"
struct kui_vmu_native_lifetime_witness {uint32_t address,value;};
struct kui_vmu_native_lifetime_interval {uint32_t begin,end;};
struct kui_vmu_native_lifetime_plan {
    uintptr_t self;
    uint32_t ready,count,alias,begin,end,lease_begin,lease_end,sentinel,cursor;
    struct kui_vmu_native_lifetime_witness identity[8];
    struct kui_vmu_native_lifetime_interval ranges[64u];
};


# 53 "include/kui/vmu_native_lifetime.h" 3 4
_Bool 
# 53 "include/kui/vmu_native_lifetime.h"
    kui_vmu_native_lifetime_prepare(struct kui_vmu_native_lifetime_plan *,
    const struct kui_vmu_native_heap_lease *,kui_vmu_native_heap_read,void *,
    uint32_t initializations,const struct kui_vmu_native_lifetime_range *,size_t count);
# 67 "include/kui/vmu_native_lifetime.h"
static inline __attribute__((always_inline)) 
# 67 "include/kui/vmu_native_lifetime.h" 3 4
                                            _Bool

# 68 "include/kui/vmu_native_lifetime.h"
kui_vmu_native_lifetime_identity_prepared_inline(
    const struct kui_vmu_native_lifetime_plan *p,kui_vmu_native_heap_read read,
    void *context,uint32_t initializations) {
    if(!p || p->self!=(uintptr_t)p || p->ready!=0x4e4c4631UL ||
       p->count>64u || !read || initializations!=1u) return 
# 72 "include/kui/vmu_native_lifetime.h" 3 4
                                                                                      0
# 72 "include/kui/vmu_native_lifetime.h"
                                                                                           ;
    for(unsigned i=0;i<8u;i++) {
        uint32_t value;
        if(!read(context,p->identity[i].address,&value) || value!=p->identity[i].value) return 
# 75 "include/kui/vmu_native_lifetime.h" 3 4
                                                                                              0
# 75 "include/kui/vmu_native_lifetime.h"
                                                                                                   ;
    }
    return 
# 77 "include/kui/vmu_native_lifetime.h" 3 4
          1
# 77 "include/kui/vmu_native_lifetime.h"
              ;
}
static inline __attribute__((always_inline)) 
# 79 "include/kui/vmu_native_lifetime.h" 3 4
                                            _Bool

# 80 "include/kui/vmu_native_lifetime.h"
kui_vmu_native_lifetime_release_prepared_inline(
    const struct kui_vmu_native_lifetime_plan *p,kui_vmu_native_heap_read read,
    void *context,uint32_t initializations,uint32_t payload) {
    if(!kui_vmu_native_lifetime_identity_prepared_inline(p,read,context,initializations)) return 
# 83 "include/kui/vmu_native_lifetime.h" 3 4
                                                                                                0
# 83 "include/kui/vmu_native_lifetime.h"
                                                                                                     ;

    const uint32_t alias=p->alias,begin=p->begin,end=p->end;
    const uint32_t guard=p->lease_begin,guard_end=p->lease_end,sentinel=p->sentinel;
    uint32_t release_begin=0u,release_end=0u;
    if(payload) {
        uint32_t at=payload&0x1fffffffUL,units;
        if((payload&0xe0000000UL)!=alias || (at&31u) ||
           at<begin+32u || (at)>0x0d000000UL || at>end) return 
# 91 "include/kui/vmu_native_lifetime.h" 3 4
                                                                                  0
# 91 "include/kui/vmu_native_lifetime.h"
                                                                                       ;
        release_begin=at-32u;
        if((at>=guard && at<guard_end) ||
           !read(context,(release_begin|alias)+4u,&units) || !units ||
           units>(end-release_begin)/32u) return 
# 95 "include/kui/vmu_native_lifetime.h" 3 4
                                                0
# 95 "include/kui/vmu_native_lifetime.h"
                                                     ;
        release_end=release_begin+units*32u;
        if(release_begin<guard_end && guard<release_end) return 
# 97 "include/kui/vmu_native_lifetime.h" 3 4
                                                               0
# 97 "include/kui/vmu_native_lifetime.h"
                                                                    ;
        for(unsigned i=0;i<p->count;i++)
            if(release_begin<p->ranges[i].end && p->ranges[i].begin<release_end) return 
# 99 "include/kui/vmu_native_lifetime.h" 3 4
                                                                                       0
# 99 "include/kui/vmu_native_lifetime.h"
                                                                                            ;
    }
    uint32_t node,cursor,previous_end=0u;
    if(!read(context,sentinel,&node) || !read(context,p->cursor,&cursor)) return 
# 102 "include/kui/vmu_native_lifetime.h" 3 4
                                                                                0
# 102 "include/kui/vmu_native_lifetime.h"
                                                                                     ;
    
# 103 "include/kui/vmu_native_lifetime.h" 3 4
   _Bool 
# 103 "include/kui/vmu_native_lifetime.h"
        cursor_seen=cursor==sentinel;
    for(unsigned i=0;i<1024u;i++) {
        if(node==sentinel) return cursor_seen;
        uint32_t at=node&0x1fffffffUL,area=node&0xe0000000UL,units,next;



        if((payload?(area!=alias):(area!=0u && area!=0x80000000UL &&
           area!=0xa0000000UL)) || (node&31u) || at<begin ||
           (at)>=0x0d000000UL || at>=end ||
           (previous_end && at<previous_end) || !read(context,node+4u,&units) ||
           !units || units>(end-at)/32u) return 
# 114 "include/kui/vmu_native_lifetime.h" 3 4
                                               0
# 114 "include/kui/vmu_native_lifetime.h"
                                                    ;
        uint32_t node_end=at+units*32u;
        if((at<guard_end && guard<node_end) ||
           (payload && at<release_end && release_begin<node_end) ||
           !read(context,node,&next)) return 
# 118 "include/kui/vmu_native_lifetime.h" 3 4
                                            0
# 118 "include/kui/vmu_native_lifetime.h"
                                                 ;
        if(node==cursor) cursor_seen=
# 119 "include/kui/vmu_native_lifetime.h" 3 4
                                    1
# 119 "include/kui/vmu_native_lifetime.h"
                                        ;
        previous_end=node_end;node=next;
    }
    return 
# 122 "include/kui/vmu_native_lifetime.h" 3 4
          0
# 122 "include/kui/vmu_native_lifetime.h"
               ;
}

# 124 "include/kui/vmu_native_lifetime.h" 3 4
_Bool 
# 124 "include/kui/vmu_native_lifetime.h"
    kui_vmu_native_lifetime_release_prepared(
    const struct kui_vmu_native_lifetime_plan *,kui_vmu_native_heap_read,void *,
    uint32_t initializations,uint32_t payload);
# 51 "src/loader/vmu_native_passive.c" 2

extern uint32_t kui_vmu_native_readonly_release_resume;






# 1 "include/kui/vmu_native_live.h" 1
# 13 "include/kui/vmu_native_live.h"
struct kui_vmu_native_live {
    uintptr_t self;
    uint32_t ready,manager_cell,manager,lock_cell,lock,tx,rx,completion_return;
    uint32_t lease_begin,lease_bytes,guard_begin,guard_bytes;
    uint32_t gun,timer1,timer2,input_count,input_address[24],input_value[24];
    uint32_t rx_slots[48u],nonzero;
};


enum kui_vmu_native_runtime_result kui_vmu_native_live_prepare(
    struct kui_vmu_native_live *out,const struct kui_vmu_native_layout *,
    const struct kui_vmu_native_discovery *,struct kui_vmu_native_runtime_config *,
    const struct kui_vmu_native_runtime_boundary *,kui_vmu_native_runtime_read,
    void *,struct kui_vmu_native_runtime_snapshot *,
    struct kui_vmu_native_layout_diagnostic *);
enum kui_vmu_native_runtime_result kui_vmu_native_live_check(
    const struct kui_vmu_native_live *,const struct kui_vmu_native_discovery *,
    const struct kui_vmu_native_runtime_boundary *,
    kui_vmu_native_runtime_read,void *,struct kui_vmu_native_runtime_snapshot *);
# 60 "src/loader/vmu_native_passive.c" 2
# 1 "include/kui/vmu_native_terminal_dispatch.h" 1
# 13 "include/kui/vmu_native_terminal_dispatch.h"
struct kui_vmu_native_terminal_dispatch_word {uint32_t offset,value,mask;};
static const uint32_t kui_vmu_native_terminal_dispatch_entries[4]={0x26u,0x7au,0x80u,0x88u};
static const struct kui_vmu_native_terminal_dispatch_word
kui_vmu_native_terminal_dispatch_words[8]={
    {0x26u,0xd4126543UL,0xffffffffUL
# 17 "include/kui/vmu_native_terminal_dispatch.h"
                                         },
    {0x2au,0x0009afe9UL,0xffffffffUL
# 18 "include/kui/vmu_native_terminal_dispatch.h"
                                         },
    {0x7au,0xafc0d417UL,0xffffffffUL
# 19 "include/kui/vmu_native_terminal_dispatch.h"
                                         },
    {0x7eu,0xd417e5ffUL,0xffffffffUL
# 20 "include/kui/vmu_native_terminal_dispatch.h"
                                         },
    {0x82u,0xafbc2f56UL,0xffffffffUL
# 21 "include/kui/vmu_native_terminal_dispatch.h"
                                         },
    {0x86u,0xd4167f04UL,0xffffffffUL
# 22 "include/kui/vmu_native_terminal_dispatch.h"
                                         },
    {0x8au,0xafb82f56UL,0xffffffffUL
# 23 "include/kui/vmu_native_terminal_dispatch.h"
                                         },
    {0x8eu,0x00007f04UL,0x0000ffffUL}
};
static inline 
# 26 "include/kui/vmu_native_terminal_dispatch.h" 3 4
             _Bool 
# 26 "include/kui/vmu_native_terminal_dispatch.h"
                  kui_vmu_native_terminal_dispatch_span(
    const struct kui_vmu_native_exit *e,uint32_t address,uint32_t bytes) {
    uint32_t area=address&0xe0000000UL,at=address&0x1fffffffUL;
    uint32_t first=e->load&0x1fffffffUL;
    uint32_t source_area=e->load&0xe0000000UL;
    return (area==0u || area==0x80000000UL || area==0xa0000000UL) &&
        (source_area==0u || source_area==0x80000000UL || source_area==0xa0000000UL) &&
        first>=0x0c000000UL && first<0x0d000000UL &&
        e->image_bytes<=0x0d000000UL -first && at>=first &&
        at-first<=e->image_bytes && bytes<=e->image_bytes-(at-first);
}
static inline 
# 37 "include/kui/vmu_native_terminal_dispatch.h" 3 4
             _Bool 
# 37 "include/kui/vmu_native_terminal_dispatch.h"
                  kui_vmu_native_terminal_dispatch_tagged(const struct kui_vmu_native_exit *e) {
    return e && e->version==2u && e->bytes==sizeof(*e) &&
        e->family==5u && kui_vmu_native_exit_shape_valid(e) &&
        !(e->load&3u) && !(e->terminal_dispatch.table&3u) &&
        (e->entries[2]&3u)==2u &&
        kui_vmu_native_terminal_dispatch_span(e,e->terminal_dispatch.table,16u) &&
        kui_vmu_native_terminal_dispatch_span(e,e->entries[2]&~3u,0x94u);
}


static inline 
# 47 "include/kui/vmu_native_terminal_dispatch.h" 3 4
             _Bool 
# 47 "include/kui/vmu_native_terminal_dispatch.h"
                  kui_vmu_native_terminal_dispatch_live(
    const struct kui_vmu_native_exit *e,kui_vmu_native_heap_read raw_read,void *context,
    uint32_t low_terminal) {
    if(!kui_vmu_native_terminal_dispatch_tagged(e) || !raw_read) return 
# 50 "include/kui/vmu_native_terminal_dispatch.h" 3 4
                                                                       0
# 50 "include/kui/vmu_native_terminal_dispatch.h"
                                                                            ;
    uint32_t common=e->entries[2],value;
    for(unsigned i=0;i<4u;i++)
        if(!raw_read(context,e->terminal_dispatch.table+4u*i,&value) ||
           value!=common+kui_vmu_native_terminal_dispatch_entries[i]) return 
# 54 "include/kui/vmu_native_terminal_dispatch.h" 3 4
                                                                            0
# 54 "include/kui/vmu_native_terminal_dispatch.h"
                                                                                 ;
    for(unsigned i=0;i<8u;i++) {
        const struct kui_vmu_native_terminal_dispatch_word *w=&kui_vmu_native_terminal_dispatch_words[i];
        if(!raw_read(context,common+w->offset,&value) || (value&w->mask)!=w->value) return 
# 57 "include/kui/vmu_native_terminal_dispatch.h" 3 4
                                                                                          0
# 57 "include/kui/vmu_native_terminal_dispatch.h"
                                                                                               ;
    }
    uint16_t patch[6];
    if(!kui_vmu_native_patch_encode(common,low_terminal,patch)) return 
# 60 "include/kui/vmu_native_terminal_dispatch.h" 3 4
                                                                      0
# 60 "include/kui/vmu_native_terminal_dispatch.h"
                                                                           ;
    for(unsigned i=0;i<6u;i++) {
        uint32_t at=common+2u*i;
        if(!raw_read(context,at&~3u,&value) ||
           (uint16_t)(value>>((at&2u)*8u))!=patch[i]) return 
# 64 "include/kui/vmu_native_terminal_dispatch.h" 3 4
                                                            0
# 64 "include/kui/vmu_native_terminal_dispatch.h"
                                                                 ;
    }
    return 
# 66 "include/kui/vmu_native_terminal_dispatch.h" 3 4
          1
# 66 "include/kui/vmu_native_terminal_dispatch.h"
              ;
}



static inline 
# 71 "include/kui/vmu_native_terminal_dispatch.h" 3 4
             _Bool 
# 71 "include/kui/vmu_native_terminal_dispatch.h"
                  kui_vmu_native_terminal_dispatch_normalize(
    const struct kui_vmu_native_exit *e,kui_vmu_native_heap_read raw_read,void *context,
    uint32_t low_terminal,uint32_t address,uint32_t dispatch_cell,uint32_t default_table,
    uint32_t *value) {
    if(!value || !e || e->family!=5u ||
       address!=dispatch_cell || *value==default_table ||
       *value!=e->terminal_dispatch.table ||
       !kui_vmu_native_terminal_dispatch_live(e,raw_read,context,low_terminal)) return 
# 78 "include/kui/vmu_native_terminal_dispatch.h" 3 4
                                                                                      0
# 78 "include/kui/vmu_native_terminal_dispatch.h"
                                                                                           ;
    *value=default_table;return 
# 79 "include/kui/vmu_native_terminal_dispatch.h" 3 4
                               1
# 79 "include/kui/vmu_native_terminal_dispatch.h"
                                   ;
}
# 61 "src/loader/vmu_native_passive.c" 2

# 1 "include/kui/vmu_native_profile.h" 1
# 9 "include/kui/vmu_native_profile.h"
enum kui_vmu_native_profile_kind {
    KUI_VMU_NATIVE_PROFILE_SUBMIT,
    KUI_VMU_NATIVE_PROFILE_COMPLETE,
    KUI_VMU_NATIVE_PROFILE_FREE,
    KUI_VMU_NATIVE_PROFILE_STORAGE,
    KUI_VMU_NATIVE_PROFILE_KINDS
};
enum kui_vmu_native_profile_flags {
    KUI_VMU_NATIVE_PROFILE_CALLS_SATURATED=1u,
    KUI_VMU_NATIVE_PROFILE_VALID_SATURATED=2u,
    KUI_VMU_NATIVE_PROFILE_INVALID_SATURATED=4u,
    KUI_VMU_NATIVE_PROFILE_TICKS_SATURATED=8u
};



struct kui_vmu_native_profile_sample {
    uint32_t frqcr,tcor,tcr,tstr,counter;
};
struct kui_vmu_native_profile_span {
    struct kui_vmu_native_profile_sample begin;
    uint32_t valid;
};
struct kui_vmu_native_profile_metric {
    uint32_t calls,valid,invalid,ticks_total,ticks_max;
};
struct kui_vmu_native_profile {
    struct kui_vmu_native_profile_metric metric[KUI_VMU_NATIVE_PROFILE_KINDS];
    uint32_t flags;
};





# 43 "include/kui/vmu_native_profile.h" 3 4
_Bool 
# 43 "include/kui/vmu_native_profile.h"
    kui_vmu_native_profile_sample_valid(const struct kui_vmu_native_profile_sample *);
void kui_vmu_native_profile_begin(struct kui_vmu_native_profile_span *,
    const struct kui_vmu_native_profile_sample *);







# 52 "include/kui/vmu_native_profile.h" 3 4
_Bool 
# 52 "include/kui/vmu_native_profile.h"
    kui_vmu_native_profile_end(struct kui_vmu_native_profile *,
    enum kui_vmu_native_profile_kind,const struct kui_vmu_native_profile_span *,
    const struct kui_vmu_native_profile_sample *);
# 63 "src/loader/vmu_native_passive.c" 2
# 1 "include/kui/vmu_volatile_chain.h" 1




# 1 "/home/user/K-UI-NeXT/.deps/sh-elf/lib/gcc/sh-elf/15.2.0/include/stddef.h" 1 3 4
# 6 "include/kui/vmu_volatile_chain.h" 2
# 21 "include/kui/vmu_volatile_chain.h"
struct kui_vmu_volatile_chain_frame {
    uint32_t control, rx, header, payload0;
    const uint8_t *payload;
};



struct kui_vmu_volatile_chain_plan {
    uint32_t source_physical, source_bytes, output_physical, output_bytes;
    uint32_t output_capacity, frame_count, physical_count, virtual_count;
    uint32_t padding_count, crc32, virtual_address;
};
_Static_assert(sizeof(struct kui_vmu_volatile_chain_frame)<=24u,
    "Captured chain frames must remain compact");
_Static_assert(sizeof(struct kui_vmu_volatile_chain_plan)==44u,
    "Filtered chain metadata must remain bounded");

enum kui_vmu_volatile_chain_result {
    KUI_VMU_VOLATILE_CHAIN_OK = 0,
    KUI_VMU_VOLATILE_CHAIN_ARGUMENT = -1,
    KUI_VMU_VOLATILE_CHAIN_SPAN = -2,
    KUI_VMU_VOLATILE_CHAIN_OVERLAP = -3,
    KUI_VMU_VOLATILE_CHAIN_DESCRIPTOR = -4,
    KUI_VMU_VOLATILE_CHAIN_UNSUPPORTED = -5,
    KUI_VMU_VOLATILE_CHAIN_CAPACITY = -6,
    KUI_VMU_VOLATILE_CHAIN_EMPTY = -7,
    KUI_VMU_VOLATILE_CHAIN_CHANGED = -8
};
# 80 "include/kui/vmu_volatile_chain.h"
int kui_vmu_volatile_chain_build(struct kui_vmu_volatile_chain_plan *,
    const struct kui_vmu_volatile_chain_frame *, size_t frame_count,
    uint32_t source_physical, uint32_t source_bytes,
    uint8_t *output, size_t output_capacity, uint32_t output_physical);
# 96 "include/kui/vmu_volatile_chain.h"
int kui_vmu_volatile_chain_build_address(struct kui_vmu_volatile_chain_plan *,
    const struct kui_vmu_volatile_chain_frame *, size_t frame_count,
    uint32_t source_physical, uint32_t source_bytes,
    uint8_t *output, size_t output_capacity, uint32_t output_physical,
    uint8_t virtual_address);






int kui_vmu_volatile_chain_verify(const struct kui_vmu_volatile_chain_plan *,
    const uint8_t *output, size_t output_capacity);
# 64 "src/loader/vmu_native_passive.c" 2
# 1 "include/kui/vmu_native_trace.h" 1
# 10 "include/kui/vmu_native_trace.h"
struct kui_vmu_native_trace_failure {
 uint32_t check,address,value,expected;
 uint32_t source,source_bytes,target,capacity,frame_count,nops;
 const struct kui_vmu_volatile_chain_frame *frames;
};
# 24 "include/kui/vmu_native_trace.h"
static inline 
# 24 "include/kui/vmu_native_trace.h" 3 4
             _Bool 
# 24 "include/kui/vmu_native_trace.h"
                  kui_vmu_native_trace_image(const struct kui_vmu_native_discovery *d) {(void)d;return 
# 24 "include/kui/vmu_native_trace.h" 3 4
                                                                                                       0
# 24 "include/kui/vmu_native_trace.h"
                                                                                                            ;}
static inline void kui_vmu_native_trace_init(const struct kui_vmu_native_passive_config *c) {(void)c;}
static inline void kui_vmu_native_trace_point(uint32_t c,const struct kui_vmu_native_passive_frame *f,uint32_t s,uint32_t n) {(void)c;(void)f;(void)s;(void)n;}
static inline void kui_vmu_native_trace_game(uint32_t c,const struct kui_vmu_native_passive_frame *f) {(void)c;(void)f;}
static inline int kui_vmu_native_trace_enabled(void) {return 0;}
static inline void kui_vmu_native_trace_failure(const struct kui_vmu_native_trace_failure *f) {(void)f;}
static inline __attribute__((noreturn)) void kui_vmu_native_trace_report(uint32_t c,uint32_t v,uint32_t a,uint32_t b) {kui_vmu_native_runtime_fault(c,v,a,b);}
# 65 "src/loader/vmu_native_passive.c" 2
# 1 "src/loader/vmu_native_fault_capture.h" 1
# 14 "src/loader/vmu_native_fault_capture.h"
int kui_vmu_native_fault_capture_install(
# 14 "src/loader/vmu_native_fault_capture.h" 3 4
                                        _Bool 
# 14 "src/loader/vmu_native_fault_capture.h"
                                             enabled,
    const struct kui_vmu_native_discovery *driver);



extern volatile uint32_t kui_vmu_native_fault_capture_state[8];
void kui_vmu_native_fault_capture_gateway(void);
# 66 "src/loader/vmu_native_passive.c" 2
# 1 "src/loader/vmu_native_sdk_coherence.h" 1
# 11 "src/loader/vmu_native_sdk_coherence.h"
extern volatile uint32_t kui_vmu_native_sdk_coherence_state[12];
int kui_vmu_native_sdk_coherence_prepare(const struct kui_vmu_native_passive_config *);
void kui_vmu_native_sdk_coherence_uniform_gate(void);
void kui_vmu_native_sdk_coherence_variable_gate(void);
# 67 "src/loader/vmu_native_passive.c" 2
# 1 "src/loader/sd_reader.h" 1





# 1 "/home/user/K-UI-NeXT/.deps/sh-elf/lib/gcc/sh-elf/15.2.0/include/stddef.h" 1 3 4
# 7 "src/loader/sd_reader.h" 2






struct kui_loader_sd_bus {
    void *ctx;
    void (*begin)(void *ctx);
    void (*end)(void *ctx);
    void (*select)(void *ctx, 
# 17 "src/loader/sd_reader.h" 3 4
                             _Bool 
# 17 "src/loader/sd_reader.h"
                                  selected);
    uint8_t (*transfer)(void *ctx, uint8_t data, 
# 18 "src/loader/sd_reader.h" 3 4
                                                _Bool 
# 18 "src/loader/sd_reader.h"
                                                     slow);
    uint32_t (*ticks)(void *ctx);
# 30 "src/loader/sd_reader.h"
    
# 30 "src/loader/sd_reader.h" 3 4
   _Bool 
# 30 "src/loader/sd_reader.h"
        (*transfer_block)(void *ctx, const uint8_t *tx, uint8_t *rx,
                           size_t count, 
# 31 "src/loader/sd_reader.h" 3 4
                                        _Bool 
# 31 "src/loader/sd_reader.h"
                                             slow, uint16_t *crc_out);
};

enum kui_loader_sd_result {
    KUI_LOADER_SD_OK = 0,
    KUI_LOADER_SD_ARGUMENT,
    KUI_LOADER_SD_NOT_READY,
    KUI_LOADER_SD_TIMEOUT,
    KUI_LOADER_SD_COMMAND,
    KUI_LOADER_SD_TOKEN,
    KUI_LOADER_SD_CRC,
    KUI_LOADER_SD_CAPACITY,
    KUI_LOADER_SD_RANGE,
    KUI_LOADER_SD_UNSUPPORTED
};

struct kui_loader_sd {
    struct kui_loader_sd_bus bus;
    uint64_t blocks;
    
# 50 "src/loader/sd_reader.h" 3 4
   _Bool 
# 50 "src/loader/sd_reader.h"
        high_capacity;
    
# 51 "src/loader/sd_reader.h" 3 4
   _Bool 
# 51 "src/loader/sd_reader.h"
        ready;
    
# 52 "src/loader/sd_reader.h" 3 4
   _Bool 
# 52 "src/loader/sd_reader.h"
        slow;
    uint8_t last_command;
    uint8_t last_response;
};





enum kui_loader_sd_result kui_loader_sd_init(struct kui_loader_sd *card);
enum kui_loader_sd_result kui_loader_sd_init_bus(
    struct kui_loader_sd *card, const struct kui_loader_sd_bus *bus);
enum kui_loader_sd_result kui_loader_sd_read(
    struct kui_loader_sd *card, uint32_t lba, uint32_t count, void *out);




struct kui_loader_sd_stream {
    uint32_t start, span, budget, remaining, next_lba;
    
# 72 "src/loader/sd_reader.h" 3 4
   _Bool 
# 72 "src/loader/sd_reader.h"
        active;
};






enum kui_loader_sd_result kui_loader_sd_stream_start(
    struct kui_loader_sd *card, struct kui_loader_sd_stream *stream,
    uint32_t lba, uint32_t count);
enum kui_loader_sd_result kui_loader_sd_stream_next(
    struct kui_loader_sd *card, struct kui_loader_sd_stream *stream, void *out);
enum kui_loader_sd_result kui_loader_sd_stream_stop(
    struct kui_loader_sd *card, struct kui_loader_sd_stream *stream);






enum kui_loader_sd_result kui_loader_sd_read_multi(
    struct kui_loader_sd *card, uint32_t lba, uint32_t count, void *out);
void kui_loader_sd_shutdown(struct kui_loader_sd *card);
const char *kui_loader_sd_result_name(enum kui_loader_sd_result result);
# 68 "src/loader/vmu_native_passive.c" 2




# 1 "include/kui/toy_cdda_player.h" 1
# 11 "include/kui/toy_cdda_player.h"
union kui_retail_slot;





enum kui_toy_cdda_state {
    KUI_TOY_CDDA_IDLE = 0u,
    KUI_TOY_CDDA_PLAYING = 1u,
    KUI_TOY_CDDA_PAUSED = 2u,
    KUI_TOY_CDDA_ENDED = 3u,
    KUI_TOY_CDDA_LOST = 4u
};
# 40 "include/kui/toy_cdda_player.h"
struct kui_toy_cdda_drive {
    uint32_t state, generation, seen_token;





    uint32_t first, end, passes, base_counter;
    int32_t base_offset;
    uint32_t frozen, done;
    uint32_t play_token, repeat, track;


    uint32_t projected, projected_token, saved_position;

    uint32_t plays, play2s, pauses, releases, ends, laps, refused, lost;
    uint32_t reads_in_play, projections, stops, keeps;
# 66 "include/kui/toy_cdda_player.h"
    uint32_t hold, held, held_open, held_at;




    const union kui_retail_slot *tracks;
    uint32_t track_count;

};
extern struct kui_toy_cdda_drive kui_toy_cdda_drive;
# 95 "include/kui/toy_cdda_player.h"
void kui_toy_cdda_player_hold(uint32_t hold);







void kui_toy_cdda_consumer_heartbeat(void);




uint32_t kui_toy_cdda_card_window(void);
void kui_toy_cdda_card_tick(void);
# 73 "src/loader/vmu_native_passive.c" 2


# 1 "include/kui/toy_cdda_output.h" 1
# 28 "include/kui/toy_cdda_output.h"
enum kui_toy_cdda_output_phase {
    KUI_TOY_CDDA_OUT_OFF = 0u,
    KUI_TOY_CDDA_OUT_PRIME = 1u,
    KUI_TOY_CDDA_OUT_RUN = 2u,
    KUI_TOY_CDDA_OUT_SILENT = 3u
};

enum kui_toy_cdda_output_why {
    KUI_TOY_CDDA_OUT_WHY_NONE = 0u,
    KUI_TOY_CDDA_OUT_WHY_DRIVER = 1u,
    KUI_TOY_CDDA_OUT_WHY_ARM = 2u,
    KUI_TOY_CDDA_OUT_WHY_ID = 3u,
    KUI_TOY_CDDA_OUT_WHY_PROOF = 4u,
    KUI_TOY_CDDA_OUT_WHY_RING = 5u,
    KUI_TOY_CDDA_OUT_WHY_TAKE = 6u,
    KUI_TOY_CDDA_OUT_WHY_FLAP = 7u,
    KUI_TOY_CDDA_OUT_WHY_CLOCK = 8u
};
# 61 "include/kui/toy_cdda_output.h"
struct kui_toy_cdda_coder {
    int32_t signal;
    uint32_t step;
};
struct kui_toy_cdda_output {
    uint32_t phase, why, why_detail;




    uint32_t generation, started, version, hash, family, seen_version, seen_hash;




    uint32_t channel[2], ring, frames, placed, place_try, place_at, wiped, spare;






    uint32_t sector, piece_end, passes, finished, audio_end, segment, track, got, card, asked, broken;






    uint32_t written, at, key_tick, key_count, played, played_tick, moved, moved_tick, carried;
    uint8_t carry[32];
    struct kui_toy_cdda_coder coder[2];
# 104 "include/kui/toy_cdda_output.h"
    uint32_t level[2], level_set[2], mixer[2], mixer_zero;







    uint32_t lead_run;
# 135 "include/kui/toy_cdda_output.h"
    union { uint16_t half[4]; uint32_t word[2]; } lend;



    uint32_t last_tick, keyed, rearms;





    uint32_t heartbeats, longest, bus_ticks, bytes, keys, restarts;
    uint32_t takes, drops, fixes, underruns, clock_faults, rekeys, fallbacks;





    uint32_t skipped_bl, skipped_dma, skipped_stack, timeouts, places, back, refusals;
# 161 "include/kui/toy_cdda_output.h"
    uint32_t faults, lost_guard, lends;
# 170 "include/kui/toy_cdda_output.h"
};
extern struct kui_toy_cdda_output kui_toy_cdda_output;







uint32_t kui_vmu_native_passive_stack_room(void);

void kui_toy_cdda_output_heartbeat(void);

void kui_toy_cdda_output_terminal(void);
# 76 "src/loader/vmu_native_passive.c" 2




__asm__(".global __kui_native_virtual_slot_worker\n.set __kui_native_virtual_slot_worker,2\n");
# 95 "src/loader/vmu_native_passive.c"
__asm__(".global __kui_native_controller_failure_witness_worker\n"
        ".set __kui_native_controller_failure_witness_worker,1\n");
__asm__(".global __kui_native_terminal_dispatch_worker\n"
        ".set __kui_native_terminal_dispatch_worker,1\n");
__asm__(".global __kui_native_owned_timer_callbacks_worker\n"
        ".set __kui_native_owned_timer_callbacks_worker,1\n");

__asm__(".global __kui_native_bottom_heap_worker\n"
        ".set __kui_native_bottom_heap_worker,1\n");
# 148 "src/loader/vmu_native_passive.c"
_Static_assert(0x11000UL==0x11000UL &&
    0x47000UL==(0?0x37000UL:0x47000UL),
    "Test 103's compact Background worker and its complete reader lease");
# 162 "src/loader/vmu_native_passive.c"
__asm__(".global __kui_native_background_compact_worker\n"
        ".set __kui_native_background_compact_worker,1\n"
        ".global __kui_native_isolation_lease_bytes\n"
        ".set __kui_native_isolation_lease_bytes,0x47000\n");
# 212 "src/loader/vmu_native_passive.c"
__asm__(".global __kui_native_split_controller_isolation_worker\n"
        ".set __kui_native_split_controller_isolation_worker,1\n");


__asm__(".global __kui_native_split_controller_general_worker\n"
        ".set __kui_native_split_controller_general_worker,1\n");

__asm__(".global __kui_native_vmu_toggle_worker\n"
        ".set __kui_native_vmu_toggle_worker,1\n");



__asm__(".global __kui_native_split_controller_prefetch_worker\n"
        ".set __kui_native_split_controller_prefetch_worker,1\n");


__asm__(".global __kui_native_split_controller_stream_guard_worker\n"
        ".set __kui_native_split_controller_stream_guard_worker,1\n");
# 239 "src/loader/vmu_native_passive.c"
_Static_assert(0x11000UL==0x11000u,
    "Worker header, runtime and linker must select the same owned span");


__asm__(".global __kui_native_general_unbounded_pairs_worker\n"
        ".set __kui_native_general_unbounded_pairs_worker,1\n");
# 273 "src/loader/vmu_native_passive.c"
extern const struct kui_vmu_native_passive_exports kui_vmu_native_worker_exports;
extern uint32_t kui_vmu_native_passive_resume,kui_vmu_native_passive_consumer;

extern uint32_t kui_vmu_native_passive_submit_pd109;

extern uint32_t stack_bottom[] __asm__("__vmu_native_worker_stack_bottom");
extern uint32_t stack_top[] __asm__("__vmu_native_worker_stack_top");
static struct kui_vmu_native_passive_config config ;
static struct {
    uint32_t armed,pending,submitted,completed,error,source,bytes,descriptors,nops;
    uint32_t submit_sr,complete_sr,rx_slots,hash,first_rx,first_response,last_response;
    uint32_t fault_at,fault_value,fault_expect,runtime_result;

    uint32_t proof,overlay_result;


    uint32_t frame_address,frame_pr,frame_sr;

} state;







static uint32_t receivers[48];
# 310 "src/loader/vmu_native_passive.c"
static struct {
    uint32_t ready,faulted,handling,inflight,commits;
} durable_card;




static union {
    uint8_t bytes[0x1000UL];
    struct {
        uint8_t reserved[2048];
        struct kui_native_return_controller_workspace controller;
    } terminal;





    uint32_t chain_copy[(0x1000UL/4u)];
    struct kui_vmu_native_lifetime_range arm_ranges[64u];

} issued_chain_storage;

_Static_assert(sizeof(issued_chain_storage)==0x1000UL,
    "Terminal Maple workspace fits the retired issued chain");



_Static_assert(sizeof(issued_chain_storage.chain_copy)==0x1000UL &&
    sizeof(issued_chain_storage.arm_ranges)<=0x1000UL &&
    
# 340 "src/loader/vmu_native_passive.c" 3 4
   __builtin_offsetof (
# 340 "src/loader/vmu_native_passive.c"
   __typeof__(issued_chain_storage)
# 340 "src/loader/vmu_native_passive.c" 3 4
   , 
# 340 "src/loader/vmu_native_passive.c"
   terminal.controller
# 340 "src/loader/vmu_native_passive.c" 3 4
   )
# 340 "src/loader/vmu_native_passive.c"
                                                                 ==2048u,
    "Room round 2: the three share the terminal's block as laid out today");







static struct kui_vmu_volatile_chain_frame chain_frames[32u];
static struct kui_vmu_volatile_chain_plan issued_plan;
static struct kui_vmu_native_passive_frame completion_frame;
static struct kui_vmu_native_live live_plan ;





static struct {
    uint32_t pending,bank,source,words,count,nops,parent;
    uint32_t snapshot[32u];
    struct {uint32_t rx,header;} frames[4u];
} controller_pair;
enum native_controller_pending {
    NATIVE_CONTROLLER_IDLE=0u,NATIVE_CONTROLLER_PREPARED=1u,NATIVE_CONTROLLER_CAPTURED=2u,
    NATIVE_CONTROLLER_STOPPED=3u
};



static unsigned protected_count;
static struct kui_vmu_native_lifetime_plan lifetime_plan ;
# 385 "src/loader/vmu_native_passive.c"
static struct {uint32_t address,value,mask;} hook_witness[32u];

static unsigned hook_witness_count;
static uint32_t hook_witness_ready;

# 1 "include/kui/native_heap_restart.h" 1
# 47 "include/kui/native_heap_restart.h"
struct kui_native_heap_restart_block {
    uint32_t slot,pr,begin_cell,begin_copy_cell,resume,allocate,release,count,armed;

    uint32_t pr2;




};
_Static_assert(sizeof(struct kui_native_heap_restart_block)==40,
    "Heap restart block layout");



struct kui_native_heap_restart_row {
    uint32_t bytes;uint8_t sha256[32];uint32_t startup_slot,slot,data,pr;
};
static const struct kui_native_heap_restart_row kui_native_heap_restart_rows[2]={
    {2609020u,{0x7d,0xa4,0x38,0x73,0x4a,0xb6,0x9a,0xa8,0x23,0x03,0x3d,0xa4,0x3d,0xca,0xda,0x5c,
               0x2f,0x7a,0x28,0x1f,0x7e,0x07,0x8d,0x20,0x18,0x9d,0x73,0x73,0xa7,0x10,0xad,0xb3},
     0x8c05b17cUL,0x8c05b224UL,0x8c05b220UL,0x8c05b208UL},
    {2611836u,{0x10,0x1b,0x81,0x46,0x42,0x33,0x01,0x9e,0x37,0xb4,0xe6,0xc4,0xc7,0xdd,0x5b,0x93,
               0x23,0xc7,0xae,0xcf,0xd4,0x20,0x89,0xa4,0x54,0x4d,0x06,0xcc,0x32,0x3e,0x4d,0xa1},
     0x8c05b1fcUL,0x8c05b2a4UL,0x8c05b2a0UL,0x8c05b288UL},
};







struct kui_native_heap_routine_row {
    uint32_t bytes;uint8_t sha256[32];uint32_t startup_slot,slot,routine,cell,load[2],pr[2];
};
static const struct kui_native_heap_routine_row kui_native_heap_routine_rows[2]={
    {1806532u,{0x13,0x8d,0xcd,0xe3,0x0b,0x20,0x38,0x80,0x12,0x60,0x73,0xf7,0xd5,0x52,0x5e,0x1b,
               0x45,0x5c,0x14,0x3c,0x02,0x68,0xee,0x5c,0x63,0x4a,0x5a,0x9d,0x77,0x6d,0x71,0x49},
     0x8c010774UL,0x8c014fd0UL,0x8c014f4cUL,0x8c1a4a54UL,
     {0x8c0101d0UL,0x8c0565d0UL},{0x8c0101d6UL,0x8c0565d8UL}},
    {847492u,{0x17,0x1b,0x3f,0xc0,0x9f,0xfe,0xd0,0x04,0x5d,0x20,0xf9,0xa9,0xf6,0x9c,0x29,0x4f,
              0x90,0x4c,0x99,0x1b,0xdc,0x3c,0x13,0xab,0xcd,0x82,0x8f,0x32,0x1b,0xfa,0xe5,0x37},
     0x8c0249ecUL,0x8c024ab4UL,0x8c024a56UL,0x8c0d1a80UL,
     {0x8c02270cUL,0x8c02270cUL},{0x8c022712UL,0x8c022712UL}},
};




static const uint16_t kui_native_heap_routine_ops[26]={
    0x4f22,0x7ffc,0xd300,0x430b,0x0009,0xd200,0xd300,0x6522,0xd200,0x2539,0xd300,0xd100,0x6032,
    0xe3e0,0x251b,0x202b,0x2039,0x6403,0x3508,0x7420,0x2f02,0x75e0,0x7f04,0xd300,0x432b,0x4f26};
# 108 "include/kui/native_heap_restart.h"
struct kui_native_heap_start_row {
    uint32_t bytes;uint8_t sha256[32];uint32_t startup_slot,load,pr,reg;
};
static const struct kui_native_heap_start_row kui_native_heap_start_rows[4]={
    {978148u,{0x0f,0xe2,0x6e,0x03,0x43,0x48,0xae,0x5b,0x70,0xa9,0xc0,0xcb,0x4b,0xe9,0x03,0x66,
              0x92,0x7a,0xeb,0x52,0x0e,0xf9,0x3c,0xf5,0x15,0x39,0x40,0xa9,0x69,0x84,0xf5,0xb1},
     0x8c010504UL,0x8c0104b4UL,0x8c0104baUL,3u},
    {944260u,{0xd6,0x62,0xc5,0xda,0x55,0x6f,0x4d,0x0c,0x13,0x0f,0x51,0x05,0xce,0xf5,0x6f,0x67,
              0xe7,0x70,0x86,0x9c,0x18,0x83,0x44,0x99,0x85,0xbf,0x09,0xdf,0x91,0x1d,0x5a,0x19},
     0x8c018b74UL,0x8c018b10UL,0x8c018b16UL,3u},
    {1135588u,{0x08,0xf3,0x4a,0x6a,0x8b,0x55,0xa0,0x4c,0x03,0xbf,0xe4,0xe6,0xd3,0xa2,0x94,0x79,
               0x2d,0x81,0x13,0xe6,0x7f,0x79,0xc7,0x75,0x9f,0x9e,0xfb,0xae,0xff,0x29,0xb9,0xa5},
     0x8c021534UL,0x8c0214c8UL,0x8c0214ceUL,3u},
    {390788u,{0xab,0x82,0xe4,0x06,0xc7,0x24,0x86,0x71,0x77,0x8e,0xd4,0x83,0x83,0xb4,0xb7,0x85,
              0xec,0xb5,0x32,0x8f,0x62,0xf6,0x22,0x8e,0xeb,0xb6,0xe4,0xd0,0x64,0xb4,0x1d,0x7d},
     0x8c011c5cUL,0x8c011b8eUL,0x8c011b9eUL,2u},
};


static const uint16_t kui_native_heap_start_r2[5]={0x20e9,0x3508,0x6403,0x1f03,0x75e0};
# 391 "src/loader/vmu_native_passive.c" 2
extern struct kui_native_heap_restart_block kui_native_heap_restart_block;
extern const char kui_native_heap_restart_entry[];







static uint32_t driver_restarts;

# 1 "src/loader/vmu_native_metadata_cache.inc" 1
# 403 "src/loader/vmu_native_passive.c" 2
static struct {
    struct kui_vmu_native_profile timing;
    uint32_t clock_started,clock_first,clock_last,clock_samples,clock_invalid;
    uint32_t ccr_first,ccr_last,ice_off,gesture_count,active,capture_poll_start;
    uint32_t fast_submit,full_submit,fast_complete,full_complete;
} diagnostic;
# 1 "src/loader/vmu_native_phase.inc" 1
# 14 "src/loader/vmu_native_phase.inc"
enum native_raw_flags {
    NATIVE_RAW_SPAN=1u,NATIVE_RAW_WORDS=2u,NATIVE_RAW_VIDEO=4u
};
enum native_phase_flags {
    NATIVE_PHASE_CLOCK=1u,NATIVE_PHASE_READ=2u,NATIVE_PHASE_VIDEO=4u,
    NATIVE_PHASE_UNWIND=8u,NATIVE_PHASE_WAIT=16u,NATIVE_PHASE_WRAP=32u
};
typedef 
# 21 "src/loader/vmu_native_phase.inc" 3 4
       _Bool 
# 21 "src/loader/vmu_native_phase.inc"
            (*native_phase_read)(void *,uint32_t,unsigned,uint32_t *);
# 30 "src/loader/vmu_native_phase.inc"
struct native_phase_record {
    union {
        struct {
            uint8_t kind,flags;uint16_t reserved;
            uint32_t scan_begin,scan_end;
            uint32_t load,vblank,control,tick_begin,tick_end;
            uint32_t pc,pr,sr,event,video_counter;
        };
        uint32_t words[13];
    };
};
struct native_raw_owner {
    union {
        struct {uint32_t frame,words,flags,tick,pr,sr,load,vblank,control,scan,event;};
        uint32_t header[11];
    };
    uint32_t data[192u];
};
# 1 "src/loader/vmu_native_wait_capture.inc" 1





enum native_wait_capture_flags {
    NATIVE_WAIT_UNWOUND=1u, NATIVE_WAIT_BANK_VALID=2u, NATIVE_WAIT_PC=4u,
    NATIVE_WAIT_OPERANDS_CHECKED=8u, NATIVE_WAIT_OPERANDS_MATCH=16u,
    NATIVE_WAIT_T_CHECKED=32u, NATIVE_WAIT_T_MATCH=64u
};
struct native_wait_record {
    uint32_t flags,frame,pc,pr,ssr,r0,r4,r12,r13,r14,isr_sr,vbr;
    uint32_t scan_begin,scan_end,tick_begin,tick_end,video_counter;
};
struct native_wait_capture {
    uint32_t attempts,valid,unwind_fail,read_fail,waits,operand_match,operand_bad;
    uint32_t bank_bad,t_checked,t_match,t_bad,first_wait,first_bad,ready;
    struct native_wait_record record[8u];

    uint32_t snapshot[32];
};
_Static_assert(sizeof(struct native_wait_record)==68u,"Wait record ABI");
_Static_assert(sizeof(struct native_wait_capture)<=884u,"Wait capture reuses phase union");
static 
# 24 "src/loader/vmu_native_wait_capture.inc" 3 4
      _Bool 
# 24 "src/loader/vmu_native_wait_capture.inc"
           native_phase_unwind(struct native_phase_record *,uint32_t,uint32_t,
    unsigned,native_phase_read,void *);
static 
# 26 "src/loader/vmu_native_wait_capture.inc" 3 4
      _Bool 
# 26 "src/loader/vmu_native_wait_capture.inc"
           native_phase_wait(const struct native_phase_record *);
static inline void native_wait_capture_reset(struct native_wait_capture *c) {
    memset(c,0,sizeof(*c));c->first_wait=c->first_bad=0xffffffffUL
# 28 "src/loader/vmu_native_wait_capture.inc"
                                                               ;
}
static inline 
# 30 "src/loader/vmu_native_wait_capture.inc" 3 4
             _Bool 
# 30 "src/loader/vmu_native_wait_capture.inc"
                  native_wait_capture_ready(const struct native_wait_capture *c) {
    return c && c->ready!=0u;
}
static inline 
# 33 "src/loader/vmu_native_wait_capture.inc" 3 4
             _Bool 
# 33 "src/loader/vmu_native_wait_capture.inc"
                  native_wait_capture_finish(struct native_wait_capture *c) {
    if(c->valid==8u) c->ready=1u;
    else if(c->attempts==120u) c->ready=2u;
    return native_wait_capture_ready(c);
}
static inline 
# 38 "src/loader/vmu_native_wait_capture.inc" 3 4
             _Bool 
# 38 "src/loader/vmu_native_wait_capture.inc"
                  native_wait_capture_add(struct native_wait_capture *c,uint32_t frame,
    uint32_t lease,unsigned lease_bytes,native_phase_read read,void *context) {
    if(!c || c->ready) return native_wait_capture_ready(c);
    ++c->attempts;
    if(!read) {++c->read_fail;return native_wait_capture_finish(c);}
    struct native_phase_record owner={.kind=KUI_VMU_NATIVE_PROFILE_COMPLETE};


    if(!native_phase_unwind(&owner,frame,lease,lease_bytes,read,context)) {
        ++c->unwind_fail;return native_wait_capture_finish(c);
    }
    struct native_wait_record *r=&c->record[c->valid];memset(r,0,sizeof(*r));
    r->flags=NATIVE_WAIT_UNWOUND;r->frame=frame;
    r->pc=owner.pc;r->pr=owner.pr;r->ssr=owner.sr;



    static const unsigned offsets[]={308u,312u,328u,360u,364u,368u,380u};
    uint32_t *const values[]={&r->isr_sr,&r->r0,&r->r4,&r->r12,&r->r13,&r->r14,&r->vbr};
    
# 57 "src/loader/vmu_native_wait_capture.inc" 3 4
   _Bool 
# 57 "src/loader/vmu_native_wait_capture.inc"
        got=read(context,0xa05f810cUL,4u,&r->scan_begin);
    got=read(context,0xffd8000cUL,4u,&r->tick_begin) && got;
    for(unsigned i=0u;i<7u;i++)
        got=read(context,frame+offsets[i],4u,values[i]) && got;
    got=read(context,0x8c358d18UL,4u,&r->video_counter) && got;
    got=read(context,0xffd8000cUL,4u,&r->tick_end) && got;
    got=read(context,0xa05f810cUL,4u,&r->scan_end) && got;
    if(!got) {memset(r,0,sizeof(*r));++c->read_fail;return native_wait_capture_finish(c);}
    
# 65 "src/loader/vmu_native_wait_capture.inc" 3 4
   _Bool 
# 65 "src/loader/vmu_native_wait_capture.inc"
        bank=(r->ssr&0x60000000UL)==0x60000000UL &&
        (r->isr_sr&0x60000000UL)==0x60000000UL;
    if(bank) r->flags|=NATIVE_WAIT_BANK_VALID;else ++c->bank_bad;
    
# 68 "src/loader/vmu_native_wait_capture.inc" 3 4
   _Bool 
# 68 "src/loader/vmu_native_wait_capture.inc"
        wait=native_phase_wait(&owner),bad=!bank;
    if(wait) {
        r->flags|=NATIVE_WAIT_PC;++c->waits;
        if(c->first_wait==0xffffffffUL
# 71 "src/loader/vmu_native_wait_capture.inc"
                                   ) c->first_wait=c->valid;
        if(bank) {
            r->flags|=NATIVE_WAIT_OPERANDS_CHECKED;
            if(r->r12==0x8c1f1f36UL && r->r13==0x3ffUL &&
               r->r14==0x10cUL && r->r4==0x10cUL) {
                r->flags|=NATIVE_WAIT_OPERANDS_MATCH;++c->operand_match;
            } else {++c->operand_bad;bad=
# 77 "src/loader/vmu_native_wait_capture.inc" 3 4
                                        1
# 77 "src/loader/vmu_native_wait_capture.inc"
                                            ;}
        }


        if(bank && r->pc==0x8c1f362eUL) {
            r->flags|=NATIVE_WAIT_T_CHECKED;++c->t_checked;
            if((r->ssr&1u)==((r->r0&r->r13)==0u)) {
                r->flags|=NATIVE_WAIT_T_MATCH;++c->t_match;
            } else {++c->t_bad;bad=
# 85 "src/loader/vmu_native_wait_capture.inc" 3 4
                                  1
# 85 "src/loader/vmu_native_wait_capture.inc"
                                      ;}
        }
    }
    if(wait && bad && c->first_bad==0xffffffffUL
# 88 "src/loader/vmu_native_wait_capture.inc"
                                             ) c->first_bad=c->valid;
    ++c->valid;return native_wait_capture_finish(c);
}
# 49 "src/loader/vmu_native_phase.inc" 2
struct native_phase_state {
    uint32_t enabled,sequence,count,valid,waits,wraps;
    union {
        struct {struct native_phase_record pending,ring[16u];};
        struct native_raw_owner raw;
        struct native_wait_capture wait;
    };
};
_Static_assert(KUI_VMU_NATIVE_PROFILE_SUBMIT==0u && KUI_VMU_NATIVE_PROFILE_COMPLETE==1u,
    "Phase kind byte contains only submit or complete");
_Static_assert((NATIVE_PHASE_CLOCK|NATIVE_PHASE_READ|NATIVE_PHASE_VIDEO|
    NATIVE_PHASE_UNWIND|NATIVE_PHASE_WAIT|NATIVE_PHASE_WRAP)==0x3fu,
    "Every phase flag fits the private byte");
_Static_assert(sizeof(struct native_phase_record)==52u && sizeof(struct native_phase_state)==908u,
    "Terminal snapshot must not grow retained phase storage");
static void native_phase_reset(struct native_phase_state *p,
# 64 "src/loader/vmu_native_phase.inc" 3 4
                                                           _Bool 
# 64 "src/loader/vmu_native_phase.inc"
                                                                enabled) {
    memset(p,0,sizeof(*p));p->enabled=enabled?1u:0u;
}
static 
# 67 "src/loader/vmu_native_phase.inc" 3 4
      _Bool 
# 67 "src/loader/vmu_native_phase.inc"
           native_phase_span_from(uint32_t frame,unsigned bytes,uint32_t lease,
    unsigned lease_bytes,uint32_t minimum) {
    uint32_t area=frame&0xe0000000UL,at=frame&0x1fffffffUL;
    uint32_t owned=lease&0x1fffffffUL;
    return (area==0u || area==0x80000000UL || area==0xa0000000UL) &&
        !(frame&3u) && at>=minimum && at<0x0d000000UL &&
        bytes<=0x0d000000UL -at && owned>=0x0c000000UL &&
        owned<0x0d000000UL && lease_bytes && lease_bytes<=0x0d000000UL -owned &&
        !(at<owned+lease_bytes && owned<at+bytes);
}
static 
# 77 "src/loader/vmu_native_phase.inc" 3 4
      _Bool 
# 77 "src/loader/vmu_native_phase.inc"
           native_phase_span(uint32_t frame,unsigned bytes,uint32_t lease,unsigned lease_bytes) {
    return native_phase_span_from(frame,bytes,lease,lease_bytes,0x0c010000UL);
}





static void native_raw_owner_capture(struct native_phase_state *p,
# 85 "src/loader/vmu_native_phase.inc" 3 4
                                                                 _Bool 
# 85 "src/loader/vmu_native_phase.inc"
                                                                      profile,
    uint32_t frame,uint32_t pr,uint32_t sr,uint32_t tick,
    uint32_t lease,unsigned lease_bytes,native_phase_read read,void *context) {
    if(!profile || p->enabled) return;
    p->enabled=2u;
    struct native_raw_owner *r=&p->raw;memset(r,0,sizeof(*r));
    r->frame=frame;r->pr=pr;r->sr=sr;r->tick=tick;


    if(!native_phase_span_from(frame,sizeof(r->data),lease,lease_bytes,
       0x0c008100UL)) return;
    r->flags=NATIVE_RAW_SPAN;
    static const uint32_t registers[]={0xa05f80d8UL,0xa05f80ccUL,
        0xa05f80d0UL,0xa05f810cUL,0xff000028UL};
    
# 99 "src/loader/vmu_native_phase.inc" 3 4
   _Bool 
# 99 "src/loader/vmu_native_phase.inc"
        video=
# 99 "src/loader/vmu_native_phase.inc" 3 4
              1
# 99 "src/loader/vmu_native_phase.inc"
                  ;
    for(unsigned i=0u;i<5u;i++)
        if(!read(context,registers[i],4u,&r->header[6u+i])) video=
# 101 "src/loader/vmu_native_phase.inc" 3 4
                                                                 0
# 101 "src/loader/vmu_native_phase.inc"
                                                                      ;
    if(video) r->flags|=NATIVE_RAW_VIDEO;
    for(;r->words<192u;r->words++)
        if(!read(context,frame+4u*r->words,4u,&r->data[r->words])) return;
    r->flags|=NATIVE_RAW_WORDS;
}
static 
# 107 "src/loader/vmu_native_phase.inc" 3 4
      _Bool 
# 107 "src/loader/vmu_native_phase.inc"
           native_phase_word(native_phase_read read,void *context,uint32_t frame,
    unsigned offset,uint32_t expected,uint32_t alternate) {
    uint32_t value;

    return read(context,frame+offset,4u,&value) && (value==expected || value==alternate);
}
static 
# 113 "src/loader/vmu_native_phase.inc" 3 4
      _Bool 
# 113 "src/loader/vmu_native_phase.inc"
           native_phase_unwind(struct native_phase_record *r,uint32_t frame,
    uint32_t lease,unsigned lease_bytes,native_phase_read read,void *context) {



    struct witness {uint16_t offset,alternate_low;uint32_t expected;};
    static const struct witness submit[]={
        {76u,0x19b0u,0x8c1b1944UL},
        {96u,0x0a1cu,0x8c1b0a1cUL},
        {120u,0x1bacu,0x8c1f1bacUL},
        {128u,0x1ad8u,0x8c1f1ad8UL},
        {200u,0xa348u,0x8c1da1bcUL}};
    static const struct witness complete[]={
        {88u,0x1500u,0x8c1b1500UL},
        {120u,0x09f6u,0x8c1b09f6UL},
        {140u,0x0ad2u,0x8c1b0ad2UL},
        {148u,0xa348u,0x8c1da1bcUL}};
    unsigned pr,pc,sr,bytes,count;const struct witness *words;
    if(r->kind==KUI_VMU_NATIVE_PROFILE_SUBMIT) {
        bytes=460u;words=submit;count=5u;
        pr=448u;pc=452u;sr=456u;
    } else if(r->kind==KUI_VMU_NATIVE_PROFILE_COMPLETE) {
        bytes=400u;words=complete;count=4u;
        pr=388u;pc=392u;sr=396u;
    } else return 
# 137 "src/loader/vmu_native_phase.inc" 3 4
                 0
# 137 "src/loader/vmu_native_phase.inc"
                      ;
    if(!native_phase_span(frame,bytes,lease,lease_bytes)) return 
# 138 "src/loader/vmu_native_phase.inc" 3 4
                                                                0
# 138 "src/loader/vmu_native_phase.inc"
                                                                     ;
    for(unsigned i=0u;i<count;i++)
        if(!native_phase_word(read,context,frame,words[i].offset,words[i].expected,
           (words[i].expected&0xffff0000UL)|words[i].alternate_low)) return 
# 141 "src/loader/vmu_native_phase.inc" 3 4
                                                                                   0
# 141 "src/loader/vmu_native_phase.inc"
                                                                                        ;
    return read(context,frame+pr,4u,&r->pr) && read(context,frame+pc,4u,&r->pc) &&
        read(context,frame+sr,4u,&r->sr);
}
static 
# 145 "src/loader/vmu_native_phase.inc" 3 4
      _Bool 
# 145 "src/loader/vmu_native_phase.inc"
           native_phase_wait(const struct native_phase_record *r) {
    return (!(r->pc&1u) && r->pc>=0x8c1f3628UL && r->pc<=0x8c1f362eUL) ||
        (!(r->pc&1u) && r->pc>=0x8c1f1f36UL && r->pc<=0x8c1f1f3aUL &&
         r->pr==0x8c1f362cUL);
}
static void native_phase_begin(struct native_phase_state *p,unsigned kind,uint32_t frame,
    uint32_t lease,unsigned lease_bytes,const struct kui_vmu_native_profile_sample *clock,
    native_phase_read read,void *context) {
    if(p->enabled!=1u) return;
    struct native_phase_record *r=&p->pending;memset(r,0,sizeof(*r));

    r->kind=kind<=KUI_VMU_NATIVE_PROFILE_COMPLETE?(uint8_t)kind:0xff
# 156 "src/loader/vmu_native_phase.inc"
                                                                        ;
    if(clock) r->tick_begin=clock->counter;
    if(kui_vmu_native_profile_sample_valid(clock)) r->flags|=NATIVE_PHASE_CLOCK;
    
# 159 "src/loader/vmu_native_phase.inc" 3 4
   _Bool 
# 159 "src/loader/vmu_native_phase.inc"
        got=read(context,0xa05f80d8UL,4u,&r->load);
    got=read(context,0xa05f80ccUL,4u,&r->vblank) && got;
    got=read(context,0xa05f80d0UL,4u,&r->control) && got;
    got=read(context,0xa05f810cUL,4u,&r->scan_begin) && got;
    got=read(context,0xff000028UL,4u,&r->event) && got;
    got=read(context,0x8c358d18UL,4u,&r->video_counter) && got;
    if(got) r->flags|=NATIVE_PHASE_READ;
    if(native_phase_unwind(r,frame,lease,lease_bytes,read,context)) {
        r->flags|=NATIVE_PHASE_UNWIND;
        if(native_phase_wait(r)) r->flags|=NATIVE_PHASE_WAIT;
    }
}
static void native_phase_end(struct native_phase_state *p,
    const struct kui_vmu_native_profile_sample *clock,native_phase_read read,void *context) {
    if(p->enabled!=1u) return;
    struct native_phase_record *r=&p->pending;uint32_t load=0u,vblank=0u,control=0u;
    if(clock) r->tick_end=clock->counter;
    if(!kui_vmu_native_profile_sample_valid(clock) ||
       r->tick_begin-r->tick_end>0x7fffffffUL) r->flags&=~NATIVE_PHASE_CLOCK;
    
# 178 "src/loader/vmu_native_phase.inc" 3 4
   _Bool 
# 178 "src/loader/vmu_native_phase.inc"
        got=read(context,0xa05f80d8UL,4u,&load);
    got=read(context,0xa05f80ccUL,4u,&vblank) && got;
    got=read(context,0xa05f80d0UL,4u,&control) && got;
    got=read(context,0xa05f810cUL,4u,&r->scan_end) && got;
    if(!got) r->flags&=~NATIVE_PHASE_READ;
    if(got && load==r->load && vblank==r->vblank && control==r->control) r->flags|=NATIVE_PHASE_VIDEO;
    unsigned required=NATIVE_PHASE_CLOCK|NATIVE_PHASE_READ|NATIVE_PHASE_VIDEO;
    if((r->flags&required)==required) {
        if(p->valid!=0xffffffffUL
# 186 "src/loader/vmu_native_phase.inc"
                              ) ++p->valid;
        if(r->flags&NATIVE_PHASE_WAIT) {if(p->waits!=0xffffffffUL
# 187 "src/loader/vmu_native_phase.inc"
                                                              ) ++p->waits;}
        uint32_t begin=r->scan_begin&1023u,end=r->scan_end&1023u;
        if(begin>end && end) {r->flags|=NATIVE_PHASE_WRAP;if(p->wraps!=0xffffffffUL
# 189 "src/loader/vmu_native_phase.inc"
                                                                                ) ++p->wraps;}
    }
    p->ring[p->sequence&(16u -1u)]=*r;
    ++p->sequence;if(p->count<16u) ++p->count;
}
# 410 "src/loader/vmu_native_passive.c" 2
static struct native_phase_state diagnostic_phase;

# 1 "src/loader/vmu_native_reader_capture.inc" 1





# 1 "include/kui/native_reader_capture.h" 1
# 10 "include/kui/native_reader_capture.h"
struct kui_reader_capture_sample {
    uint32_t tick,valid,call_max,irq_max,irq_blocks,call_blocks,polled;
    uint32_t crc,token_errors,foreign,repaired,overruns,deferred;
    uint32_t function,command,token,block,done,pending,pr;
};
struct kui_reader_capture_event {
    uint32_t gap,call_max,irq_max,irq_blocks,call_blocks,polled;
    uint32_t crc,token_errors,foreign,repaired,overruns,deferred;
    uint32_t function,command,token,block,done,pending,pr,previous_token;
};
struct kui_reader_capture {
    uint32_t samples,bad,have_previous,gap_max,call_max,irq_max,top_count;
    struct kui_reader_capture_sample first,previous;
    struct kui_reader_capture_event top[4u];
};
static inline void kui_reader_capture_reset(struct kui_reader_capture *c) {
    memset(c,0,sizeof(*c));
}
static inline void kui_reader_capture_add(struct kui_reader_capture *c,
    const struct kui_reader_capture_sample *s) {
    ++c->samples;
    if(!c->have_previous) {c->first=*s;c->previous=*s;c->have_previous=1u;return;}
    const struct kui_reader_capture_sample *p=&c->previous;
    uint32_t gap=p->tick-s->tick;
    if(!p->valid || !s->valid || gap>0x7fffffffUL ||
       s->call_max>0x7fffffffUL || s->irq_max>0x7fffffffUL) {
        ++c->bad;c->previous=*s;return;
    }
    if(gap>c->gap_max)c->gap_max=gap;
    if(s->call_max>c->call_max)c->call_max=s->call_max;
    if(s->irq_max>c->irq_max)c->irq_max=s->irq_max;
    unsigned at=0u;
    while(at<c->top_count && c->top[at].gap>=gap)++at;
    if(at<4u) {
        if(c->top_count<4u)++c->top_count;
        for(unsigned i=c->top_count-1u;i>at;--i)c->top[i]=c->top[i-1u];
        c->top[at]=(struct kui_reader_capture_event){
            .gap=gap,.call_max=s->call_max,.irq_max=s->irq_max,
            .irq_blocks=s->irq_blocks-p->irq_blocks,.call_blocks=s->call_blocks-p->call_blocks,
            .polled=s->polled-p->polled,.crc=s->crc-p->crc,
            .token_errors=s->token_errors-p->token_errors,.foreign=s->foreign-p->foreign,
            .repaired=s->repaired-p->repaired,.overruns=s->overruns-p->overruns,
            .deferred=s->deferred-p->deferred,.function=s->function,.command=s->command,
            .token=s->token,.block=s->block,.done=s->done,.pending=s->pending,
            .pr=s->pr,.previous_token=p->token};
    }
    c->previous=*s;
}
# 7 "src/loader/vmu_native_reader_capture.inc" 2
__asm__(".global __kui_native_reader_stall_capture\n"
        ".set __kui_native_reader_stall_capture,1\n");
# 20 "src/loader/vmu_native_reader_capture.inc"
# 1 "src/loader/retail_async.h" 1



# 1 "include/kui/retail_gd.h" 1






# 1 "include/kui/retail_native_drive.h" 1
# 8 "include/kui/retail_gd.h" 2
# 103 "include/kui/retail_gd.h"
enum kui_retail_map_access {


    KUI_RETAIL_MAP_VALIDATE = 2,


    KUI_RETAIL_MAP_DMA_VALIDATE = 3,
    KUI_RETAIL_MAP_DMA_WRITE = 4
};
enum kui_retail_gd_command {
    KUI_RETAIL_GD_GETTOC = 18, KUI_RETAIL_GD_PLAY = 20, KUI_RETAIL_GD_PLAY2 = 21,
    KUI_RETAIL_GD_PAUSE = 22, KUI_RETAIL_GD_RELEASE = 23, KUI_RETAIL_GD_SEEK = 27,
    KUI_RETAIL_GD_REQ_MODE = 30, KUI_RETAIL_GD_SET_MODE = 31,
    KUI_RETAIL_GD_GETSCD = 34,
    KUI_RETAIL_GD_REQ_STAT = 36, KUI_RETAIL_GD_GET_VERS = 40
};
# 161 "include/kui/retail_gd.h"
enum kui_retail_gd_rejection {
    KUI_RETAIL_GD_REJECT_NONE,
    KUI_RETAIL_GD_REJECT_OWNED,
    KUI_RETAIL_GD_REJECT_UNSUPPORTED,
    KUI_RETAIL_GD_REJECT_PARAMETERS,
    KUI_RETAIL_GD_REJECT_READ_FAD,
    KUI_RETAIL_GD_REJECT_READ_COUNT,
    KUI_RETAIL_GD_REJECT_READ_FLAGS,
    KUI_RETAIL_GD_REJECT_DESTINATION,
    KUI_RETAIL_GD_REJECT_IMAGE_RANGE,
    KUI_RETAIL_GD_REJECT_COMMAND_PARAMETERS,
    KUI_RETAIL_GD_REJECT_FUNCTION_ARGUMENT
};



enum kui_retail_gd_transfer_rejection {
    KUI_RETAIL_GD_TRANSFER_NONE,
    KUI_RETAIL_GD_TRANSFER_OWNERSHIP,
    KUI_RETAIL_GD_TRANSFER_STATE,
    KUI_RETAIL_GD_TRANSFER_PACKET,
    KUI_RETAIL_GD_TRANSFER_EMPTY,
    KUI_RETAIL_GD_TRANSFER_CURSOR,
    KUI_RETAIL_GD_TRANSFER_REMAINING,
    KUI_RETAIL_GD_TRANSFER_BYTE_ALIGNMENT,
    KUI_RETAIL_GD_TRANSFER_SECTOR_ALIGNMENT,
    KUI_RETAIL_GD_TRANSFER_DESTINATION
};







struct kui_retail_gd_diagnostics {

    uint32_t calls, requests, exec_calls, read_steps, sectors_read, rejected;
    uint32_t last_function, last_command, last_lba, last_count, last_destination;

    uint32_t last_error;
    int32_t last_result;



};
struct kui_retail_gd {
    struct kui_gd_ops ops;
    const union kui_retail_slot *tracks;
    uint32_t track_count, guest_begin, guest_end;
    uint32_t sector_part, track_type, sector_bytes;
    uint32_t token, command, lba, count, destination, area, request_bytes;
    uint32_t completed_bytes, error, pending, executing, initialized;
    uint32_t position_lba, drive_status, mode[4], outputs[4];
    uint32_t disc_type;
    int32_t status;


    uint32_t step;
# 252 "include/kui/retail_gd.h"
    struct kui_retail_gd_diagnostics diag;
};
# 268 "include/kui/retail_gd.h"
int kui_retail_gd_init(struct kui_retail_gd *, const union kui_retail_slot *tracks,
    uint32_t count, const struct kui_gd_ops *, uint32_t guest_begin,
    uint32_t guest_end);





void kui_retail_gd_init_validated(struct kui_retail_gd *, const union kui_retail_slot *tracks,
    uint32_t count, const struct kui_gd_ops *, uint32_t guest_begin,
    uint32_t guest_end);




void kui_retail_gd_init_prepared(struct kui_retail_gd *, const struct kui_retail_manifest *,
    const struct kui_gd_ops *, uint32_t guest_begin, uint32_t guest_end);


void kui_retail_gd_set_disc_type(struct kui_retail_gd *, uint32_t disc_type,
    uint32_t session_lba);
# 324 "include/kui/retail_gd.h"
int32_t kui_retail_gd_dispatch(struct kui_retail_gd *, uint32_t r4,
    uint32_t r5, uint32_t r6, uint32_t r7);







void kui_retail_gd_progress(struct kui_retail_gd *, uint32_t sectors, uint32_t error);
# 5 "src/loader/retail_async.h" 2
# 1 "include/kui/retail_cursor.h" 1
# 21 "include/kui/retail_cursor.h"
typedef void (*kui_retail_cursor_write)(void *context, uint32_t offset,
    const uint8_t *bytes, uint32_t count);
struct kui_retail_cursor {
    const struct kui_retail_manifest *manifest;
    kui_retail_cursor_write write;
    void *context;
    uint32_t lba, count, raw;
    uint32_t done;
    uint32_t offset;
    uint32_t track;
    uint32_t block;
    uint32_t run;
    uint32_t subheader;
};

enum kui_game_result kui_retail_cursor_begin(struct kui_retail_cursor *,
    const struct kui_retail_manifest *, uint32_t lba, uint32_t count,
    enum kui_game_sector_format, kui_retail_cursor_write, void *context);



enum kui_game_result kui_retail_cursor_feed(struct kui_retail_cursor *, const uint8_t block[512]);
# 6 "src/loader/retail_async.h" 2
# 1 "src/loader/retail_storage.h" 1



# 1 "src/loader/retail_sd.h" 1
# 26 "src/loader/retail_sd.h"
enum kui_loader_sd_result kui_retail_sd_init(struct kui_loader_sd *card);




enum kui_loader_sd_result kui_retail_sd_adopt(struct kui_loader_sd *card,
    const struct kui_loader_sd *prepared);
# 42 "src/loader/retail_sd.h"
enum kui_loader_sd_result kui_retail_sd_read_run(struct kui_loader_sd *card,
    struct kui_loader_sd_stream *stream, uint32_t lba, uint32_t available,
    uint8_t out[512]);
enum kui_loader_sd_result kui_retail_sd_acquire(void);
void kui_retail_sd_release(void);
# 5 "src/loader/retail_storage.h" 2

# 1 "include/kui/ata.h" 1
# 11 "include/kui/ata.h"
enum kui_ata_reg {
    KUI_ATA_ALTSTATUS, KUI_ATA_STATUS, KUI_ATA_ERROR, KUI_ATA_COUNT,
    KUI_ATA_LBA0, KUI_ATA_LBA1, KUI_ATA_LBA2, KUI_ATA_DEVICE, KUI_ATA_COMMAND
};
struct kui_ata_bus {
    void *ctx;
    uint8_t (*read8)(void *, enum kui_ata_reg);
    void (*write8)(void *, enum kui_ata_reg, uint8_t);
    uint16_t (*read16)(void *);
    void (*write16)(void *, uint16_t);
    
# 21 "include/kui/ata.h" 3 4
   _Bool 
# 21 "include/kui/ata.h"
        (*dma_busy)(void *);

    void (*prepare)(void *);


    uint64_t (*now_us)(void *);
    void (*pause)(void *);


    
# 30 "include/kui/ata.h" 3 4
   _Bool 
# 30 "include/kui/ata.h"
        (*activate)(void *);


    void (*read_sector)(void *, void *);
    void (*write_sector)(void *, const void *);
};
enum kui_ata_error {
    KUI_ATA_OK, KUI_ATA_INVALID, KUI_ATA_BUSY, KUI_ATA_ABSENT,
    KUI_ATA_TIMEOUT, KUI_ATA_DEVICE_ERROR, KUI_ATA_UNSUPPORTED, KUI_ATA_RANGE,
    KUI_ATA_PROTECTION
};
struct kui_ata {
    const struct kui_ata_bus *bus;
    uint64_t sectors;
    
# 44 "include/kui/ata.h" 3 4
   _Bool 
# 44 "include/kui/ata.h"
        ready, lba48, write_cache, flush_supported;
    enum kui_ata_error error;
    uint64_t read_next_lba;
    uint8_t read_remaining, read_previous;
    
# 48 "include/kui/ata.h" 3 4
   _Bool 
# 48 "include/kui/ata.h"
        read_active;
};








# 57 "include/kui/ata.h" 3 4
_Bool 
# 57 "include/kui/ata.h"
    kui_ata_init(struct kui_ata *, const struct kui_ata_bus *);

# 58 "include/kui/ata.h" 3 4
_Bool 
# 58 "include/kui/ata.h"
    kui_ata_read(struct kui_ata *, uint64_t lba, uint32_t count, void *data);

# 59 "include/kui/ata.h" 3 4
_Bool 
# 59 "include/kui/ata.h"
    kui_ata_write(struct kui_ata *, uint64_t lba, uint32_t count, const void *data);

# 60 "include/kui/ata.h" 3 4
_Bool 
# 60 "include/kui/ata.h"
    kui_ata_sync(struct kui_ata *);







# 67 "include/kui/ata.h" 3 4
_Bool 
# 67 "include/kui/ata.h"
    kui_ata_read_run(struct kui_ata *, uint64_t lba, uint32_t available, void *data);

# 68 "include/kui/ata.h" 3 4
_Bool 
# 68 "include/kui/ata.h"
    kui_ata_read_stop(struct kui_ata *);

void kui_ata_shutdown(struct kui_ata *);
const struct kui_ata_bus *kui_ata_native_bus(void);
# 7 "src/loader/retail_storage.h" 2

struct kui_retail_storage {
    uint32_t transport;
    union { struct kui_loader_sd sd; struct kui_ata ata; } device;
    struct kui_loader_sd_stream stream;
};
# 21 "src/loader/retail_storage.h"
static inline __attribute__((always_inline)) enum kui_loader_sd_result kui_retail_storage_init(struct kui_retail_storage *, uint32_t transport);
static inline __attribute__((always_inline)) enum kui_loader_sd_result kui_retail_storage_adopt(struct kui_retail_storage *, const struct kui_retail_storage *);
static inline __attribute__((always_inline)) enum kui_loader_sd_result kui_retail_storage_acquire(struct kui_retail_storage *);
static inline __attribute__((always_inline)) enum kui_loader_sd_result kui_retail_storage_read_run(struct kui_retail_storage *, uint32_t lba, uint32_t available, uint8_t out[512]);
static inline __attribute__((always_inline)) enum kui_loader_sd_result kui_retail_storage_stop(struct kui_retail_storage *);
static inline __attribute__((always_inline)) void kui_retail_storage_release(struct kui_retail_storage *);
static inline __attribute__((always_inline)) uint64_t kui_retail_storage_blocks(const struct kui_retail_storage *);
static inline __attribute__((always_inline)) const char *kui_retail_storage_name(uint32_t transport);

# 1 "src/loader/retail_storage_impl.h" 1

# 1 "src/loader/sci_sd_bus.h" 1
# 34 "src/loader/sci_sd_bus.h"
enum kui_loader_sd_result kui_sci_sd_acquire(void);
void kui_sci_sd_release(void);



struct kui_sci_sd_port {
    uint32_t work, mode;
    uint16_t data;
    uint8_t smr, brr, scr, ptr, standby;
    
# 43 "src/loader/sci_sd_bus.h" 3 4
   _Bool 
# 43 "src/loader/sci_sd_bus.h"
        acquired, fault, slow;
};
const struct kui_loader_sd_bus *kui_sci_sd_bus(void);

# 46 "src/loader/sci_sd_bus.h" 3 4
_Bool 
# 46 "src/loader/sci_sd_bus.h"
    kui_sci_sd_healthy(void);
# 63 "src/loader/sci_sd_bus.h"

# 63 "src/loader/sci_sd_bus.h" 3 4
_Bool 
# 63 "src/loader/sci_sd_bus.h"
    kui_sci_sd_faulted(void);
# 3 "src/loader/retail_storage_impl.h" 2






_Static_assert(1 >= KUI_STORAGE_SCIF &&
               1 <= KUI_STORAGE_IDE, "resident transport");

static inline uint32_t selected(const struct kui_retail_storage *s) {

    (void)s;
    return 1;



}
static inline 
# 20 "src/loader/retail_storage_impl.h" 3 4
             _Bool 
# 20 "src/loader/retail_storage_impl.h"
                  supported(uint32_t transport) {

    return transport == 1;



}

static inline __attribute__((always_inline)) const char *kui_retail_storage_name(uint32_t transport) {

    (void)transport;



    return "SCI MICROSD";
# 46 "src/loader/retail_storage_impl.h"
}
static inline __attribute__((always_inline)) uint64_t kui_retail_storage_blocks(const struct kui_retail_storage *s) {
    return selected(s) == KUI_STORAGE_IDE ? s->device.ata.sectors : s->device.sd.blocks;
}
static inline __attribute__((always_inline)) enum kui_loader_sd_result kui_retail_storage_init(struct kui_retail_storage *s, uint32_t transport) {
    if(!s || !supported(transport)) return KUI_LOADER_SD_ARGUMENT;
    memset(s, 0, sizeof(*s)); s->transport = transport;
    if(selected(s) == KUI_STORAGE_IDE)
        return kui_ata_init(&s->device.ata, kui_ata_native_bus()) ? KUI_LOADER_SD_OK : KUI_LOADER_SD_NOT_READY;
    if(selected(s) == KUI_STORAGE_SCIF) return kui_retail_sd_init(&s->device.sd);
    enum kui_loader_sd_result r = kui_sci_sd_acquire();
    if(r != KUI_LOADER_SD_OK) return r;
    r = kui_loader_sd_init_bus(&s->device.sd, kui_sci_sd_bus());
    if(r == KUI_LOADER_SD_OK && !kui_sci_sd_healthy()) {
        s->device.sd.ready = 
# 60 "src/loader/retail_storage_impl.h" 3 4
                            0
# 60 "src/loader/retail_storage_impl.h"
                                 ; r = KUI_LOADER_SD_TIMEOUT;
    }
    kui_sci_sd_release();
    return r;
}
static inline __attribute__((always_inline)) enum kui_loader_sd_result kui_retail_storage_adopt(struct kui_retail_storage *s,
    const struct kui_retail_storage *prepared) {
    if(!s || !prepared || s == prepared || !supported(prepared->transport))
        return KUI_LOADER_SD_ARGUMENT;
    if(prepared->stream.active ||
       (selected(prepared) == KUI_STORAGE_IDE && prepared->device.ata.read_active))
        return KUI_LOADER_SD_NOT_READY;
    memset(s, 0, sizeof(*s)); s->transport = prepared->transport;
    if(selected(s) == KUI_STORAGE_IDE) {
        if(!prepared->device.ata.ready || !prepared->device.ata.sectors)
            return KUI_LOADER_SD_NOT_READY;
        s->device.ata = prepared->device.ata;
        s->device.ata.bus = kui_ata_native_bus();
        return s->device.ata.bus ? KUI_LOADER_SD_OK : KUI_LOADER_SD_UNSUPPORTED;
    }
    if(selected(s) == KUI_STORAGE_SCIF)
        return kui_retail_sd_adopt(&s->device.sd, &prepared->device.sd);
    if(!prepared->device.sd.ready || prepared->device.sd.slow || !prepared->device.sd.blocks)
        return KUI_LOADER_SD_NOT_READY;
    const struct kui_loader_sd_bus *bus = kui_sci_sd_bus();
    if(!bus) return KUI_LOADER_SD_UNSUPPORTED;
    s->device.sd = prepared->device.sd;
    s->device.sd.bus = *bus;
    return KUI_LOADER_SD_OK;
}
static inline __attribute__((always_inline)) enum kui_loader_sd_result kui_retail_storage_acquire(struct kui_retail_storage *s) {
    if(!s || !supported(s->transport)) return KUI_LOADER_SD_ARGUMENT;
    switch(selected(s)) {
        case KUI_STORAGE_SCIF: return kui_retail_sd_acquire();
        case KUI_STORAGE_SCI: return kui_sci_sd_acquire();
        case KUI_STORAGE_IDE: return s->device.ata.ready ? KUI_LOADER_SD_OK : KUI_LOADER_SD_NOT_READY;
        default: return KUI_LOADER_SD_ARGUMENT;
    }
}
static inline __attribute__((always_inline)) enum kui_loader_sd_result kui_retail_storage_read_run(struct kui_retail_storage *s,
    uint32_t lba, uint32_t available, uint8_t out[512]) {
    if(!s || !out || !available || !supported(s->transport))
        return KUI_LOADER_SD_ARGUMENT;
    if(selected(s) == KUI_STORAGE_IDE)
        return kui_ata_read_run(&s->device.ata, lba, available, out) ? KUI_LOADER_SD_OK : KUI_LOADER_SD_COMMAND;
    return kui_retail_sd_read_run(&s->device.sd, &s->stream, lba, available, out);
}
static inline __attribute__((always_inline)) enum kui_loader_sd_result kui_retail_storage_stop(struct kui_retail_storage *s) {
    if(!s || !supported(s->transport)) return KUI_LOADER_SD_ARGUMENT;
    if(selected(s) == KUI_STORAGE_IDE)
        return kui_ata_read_stop(&s->device.ata) ? KUI_LOADER_SD_OK : KUI_LOADER_SD_COMMAND;
    enum kui_loader_sd_result r = kui_loader_sd_stream_stop(&s->device.sd, &s->stream);
    if(selected(s) == KUI_STORAGE_SCI && !kui_sci_sd_healthy()) {
        s->device.sd.ready = 
# 113 "src/loader/retail_storage_impl.h" 3 4
                            0
# 113 "src/loader/retail_storage_impl.h"
                                 ;
        return KUI_LOADER_SD_TIMEOUT;
    }
    return r;
}
static inline __attribute__((always_inline)) void kui_retail_storage_release(struct kui_retail_storage *s) {
    if(selected(s) == KUI_STORAGE_SCIF) kui_retail_sd_release();
    else if(selected(s) == KUI_STORAGE_SCI) kui_sci_sd_release();
}
# 31 "src/loader/retail_storage.h" 2
# 7 "src/loader/retail_async.h" 2

# 1 "src/loader/sci_stream.h" 1
# 77 "src/loader/sci_stream.h"
enum kui_sci_stream_result {
    KUI_SCI_STREAM_OK, KUI_SCI_STREAM_PENDING,
    KUI_SCI_STREAM_BUSY,
    KUI_SCI_STREAM_COMMAND,
    KUI_SCI_STREAM_TOKEN,
    KUI_SCI_STREAM_CRC,
    KUI_SCI_STREAM_OVERRUN,
    KUI_SCI_STREAM_RESET
};
struct kui_sci_stream_stats {
# 97 "src/loader/sci_stream.h"
    uint32_t blocks, polled, starts, kept, overruns;
    uint32_t crc_errors, token_errors, foreign;
# 107 "src/loader/sci_stream.h"
    union {
        uint32_t repaired;
        uint32_t toy_resumed_blocks;
    };





    uint32_t ahead;
    uint32_t deferred;
# 139 "src/loader/sci_stream.h"
};

struct kui_sci_stream_state {
    const struct kui_loader_sd *card;
    uint8_t *area[2];


    uint32_t state, position, fill, ready_lba[2], kept_lba, saved[4], arrived;






    union { uint16_t lost[2]; uint32_t token_used; };
    uint8_t ready[2],wire[2],rdr[2];
    uint8_t token_bounded,token_polled,token_budget,stop_failed;
    uint8_t kept,sptr;

    uint8_t toy_suite_poll;



    uint8_t toy_suite_active,toy_suite_kick;
# 206 "src/loader/sci_stream.h"
    struct kui_sci_stream_stats stats;
};
# 218 "src/loader/sci_stream.h"
enum kui_sci_stream_result kui_sci_stream_open(const struct kui_loader_sd *card,
    uint8_t *area0, uint8_t *area1, 
# 219 "src/loader/sci_stream.h" 3 4
                                   _Bool 
# 219 "src/loader/sci_stream.h"
                                        unknown);







enum kui_sci_stream_result kui_sci_stream_fetch(uint32_t lba, uint32_t token_limit, 
# 227 "src/loader/sci_stream.h" 3 4
                                                                                   _Bool 
# 227 "src/loader/sci_stream.h"
                                                                                        polled);


# 229 "src/loader/sci_stream.h" 3 4
_Bool 
# 229 "src/loader/sci_stream.h"
    kui_sci_stream_busy(void);




# 233 "src/loader/sci_stream.h" 3 4
_Bool 
# 233 "src/loader/sci_stream.h"
    kui_sci_stream_ready(uint32_t lba);
# 249 "src/loader/sci_stream.h"
void kui_sci_stream_token_budget(
# 249 "src/loader/sci_stream.h" 3 4
                                _Bool 
# 249 "src/loader/sci_stream.h"
                                     bounded);

# 250 "src/loader/sci_stream.h" 3 4
_Bool 
# 250 "src/loader/sci_stream.h"
    kui_sci_stream_token_pending(void);
# 296 "src/loader/sci_stream.h"
enum kui_sci_stream_result kui_sci_stream_poll(
# 296 "src/loader/sci_stream.h" 3 4
                                              _Bool 
# 296 "src/loader/sci_stream.h"
                                                   interrupt);

enum kui_sci_stream_result kui_sci_stream_wait(void);
# 311 "src/loader/sci_stream.h"
const uint8_t *kui_sci_stream_take(uint32_t lba, enum kui_sci_stream_result *result);

void kui_sci_stream_discard(void);

enum kui_sci_stream_result kui_sci_stream_stop(void);
const struct kui_sci_stream_stats *kui_sci_stream_stats(void);
# 9 "src/loader/retail_async.h" 2
# 1 "include/kui/native_background_budget.h" 1
# 10 "src/loader/retail_async.h" 2

# 1 "include/kui/armada_ce_vmu_sd_loan.h" 1
# 14 "include/kui/armada_ce_vmu_sd_loan.h"
enum kui_armada_ce_vmu_loan_result {
    KUI_ARMADA_CE_VMU_LOAN_OK,
    KUI_ARMADA_CE_VMU_LOAN_BUSY,
    KUI_ARMADA_CE_VMU_LOAN_FAULT,
    KUI_ARMADA_CE_VMU_LOAN_CONTEXT
};
enum kui_armada_ce_vmu_loan_state {
    KUI_ARMADA_CE_VMU_LOAN_IDLE,
    KUI_ARMADA_CE_VMU_LOAN_STOPPING,
    KUI_ARMADA_CE_VMU_LOAN_WRITER,
    KUI_ARMADA_CE_VMU_LOAN_QUARANTINED
};



struct kui_loader_sd;
# 42 "include/kui/armada_ce_vmu_sd_loan.h"
enum kui_armada_ce_vmu_loan_result kui_retail_async_vmu_loan_begin(
    struct kui_loader_sd *copied_card);
enum kui_armada_ce_vmu_loan_result kui_retail_async_vmu_loan_end(
# 44 "include/kui/armada_ce_vmu_sd_loan.h" 3 4
                                                                _Bool 
# 44 "include/kui/armada_ce_vmu_sd_loan.h"
                                                                     healthy);
# 12 "src/loader/retail_async.h" 2
# 1 "include/kui/vmu_native_async_loan.h" 1
# 23 "include/kui/vmu_native_async_loan.h"
enum kui_vmu_native_async_loan_result {
    KUI_VMU_NATIVE_ASYNC_LOAN_OK,
    KUI_VMU_NATIVE_ASYNC_LOAN_BUSY,
    KUI_VMU_NATIVE_ASYNC_LOAN_FAULT,
    KUI_VMU_NATIVE_ASYNC_LOAN_CONTEXT
};
enum kui_vmu_native_async_loan_state {
    KUI_VMU_NATIVE_ASYNC_LOAN_IDLE,
    KUI_VMU_NATIVE_ASYNC_LOAN_STOPPING,
    KUI_VMU_NATIVE_ASYNC_LOAN_WRITER,
    KUI_VMU_NATIVE_ASYNC_LOAN_QUARANTINED
};
struct kui_loader_sd;
# 44 "include/kui/vmu_native_async_loan.h"
enum kui_vmu_native_async_loan_result kui_retail_native_async_loan_begin(
    struct kui_loader_sd *copied_card);
enum kui_vmu_native_async_loan_result kui_retail_native_async_loan_end(
# 46 "include/kui/vmu_native_async_loan.h" 3 4
                                                                      _Bool 
# 46 "include/kui/vmu_native_async_loan.h"
                                                                           healthy);
# 13 "src/loader/retail_async.h" 2
# 1 "/home/user/K-UI-NeXT/.deps/sh-elf/lib/gcc/sh-elf/15.2.0/include/stddef.h" 1 3 4
# 14 "src/loader/retail_async.h" 2
# 54 "src/loader/retail_async.h"
struct kui_retail_async_stats {
# 67 "src/loader/retail_async.h"
    uint32_t irq_blocks, call_blocks, waits, execs, exec_int;
    uint32_t hooks, releases;

};




void kui_retail_async_trace(uint32_t exit,uint32_t function);



struct kui_retail_async_release {





    uint32_t vbr;
    uint32_t sci;
    uint32_t armed;
    uint32_t depth;


    uint32_t pending[3u][2];



    uint32_t rehooks, released[3], vbr_changes;

};
struct kui_retail_async {
    struct kui_retail_async_release release;
    const struct kui_retail_manifest *manifest;
    struct kui_retail_cursor cursor;


    uint32_t token, destination, since;



    uint32_t active, failed, opened, retries, in_irq, hooked, target;
    struct kui_retail_async_stats stats;


    uint32_t native_loan_state;




    uint32_t native_max_lba,native_max_count;
# 157 "src/loader/retail_async.h"
};


struct kui_retail_async_shared {
    struct kui_retail_gd service;
    struct kui_retail_storage card;
    struct retail_display_state display;
    struct kui_sci_stream_state stream;
    struct kui_sci_sd_port port;
};
# 215 "src/loader/retail_async.h"
struct kui_retail_async_region {
    uint32_t vector100[8];
    uint8_t area0[544u] __attribute__((aligned(32)));





    union { struct kui_retail_async engine; uint8_t gap_a[0x300u - 0x240u]; };
    uint32_t vector400[8];
    union { struct kui_retail_async_shared shared; uint8_t gap_b[0x500u - 0x320u]; };

    uint32_t vector600[16];
    uint8_t area1[544u] __attribute__((aligned(32)));
};

_Static_assert(
# 231 "src/loader/retail_async.h" 3 4
              __builtin_offsetof (
# 231 "src/loader/retail_async.h"
              struct kui_retail_async_region
# 231 "src/loader/retail_async.h" 3 4
              , 
# 231 "src/loader/retail_async.h"
              area0
# 231 "src/loader/retail_async.h" 3 4
              ) 
# 231 "src/loader/retail_async.h"
                                                              == 0x20u, "area0");
_Static_assert(
# 232 "src/loader/retail_async.h" 3 4
              __builtin_offsetof (
# 232 "src/loader/retail_async.h"
              struct kui_retail_async_region
# 232 "src/loader/retail_async.h" 3 4
              , 
# 232 "src/loader/retail_async.h"
              engine
# 232 "src/loader/retail_async.h" 3 4
              ) 
# 232 "src/loader/retail_async.h"
                                                               == 0x240u, "engine");
_Static_assert(
# 233 "src/loader/retail_async.h" 3 4
              __builtin_offsetof (
# 233 "src/loader/retail_async.h"
              struct kui_retail_async_region
# 233 "src/loader/retail_async.h" 3 4
              , 
# 233 "src/loader/retail_async.h"
              vector400
# 233 "src/loader/retail_async.h" 3 4
              ) 
# 233 "src/loader/retail_async.h"
                                                                  == 0x300u, "vector 0x400");
_Static_assert(
# 234 "src/loader/retail_async.h" 3 4
              __builtin_offsetof (
# 234 "src/loader/retail_async.h"
              struct kui_retail_async_region
# 234 "src/loader/retail_async.h" 3 4
              , 
# 234 "src/loader/retail_async.h"
              shared
# 234 "src/loader/retail_async.h" 3 4
              ) 
# 234 "src/loader/retail_async.h"
                                                               == 0x320u, "shared");
_Static_assert(
# 235 "src/loader/retail_async.h" 3 4
              __builtin_offsetof (
# 235 "src/loader/retail_async.h"
              struct kui_retail_async_region
# 235 "src/loader/retail_async.h" 3 4
              , 
# 235 "src/loader/retail_async.h"
              vector600
# 235 "src/loader/retail_async.h" 3 4
              ) 
# 235 "src/loader/retail_async.h"
                                                                  == 0x500u, "vector 0x600");
_Static_assert(
# 236 "src/loader/retail_async.h" 3 4
              __builtin_offsetof (
# 236 "src/loader/retail_async.h"
              struct kui_retail_async_region
# 236 "src/loader/retail_async.h" 3 4
              , 
# 236 "src/loader/retail_async.h"
              area1
# 236 "src/loader/retail_async.h" 3 4
              ) 
# 236 "src/loader/retail_async.h"
                                                              == 0x540u, "area1");
_Static_assert(sizeof(struct kui_retail_async) <= 0xc0u, "engine fits gap A");
_Static_assert(
# 238 "src/loader/retail_async.h" 3 4
              __builtin_offsetof (
# 238 "src/loader/retail_async.h"
              struct kui_retail_async
# 238 "src/loader/retail_async.h" 3 4
              , 
# 238 "src/loader/retail_async.h"
              release
# 238 "src/loader/retail_async.h" 3 4
              ) 
# 238 "src/loader/retail_async.h"
                                                         == 0 &&
               
# 239 "src/loader/retail_async.h" 3 4
              __builtin_offsetof (
# 239 "src/loader/retail_async.h"
              struct kui_retail_async_release
# 239 "src/loader/retail_async.h" 3 4
              , 
# 239 "src/loader/retail_async.h"
              armed
# 239 "src/loader/retail_async.h" 3 4
              ) 
# 239 "src/loader/retail_async.h"
                                                               == 8u &&
               
# 240 "src/loader/retail_async.h" 3 4
              __builtin_offsetof (
# 240 "src/loader/retail_async.h"
              struct kui_retail_async_release
# 240 "src/loader/retail_async.h" 3 4
              , 
# 240 "src/loader/retail_async.h"
              depth
# 240 "src/loader/retail_async.h" 3 4
              ) 
# 240 "src/loader/retail_async.h"
                                                               == 12u &&
               
# 241 "src/loader/retail_async.h" 3 4
              __builtin_offsetof (
# 241 "src/loader/retail_async.h"
              struct kui_retail_async_release
# 241 "src/loader/retail_async.h" 3 4
              , 
# 241 "src/loader/retail_async.h"
              pending
# 241 "src/loader/retail_async.h" 3 4
              ) 
# 241 "src/loader/retail_async.h"
                                                                 == 16u &&
               
# 242 "src/loader/retail_async.h" 3 4
              __builtin_offsetof (
# 242 "src/loader/retail_async.h"
              struct kui_retail_async_release
# 242 "src/loader/retail_async.h" 3 4
              , 
# 242 "src/loader/retail_async.h"
              rehooks
# 242 "src/loader/retail_async.h" 3 4
              ) 
# 242 "src/loader/retail_async.h"
                                                                 == 40u &&
               
# 243 "src/loader/retail_async.h" 3 4
              __builtin_offsetof (
# 243 "src/loader/retail_async.h"
              struct kui_retail_async_release
# 243 "src/loader/retail_async.h" 3 4
              , 
# 243 "src/loader/retail_async.h"
              released
# 243 "src/loader/retail_async.h" 3 4
              ) 
# 243 "src/loader/retail_async.h"
                                                                  == 44u,
               "release frame offsets used by retail_resident.S");
_Static_assert(sizeof(struct kui_retail_async_shared) <= 0x1e0u, "shared fits gap B");


typedef struct kui_retail_async_region kui_retail_async_region_type;
# 258 "src/loader/retail_async.h"
extern kui_retail_async_region_type *kui_retail_async_region_storage;







void kui_retail_async_init(const struct kui_retail_manifest *);
# 296 "src/loader/retail_async.h"
void kui_retail_async_call(uint32_t function);



# 299 "src/loader/retail_async.h" 3 4
_Bool 
# 299 "src/loader/retail_async.h"
    kui_retail_native_demand_wake(void);


void kui_retail_async_after(uint32_t function, int32_t result);







uint32_t kui_retail_async_irq(void);
# 322 "src/loader/retail_async.h"
void kui_retail_release_100(void);
void kui_retail_release_400(void);
void kui_retail_release_600(void);
void kui_retail_rehook(void);
# 21 "src/loader/vmu_native_reader_capture.inc" 2
# 30 "src/loader/vmu_native_reader_capture.inc"
# 1 "include/kui/native_readahead.h" 1





# 1 "/home/user/K-UI-NeXT/.deps/sh-elf/lib/gcc/sh-elf/15.2.0/include/stddef.h" 1 3 4
# 7 "include/kui/native_readahead.h" 2




# 1 "src/loader/sci_stream.h" 1
# 12 "include/kui/native_readahead.h" 2
# 1 "src/loader/retail_async.h" 1
# 13 "include/kui/native_readahead.h" 2


# 1 "include/kui/toy_movie_trace.h" 1







struct kui_toy_movie_range { uint32_t lba, count; };

struct kui_toy_suite_seed { uint32_t base[2], count[2]; };

struct kui_toy_movie_stats {
    union {
        struct { uint32_t completed, sectors, failed, bad_clock; };
        uint32_t totals[4];
    };
    union {
        struct { uint32_t longest, longest_lba, longest_count, gap, gap_lba; };
        uint32_t timing[5];
    };
    union {
        struct { uint32_t first_error, first_error_lba, first_error_count, first_error_bytes; };
        uint32_t error[4];
    };
};

struct kui_toy_playback_stats {
    union {
        struct { uint32_t sectors, span, end_lba, failed, bad_clock; };
        uint32_t progress[5];
    };
    union {
        struct { uint32_t foreground, foreground_wait, sci_irq, foreground_max, sci_irq_max; };
        uint32_t costs[5];
    };
    union {



        struct { uint32_t gap, gap_lba, foreground_blocks, sci_irq_blocks, longest; };

        uint32_t reads[5];
    };
};
# 16 "include/kui/native_readahead.h" 2


# 1 "include/kui/toy_movie_exit.h" 1
# 17 "include/kui/toy_movie_exit.h"
struct kui_toy_movie_exit_witness {
    uint32_t flags, start_status;

    uint32_t output_frames, skipped_frames;



    uint32_t status, frame, samples, lag, limit;
};

_Static_assert(sizeof(struct kui_toy_movie_exit_witness)==36,
    "Toy movie exit witness assembly stride");
# 19 "include/kui/native_readahead.h" 2





# 1 "include/kui/toy_demand_trace.h" 1





struct kui_toy_demand_timing {
    uint32_t count,ticks,max;
};

struct kui_toy_demand_movie_trace {
    struct kui_toy_demand_timing exec,check,no_arm;
    uint32_t wakes,wake_arms;

    uint32_t polls[4];
# 30 "include/kui/toy_demand_trace.h"
    uint32_t slice_visits, slice_blocks;

    uint32_t wake_resumes;


};
# 46 "include/kui/toy_demand_trace.h"
struct kui_toy_demand_trace {
    struct kui_toy_demand_movie_trace movie[2];

    uint32_t owner_verified;




    uint32_t gd_variant,gd_function,gd_tick;
    uint32_t idle_variant,idle_token,idle_tick;
};
# 25 "include/kui/native_readahead.h" 2

enum kui_native_ra_event {
    KUI_NATIVE_RA_DELIVER=1u,
    KUI_NATIVE_RA_TICK=2u,
    KUI_NATIVE_RA_QUIESCE=3u,
    KUI_NATIVE_RA_RESUME=4u,
    KUI_NATIVE_RA_RESET=5u,

    KUI_NATIVE_RA_CAPTURE_START=6u,




    KUI_NATIVE_RA_MOVIE_COMPLETE=7u,
# 48 "include/kui/native_readahead.h"
    KUI_NATIVE_RA_DEMAND_GD_ENTER=11u,
    KUI_NATIVE_RA_DEMAND_GD_LEAVE=12u,


    KUI_NATIVE_RA_MOVIE_AHEAD=13u,




    KUI_NATIVE_RA_WIRE_TIMER=14u,

};






struct kui_retail_cursor;


struct kui_native_ra_low_ops {
    uint32_t magic,version,bytes;
    kui_retail_async_region_type **region_storage;
    void (*deliver)(uint32_t wait);
    void (*hook)(void);
    void (*unhook)(void);
    enum kui_sci_stream_result (*fetch)(uint32_t lba,uint32_t token_limit,
# 75 "include/kui/native_readahead.h" 3 4
                                                                         _Bool 
# 75 "include/kui/native_readahead.h"
                                                                              polled);



    enum kui_sci_stream_result (*poll)(
# 79 "include/kui/native_readahead.h" 3 4
                                      _Bool 
# 79 "include/kui/native_readahead.h"
                                           interrupt);

    const uint8_t *(*take)(uint32_t lba,enum kui_sci_stream_result *result);
    enum kui_sci_stream_result (*stop)(void);
    
# 83 "include/kui/native_readahead.h" 3 4
   _Bool 
# 83 "include/kui/native_readahead.h"
        (*busy)(void);
    enum kui_game_result (*feed)(struct kui_retail_cursor *,const uint8_t block[512]);
};
typedef uint32_t (*kui_native_ra_visit)(uint32_t event,uint32_t arg,
    kui_retail_async_region_type *region,uint32_t reserved);







typedef uint32_t (*kui_toy_cdda_player)(uint32_t event,uint32_t arg,
    kui_retail_async_region_type *region,const struct kui_native_ra_low_ops *ops);
uint32_t kui_toy_cdda_player_visit(uint32_t event,uint32_t arg,
    kui_retail_async_region_type *region,const struct kui_native_ra_low_ops *ops);


struct kui_toy_cdda_mail;

struct kui_native_ra_config {
    uint32_t version,bytes;
    kui_retail_async_region_type *region;
    const struct kui_native_ra_low_ops *ops;
    uint8_t *data;
    uint32_t data_bytes,lease,lease_bytes;

    struct kui_toy_movie_range movie_ranges[4];


    struct kui_toy_suite_seed suite_seed;
    uint32_t suite_source;


    uint32_t toy_poll_owner;



    kui_toy_cdda_player cdda_player;





    struct kui_toy_cdda_mail *cdda_mail;

};


struct kui_native_ra_exports {
    uint32_t magic,version,bytes;
    kui_native_ra_visit visit;
    int (*init)(const struct kui_native_ra_config *);
    void *context;
    uint32_t image_end,stack_bottom,stack_top,memory_end;
    uint32_t reserved[6];
};
struct kui_native_ra_stats {
    uint32_t hits,misses,hit_requests,producer_blocks,producer_visits;
    uint32_t crc_errors,token_errors,abandoned,seeks,quiesces,resumes;
    uint32_t full,extent_ends,heartbeat_visits,irq_visits,guard_faults;
    uint32_t max_visit_ticks,clock_bad;
};


enum kui_native_ra_failure_stage {
    KUI_NATIVE_RA_STAGE_NONE=0u,KUI_NATIVE_RA_STAGE_POLL,
    KUI_NATIVE_RA_STAGE_TAKE,KUI_NATIVE_RA_STAGE_APPEND,
    KUI_NATIVE_RA_STAGE_FETCH,KUI_NATIVE_RA_STAGE_RESUME,
    KUI_NATIVE_RA_STAGE_QUIESCE,KUI_NATIVE_RA_STAGE_COUNT
};






enum kui_native_ra_pio_metric {
    KUI_NATIVE_RA_PIO_ATTEMPTS=0u,KUI_NATIVE_RA_PIO_MAX_TICKS,
    KUI_NATIVE_RA_PIO_CLOCK_BAD,KUI_NATIVE_RA_PIO_SECOND_ATTEMPTS,
    KUI_NATIVE_RA_PIO_SECOND_TIME_SKIPS,KUI_NATIVE_RA_PIO_MAX_SINGLE_TICKS,
    KUI_NATIVE_RA_PIO_WINDOW_OVERRUNS,





    KUI_NATIVE_RA_AUX_MAX_CONTEXT
};





enum kui_native_ra_skip {
    KUI_NATIVE_RA_SKIP_QUIESCED=0u,KUI_NATIVE_RA_SKIP_ABANDONED,
    KUI_NATIVE_RA_SKIP_NO_SEED,KUI_NATIVE_RA_SKIP_LOAN,
    KUI_NATIVE_RA_SKIP_ACTIVE,KUI_NATIVE_RA_SKIP_PENDING,
    KUI_NATIVE_RA_SKIP_FAILED,KUI_NATIVE_RA_SKIP_NOT_OPENED,
    KUI_NATIVE_RA_SKIP_PORT_FAULT,KUI_NATIVE_RA_SKIP_BUSY,
    KUI_NATIVE_RA_SKIP_GUEST_DMA,KUI_NATIVE_RA_SKIP_STREAM_POSITION,
    KUI_NATIVE_RA_SKIP_DEFERRED,KUI_NATIVE_RA_SKIP_SPEC_OWNED,
    KUI_NATIVE_RA_SKIP_COUNT
};
enum kui_native_ra_snapshot_flag {
    KUI_NATIVE_RA_SNAP_ACTIVE=1u,KUI_NATIVE_RA_SNAP_PENDING=2u,
    KUI_NATIVE_RA_SNAP_EXECUTING=4u,KUI_NATIVE_RA_SNAP_FAILED=8u,
    KUI_NATIVE_RA_SNAP_SPEC_OWNED=16u,KUI_NATIVE_RA_SNAP_DEFERRED=32u,
    KUI_NATIVE_RA_SNAP_QUIESCED=64u,KUI_NATIVE_RA_SNAP_ABANDONED=128u,
    KUI_NATIVE_RA_SNAP_HAVE_SEED=256u,KUI_NATIVE_RA_SNAP_ACQUIRED=512u,
    KUI_NATIVE_RA_SNAP_PORT_FAULT=1024u,KUI_NATIVE_RA_SNAP_OPENED=2048u,
    KUI_NATIVE_RA_SNAP_IRQ=4096u
};
struct kui_native_ra_hw_snapshot {
    uint32_t sar,dar,tcr,chcr,dmaor;

    uint32_t sci;

    uint32_t pins,tmu;
};
struct kui_native_ra_failure_snapshot {
    uint32_t stage,result,event,flags,token,cursor_block;
    uint32_t stream_state,stream_position,cache_base,cache_count,cache_end;


    uint32_t operation_lba;



    uint32_t loan_state;

    uint32_t rx_flags,ready_lba[2],kept_lba,arrived;

    uint32_t lost;
    struct kui_native_ra_hw_snapshot pre,post;
    uint32_t post_stream_state,post_stream_position;
};
struct kui_native_ra_diagnostics {
    uint32_t failures;
    uint32_t stage_result[KUI_NATIVE_RA_STAGE_COUNT][8u];
    uint32_t skipped[KUI_NATIVE_RA_SKIP_COUNT];
    struct kui_native_ra_failure_snapshot first,last;
};
# 245 "include/kui/native_readahead.h"
struct kui_toy_movie_chunk_trace {
    uint32_t ready, wait_gd, wait_no_gd, other;
};


struct kui_toy_movie_onset_trace {

    uint32_t wait_frame, wait_used, wait_missing, skip_frame, last_out_frame;
    uint32_t skip_used, skip_missing, last_out_count;

    uint32_t quiet_ctx, quiet_tick, quiet_defers, quiet_reason, quiet_end_frame;



};
_Static_assert(sizeof(struct kui_toy_movie_onset_trace)==sizeof(struct kui_toy_movie_stats),
    "Onset trace reuses the unused suite movie-statistics slot");


struct kui_toy_movie_present_trace {
    uint32_t submitted, on_time, first_gap, max_gap, max_gap_frame;
    uint32_t tail_gap, last_frame, last_tick, clock_lost;

    uint32_t render_entries, scene_hits;

};
struct kui_toy_movie_wait_trace {
    uint32_t lba, sectors, verified, elapsed;

    uint32_t age, to_complete;

};

struct kui_native_ra_public {
    uint32_t busy;
    struct kui_native_ra_stats stats;
    struct kui_native_ra_diagnostics diagnostics;

    struct kui_toy_movie_exit_witness movie_exit[2];


    struct kui_toy_movie_chunk_trace movie_chunk[2];



    struct kui_toy_movie_onset_trace onset[2];



    uint32_t movie_mask;


    struct kui_toy_playback_stats playback[2];


    uint32_t suite[5], suite_source;


    struct kui_toy_demand_trace demand;


    struct kui_toy_movie_present_trace present[2];
    struct kui_toy_movie_wait_trace wait[2];
# 320 "include/kui/native_readahead.h"
};
_Static_assert(sizeof(struct kui_native_ra_hw_snapshot)==32u,"read-ahead hardware snapshot ABI");
_Static_assert(sizeof(struct kui_native_ra_failure_snapshot)==148u,"read-ahead failure snapshot ABI");

_Static_assert(
# 324 "include/kui/native_readahead.h" 3 4
              __builtin_offsetof (
# 324 "include/kui/native_readahead.h"
              struct kui_native_ra_public
# 324 "include/kui/native_readahead.h" 3 4
              , 
# 324 "include/kui/native_readahead.h"
              diagnostics
# 324 "include/kui/native_readahead.h" 3 4
              )
# 324 "include/kui/native_readahead.h"
                                                               ==76u,"read-ahead diagnostic prefix ABI");

_Static_assert(
# 326 "include/kui/native_readahead.h" 3 4
              __builtin_offsetof (
# 326 "include/kui/native_readahead.h"
              struct kui_native_ra_public
# 326 "include/kui/native_readahead.h" 3 4
              , 
# 326 "include/kui/native_readahead.h"
              movie_exit
# 326 "include/kui/native_readahead.h" 3 4
              )
# 326 "include/kui/native_readahead.h"
                                                              ==656,
    "Toy movie exit witness assembly offset");





_Static_assert(sizeof(struct kui_native_ra_low_ops)==52u,"read-ahead low operations ABI");
_Static_assert(sizeof(struct kui_native_ra_exports)==64u,"read-ahead auxiliary exports ABI");

_Static_assert(sizeof(struct kui_native_ra_config)==96u,"Test 85 audio configuration ABI");
# 31 "src/loader/vmu_native_reader_capture.inc" 2

# 1 "include/kui/native_sdk_sci_runtime.h" 1
# 86 "include/kui/native_sdk_sci_runtime.h"
static inline 
# 86 "include/kui/native_sdk_sci_runtime.h" 3 4
             _Bool 
# 86 "include/kui/native_sdk_sci_runtime.h"
                  kui_native_sdk_sci_vbr_address(uint32_t vbr) {
    return !(vbr&255u) && vbr-0x8c000000UL<0x00fffa00UL;
}
struct kui_native_sdk_sci_runtime_exports {
    uint32_t magic,version,bytes,callback,region_storage;
};
_Static_assert(sizeof(struct kui_native_sdk_sci_runtime_exports)==20,
    "SDK SCI runtime descriptor");
void kui_retail_sdk_sci_entry(void);
uint32_t kui_retail_sdk_sci_dispatch(uint32_t event);
# 33 "src/loader/vmu_native_reader_capture.inc" 2
__asm__(".global __kui_native_dual_readers_worker\n.set __kui_native_dual_readers_worker,1\n");

__asm__(".global __kui_native_readahead_worker\n.set __kui_native_readahead_worker,1\n");
__asm__(".global __kui_native_readahead_diagnostic_worker\n"
        ".set __kui_native_readahead_diagnostic_worker,1\n");
__asm__(".global __kui_native_readahead_pio_worker\n"
        ".set __kui_native_readahead_pio_worker,1\n");
__asm__(".global __kui_native_readahead_pio_pair_worker\n"
        ".set __kui_native_readahead_pio_pair_worker,1\n");
__asm__(".global __kui_native_readahead_tick_budget_worker\n"
        ".set __kui_native_readahead_tick_budget_worker,1\n");
__asm__(".global __kui_native_readahead_max_context_worker\n"
        ".set __kui_native_readahead_max_context_worker,1\n");

static struct kui_reader_capture reader_capture;
static kui_retail_async_region_type *reader_capture_region(void);

static const struct kui_native_ra_exports *reader_readahead_exports(
    const kui_retail_async_region_type *r) {
    uint32_t lease=(config.lease.payload&0x1fffffffUL)|0x80000000UL;




    const struct kui_retail_manifest *owned=(const void *)(uintptr_t)
        (lease+0x11000UL);
    if(!r || r->engine.manifest!=owned || !kui_native_reader_uses_sdk(owned->reader) ||
       r->vector600[12]!=0x53434931)return 
# 60 "src/loader/vmu_native_reader_capture.inc" 3 4
                                                                                      ((void *)0)
# 60 "src/loader/vmu_native_reader_capture.inc"
                                                                                          ;

    uint32_t load=lease+0x13000UL;
    const struct kui_native_ra_exports *a=(const void *)(uintptr_t)(load|0x20000000UL);
    if(!r || a->magic!=0x4b524131UL || a->version!=1u || a->bytes!=sizeof(*a) ||
       a->image_end<load+0x1002UL || a->image_end>load+0x6900UL ||
       (uint32_t)(uintptr_t)a->visit<load+0x1000UL ||
       (uint32_t)(uintptr_t)a->visit>=a->image_end ||
       r->vector600[0u]!=(uint32_t)(uintptr_t)a->visit ||
       r->vector600[1u]!=(uint32_t)(uintptr_t)a->context ||
       (uint32_t)(uintptr_t)a->context<(load|0x20000000UL)+64u ||
       (uint32_t)(uintptr_t)a->context>(load|0x20000000UL)+4096u-sizeof(struct kui_native_ra_public))return 
# 71 "src/loader/vmu_native_reader_capture.inc" 3 4
                                                                                                                   ((void *)0)
# 71 "src/loader/vmu_native_reader_capture.inc"
                                                                                                                       ;
    return a;
}
static void reader_readahead_visit(uint32_t event,uint32_t arg) {
    kui_retail_async_region_type *r=reader_capture_region();
    const struct kui_native_ra_exports *a=reader_readahead_exports(r);
    if(a)(void)a->visit(event,arg,r,0u);
}






uint32_t kui_toy_cdda_card_window(void) {
    if(!reader_readahead_exports(reader_capture_region()))return 0u;
    return kui_vmu_native_caller_level_server(config.driver.family)?
        2344u/2u:2344u;
}


void kui_toy_cdda_card_tick(void) {
    kui_retail_async_region_type *r=reader_capture_region();
    const struct kui_native_ra_exports *a=reader_readahead_exports(r);
    if(a)(void)a->visit(KUI_NATIVE_RA_TICK,0u,r,0u);
}




static void reader_readahead_failure(const struct retail_display_state *display,
    const struct kui_native_ra_failure_snapshot *s,const char *heading) {

    static const uint8_t field[37]={(
# 104 "src/loader/vmu_native_reader_capture.inc" 3 4
                                   __builtin_offsetof (
# 104 "src/loader/vmu_native_reader_capture.inc"
                                   struct kui_native_ra_failure_snapshot
# 104 "src/loader/vmu_native_reader_capture.inc" 3 4
                                   , 
# 104 "src/loader/vmu_native_reader_capture.inc"
                                   stage
# 104 "src/loader/vmu_native_reader_capture.inc" 3 4
                                   )
# 104 "src/loader/vmu_native_reader_capture.inc"
                                   /4u),(
# 104 "src/loader/vmu_native_reader_capture.inc" 3 4
                                                   __builtin_offsetof (
# 104 "src/loader/vmu_native_reader_capture.inc"
                                                   struct kui_native_ra_failure_snapshot
# 104 "src/loader/vmu_native_reader_capture.inc" 3 4
                                                   , 
# 104 "src/loader/vmu_native_reader_capture.inc"
                                                   result
# 104 "src/loader/vmu_native_reader_capture.inc" 3 4
                                                   )
# 104 "src/loader/vmu_native_reader_capture.inc"
                                                   /4u),(
# 104 "src/loader/vmu_native_reader_capture.inc" 3 4
                                                                    __builtin_offsetof (
# 104 "src/loader/vmu_native_reader_capture.inc"
                                                                    struct kui_native_ra_failure_snapshot
# 104 "src/loader/vmu_native_reader_capture.inc" 3 4
                                                                    , 
# 104 "src/loader/vmu_native_reader_capture.inc"
                                                                    event
# 104 "src/loader/vmu_native_reader_capture.inc" 3 4
                                                                    )
# 104 "src/loader/vmu_native_reader_capture.inc"
                                                                    /4u),
        (
# 105 "src/loader/vmu_native_reader_capture.inc" 3 4
       __builtin_offsetof (
# 105 "src/loader/vmu_native_reader_capture.inc"
       struct kui_native_ra_failure_snapshot
# 105 "src/loader/vmu_native_reader_capture.inc" 3 4
       , 
# 105 "src/loader/vmu_native_reader_capture.inc"
       flags
# 105 "src/loader/vmu_native_reader_capture.inc" 3 4
       )
# 105 "src/loader/vmu_native_reader_capture.inc"
       /4u),(
# 105 "src/loader/vmu_native_reader_capture.inc" 3 4
                       __builtin_offsetof (
# 105 "src/loader/vmu_native_reader_capture.inc"
                       struct kui_native_ra_failure_snapshot
# 105 "src/loader/vmu_native_reader_capture.inc" 3 4
                       , 
# 105 "src/loader/vmu_native_reader_capture.inc"
                       token
# 105 "src/loader/vmu_native_reader_capture.inc" 3 4
                       )
# 105 "src/loader/vmu_native_reader_capture.inc"
                       /4u),(
# 105 "src/loader/vmu_native_reader_capture.inc" 3 4
                                       __builtin_offsetof (
# 105 "src/loader/vmu_native_reader_capture.inc"
                                       struct kui_native_ra_failure_snapshot
# 105 "src/loader/vmu_native_reader_capture.inc" 3 4
                                       , 
# 105 "src/loader/vmu_native_reader_capture.inc"
                                       cursor_block
# 105 "src/loader/vmu_native_reader_capture.inc" 3 4
                                       )
# 105 "src/loader/vmu_native_reader_capture.inc"
                                       /4u),(
# 105 "src/loader/vmu_native_reader_capture.inc" 3 4
                                                              __builtin_offsetof (
# 105 "src/loader/vmu_native_reader_capture.inc"
                                                              struct kui_native_ra_failure_snapshot
# 105 "src/loader/vmu_native_reader_capture.inc" 3 4
                                                              , 
# 105 "src/loader/vmu_native_reader_capture.inc"
                                                              cache_base
# 105 "src/loader/vmu_native_reader_capture.inc" 3 4
                                                              )
# 105 "src/loader/vmu_native_reader_capture.inc"
                                                              /4u),
        (
# 106 "src/loader/vmu_native_reader_capture.inc" 3 4
       __builtin_offsetof (
# 106 "src/loader/vmu_native_reader_capture.inc"
       struct kui_native_ra_failure_snapshot
# 106 "src/loader/vmu_native_reader_capture.inc" 3 4
       , 
# 106 "src/loader/vmu_native_reader_capture.inc"
       cache_count
# 106 "src/loader/vmu_native_reader_capture.inc" 3 4
       )
# 106 "src/loader/vmu_native_reader_capture.inc"
       /4u),(
# 106 "src/loader/vmu_native_reader_capture.inc" 3 4
                             __builtin_offsetof (
# 106 "src/loader/vmu_native_reader_capture.inc"
                             struct kui_native_ra_failure_snapshot
# 106 "src/loader/vmu_native_reader_capture.inc" 3 4
                             , 
# 106 "src/loader/vmu_native_reader_capture.inc"
                             cache_end
# 106 "src/loader/vmu_native_reader_capture.inc" 3 4
                             )
# 106 "src/loader/vmu_native_reader_capture.inc"
                             /4u),(
# 106 "src/loader/vmu_native_reader_capture.inc" 3 4
                                                 __builtin_offsetof (
# 106 "src/loader/vmu_native_reader_capture.inc"
                                                 struct kui_native_ra_failure_snapshot
# 106 "src/loader/vmu_native_reader_capture.inc" 3 4
                                                 , 
# 106 "src/loader/vmu_native_reader_capture.inc"
                                                 operation_lba
# 106 "src/loader/vmu_native_reader_capture.inc" 3 4
                                                 )
# 106 "src/loader/vmu_native_reader_capture.inc"
                                                 /4u),(
# 106 "src/loader/vmu_native_reader_capture.inc" 3 4
                                                                         __builtin_offsetof (
# 106 "src/loader/vmu_native_reader_capture.inc"
                                                                         struct kui_native_ra_failure_snapshot
# 106 "src/loader/vmu_native_reader_capture.inc" 3 4
                                                                         , 
# 106 "src/loader/vmu_native_reader_capture.inc"
                                                                         loan_state
# 106 "src/loader/vmu_native_reader_capture.inc" 3 4
                                                                         )
# 106 "src/loader/vmu_native_reader_capture.inc"
                                                                         /4u),
        (
# 107 "src/loader/vmu_native_reader_capture.inc" 3 4
       __builtin_offsetof (
# 107 "src/loader/vmu_native_reader_capture.inc"
       struct kui_native_ra_failure_snapshot
# 107 "src/loader/vmu_native_reader_capture.inc" 3 4
       , 
# 107 "src/loader/vmu_native_reader_capture.inc"
       rx_flags
# 107 "src/loader/vmu_native_reader_capture.inc" 3 4
       )
# 107 "src/loader/vmu_native_reader_capture.inc"
       /4u),(
# 107 "src/loader/vmu_native_reader_capture.inc" 3 4
                          __builtin_offsetof (
# 107 "src/loader/vmu_native_reader_capture.inc"
                          struct kui_native_ra_failure_snapshot
# 107 "src/loader/vmu_native_reader_capture.inc" 3 4
                          , 
# 107 "src/loader/vmu_native_reader_capture.inc"
                          ready_lba[0]
# 107 "src/loader/vmu_native_reader_capture.inc" 3 4
                          )
# 107 "src/loader/vmu_native_reader_capture.inc"
                          /4u),(
# 107 "src/loader/vmu_native_reader_capture.inc" 3 4
                                                 __builtin_offsetof (
# 107 "src/loader/vmu_native_reader_capture.inc"
                                                 struct kui_native_ra_failure_snapshot
# 107 "src/loader/vmu_native_reader_capture.inc" 3 4
                                                 , 
# 107 "src/loader/vmu_native_reader_capture.inc"
                                                 ready_lba[1]
# 107 "src/loader/vmu_native_reader_capture.inc" 3 4
                                                 )
# 107 "src/loader/vmu_native_reader_capture.inc"
                                                 /4u),(
# 107 "src/loader/vmu_native_reader_capture.inc" 3 4
                                                                        __builtin_offsetof (
# 107 "src/loader/vmu_native_reader_capture.inc"
                                                                        struct kui_native_ra_failure_snapshot
# 107 "src/loader/vmu_native_reader_capture.inc" 3 4
                                                                        , 
# 107 "src/loader/vmu_native_reader_capture.inc"
                                                                        kept_lba
# 107 "src/loader/vmu_native_reader_capture.inc" 3 4
                                                                        )
# 107 "src/loader/vmu_native_reader_capture.inc"
                                                                        /4u),
        (
# 108 "src/loader/vmu_native_reader_capture.inc" 3 4
       __builtin_offsetof (
# 108 "src/loader/vmu_native_reader_capture.inc"
       struct kui_native_ra_failure_snapshot
# 108 "src/loader/vmu_native_reader_capture.inc" 3 4
       , 
# 108 "src/loader/vmu_native_reader_capture.inc"
       arrived
# 108 "src/loader/vmu_native_reader_capture.inc" 3 4
       )
# 108 "src/loader/vmu_native_reader_capture.inc"
       /4u),(
# 108 "src/loader/vmu_native_reader_capture.inc" 3 4
                         __builtin_offsetof (
# 108 "src/loader/vmu_native_reader_capture.inc"
                         struct kui_native_ra_failure_snapshot
# 108 "src/loader/vmu_native_reader_capture.inc" 3 4
                         , 
# 108 "src/loader/vmu_native_reader_capture.inc"
                         lost
# 108 "src/loader/vmu_native_reader_capture.inc" 3 4
                         )
# 108 "src/loader/vmu_native_reader_capture.inc"
                         /4u),(
# 108 "src/loader/vmu_native_reader_capture.inc" 3 4
                                        __builtin_offsetof (
# 108 "src/loader/vmu_native_reader_capture.inc"
                                        struct kui_native_ra_failure_snapshot
# 108 "src/loader/vmu_native_reader_capture.inc" 3 4
                                        , 
# 108 "src/loader/vmu_native_reader_capture.inc"
                                        stream_state
# 108 "src/loader/vmu_native_reader_capture.inc" 3 4
                                        )
# 108 "src/loader/vmu_native_reader_capture.inc"
                                        /4u),(
# 108 "src/loader/vmu_native_reader_capture.inc" 3 4
                                                               __builtin_offsetof (
# 108 "src/loader/vmu_native_reader_capture.inc"
                                                               struct kui_native_ra_failure_snapshot
# 108 "src/loader/vmu_native_reader_capture.inc" 3 4
                                                               , 
# 108 "src/loader/vmu_native_reader_capture.inc"
                                                               stream_position
# 108 "src/loader/vmu_native_reader_capture.inc" 3 4
                                                               )
# 108 "src/loader/vmu_native_reader_capture.inc"
                                                               /4u),
        (
# 109 "src/loader/vmu_native_reader_capture.inc" 3 4
       __builtin_offsetof (
# 109 "src/loader/vmu_native_reader_capture.inc"
       struct kui_native_ra_failure_snapshot
# 109 "src/loader/vmu_native_reader_capture.inc" 3 4
       , 
# 109 "src/loader/vmu_native_reader_capture.inc"
       pre.sar
# 109 "src/loader/vmu_native_reader_capture.inc" 3 4
       )
# 109 "src/loader/vmu_native_reader_capture.inc"
       /4u),(
# 109 "src/loader/vmu_native_reader_capture.inc" 3 4
                         __builtin_offsetof (
# 109 "src/loader/vmu_native_reader_capture.inc"
                         struct kui_native_ra_failure_snapshot
# 109 "src/loader/vmu_native_reader_capture.inc" 3 4
                         , 
# 109 "src/loader/vmu_native_reader_capture.inc"
                         pre.dar
# 109 "src/loader/vmu_native_reader_capture.inc" 3 4
                         )
# 109 "src/loader/vmu_native_reader_capture.inc"
                         /4u),(
# 109 "src/loader/vmu_native_reader_capture.inc" 3 4
                                           __builtin_offsetof (
# 109 "src/loader/vmu_native_reader_capture.inc"
                                           struct kui_native_ra_failure_snapshot
# 109 "src/loader/vmu_native_reader_capture.inc" 3 4
                                           , 
# 109 "src/loader/vmu_native_reader_capture.inc"
                                           pre.tcr
# 109 "src/loader/vmu_native_reader_capture.inc" 3 4
                                           )
# 109 "src/loader/vmu_native_reader_capture.inc"
                                           /4u),(
# 109 "src/loader/vmu_native_reader_capture.inc" 3 4
                                                             __builtin_offsetof (
# 109 "src/loader/vmu_native_reader_capture.inc"
                                                             struct kui_native_ra_failure_snapshot
# 109 "src/loader/vmu_native_reader_capture.inc" 3 4
                                                             , 
# 109 "src/loader/vmu_native_reader_capture.inc"
                                                             pre.chcr
# 109 "src/loader/vmu_native_reader_capture.inc" 3 4
                                                             )
# 109 "src/loader/vmu_native_reader_capture.inc"
                                                             /4u),(
# 109 "src/loader/vmu_native_reader_capture.inc" 3 4
                                                                                __builtin_offsetof (
# 109 "src/loader/vmu_native_reader_capture.inc"
                                                                                struct kui_native_ra_failure_snapshot
# 109 "src/loader/vmu_native_reader_capture.inc" 3 4
                                                                                , 
# 109 "src/loader/vmu_native_reader_capture.inc"
                                                                                pre.dmaor
# 109 "src/loader/vmu_native_reader_capture.inc" 3 4
                                                                                )
# 109 "src/loader/vmu_native_reader_capture.inc"
                                                                                /4u),
        (
# 110 "src/loader/vmu_native_reader_capture.inc" 3 4
       __builtin_offsetof (
# 110 "src/loader/vmu_native_reader_capture.inc"
       struct kui_native_ra_failure_snapshot
# 110 "src/loader/vmu_native_reader_capture.inc" 3 4
       , 
# 110 "src/loader/vmu_native_reader_capture.inc"
       post.sar
# 110 "src/loader/vmu_native_reader_capture.inc" 3 4
       )
# 110 "src/loader/vmu_native_reader_capture.inc"
       /4u),(
# 110 "src/loader/vmu_native_reader_capture.inc" 3 4
                          __builtin_offsetof (
# 110 "src/loader/vmu_native_reader_capture.inc"
                          struct kui_native_ra_failure_snapshot
# 110 "src/loader/vmu_native_reader_capture.inc" 3 4
                          , 
# 110 "src/loader/vmu_native_reader_capture.inc"
                          post.dar
# 110 "src/loader/vmu_native_reader_capture.inc" 3 4
                          )
# 110 "src/loader/vmu_native_reader_capture.inc"
                          /4u),(
# 110 "src/loader/vmu_native_reader_capture.inc" 3 4
                                             __builtin_offsetof (
# 110 "src/loader/vmu_native_reader_capture.inc"
                                             struct kui_native_ra_failure_snapshot
# 110 "src/loader/vmu_native_reader_capture.inc" 3 4
                                             , 
# 110 "src/loader/vmu_native_reader_capture.inc"
                                             post.tcr
# 110 "src/loader/vmu_native_reader_capture.inc" 3 4
                                             )
# 110 "src/loader/vmu_native_reader_capture.inc"
                                             /4u),(
# 110 "src/loader/vmu_native_reader_capture.inc" 3 4
                                                                __builtin_offsetof (
# 110 "src/loader/vmu_native_reader_capture.inc"
                                                                struct kui_native_ra_failure_snapshot
# 110 "src/loader/vmu_native_reader_capture.inc" 3 4
                                                                , 
# 110 "src/loader/vmu_native_reader_capture.inc"
                                                                post.chcr
# 110 "src/loader/vmu_native_reader_capture.inc" 3 4
                                                                )
# 110 "src/loader/vmu_native_reader_capture.inc"
                                                                /4u),(
# 110 "src/loader/vmu_native_reader_capture.inc" 3 4
                                                                                    __builtin_offsetof (
# 110 "src/loader/vmu_native_reader_capture.inc"
                                                                                    struct kui_native_ra_failure_snapshot
# 110 "src/loader/vmu_native_reader_capture.inc" 3 4
                                                                                    , 
# 110 "src/loader/vmu_native_reader_capture.inc"
                                                                                    post.dmaor
# 110 "src/loader/vmu_native_reader_capture.inc" 3 4
                                                                                    )
# 110 "src/loader/vmu_native_reader_capture.inc"
                                                                                    /4u),
        (
# 111 "src/loader/vmu_native_reader_capture.inc" 3 4
       __builtin_offsetof (
# 111 "src/loader/vmu_native_reader_capture.inc"
       struct kui_native_ra_failure_snapshot
# 111 "src/loader/vmu_native_reader_capture.inc" 3 4
       , 
# 111 "src/loader/vmu_native_reader_capture.inc"
       pre.sci
# 111 "src/loader/vmu_native_reader_capture.inc" 3 4
       )
# 111 "src/loader/vmu_native_reader_capture.inc"
       /4u),(
# 111 "src/loader/vmu_native_reader_capture.inc" 3 4
                         __builtin_offsetof (
# 111 "src/loader/vmu_native_reader_capture.inc"
                         struct kui_native_ra_failure_snapshot
# 111 "src/loader/vmu_native_reader_capture.inc" 3 4
                         , 
# 111 "src/loader/vmu_native_reader_capture.inc"
                         pre.pins
# 111 "src/loader/vmu_native_reader_capture.inc" 3 4
                         )
# 111 "src/loader/vmu_native_reader_capture.inc"
                         /4u),(
# 111 "src/loader/vmu_native_reader_capture.inc" 3 4
                                            __builtin_offsetof (
# 111 "src/loader/vmu_native_reader_capture.inc"
                                            struct kui_native_ra_failure_snapshot
# 111 "src/loader/vmu_native_reader_capture.inc" 3 4
                                            , 
# 111 "src/loader/vmu_native_reader_capture.inc"
                                            pre.tmu
# 111 "src/loader/vmu_native_reader_capture.inc" 3 4
                                            )
# 111 "src/loader/vmu_native_reader_capture.inc"
                                            /4u),(
# 111 "src/loader/vmu_native_reader_capture.inc" 3 4
                                                              __builtin_offsetof (
# 111 "src/loader/vmu_native_reader_capture.inc"
                                                              struct kui_native_ra_failure_snapshot
# 111 "src/loader/vmu_native_reader_capture.inc" 3 4
                                                              , 
# 111 "src/loader/vmu_native_reader_capture.inc"
                                                              post_stream_state
# 111 "src/loader/vmu_native_reader_capture.inc" 3 4
                                                              )
# 111 "src/loader/vmu_native_reader_capture.inc"
                                                              /4u),
        (
# 112 "src/loader/vmu_native_reader_capture.inc" 3 4
       __builtin_offsetof (
# 112 "src/loader/vmu_native_reader_capture.inc"
       struct kui_native_ra_failure_snapshot
# 112 "src/loader/vmu_native_reader_capture.inc" 3 4
       , 
# 112 "src/loader/vmu_native_reader_capture.inc"
       post_stream_position
# 112 "src/loader/vmu_native_reader_capture.inc" 3 4
       )
# 112 "src/loader/vmu_native_reader_capture.inc"
       /4u),(
# 112 "src/loader/vmu_native_reader_capture.inc" 3 4
                                      __builtin_offsetof (
# 112 "src/loader/vmu_native_reader_capture.inc"
                                      struct kui_native_ra_failure_snapshot
# 112 "src/loader/vmu_native_reader_capture.inc" 3 4
                                      , 
# 112 "src/loader/vmu_native_reader_capture.inc"
                                      post.sci
# 112 "src/loader/vmu_native_reader_capture.inc" 3 4
                                      )
# 112 "src/loader/vmu_native_reader_capture.inc"
                                      /4u),(
# 112 "src/loader/vmu_native_reader_capture.inc" 3 4
                                                         __builtin_offsetof (
# 112 "src/loader/vmu_native_reader_capture.inc"
                                                         struct kui_native_ra_failure_snapshot
# 112 "src/loader/vmu_native_reader_capture.inc" 3 4
                                                         , 
# 112 "src/loader/vmu_native_reader_capture.inc"
                                                         post.pins
# 112 "src/loader/vmu_native_reader_capture.inc" 3 4
                                                         )
# 112 "src/loader/vmu_native_reader_capture.inc"
                                                         /4u),(
# 112 "src/loader/vmu_native_reader_capture.inc" 3 4
                                                                             __builtin_offsetof (
# 112 "src/loader/vmu_native_reader_capture.inc"
                                                                             struct kui_native_ra_failure_snapshot
# 112 "src/loader/vmu_native_reader_capture.inc" 3 4
                                                                             , 
# 112 "src/loader/vmu_native_reader_capture.inc"
                                                                             post.tmu
# 112 "src/loader/vmu_native_reader_capture.inc" 3 4
                                                                             )
# 112 "src/loader/vmu_native_reader_capture.inc"
                                                                             /4u)};

    static const uint8_t count[8]={5,5,5,4,5,5,5,3};
    static const char *const label[7]={"BLK BASE COUNT END OP","LOAN RX R0 R1 KEPT",
        "ARRIVED LOST STATE POS","PRE SAR DAR TCR CHCR DMAOR",
        "POST SAR DAR TCR CHCR DMAOR","PRE SCI PINS TMU POST STATE POS","POST SCI PINS TMU"};
    uint32_t values[5];unsigned at=0u;
    retail_display_restore(display);
    for(unsigned row=0u;row<8u;row++) {
        for(unsigned col=0u;col<count[row];col++,at++)
            memcpy(&values[col],(const uint8_t *)s+4u*field[at],4u);
        retail_display_values(row?label[row-1u]:heading,values,count[row]);
    }
    retail_display_pause(240u);
}
static void reader_readahead_diagnostics(const struct retail_display_state *display,
    const struct kui_native_ra_diagnostics *d) {
    retail_display_restore(display);
    retail_display_line("READ AHEAD");
    uint32_t stages[7]={d->failures,0,0,0,0,0,0};
    for(unsigned stage=1u;stage<KUI_NATIVE_RA_STAGE_COUNT;stage++)
        for(unsigned result=0u;result<8u;result++)
            stages[stage]+=d->stage_result[stage][result];
    retail_display_values("FAIL POLL TAKE APPEND FETCH",stages,5u);
    retail_display_values(

        "RESUME STOP FIRST LAST",



        (uint32_t[4]){
        stages[5],stages[6],d->first.stage,d->last.stage},4u);
    const uint32_t *n=d->skipped;
    retail_display_values("QUIET ABORT SEED LOAN ACTIVE",n,5u);
    retail_display_values("PEND FAIL OPEN PORT BUSY",n+5u,5u);
    retail_display_values("DMA POS DEFER OWNED",n+10u,4u);
    retail_display_pause(240u);
    if(!d->failures)return;
    
# 150 "src/loader/vmu_native_reader_capture.inc" 3 4
   _Bool 
# 150 "src/loader/vmu_native_reader_capture.inc"
        same=!memcmp(&d->first,&d->last,sizeof(d->first));
    reader_readahead_failure(display,&d->first,same?
        "BOTH ST RES EVT FL TOK":
        "FIRST ST RES EVT FL TOK");
    if(!same)reader_readahead_failure(display,&d->last,
        "LAST ST RES EVT FL TOK");
}
static void reader_readahead_report(const struct retail_display_state *display) {
    const struct kui_native_ra_exports *a=reader_readahead_exports(reader_capture_region());
    if(!a)return;
    const struct kui_native_ra_stats *s=&((const struct kui_native_ra_public *)a->context)->stats;
    retail_display_restore(display);
    retail_display_line("READ AHEAD");
    retail_display_values("CAP HITS MISS HIT REQS",(uint32_t[4]){
        360u,s->hits,s->misses,s->hit_requests},4u);
    retail_display_values("MADE VISITS HEARTBEAT IRQ",(uint32_t[4]){
        s->producer_blocks,s->producer_visits,s->heartbeat_visits,s->irq_visits},4u);
    retail_display_values("SEEK STOP RESUME FULL EXTENT",(uint32_t[5]){
        s->seeks,s->quiesces,s->resumes,s->full,s->extent_ends},5u);
    retail_display_values("CRC TOKEN ABORT GUARD CLOCK",(uint32_t[5]){
        s->crc_errors,s->token_errors,s->abandoned,s->guard_faults,s->clock_bad},5u);
    retail_display_values("PIO N MAX BAD",
        ((const struct kui_native_ra_public *)a->context)->diagnostics.stage_result[KUI_NATIVE_RA_STAGE_NONE],3u);
    retail_display_values("SECOND SKIP ONE MAX OVER",
        ((const struct kui_native_ra_public *)a->context)->diagnostics.stage_result[KUI_NATIVE_RA_STAGE_NONE]+
            KUI_NATIVE_RA_PIO_SECOND_ATTEMPTS,4u);
    retail_display_hex("AUX MAX TICKS",s->max_visit_ticks);
    retail_display_line("HEX / 781250HZ");
    retail_display_pause(240u);
    reader_readahead_diagnostics(display,
        &((const struct kui_native_ra_public *)a->context)->diagnostics);
}



__asm__(".global __kui_native_cooperative_reader\n.set __kui_native_cooperative_reader,1\n");

__asm__(".global __kui_native_irq_rearm_reader\n.set __kui_native_irq_rearm_reader,1\n");





static struct {
    uint32_t calls,blocks,busy,faults;
    uint32_t max_lba,max_count;



} reader_cooperative;
# 275 "src/loader/vmu_native_reader_capture.inc"
static void __attribute__((noipa)) reader_cooperative_service(void) {




    if(config.diagnostics!=KUI_VMU_NATIVE_DIAGNOSTICS_READER_ONLY ||
       durable_card.inflight || durable_card.handling) return;
    const kui_retail_async_region_type *r=reader_capture_region();
    if(!r || !r->engine.active || !r->shared.stream.toy_suite_active) return;




    int (*visit)(kui_vmu_sd_transaction,void *)=(void *)(uintptr_t)config.sd_lease;
    (void)visit(
# 289 "src/loader/vmu_native_reader_capture.inc" 3 4
               ((void *)0)
# 289 "src/loader/vmu_native_reader_capture.inc"
                   ,(void *)(uintptr_t)0x4b504d50UL);
# 385 "src/loader/vmu_native_reader_capture.inc"
}

static kui_retail_async_region_type *reader_capture_region(void) {
    uint32_t address=(config.lease.payload&0x1fffffffUL)|0x80000000UL;
    address+=0x11880UL;
    if(!kui_vmu_native_background_region_address(config.lease.payload,address)) return 
# 390 "src/loader/vmu_native_reader_capture.inc" 3 4
                                                                                      ((void *)0)
# 390 "src/loader/vmu_native_reader_capture.inc"
                                                                                          ;




    return (void *)(uintptr_t)address;

}
static void reader_capture_start(void) {

    reader_readahead_visit(KUI_NATIVE_RA_CAPTURE_START,0u);

    kui_reader_capture_reset(&reader_capture);
    kui_retail_async_region_type *r=reader_capture_region();

    if(r)r->engine.stats.releases=0u;

    if(r)r->engine.stats.execs=r->engine.stats.exec_int=0u;

    memset(&reader_cooperative,0,sizeof(reader_cooperative));

    if(r) {
        reader_cooperative.calls=r->engine.release.rehooks;
        reader_cooperative.blocks=r->engine.release.released[0];
        reader_cooperative.busy=r->engine.release.released[1];
        reader_cooperative.faults=r->engine.release.released[2];
    }




}
static void reader_capture_poll(const struct kui_vmu_native_profile_sample *clock) {
    kui_retail_async_region_type *r=reader_capture_region();
    if(!r)return;
    const struct kui_retail_async *a=&r->engine;
    const struct kui_sci_stream_stats *s=&r->shared.stream.stats;
    const struct kui_retail_gd *g=&r->shared.service;

    const struct kui_retail_manifest *owned=(const void *)(uintptr_t)
        (((config.lease.payload&0x1fffffffUL)|0x80000000UL)+
         0x11000UL);
    
# 432 "src/loader/vmu_native_reader_capture.inc" 3 4
   _Bool 
# 432 "src/loader/vmu_native_reader_capture.inc"
        timing=a->manifest==owned && kui_native_reader_uses_sdk(owned->reader);

    struct kui_reader_capture_sample sample={
        .tick=clock->counter,.valid=kui_vmu_native_profile_sample_valid(clock)?1u:0u,

        .call_max=

            timing?

            a->stats.releases

            :0u

            ,
        .irq_max=

            timing &&

            g->pending && a->token==g->token?a->stats.hooks-clock->counter:0u,
        .irq_blocks=a->stats.irq_blocks



            ,



        .call_blocks=a->stats.call_blocks,.polled=s->polled,
        .crc=s->crc_errors,.token_errors=s->token_errors,.foreign=s->foreign,

        .overruns=s->overruns,

        .repaired=s->repaired,.deferred=s->deferred,

        .function=g->diag.last_function,.command=g->command,.token=g->token,




        .block=a->cursor.block,.done=a->cursor.done,.pending=g->pending};

    if(sample.valid && sample.call_max<=0x7fffffffUL &&
       sample.call_max>reader_capture.call_max) {
        reader_cooperative.max_lba=a->native_max_lba;
        reader_cooperative.max_count=a->native_max_count;
    }
    r->engine.stats.releases=0u;



    kui_reader_capture_add(&reader_capture,&sample);



    if(reader_capture.samples==1u && sample.valid &&
       sample.call_max<=0x7fffffffUL &&
       sample.irq_max<=0x7fffffffUL) {
        reader_capture.call_max=sample.call_max;reader_capture.irq_max=sample.irq_max;
    }

}

static void reader_capture_report(const struct retail_display_state *display) {
    retail_display_restore(display);


    retail_display_line("READ/AGE TICKS / X OR Y");






    retail_display_line("HEX / 781250HZ");
    retail_display_values(

        "N BAD GAPMAX READMAX AGEMAX",



        (uint32_t[5]){
        reader_capture.samples,reader_capture.bad,reader_capture.gap_max,
        reader_capture.call_max,reader_capture.irq_max},5u);
    const struct kui_reader_capture_sample *a=&reader_capture.first,*b=&reader_capture.previous;
    retail_display_values("IRQBLK CALLBLK PIO CRC TOKERR",(uint32_t[5]){
        b->irq_blocks-a->irq_blocks,b->call_blocks-a->call_blocks,b->polled-a->polled,
        b->crc-a->crc,b->token_errors-a->token_errors},5u);
    retail_display_values("FOREIGN FIX OVER DEFER CLK_BAD",(uint32_t[5]){
        b->foreign-a->foreign,b->repaired-a->repaired,b->overruns-a->overruns,
        b->deferred-a->deferred,diagnostic.clock_invalid},5u);


    const kui_retail_async_region_type *region=reader_capture_region();
    retail_display_values("SCI REARM IRQS",(uint32_t[2]){
        region?region->engine.stats.execs:0u,region?region->engine.stats.exec_int:0u},2u);
    if(region)retail_display_values(

        "HOOK R100 R400 R600 VBR",(uint32_t[5]){



        region->engine.release.rehooks-reader_cooperative.calls,
        region->engine.release.released[0]-reader_cooperative.blocks,
        region->engine.release.released[1]-reader_cooperative.busy,
        region->engine.release.released[2]-reader_cooperative.faults

        ,region->engine.release.vbr_changes},5u);
# 552 "src/loader/vmu_native_reader_capture.inc"
    retail_display_values("MAX READ LBA N",(uint32_t[2]){
        reader_cooperative.max_lba,reader_cooperative.max_count},2u);
# 568 "src/loader/vmu_native_reader_capture.inc"
    retail_display_pause(300u);
    for(unsigned first=0u;first<reader_capture.top_count;first+=2u) {
        retail_display_restore(display);
        retail_display_line("POLL GAPS");

        retail_display_line("GAP READ AGE / DELTAS");



        for(unsigned i=first;i<first+2u && i<reader_capture.top_count;++i) {
            const struct kui_reader_capture_event *e=&reader_capture.top[i];
            retail_display_values(

                "I GAP RMAX AMAX PEND",



                (uint32_t[5]){
                i,e->gap,e->call_max,e->irq_max,e->pending},5u);
            retail_display_values("IRQBLK CALLBLK PIO CRC TOKERR",(uint32_t[5]){
                e->irq_blocks,e->call_blocks,e->polled,e->crc,e->token_errors},5u);
            retail_display_values("FN CMD TOK0 TOK1 BLOCK",(uint32_t[5]){
                e->function,e->command,e->previous_token,e->token,e->block},5u);
        }
        retail_display_line(

            "PHOTO / POWER OFF"



            );
        retail_display_pause(300u);
    }
}
# 413 "src/loader/vmu_native_passive.c" 2


# 1 "src/loader/vmu_native_loader_timeline.inc" 1




# 1 "include/kui/native_loader_timeline.h" 1
# 12 "include/kui/native_loader_timeline.h"
enum kui_native_loader_event_flags {
    KUI_NATIVE_TIMELINE_ENTER=1u,
    KUI_NATIVE_TIMELINE_EXIT=2u,
    KUI_NATIVE_TIMELINE_MAPLE=3u,
    KUI_NATIVE_TIMELINE_KIND_MASK=15u,
    KUI_NATIVE_TIMELINE_CLOCK_VALID=0x100u,
    KUI_NATIVE_TIMELINE_CLOCK_BREAK=0x200u,
    KUI_NATIVE_TIMELINE_READ=0x400u,
    KUI_NATIVE_TIMELINE_PENDING=0x800u,
    KUI_NATIVE_TIMELINE_COMPLETE=0x1000u,
    KUI_NATIVE_TIMELINE_FAILED=0x2000u
};
enum kui_native_loader_request_flags {
    KUI_NATIVE_TIMELINE_PARTIAL=1u,
    KUI_NATIVE_TIMELINE_REQUEST_FAILED=2u,
    KUI_NATIVE_TIMELINE_REPLACED=4u,
    KUI_NATIVE_TIMELINE_BAD_CLOCK=8u
};






struct kui_native_loader_event {
    uint32_t tick,flags,function,result,token,lba,count,progress;
    uint32_t caller_sr,vbr,iprb,chcr,tcr,dmaor,ssr,state;
};
struct kui_native_loader_bin {
    uint32_t epoch,tick,gd_ticks,calls,read_starts,read_completes,maples,invalid;
};
struct kui_native_loader_call {
    struct kui_native_loader_event begin,end;
    uint32_t elapsed,gap,epoch;
};
struct kui_native_loader_request {
    uint32_t epoch,token,lba,count,begin_tick,end_tick,total_ticks,inside_ticks;
    uint32_t outside_ticks,calls,progress,result,flags,chain_length,chain_ticks,chain_inside;
};
struct kui_native_loader_timeline {
    struct kui_native_loader_bin bins[32u];
    struct kui_native_loader_call longest[8u];
    struct kui_native_loader_request requests[16u];
    struct kui_native_loader_event entered;
    struct kui_native_loader_request active;
    uint32_t events,valid,invalid,epoch,clock_breaks,unmatched,overflow,saturated;
    uint32_t have_clock,last_tick,origin_tick,epoch_bin,bin_count,have_enter,have_exit,last_exit;
    uint32_t longest_count,request_count,request_next,have_request,last_token;
    uint32_t chain_length,chain_begin,chain_end,chain_inside,chain_epoch;
    uint32_t max_call_ticks,max_gap_ticks,max_chain_length,max_chain_ticks,max_chain_inside;
};
_Static_assert(sizeof(struct kui_native_loader_event)==64u,"timeline input remains sixteen words");
_Static_assert(sizeof(struct kui_native_loader_timeline)<=4096u,"timeline owns at most four KiB");
void kui_native_loader_timeline_reset(struct kui_native_loader_timeline *);
void kui_native_loader_timeline_add(struct kui_native_loader_timeline *,const struct kui_native_loader_event *);
# 6 "src/loader/vmu_native_loader_timeline.inc" 2
# 1 "/home/user/K-UI-NeXT/.deps/sh-elf/lib/gcc/sh-elf/15.2.0/include/stddef.h" 1 3 4
# 7 "src/loader/vmu_native_loader_timeline.inc" 2
__asm__(".global __kui_native_loader_timeline_worker\n"
        ".set __kui_native_loader_timeline_worker,1\n");





__asm__(".global __kui_native_sdk_sci_route_worker\n"
        ".set __kui_native_sdk_sci_route_worker,1\n");





__asm__(".global __kui_native_general_timeline_elided_worker\n"
        ".set __kui_native_general_timeline_elided_worker,1\n");
void __attribute__((noipa)) kui_native_loader_timeline_visit(
    uint32_t exit,uint32_t function,uint32_t original_sr,void *region) {
    (void)exit;(void)function;(void)original_sr;(void)region;
}


static void native_loader_timeline_start(void) {}
static void native_loader_timeline_heartbeat(const struct kui_vmu_native_profile_sample *clock) {
    (void)clock;
}

static void native_loader_timeline_row(unsigned prefix,unsigned row,
    const uint32_t *values,unsigned count) {
    (void)prefix;(void)row;(void)values;(void)count;
}
static void native_loader_timeline_report(const struct retail_display_state *display) {(void)display;}
# 416 "src/loader/vmu_native_passive.c" 2

static 
# 417 "src/loader/vmu_native_passive.c" 3 4
      _Bool 
# 417 "src/loader/vmu_native_passive.c"
           persistent_storage_guard(void);
static 
# 418 "src/loader/vmu_native_passive.c" 3 4
      _Bool 
# 418 "src/loader/vmu_native_passive.c"
           persistent_context_guard(void);
static 
# 419 "src/loader/vmu_native_passive.c" 3 4
      _Bool 
# 419 "src/loader/vmu_native_passive.c"
           installed_hooks_valid(void);
static 
# 420 "src/loader/vmu_native_passive.c" 3 4
      _Bool 
# 420 "src/loader/vmu_native_passive.c"
           reader_only(void) {



    return 
# 424 "src/loader/vmu_native_passive.c" 3 4
          1
# 424 "src/loader/vmu_native_passive.c"
              ;





}

static 
# 432 "src/loader/vmu_native_passive.c" 3 4
      _Bool 
# 432 "src/loader/vmu_native_passive.c"
           split_controller_geometry(void);







static int persistent_handler(void *context,const uint8_t *request,size_t request_bytes,
    uint8_t *response,size_t capacity,size_t *response_bytes) {
    if(reader_only()) return 0;
    return kui_vmu_durable_handle(context,request,request_bytes,response,capacity,response_bytes);
}
static int persistent_admit(void *context,uint32_t header,uint32_t payload0,uint32_t payload1) {
    if(reader_only()) return 0;
    return kui_vmu_durable_admit(context,header,payload0,payload1);
}
# 464 "src/loader/vmu_native_passive.c"
static struct toy_cdda_slim_overlay {
    struct kui_vmu_readonly_overlay_stats stats;
    kui_vmu_readonly_overlay_handler handler;
    kui_vmu_readonly_overlay_admit admit;
    void *context;
    uint32_t magic, admitted, pending, address;
    uint32_t frame_count, parent_index, target_count;
} overlay;
_Static_assert(
# 472 "src/loader/vmu_native_passive.c" 3 4
              __builtin_offsetof (
# 472 "src/loader/vmu_native_passive.c"
              struct toy_cdda_slim_overlay
# 472 "src/loader/vmu_native_passive.c" 3 4
              , 
# 472 "src/loader/vmu_native_passive.c"
              stats
# 472 "src/loader/vmu_native_passive.c" 3 4
              )
# 472 "src/loader/vmu_native_passive.c"
                                                          ==
# 472 "src/loader/vmu_native_passive.c" 3 4
                                                            __builtin_offsetof (
# 472 "src/loader/vmu_native_passive.c"
                                                            struct kui_vmu_readonly_overlay
# 472 "src/loader/vmu_native_passive.c" 3 4
                                                            , 
# 472 "src/loader/vmu_native_passive.c"
                                                            stats
# 472 "src/loader/vmu_native_passive.c" 3 4
                                                            ) 
# 472 "src/loader/vmu_native_passive.c"
                                                                                                            &&
    
# 473 "src/loader/vmu_native_passive.c" 3 4
   __builtin_offsetof (
# 473 "src/loader/vmu_native_passive.c"
   struct toy_cdda_slim_overlay
# 473 "src/loader/vmu_native_passive.c" 3 4
   , 
# 473 "src/loader/vmu_native_passive.c"
   handler
# 473 "src/loader/vmu_native_passive.c" 3 4
   )
# 473 "src/loader/vmu_native_passive.c"
                                                 ==
# 473 "src/loader/vmu_native_passive.c" 3 4
                                                   __builtin_offsetof (
# 473 "src/loader/vmu_native_passive.c"
                                                   struct kui_vmu_readonly_overlay
# 473 "src/loader/vmu_native_passive.c" 3 4
                                                   , 
# 473 "src/loader/vmu_native_passive.c"
                                                   handler
# 473 "src/loader/vmu_native_passive.c" 3 4
                                                   ) 
# 473 "src/loader/vmu_native_passive.c"
                                                                                                     &&
    
# 474 "src/loader/vmu_native_passive.c" 3 4
   __builtin_offsetof (
# 474 "src/loader/vmu_native_passive.c"
   struct toy_cdda_slim_overlay
# 474 "src/loader/vmu_native_passive.c" 3 4
   , 
# 474 "src/loader/vmu_native_passive.c"
   admit
# 474 "src/loader/vmu_native_passive.c" 3 4
   )
# 474 "src/loader/vmu_native_passive.c"
                                               ==
# 474 "src/loader/vmu_native_passive.c" 3 4
                                                 __builtin_offsetof (
# 474 "src/loader/vmu_native_passive.c"
                                                 struct kui_vmu_readonly_overlay
# 474 "src/loader/vmu_native_passive.c" 3 4
                                                 , 
# 474 "src/loader/vmu_native_passive.c"
                                                 admit
# 474 "src/loader/vmu_native_passive.c" 3 4
                                                 ) 
# 474 "src/loader/vmu_native_passive.c"
                                                                                                 &&
    
# 475 "src/loader/vmu_native_passive.c" 3 4
   __builtin_offsetof (
# 475 "src/loader/vmu_native_passive.c"
   struct toy_cdda_slim_overlay
# 475 "src/loader/vmu_native_passive.c" 3 4
   , 
# 475 "src/loader/vmu_native_passive.c"
   context
# 475 "src/loader/vmu_native_passive.c" 3 4
   )
# 475 "src/loader/vmu_native_passive.c"
                                                 ==
# 475 "src/loader/vmu_native_passive.c" 3 4
                                                   __builtin_offsetof (
# 475 "src/loader/vmu_native_passive.c"
                                                   struct kui_vmu_readonly_overlay
# 475 "src/loader/vmu_native_passive.c" 3 4
                                                   , 
# 475 "src/loader/vmu_native_passive.c"
                                                   context
# 475 "src/loader/vmu_native_passive.c" 3 4
                                                   ) 
# 475 "src/loader/vmu_native_passive.c"
                                                                                                     &&
    
# 476 "src/loader/vmu_native_passive.c" 3 4
   __builtin_offsetof (
# 476 "src/loader/vmu_native_passive.c"
   struct toy_cdda_slim_overlay
# 476 "src/loader/vmu_native_passive.c" 3 4
   , 
# 476 "src/loader/vmu_native_passive.c"
   magic
# 476 "src/loader/vmu_native_passive.c" 3 4
   )
# 476 "src/loader/vmu_native_passive.c"
                                               ==
# 476 "src/loader/vmu_native_passive.c" 3 4
                                                 __builtin_offsetof (
# 476 "src/loader/vmu_native_passive.c"
                                                 struct kui_vmu_readonly_overlay
# 476 "src/loader/vmu_native_passive.c" 3 4
                                                 , 
# 476 "src/loader/vmu_native_passive.c"
                                                 magic
# 476 "src/loader/vmu_native_passive.c" 3 4
                                                 ) 
# 476 "src/loader/vmu_native_passive.c"
                                                                                                 &&
    
# 477 "src/loader/vmu_native_passive.c" 3 4
   __builtin_offsetof (
# 477 "src/loader/vmu_native_passive.c"
   struct toy_cdda_slim_overlay
# 477 "src/loader/vmu_native_passive.c" 3 4
   , 
# 477 "src/loader/vmu_native_passive.c"
   admitted
# 477 "src/loader/vmu_native_passive.c" 3 4
   )
# 477 "src/loader/vmu_native_passive.c"
                                                  ==
# 477 "src/loader/vmu_native_passive.c" 3 4
                                                    __builtin_offsetof (
# 477 "src/loader/vmu_native_passive.c"
                                                    struct kui_vmu_readonly_overlay
# 477 "src/loader/vmu_native_passive.c" 3 4
                                                    , 
# 477 "src/loader/vmu_native_passive.c"
                                                    admitted
# 477 "src/loader/vmu_native_passive.c" 3 4
                                                    ) 
# 477 "src/loader/vmu_native_passive.c"
                                                                                                       &&
    
# 478 "src/loader/vmu_native_passive.c" 3 4
   __builtin_offsetof (
# 478 "src/loader/vmu_native_passive.c"
   struct toy_cdda_slim_overlay
# 478 "src/loader/vmu_native_passive.c" 3 4
   , 
# 478 "src/loader/vmu_native_passive.c"
   pending
# 478 "src/loader/vmu_native_passive.c" 3 4
   )
# 478 "src/loader/vmu_native_passive.c"
                                                 ==
# 478 "src/loader/vmu_native_passive.c" 3 4
                                                   __builtin_offsetof (
# 478 "src/loader/vmu_native_passive.c"
                                                   struct kui_vmu_readonly_overlay
# 478 "src/loader/vmu_native_passive.c" 3 4
                                                   , 
# 478 "src/loader/vmu_native_passive.c"
                                                   pending
# 478 "src/loader/vmu_native_passive.c" 3 4
                                                   ) 
# 478 "src/loader/vmu_native_passive.c"
                                                                                                     &&
    
# 479 "src/loader/vmu_native_passive.c" 3 4
   __builtin_offsetof (
# 479 "src/loader/vmu_native_passive.c"
   struct toy_cdda_slim_overlay
# 479 "src/loader/vmu_native_passive.c" 3 4
   , 
# 479 "src/loader/vmu_native_passive.c"
   address
# 479 "src/loader/vmu_native_passive.c" 3 4
   )
# 479 "src/loader/vmu_native_passive.c"
                                                 ==
# 479 "src/loader/vmu_native_passive.c" 3 4
                                                   __builtin_offsetof (
# 479 "src/loader/vmu_native_passive.c"
                                                   struct kui_vmu_readonly_overlay
# 479 "src/loader/vmu_native_passive.c" 3 4
                                                   , 
# 479 "src/loader/vmu_native_passive.c"
                                                   address
# 479 "src/loader/vmu_native_passive.c" 3 4
                                                   ) 
# 479 "src/loader/vmu_native_passive.c"
                                                                                                     &&
    
# 480 "src/loader/vmu_native_passive.c" 3 4
   __builtin_offsetof (
# 480 "src/loader/vmu_native_passive.c"
   struct toy_cdda_slim_overlay
# 480 "src/loader/vmu_native_passive.c" 3 4
   , 
# 480 "src/loader/vmu_native_passive.c"
   target_count
# 480 "src/loader/vmu_native_passive.c" 3 4
   )
# 480 "src/loader/vmu_native_passive.c"
                                                      ==
# 480 "src/loader/vmu_native_passive.c" 3 4
                                                        __builtin_offsetof (
# 480 "src/loader/vmu_native_passive.c"
                                                        struct kui_vmu_readonly_overlay
# 480 "src/loader/vmu_native_passive.c" 3 4
                                                        , 
# 480 "src/loader/vmu_native_passive.c"
                                                        target_count
# 480 "src/loader/vmu_native_passive.c" 3 4
                                                        )
# 480 "src/loader/vmu_native_passive.c"
                                                                                                              ,
    "The stand-in is the head of the reply state, member for member");
# 1 "include/kui/target.h" 1
# 483 "src/loader/vmu_native_passive.c" 2

_Static_assert(sizeof(struct toy_cdda_slim_overlay)==96u &&
    
# 485 "src/loader/vmu_native_passive.c" 3 4
   __builtin_offsetof (
# 485 "src/loader/vmu_native_passive.c"
   struct kui_vmu_readonly_overlay
# 485 "src/loader/vmu_native_passive.c" 3 4
   , 
# 485 "src/loader/vmu_native_passive.c"
   frames
# 485 "src/loader/vmu_native_passive.c" 3 4
   )
# 485 "src/loader/vmu_native_passive.c"
                                                   ==96u && sizeof(durable_card)==20u,
    "The stand-ins are 96 and 20 bytes");




_Static_assert(2u==1u || 2u==2u,
    "The reply state's address is A1 or A2");
static int toy_cdda_slim_overlay_init(void) {
    memset(&overlay,0,sizeof(overlay));
    overlay.magic=0x56524f31UL;overlay.handler=persistent_handler;overlay.admit=persistent_admit;
    overlay.address=2u;overlay.context=&durable_card;overlay.admitted=1u;
    return KUI_VMU_OVERLAY_OK;
}



static struct kui_vmu_readonly_overlay_frame overlay_frames[32u];
# 528 "src/loader/vmu_native_passive.c"
static uint32_t current_sr(void) {uint32_t r;__asm__ volatile("stc sr,%0":"=r"(r));return r;}
static uint32_t current_sp(void) {uint32_t r;__asm__ volatile("mov r15,%0":"=r"(r));return r;}




static uint32_t active_stack_low(void) {

    return ((uint32_t)(uintptr_t)stack_bottom)-(state.armed?0x20000000UL:0u);



}





__attribute__((noinline)) uint32_t kui_vmu_native_passive_stack_room(void) {
    const uint32_t sp=current_sp(),low=active_stack_low();
    return sp>=low && sp<low+0x7c0u?sp-low:0u;
}



uint32_t kui_vmu_native_passive_image_word(void);
uint32_t kui_vmu_native_passive_image_word(void) {
    uint32_t word;
    memcpy(&word,config.driver.image_sha256,sizeof(word));
    return word;
}





static uint32_t guard(uint32_t sp,unsigned i) {
    uint32_t address=(((uint32_t)(uintptr_t)stack_bottom)&0x1fffffffUL)|(sp&0xe0000000UL);
    address+=i*4u;



    return *(const uint32_t *)(uintptr_t)address;

}
static uint32_t physical(uint32_t a) {return a&0x1fffffffUL;}
static 
# 574 "src/loader/vmu_native_passive.c" 3 4
      _Bool 
# 574 "src/loader/vmu_native_passive.c"
           ram(uint32_t a,unsigned bytes,unsigned alignment) {
    uint32_t area=a&0xe0000000UL,p=physical(a);
    return (area==0u || area==0x80000000UL || area==0xa0000000UL) &&
        !(p&(alignment-1u)) && bytes && p>=0x0c000000UL &&
        p<0x0d000000UL && bytes<=0x0d000000UL -p;
}



static 
# 583 "src/loader/vmu_native_passive.c" 3 4
      _Bool 
# 583 "src/loader/vmu_native_passive.c"
           read_value(void *unused,uint32_t a,unsigned width,uint32_t *v) {
    (void)unused;
    if(width!=1u && width!=2u && width!=4u) return 
# 585 "src/loader/vmu_native_passive.c" 3 4
                                                  0
# 585 "src/loader/vmu_native_passive.c"
                                                       ;
    if(!ram(a,width,width) && !(width==4u &&
       (a==0xa05f6c04UL || a==0xa05f6c10UL ||
        a==0xa05f6c14UL || a==0xa05f6c18UL))) return 
# 588 "src/loader/vmu_native_passive.c" 3 4
                                                                    0
# 588 "src/loader/vmu_native_passive.c"
                                                                         ;



    *v=width==1u?*(volatile const uint8_t *)(uintptr_t)a:
        width==2u?*(volatile const uint16_t *)(uintptr_t)a:*(volatile const uint32_t *)(uintptr_t)a;
    return 
# 594 "src/loader/vmu_native_passive.c" 3 4
          1
# 594 "src/loader/vmu_native_passive.c"
              ;

}
static 
# 597 "src/loader/vmu_native_passive.c" 3 4
      _Bool 
# 597 "src/loader/vmu_native_passive.c"
           read_heap_raw(void *unused,uint32_t a,uint32_t *v) {return read_value(unused,a,4u,v);}




static void __attribute__((noipa)) normalize_heap_dispatch(uint32_t address,uint32_t *value) {



    (void)kui_vmu_native_terminal_dispatch_normalize(&config.exits,read_heap_raw,
# 606 "src/loader/vmu_native_passive.c" 3 4
                                                                                           ((void *)0)
# 606 "src/loader/vmu_native_passive.c"
                                                                                               ,
        config.low_terminal,address,config.lease.owner.dispatch_cell,
        config.lease.owner.dispatch_table,value);
}





__asm__(".global __kui_native_dispatch_read_gate_worker\n"
        ".set __kui_native_dispatch_read_gate_worker,1\n");
static void __attribute__((noipa)) normalize_heap_dispatch_if_routing(
    uint32_t address,uint32_t *value) {



    if(address==config.lease.owner.dispatch_cell &&
       config.exits.family==5u)
        normalize_heap_dispatch(address,value);
}

static 
# 627 "src/loader/vmu_native_passive.c" 3 4
      _Bool 
# 627 "src/loader/vmu_native_passive.c"
           read_heap(void *unused,uint32_t a,uint32_t *v) {
    if(!read_heap_raw(unused,a,v)) return 
# 628 "src/loader/vmu_native_passive.c" 3 4
                                         0
# 628 "src/loader/vmu_native_passive.c"
                                              ;

    normalize_heap_dispatch_if_routing(a,v);

    return 
# 632 "src/loader/vmu_native_passive.c" 3 4
          1
# 632 "src/loader/vmu_native_passive.c"
              ;
}





static inline __attribute__((always_inline)) 
# 639 "src/loader/vmu_native_passive.c" 3 4
                                            _Bool 
# 639 "src/loader/vmu_native_passive.c"
                                                 read_heap_proved(void *unused,uint32_t a,uint32_t *v) {
    (void)unused;



    *v=*(volatile const uint32_t *)(uintptr_t)a;

    normalize_heap_dispatch_if_routing(a,v);return 
# 646 "src/loader/vmu_native_passive.c" 3 4
                                                  1
# 646 "src/loader/vmu_native_passive.c"
                                                      ;
}

static 
# 649 "src/loader/vmu_native_passive.c" 3 4
      _Bool 
# 649 "src/loader/vmu_native_passive.c"
           stack_valid(void) {
    uint32_t sp=current_sp(),low=active_stack_low();
    if(((current_sr()>>4)&15u)!=15u || sp<low+256u || sp>=low+0x7c0u) return 
# 651 "src/loader/vmu_native_passive.c" 3 4
                                                                                                        0
# 651 "src/loader/vmu_native_passive.c"
                                                                                                             ;
    for(unsigned i=0;i<16u;i++) if(guard(sp,i)!=0x4b535431UL) return 
# 652 "src/loader/vmu_native_passive.c" 3 4
                                                             0
# 652 "src/loader/vmu_native_passive.c"
                                                                  ;
    return 
# 653 "src/loader/vmu_native_passive.c" 3 4
          1
# 653 "src/loader/vmu_native_passive.c"
              ;
}


extern struct kui_native_heap_restart_block kui_native_heap_restart_block;
static 
# 658 "src/loader/vmu_native_passive.c" 3 4
      _Bool 
# 658 "src/loader/vmu_native_passive.c"
           poll_lease_valid(void);

static 
# 660 "src/loader/vmu_native_passive.c" 3 4
      _Bool 
# 660 "src/loader/vmu_native_passive.c"
           lease_valid(void) {
    ((void)0);




    if(state.armed && kui_native_heap_restart_block.slot) return poll_lease_valid();

    return kui_vmu_native_heap_lease_valid(&config.lease,read_heap,
# 668 "src/loader/vmu_native_passive.c" 3 4
                                                                  ((void *)0)
# 668 "src/loader/vmu_native_passive.c"
                                                                      ,1u);
}
# 679 "src/loader/vmu_native_passive.c"
static 
# 679 "src/loader/vmu_native_passive.c" 3 4
      _Bool 
# 679 "src/loader/vmu_native_passive.c"
           __attribute__((noinline)) failure_witness(uint32_t code,
    uint32_t address,uint32_t value,uint32_t expected) {
    state.fault_at=address;state.fault_value=value;state.fault_expect=expected;
    state.runtime_result=code;return 
# 682 "src/loader/vmu_native_passive.c" 3 4
                                    0
# 682 "src/loader/vmu_native_passive.c"
                                         ;
}
static 
# 684 "src/loader/vmu_native_passive.c" 3 4
      _Bool 
# 684 "src/loader/vmu_native_passive.c"
           poll_lease_valid(void) {
    ((void)0);


    const struct kui_vmu_native_lifetime_plan *p=&lifetime_plan;
    if(p->self!=(uintptr_t)p || p->ready!=0x4e4c4631UL ||
       p->count>64u) {
        uint32_t bad=(p->self!=(uintptr_t)p) | ((p->ready!=0x4e4c4631UL)<<1) |
            ((p->count>64u)<<2);
        return failure_witness(0x50001UL,(uint32_t)(uintptr_t)p,bad,0u);
    }






    for(unsigned i=0;i<8u;i++) {
        uint32_t value,address=p->identity[i].address,expected=p->identity[i].value;
        if(!read_heap_proved(
# 703 "src/loader/vmu_native_passive.c" 3 4
                            ((void *)0)
# 703 "src/loader/vmu_native_passive.c"
                                ,address,&value))
            return failure_witness(0x50002UL|(i<<8),address,0xffffffffUL
# 704 "src/loader/vmu_native_passive.c"
                                                                             ,expected);
        if(value!=expected)
            return failure_witness(0x50003UL|(i<<8),address,value,expected);
    }
    return 
# 708 "src/loader/vmu_native_passive.c" 3 4
          1
# 708 "src/loader/vmu_native_passive.c"
              ;

}







static void diagnostic_sample(struct kui_vmu_native_profile_sample *sample) {
    uint32_t ccr;




    sample->frqcr=*(volatile const uint16_t *)(uintptr_t)0xffc00000UL;
    sample->tcor=*(volatile const uint32_t *)(uintptr_t)0xffd80008UL;
    sample->tcr=*(volatile const uint16_t *)(uintptr_t)0xffd80010UL;
    sample->tstr=*(volatile const uint8_t *)(uintptr_t)0xffd80004UL;
    sample->counter=*(volatile const uint32_t *)(uintptr_t)0xffd8000cUL;
    ccr=*(volatile const uint32_t *)(uintptr_t)0xff00001cUL;

    if(!diagnostic.clock_samples) diagnostic.ccr_first=ccr;
    diagnostic.ccr_last=ccr;
    if(!(ccr&0x100UL) && diagnostic.ice_off!=0xffffffffUL
# 733 "src/loader/vmu_native_passive.c"
                                                              ) ++diagnostic.ice_off;
    if(diagnostic.clock_samples!=0xffffffffUL
# 734 "src/loader/vmu_native_passive.c"
                                          ) ++diagnostic.clock_samples;
    if(kui_vmu_native_profile_sample_valid(sample)) {
        if(!diagnostic.clock_started) {
            diagnostic.clock_first=sample->counter;diagnostic.clock_started=1u;
        }
        diagnostic.clock_last=sample->counter;
    } else if(diagnostic.clock_invalid!=0xffffffffUL
# 740 "src/loader/vmu_native_passive.c"
                                                 ) ++diagnostic.clock_invalid;
}
static void diagnostic_begin(struct kui_vmu_native_profile_span *span) {
    struct kui_vmu_native_profile_sample sample;
    diagnostic_sample(&sample);kui_vmu_native_profile_begin(span,&sample);
}


static 
# 748 "src/loader/vmu_native_passive.c" 3 4
      _Bool 
# 748 "src/loader/vmu_native_passive.c"
           diagnostic_phase_read(void *unused,uint32_t address,unsigned width,uint32_t *value) {
    (void)unused;
    if(width!=4u || (!ram(address,4u,4u) && address!=0xa05f80d8UL &&
       address!=0xa05f80ccUL && address!=0xa05f80d0UL &&
       address!=0xa05f810cUL && address!=0xff000028UL



       )) return 
# 756 "src/loader/vmu_native_passive.c" 3 4
                0
# 756 "src/loader/vmu_native_passive.c"
                     ;
# 765 "src/loader/vmu_native_passive.c"
    *value=*(volatile const uint32_t *)(uintptr_t)address;return 
# 765 "src/loader/vmu_native_passive.c" 3 4
                                                                1
# 765 "src/loader/vmu_native_passive.c"
                                                                    ;

}
static void diagnostic_pair_begin(struct kui_vmu_native_profile_span *span,
    const struct kui_vmu_native_passive_frame *frame,unsigned kind) {
    diagnostic_begin(span);
    native_phase_begin(&diagnostic_phase,kind,(uint32_t)(uintptr_t)frame,
        physical(config.lease.payload)-32u,config.lease.lease_bytes+32u,
        &span->begin,diagnostic_phase_read,
# 773 "src/loader/vmu_native_passive.c" 3 4
                                          ((void *)0)
# 773 "src/loader/vmu_native_passive.c"
                                              );
}
static void diagnostic_end(enum kui_vmu_native_profile_kind kind,
    const struct kui_vmu_native_profile_span *span) {
    struct kui_vmu_native_profile_sample sample;
    diagnostic_sample(&sample);kui_vmu_native_profile_end(&diagnostic.timing,kind,span,&sample);




    if(diagnostic.active && kind==KUI_VMU_NATIVE_PROFILE_COMPLETE) {
        reader_capture_poll(&sample);

        native_loader_timeline_heartbeat(&sample);

    }

    if(kind==KUI_VMU_NATIVE_PROFILE_SUBMIT || kind==KUI_VMU_NATIVE_PROFILE_COMPLETE)
        native_phase_end(&diagnostic_phase,&sample,diagnostic_phase_read,
# 791 "src/loader/vmu_native_passive.c" 3 4
                                                                        ((void *)0)
# 791 "src/loader/vmu_native_passive.c"
                                                                            );
}
static void diagnostic_report(void) __attribute__((noreturn));


static void diagnostic_phase_row(const uint32_t values[5]) {
    native_loader_timeline_row(0xffffffffUL
# 797 "src/loader/vmu_native_passive.c"
                                        ,0u,values,5u);
}
# 811 "src/loader/vmu_native_passive.c"
static void diagnostic_report(void) {




    native_raw_owner_capture(&diagnostic_phase,
        (!0 && !0 && !1 && config.diagnostics==KUI_VMU_NATIVE_DIAGNOSTICS_PROFILE),
        state.frame_address,state.frame_pr,state.frame_sr,diagnostic.clock_last,
        physical(config.lease.payload)-32u,
        config.lease.lease_bytes<=0xffffffffUL 
# 820 "src/loader/vmu_native_passive.c"
                                           -32u?config.lease.lease_bytes+32u:0u,
        diagnostic_phase_read,
# 821 "src/loader/vmu_native_passive.c" 3 4
                             ((void *)0)
# 821 "src/loader/vmu_native_passive.c"
                                 );



    struct retail_display_state display;memcpy(display.regs,config.display,sizeof(display.regs));
    for(;;) {

    reader_capture_report(&display);

    reader_readahead_report(&display);


    native_loader_timeline_report(&display);


    retail_display_restore(&display);
    retail_display_line("VMU LATENCY");




    retail_display_line("N OK BAD SUM MAX");
    const char *const labels[4]={"SUB","END","FREE","STORE"};
    for(unsigned i=0;i<4u;i++) {
        const struct kui_vmu_native_profile_metric *m=&diagnostic.timing.metric[i];
        retail_display_values(labels[i],(uint32_t[5]){m->calls,m->valid,m->invalid,m->ticks_total,m->ticks_max},5u);
    }
    retail_display_values("WALL SAMPLES BAD FLAGS",(uint32_t[4]){
        diagnostic.clock_started?diagnostic.clock_first-diagnostic.clock_last:0u,
        diagnostic.clock_samples,diagnostic.clock_invalid,diagnostic.timing.flags},4u);
    retail_display_values("FAST/FULL SUB/END",(uint32_t[4]){
        diagnostic.fast_submit,diagnostic.full_submit,diagnostic.fast_complete,diagnostic.full_complete},4u);
    retail_display_line("PHOTO / POWER OFF");
    retail_display_pause(300u);
    retail_display_restore(&display);
    retail_display_line("CLOCK/VIDEO");
    retail_display_line("HEX / 781250HZ");
    retail_display_values("CCR0 CCR1 ICEOFF POLL COMMIT",(uint32_t[5]){
        diagnostic.ccr_first,diagnostic.ccr_last,diagnostic.ice_off,
        state.completed-diagnostic.capture_poll_start,durable_card.commits},5u);
    retail_display_values("MODE N VALID WAIT WRAP",(uint32_t[5]){
        diagnostic_phase.enabled,diagnostic_phase.sequence,diagnostic_phase.valid,
        diagnostic_phase.waits,diagnostic_phase.wraps},5u);
    retail_display_hex("FAULT VEC ARMED",kui_vmu_native_fault_capture_state[7]);
    retail_display_line("PHOTO / POWER OFF");
    retail_display_pause(300u);
    if(diagnostic_phase.enabled==2u) {
        const struct native_raw_owner *r=&diagnostic_phase.raw;
        retail_display_restore(&display);
        retail_display_line("RAW OWNER STACK");
        retail_display_line("FRAME N FLAGS TICK PR");
        diagnostic_phase_row(r->header);
        retail_display_line("SR LOAD VBL CTRL SCAN");
        diagnostic_phase_row(r->header+5u);
        retail_display_hex("INTEVT",r->event);
        retail_display_line("FLAGS: SPAN1 WORDS2 VIDEO4");
        retail_display_line("RAW / NOT FAULT PC");
        retail_display_pause(300u);
        for(unsigned first=0u;first<r->words;first+=48u) {
            retail_display_restore(&display);
            retail_display_line("RAW OWNER STACK");
            retail_display_line("ADDRESS / RAW WORDS");
            for(unsigned i=first;i<first+48u && i<r->words;i+=4u) {


                uint32_t row[5];row[0]=r->frame+4u*i;
                memcpy(row+1u,r->data+i,4u*sizeof(uint32_t));
                diagnostic_phase_row(row);
            }
            retail_display_line("RAW / NOT FAULT PC");
            retail_display_pause(300u);
        }
    }
    for(unsigned first=0;first<diagnostic_phase.count;first+=4u) {
        retail_display_restore(&display);
        retail_display_line("PHASE HISTORY");
        retail_display_line("KIND+FLAGS IN OUT TICKS I");
        retail_display_line("PC PR SR EVT FR / LOAD VBL CTRL T0 T1");
        for(unsigned i=first;i<first+4u && i<diagnostic_phase.count;i++) {
            unsigned at=(diagnostic_phase.sequence-diagnostic_phase.count+i)&(16u -1u);
            const struct native_phase_record *r=&diagnostic_phase.ring[at];
            diagnostic_phase_row((uint32_t[5]){r->kind|(r->flags<<8),r->scan_begin,r->scan_end,
                r->tick_begin-r->tick_end,i});
            diagnostic_phase_row(r->words+8u);
            diagnostic_phase_row(r->words+3u);
        }
        retail_display_line("CLK1 RD2 VID4 FRM8 WAIT10 WRAP20");
        retail_display_pause(300u);
    }
    }

}
static 
# 913 "src/loader/vmu_native_passive.c" 3 4
      _Bool 
# 913 "src/loader/vmu_native_passive.c"
           diagnostic_gesture(uint32_t controls) {
    return !(controls&2u) && ((controls>>16)&255u)>=200u && (controls>>24)>=200u;
}
# 924 "src/loader/vmu_native_passive.c"
static uint32_t held_report;
# 935 "src/loader/vmu_native_passive.c"
static 
# 935 "src/loader/vmu_native_passive.c" 3 4
      _Bool 
# 935 "src/loader/vmu_native_passive.c"
           held_report_gesture(uint32_t controls) {
    return !(controls&0x0606UL) && ((controls>>16)&255u)>=200u && (controls>>24)>=200u;
}

static 
# 939 "src/loader/vmu_native_passive.c" 3 4
      _Bool 
# 939 "src/loader/vmu_native_passive.c"
           diagnostic_fast_gesture(void) {
    for(unsigned i=0;i<controller_pair.count;i++) {
        uint32_t header=controller_pair.frames[i].header,controls;
        if(((header>>14)&3u)==0u && (header&255u)==9u &&
           read_value(
# 943 "src/loader/vmu_native_passive.c" 3 4
                     ((void *)0)
# 943 "src/loader/vmu_native_passive.c"
                         ,(controller_pair.frames[i].rx+8u)|0xa0000000UL,4u,&controls))
            return diagnostic_gesture(controls);
    }
    return 
# 946 "src/loader/vmu_native_passive.c" 3 4
          0
# 946 "src/loader/vmu_native_passive.c"
               ;
}



static void diagnostic_complete(const struct kui_vmu_native_profile_span *span,
# 951 "src/loader/vmu_native_passive.c" 3 4
                                                                              _Bool 
# 951 "src/loader/vmu_native_passive.c"
                                                                                   gesture,
# 951 "src/loader/vmu_native_passive.c" 3 4
                                                                                           _Bool 
# 951 "src/loader/vmu_native_passive.c"
                                                                                                fast) {
    diagnostic_end(KUI_VMU_NATIVE_PROFILE_COMPLETE,span);
    if(fast) ++diagnostic.fast_complete;else ++diagnostic.full_complete;
    if(!diagnostic.active) {
        diagnostic.gesture_count=gesture?diagnostic.gesture_count+1u:0u;
        if(diagnostic.gesture_count>=30u) {
            
# 957 "src/loader/vmu_native_passive.c" 3 4
           _Bool 
# 957 "src/loader/vmu_native_passive.c"
                phase_enabled=diagnostic_phase.enabled!=0u;
            memset(&diagnostic,0,sizeof(diagnostic));diagnostic.active=1u;
            diagnostic.capture_poll_start=state.completed;
            native_phase_reset(&diagnostic_phase,phase_enabled);

            reader_capture_start();

            native_loader_timeline_start();


        }
    } else if((diagnostic.clock_started && !diagnostic.clock_invalid &&
               diagnostic.clock_first-diagnostic.clock_last>=20u*781250u) ||
              state.completed-diagnostic.capture_poll_start>=1200u) diagnostic_report();
}
static void write_mdstar(uint32_t source) {




    *(volatile uint32_t *)(uintptr_t)0xa05f6c04UL=source;

}
static uint32_t issued_physical(void) {




    uint32_t pointer=(uint32_t)(uintptr_t)issued_chain_storage.bytes;
    if((pointer&0xe0000000UL)!=0xa0000000UL) return 0u;
    uint32_t address=physical(pointer);

    uint32_t begin=physical(config.lease.payload);
    return ram(address,sizeof(issued_chain_storage.bytes),32u) && address>=begin &&
        address-begin<=0x11000UL -sizeof(issued_chain_storage.bytes)?address:0u;
}

# 1 "src/loader/toy_suite_report_write.inc" 1

# 1 "src/loader/../dreamcast/sci_sd_storage.h" 1



# 1 "src/loader/../dreamcast/../loader/sd_reader.h" 1
# 5 "src/loader/../dreamcast/sci_sd_storage.h" 2





enum kui_loader_sd_result kui_sci_sd_write(struct kui_loader_sd *card,
    uint32_t lba, uint32_t count, const uint8_t *data);
enum kui_loader_sd_result kui_sci_sd_sync(struct kui_loader_sd *card);
# 3 "src/loader/toy_suite_report_write.inc" 2
# 1 "include/kui/vmu_backing.h" 1
# 10 "include/kui/vmu_backing.h"
struct kui_loader_sd;
struct kui_loader_sd_stream;

struct kui_vmu_sd_identity {
    uint8_t cid[16];
    uint64_t sectors;
    
# 16 "include/kui/vmu_backing.h" 3 4
   _Bool 
# 16 "include/kui/vmu_backing.h"
        high_capacity;
};




int kui_vmu_sd_identity_read(struct kui_loader_sd *,struct kui_vmu_sd_identity *);
# 35 "include/kui/vmu_backing.h"
struct kui_vmu_backing_bus {
    void *context;
    struct kui_loader_sd *card;
    
# 38 "include/kui/vmu_backing.h" 3 4
   _Bool 
# 38 "include/kui/vmu_backing.h"
        (*enter)(void *);
    void (*leave)(void *);
    int (*acquire)(void *);
    void (*release)(void *);
    
# 42 "include/kui/vmu_backing.h" 3 4
   _Bool 
# 42 "include/kui/vmu_backing.h"
        (*healthy)(void *);

    struct kui_loader_sd_stream *reader_stream;
    
# 45 "include/kui/vmu_backing.h" 3 4
   _Bool 
# 45 "include/kui/vmu_backing.h"
        *reader_lease;
};
struct kui_vmu_backing_config {
    struct kui_vmu_sd_identity identity;
    const struct kui_vmu_store_config *store;
    uint64_t partition_first,partition_sectors;

    const struct kui_vmu_store_extent *forbidden;
    size_t forbidden_count;
    
# 54 "include/kui/vmu_backing.h" 3 4
   _Bool 
# 54 "include/kui/vmu_backing.h"
        allow_writes;
};
enum kui_vmu_backing_result {
    KUI_VMU_BACKING_OK=0,
    KUI_VMU_BACKING_ARGUMENT=-1,
    KUI_VMU_BACKING_MAPPING=-2,
    KUI_VMU_BACKING_IDENTITY=-3,
    KUI_VMU_BACKING_BUSY=-4,
    KUI_VMU_BACKING_IO=-5,
    KUI_VMU_BACKING_READ_ONLY=-6,
    KUI_VMU_BACKING_POISONED=-7
};



struct kui_vmu_backing {
    struct kui_vmu_backing_bus bus;
    struct kui_vmu_sd_identity identity;
    struct kui_vmu_store_extent allowed[16u*2u];
    size_t allowed_count;
    int last_result,last_sd_result;
    
# 75 "include/kui/vmu_backing.h" 3 4
   _Bool 
# 75 "include/kui/vmu_backing.h"
        initialized,allow_writes,poisoned,inflight,reserved,callback_active;
};




int kui_vmu_backing_init(struct kui_vmu_backing *,
    const struct kui_vmu_backing_bus *,const struct kui_vmu_backing_config *);
struct kui_vmu_store_io kui_vmu_backing_io(struct kui_vmu_backing *);
int kui_vmu_backing_read(void *,uint64_t absolute_lba,void *sector);
int kui_vmu_backing_write(void *,uint64_t absolute_lba,const void *sector);
int kui_vmu_backing_sync(void *);
# 100 "include/kui/vmu_backing.h"
int kui_vmu_backing_reserve(struct kui_vmu_backing *);
int kui_vmu_backing_unreserve(struct kui_vmu_backing *);
# 4 "src/loader/toy_suite_report_write.inc" 2

static int toy_suite_report_write(struct kui_loader_sd *loan) {
    const struct kui_toy_report_wire *seed=&config.toy_report;
    if(!loan || !state.armed || state.error!=0x4fu || state.pending ||
       state.submitted!=state.completed || !seed->test || !loan->ready || loan->slow ||
       loan->high_capacity!=!!seed->high_capacity ||
       seed->lba[0]==seed->lba[1] || seed->lba[0]>=loan->blocks || seed->lba[1]>=loan->blocks ||
       kui_retail_crc32(0,seed,60)!=seed->crc32)return -1;
    struct kui_vmu_sd_identity identity;
    if(kui_vmu_sd_identity_read(loan,&identity)!=KUI_VMU_BACKING_OK ||
       memcmp(identity.cid,seed->cid,sizeof(identity.cid)))return -1;
    uint8_t *verify=issued_chain_storage.bytes+1024;
    for(unsigned i=0;i<2u;i++) {
        if(kui_loader_sd_read(loan,seed->lba[i],1u,verify)!=KUI_LOADER_SD_OK ||
           kui_retail_crc32(0,verify,512)!=seed->placeholder_crc[i])return -1;
    }


    
# 22 "src/loader/toy_suite_report_write.inc" 3 4
   _Bool 
# 22 "src/loader/toy_suite_report_write.inc"
        (*block)(void *,const uint8_t *,uint8_t *,size_t,
# 22 "src/loader/toy_suite_report_write.inc" 3 4
                                                         _Bool
# 22 "src/loader/toy_suite_report_write.inc"
                                                             ,uint16_t *)=loan->bus.transfer_block;
    loan->bus.transfer_block=
# 23 "src/loader/toy_suite_report_write.inc" 3 4
                            ((void *)0)
# 23 "src/loader/toy_suite_report_write.inc"
                                ;
    int result=0;
    for(unsigned i=0;i<2u;i++) {
        if(kui_sci_sd_write(loan,seed->lba[i],1u,issued_chain_storage.bytes+i*512)!=KUI_LOADER_SD_OK) {
            result=-1;break;
        }
    }
    loan->bus.transfer_block=block;
    if(result || kui_sci_sd_sync(loan)!=KUI_LOADER_SD_OK)return -1;
    for(unsigned i=0;i<2u;i++) {
        if(kui_loader_sd_read(loan,seed->lba[i],1u,verify)!=KUI_LOADER_SD_OK ||
           memcmp(verify,issued_chain_storage.bytes+i*512,512))return -1;
    }
    return 0;
}
# 995 "src/loader/vmu_native_passive.c" 2

int kui_vmu_native_persistent_sd_transaction(void *context,struct kui_loader_sd *loan) {

    if(context==&config.toy_report)return toy_suite_report_write(loan);
# 1008 "src/loader/vmu_native_passive.c"
    if(reader_only() || context!=&durable_card || !loan || !persistent_context_guard()) {
        if(loan) loan->ready=
# 1009 "src/loader/vmu_native_passive.c" 3 4
                            0
# 1009 "src/loader/vmu_native_passive.c"
                                 ;
        return -1;
    }
    int result=kui_vmu_durable_transaction(context,loan);
    if(!persistent_context_guard()) {loan->ready=
# 1013 "src/loader/vmu_native_passive.c" 3 4
                                                0
# 1013 "src/loader/vmu_native_passive.c"
                                                     ;return -1;}
    return result;
}
static int persistent_lease(kui_vmu_sd_transaction transaction,void *context) {
    if(reader_only()) return KUI_VMU_SD_LEASE_FAULT;
    if(config.diagnostics==KUI_VMU_NATIVE_DIAGNOSTICS_RAW_CHAIN) return KUI_VMU_SD_LEASE_FAULT;
    struct kui_vmu_native_profile_span span;
    if((!0 && !0 && !1 && config.diagnostics==KUI_VMU_NATIVE_DIAGNOSTICS_PROFILE)) diagnostic_begin(&span);
    if(transaction!=kui_vmu_native_persistent_sd_transaction || context!=&durable_card ||
       !persistent_storage_guard()) {
        if((!0 && !0 && !1 && config.diagnostics==KUI_VMU_NATIVE_DIAGNOSTICS_PROFILE)) diagnostic_end(KUI_VMU_NATIVE_PROFILE_STORAGE,&span);
        return KUI_VMU_SD_LEASE_FAULT;
    }




    int (*lease)(kui_vmu_sd_transaction,void *)=(void *)(uintptr_t)config.sd_lease;
    int result=lease(transaction,context);

    if(!persistent_storage_guard()) result=KUI_VMU_SD_LEASE_FAULT;
    if((!0 && !0 && !1 && config.diagnostics==KUI_VMU_NATIVE_DIAGNOSTICS_PROFILE)) diagnostic_end(KUI_VMU_NATIVE_PROFILE_STORAGE,&span);
    return result;
}
static 
# 1037 "src/loader/vmu_native_passive.c" 3 4
      _Bool 
# 1037 "src/loader/vmu_native_passive.c"
           protect_range(uint32_t begin,uint32_t bytes) {
    if(protected_count==64u || !ram(begin,bytes,1u)) return 
# 1038 "src/loader/vmu_native_passive.c" 3 4
                                                                                      0
# 1038 "src/loader/vmu_native_passive.c"
                                                                                           ;
    issued_chain_storage.arm_ranges[protected_count++]=(struct kui_vmu_native_lifetime_range){begin,bytes};
    return 
# 1040 "src/loader/vmu_native_passive.c" 3 4
          1
# 1040 "src/loader/vmu_native_passive.c"
              ;
}
static 
# 1042 "src/loader/vmu_native_passive.c" 3 4
      _Bool 
# 1042 "src/loader/vmu_native_passive.c"
           protect_sdk(void) {
    if(config.layout.inputs>24u || !config.layout.inputs) return 
# 1043 "src/loader/vmu_native_passive.c" 3 4
                                                                                         0
# 1043 "src/loader/vmu_native_passive.c"
                                                                                              ;
    protected_count=0u;
    if(!protect_range(config.driver.load_address,config.driver.image_bytes) ||
       !protect_range(config.tx_base,2u*0x3000u) ||
       !protect_range(config.driver.manager_initial,0x1100u) ||
       !protect_range(config.driver.manager_cell,4u) || !protect_range(config.driver.lock_cell,5u) ||
       !protect_range(config.driver.completion_slot,4u) ||
       !protect_range(config.layout.rx_base,4u) ||
       !protect_range(config.layout.input_array,config.layout.inputs*4u) ||




       !protect_range(config.layout.index_array,config.layout.inputs*4u) ||

       (kui_vmu_native_has_gun(config.driver.family) && !protect_range(config.layout.gun_flag,4u)) ||
       !protect_range(config.layout.timer1_callback,4u) ||
       !protect_range(config.layout.timer2_callback,4u)) return 
# 1060 "src/loader/vmu_native_passive.c" 3 4
                                                               0
# 1060 "src/loader/vmu_native_passive.c"
                                                                    ;
    for(unsigned i=0;i<48u;i++)
        if(config.layout.rx_slots[i] && !protect_range(config.layout.rx_slots[i],1024u)) return 
# 1062 "src/loader/vmu_native_passive.c" 3 4
                                                                                               0
# 1062 "src/loader/vmu_native_passive.c"
                                                                                                    ;
    return kui_vmu_native_lifetime_prepare(&lifetime_plan,&config.lease,read_heap,
# 1063 "src/loader/vmu_native_passive.c" 3 4
                                                                                 ((void *)0)
# 1063 "src/loader/vmu_native_passive.c"
                                                                                     ,1u,
        issued_chain_storage.arm_ranges,protected_count);
}
static 
# 1066 "src/loader/vmu_native_passive.c" 3 4
      _Bool 
# 1066 "src/loader/vmu_native_passive.c"
           hook_word(uint32_t address,uint32_t value,uint32_t mask) {
    if(!mask || !ram(address,4u,4u) || hook_witness_count==32u) return 
# 1067 "src/loader/vmu_native_passive.c" 3 4
                                                                                 0
# 1067 "src/loader/vmu_native_passive.c"
                                                                                      ;
    unsigned i=hook_witness_count++;
    hook_witness[i].address=physical(address)|0xa0000000UL;
    hook_witness[i].value=value&mask;hook_witness[i].mask=mask;return 
# 1070 "src/loader/vmu_native_passive.c" 3 4
                                                                     1
# 1070 "src/loader/vmu_native_passive.c"
                                                                         ;
}



static 
# 1075 "src/loader/vmu_native_passive.c" 3 4
      _Bool 
# 1075 "src/loader/vmu_native_passive.c"
           prepare_hook_entry(uint32_t address,uint32_t target,unsigned bytes) {
    uint16_t patch[6];
    if(!ram(address,bytes,2u) || !kui_vmu_native_patch_encode(address,target,patch)) return 
# 1077 "src/loader/vmu_native_passive.c" 3 4
                                                                                           0
# 1077 "src/loader/vmu_native_passive.c"
                                                                                                ;



    if(bytes==8u) {patch[0]=0xd003;patch[3]=9u;}
    uint32_t word=physical(address)&~3u,value=0u,mask=0u;
    for(unsigned i=0;i<bytes/2u;i++) {
        uint32_t at=physical(address)+2u*i;
        if((at&~3u)!=word) {
            if(!hook_word(word,value,mask)) return 
# 1086 "src/loader/vmu_native_passive.c" 3 4
                                                  0
# 1086 "src/loader/vmu_native_passive.c"
                                                       ;
            word=at&~3u;value=mask=0u;
        }
        unsigned shift=(at&2u)*8u;
        value|=(uint32_t)patch[i]<<shift;mask|=0xffffUL<<shift;
    }
    return hook_word(word,value,mask);
}

static 
# 1095 "src/loader/vmu_native_passive.c" 3 4
      _Bool 
# 1095 "src/loader/vmu_native_passive.c"
           prepare_sdk_coherence_hook(void) {
    extern const uint32_t kui_vmu_native_trace_exports[10];

    if(kui_vmu_native_cached_lock(config.driver.family)) return 
# 1098 "src/loader/vmu_native_passive.c" 3 4
                                                               1
# 1098 "src/loader/vmu_native_passive.c"
                                                                   ;
    const uint32_t *table=kui_vmu_native_trace_exports;
    unsigned kind=config.layout.rx_layout==KUI_VMU_NATIVE_RX_UNIFORM48?0u:1u;
    uint32_t pc=config.layout.initializer_wrapper+(kind?46u:
        config.driver.family==3u?34u:42u),op,word;
    uint32_t begin=physical(config.driver.load_address),bytes=config.driver.image_bytes;
    if(table[0]!=0x4b545231UL || table[1]!=2u || table[2]!=40u ||
       !ram(pc,10u,2u) || physical(pc)<begin || bytes<10u ||
       physical(pc)-begin>bytes-10u || !read_value(
# 1106 "src/loader/vmu_native_passive.c" 3 4
                                                  ((void *)0)
# 1106 "src/loader/vmu_native_passive.c"
                                                      ,pc,2u,&op) || (op&0xff00u)!=0xd300u)
        return 
# 1107 "src/loader/vmu_native_passive.c" 3 4
              0
# 1107 "src/loader/vmu_native_passive.c"
                   ;
    const uint16_t uniform[4]={0x66f2u,0x6573u,0x430bu,0x54f1u};
    const uint16_t variable[4]={0x67f2u,0x56f1u,0x430bu,0x54f3u};
    for(unsigned i=0;i<4u;i++)
        if(!read_value(
# 1111 "src/loader/vmu_native_passive.c" 3 4
                      ((void *)0)
# 1111 "src/loader/vmu_native_passive.c"
                          ,pc+2u+2u*i,2u,&word) || word!=(kind?variable[i]:uniform[i]))
            return 
# 1112 "src/loader/vmu_native_passive.c" 3 4
                  0
# 1112 "src/loader/vmu_native_passive.c"
                       ;
    uint32_t slot=((pc+4u)&~3u)+4u*(op&255u);
    if(!ram(slot,4u,4u) || physical(slot)<begin || physical(slot)-begin>bytes-4u ||
       !read_value(
# 1115 "src/loader/vmu_native_passive.c" 3 4
                  ((void *)0)
# 1115 "src/loader/vmu_native_passive.c"
                      ,slot,4u,&word) || !ram(word,12u,2u) ||
       physical(word)!=physical(config.layout.initializer)) return 
# 1116 "src/loader/vmu_native_passive.c" 3 4
                                                                  0
# 1116 "src/loader/vmu_native_passive.c"
                                                                       ;
    return hook_word(slot,table[7u+kind],0xffffffffUL
# 1117 "src/loader/vmu_native_passive.c"
                                                  );
}

static 
# 1120 "src/loader/vmu_native_passive.c" 3 4
      _Bool 
# 1120 "src/loader/vmu_native_passive.c"
           prepare_installed_hooks(void) {
    hook_witness_ready=0u;hook_witness_count=0u;


    
# 1124 "src/loader/vmu_native_passive.c" 3 4
   _Bool 
# 1124 "src/loader/vmu_native_passive.c"
        allocator=config.lease.owner.family!=2u;





    if((config.driver.submit&3u)!=(kui_vmu_native_pd109(config.driver.family)?2u:0u) ||
       (config.lease.owner.initializer&3u) ||
       (config.lease.owner.release&3u)!=(((config.lease.owner.family)==7u)?2u:0u) ||







       !prepare_hook_entry(config.driver.submit,kui_vmu_native_worker_exports.submit_hook,12u) ||
       (allocator &&
        (!prepare_hook_entry(config.lease.owner.release,kui_vmu_native_worker_exports.release_hook,12u) ||
         !prepare_hook_entry(config.lease.owner.initializer,config.low_terminal,12u))) ||




       (kui_native_heap_restart_block.slot!=config.lease.owner.initializer_slot &&
        !hook_word(config.lease.owner.initializer_slot,config.low_heap_hook,0xffffffffUL
# 1149 "src/loader/vmu_native_passive.c"
                                                                                     )) ||



       !hook_word(config.driver.completion_slot,kui_vmu_native_worker_exports.complete_hook,0xffffffffUL
# 1153 "src/loader/vmu_native_passive.c"
                                                                                                     )) return 
# 1153 "src/loader/vmu_native_passive.c" 3 4
                                                                                                               0
# 1153 "src/loader/vmu_native_passive.c"
                                                                                                                    ;
    for(unsigned i=0;i<config.exits.count;i++)



        if(kui_vmu_native_exit_hooked(&config.exits,i))

        if(!prepare_hook_entry(config.exits.entries[i],config.low_terminal,
                               kui_vmu_native_exit_window(&config.exits,i))) return 
# 1161 "src/loader/vmu_native_passive.c" 3 4
                                                                                   0
# 1161 "src/loader/vmu_native_passive.c"
                                                                                        ;
# 1172 "src/loader/vmu_native_passive.c"
    if(!prepare_sdk_coherence_hook()) return 
# 1172 "src/loader/vmu_native_passive.c" 3 4
                                            0
# 1172 "src/loader/vmu_native_passive.c"
                                                 ;




    if(kui_native_heap_restart_block.slot &&
       !hook_word(kui_native_heap_restart_block.slot,
           (uint32_t)(uintptr_t)kui_native_heap_restart_entry,0xffffffffUL
# 1179 "src/loader/vmu_native_passive.c"
                                                                       )) return 
# 1179 "src/loader/vmu_native_passive.c" 3 4
                                                                                 0
# 1179 "src/loader/vmu_native_passive.c"
                                                                                      ;

    hook_witness_ready=0x4e485031UL;return 
# 1181 "src/loader/vmu_native_passive.c" 3 4
                                                  1
# 1181 "src/loader/vmu_native_passive.c"
                                                      ;
}
static 
# 1183 "src/loader/vmu_native_passive.c" 3 4
      _Bool 
# 1183 "src/loader/vmu_native_passive.c"
           installed_hooks_valid(void) {
# 1199 "src/loader/vmu_native_passive.c"
    ((void)0);
    if(hook_witness_ready!=0x4e485031UL || !hook_witness_count ||
       hook_witness_count>32u) return 
# 1201 "src/loader/vmu_native_passive.c" 3 4
                                                0
# 1201 "src/loader/vmu_native_passive.c"
                                                     ;
    for(unsigned i=0;i<hook_witness_count;i++) {
        uint32_t value;
        if(!read_heap_proved(
# 1204 "src/loader/vmu_native_passive.c" 3 4
                            ((void *)0)
# 1204 "src/loader/vmu_native_passive.c"
                                ,hook_witness[i].address,&value) ||
           (value&hook_witness[i].mask)!=hook_witness[i].value) return 
# 1205 "src/loader/vmu_native_passive.c" 3 4
                                                                      0
# 1205 "src/loader/vmu_native_passive.c"
                                                                           ;
    }
    return 
# 1207 "src/loader/vmu_native_passive.c" 3 4
          1
# 1207 "src/loader/vmu_native_passive.c"
              ;

}


static uint8_t *readonly_rx(uint32_t address,unsigned bytes) {
    if(!ram(address,bytes,32u)) return 
# 1213 "src/loader/vmu_native_passive.c" 3 4
                                      ((void *)0)
# 1213 "src/loader/vmu_native_passive.c"
                                          ;



    return (uint8_t *)(uintptr_t)(address|0xa0000000UL);

}

static void report(void) __attribute__((noreturn));
static void fail(uint32_t code) __attribute__((noreturn));

static void toy_suite_finish_gesture(
# 1224 "src/loader/vmu_native_passive.c" 3 4
                                    _Bool 
# 1224 "src/loader/vmu_native_passive.c"
                                         held) {
    if(held_report<180u) {
        held_report=held?held_report+1u:0u;
        if(held_report<180u)return;
    }



    const kui_retail_async_region_type *r=reader_capture_region();




    if(!r ||



       (!r->shared.service.pending && !r->shared.service.executing && !r->engine.active) ||
       ++held_report>=180u +60u)fail(0x4fu);
}
# 1292 "src/loader/vmu_native_passive.c"
static void toy_playback_page(const struct kui_native_ra_public *ra) {





    retail_display_line("TOY TEST 81" " 1/2 PLAYBACK / 781250 HZ");






    for(unsigned i=0;i<2u;i++) {
        const struct kui_toy_movie_present_trace *present=&ra->present[i];
        const struct kui_toy_movie_exit_witness *w=&ra->movie_exit[i];
        retail_display_values(i?"I SUBMIT CADENCE MAX AT TAIL":"B SUBMIT CADENCE MAX AT TAIL",
            (uint32_t[]){present->submitted,present->on_time,present->max_gap,
                present->max_gap_frame,present->tail_gap},5u);

        retail_display_values(i?"I FIRST LAST CLK OUT SKIP":"B FIRST LAST CLK OUT SKIP",
            (uint32_t[]){present->first_gap,present->last_frame,present->clock_lost,
                w->output_frames,w->skipped_frames},5u);
        retail_display_values(i?"I ENTER SCENE EXIT FRAME":"B ENTER SCENE EXIT FRAME",
            (uint32_t[]){present->render_entries,present->scene_hits,w->status,w->frame},4u);






    }
# 1343 "src/loader/vmu_native_passive.c"
}
# 1367 "src/loader/vmu_native_passive.c"
static void toy_storage_page(const struct kui_native_ra_public *ra,
    const kui_retail_async_region_type *region) {

    (void)region;
# 1379 "src/loader/vmu_native_passive.c"
    retail_display_line(ra->demand.owner_verified?"TOY TEST 81" " 2/2 / ID1 HEX":
        "TOY TEST 81" " 2/2 / ID0 HEX");
# 1403 "src/loader/vmu_native_passive.c"
    const struct kui_sci_stream_stats *sd=&region->shared.stream.stats;
    retail_display_values("SD BLOCKS PIO OVR CRC",
        (uint32_t[]){sd->blocks,sd->polled,sd->overruns,sd->crc_errors},4u);






    const uint32_t *ahead=ra->diagnostics.stage_result[KUI_NATIVE_RA_STAGE_NONE];
    retail_display_values("AHEAD B I REQS VERIFIED FALLBACK",
        (uint32_t[]){ahead[0],ahead[1],ra->stats.hit_requests,
            ra->stats.producer_blocks,ra->stats.abandoned},5u);


    retail_display_values("PIPE B I CALLS IRQ FAIL",



        (uint32_t[]){ahead[2],ahead[3],ahead[4],ahead[5],
            ra->playback[0].failed+ra->playback[1].failed},5u);






    for(unsigned i=0;i<2u;i++) {
        const struct kui_toy_movie_onset_trace *onset=&ra->onset[i];
        const struct kui_toy_movie_wait_trace *wait=&ra->wait[i];
        retail_display_values(i?"I WAIT USED NEED SKIP LBA":"B WAIT USED NEED SKIP LBA",
            (uint32_t[]){onset->wait_frame,onset->wait_used,onset->wait_missing,
                onset->skip_frame,wait->lba},5u);

        retail_display_values(i?"I READ N VERIFIED TICK AGE DONE":"B READ N VERIFIED TICK AGE DONE",
            (uint32_t[]){wait->sectors,wait->verified,wait->elapsed,wait->age,wait->to_complete},5u);




    }
# 1592 "src/loader/vmu_native_passive.c"
}

static void toy_report_pause(unsigned frames,
# 1594 "src/loader/vmu_native_passive.c" 3 4
                                            _Bool 
# 1594 "src/loader/vmu_native_passive.c"
                                                 *start_released,
# 1594 "src/loader/vmu_native_passive.c" 3 4
                                                                 _Bool 
# 1594 "src/loader/vmu_native_passive.c"
                                                                      *reboot_refused) {
    while(frames--) {
        retail_display_pause(1u);
        uint32_t buttons;
        if(kui_native_return_controller_in(&issued_chain_storage.terminal.controller,&buttons)!=1)continue;
        if(!(buttons&8u)) {*start_released=
# 1599 "src/loader/vmu_native_passive.c" 3 4
                                          1
# 1599 "src/loader/vmu_native_passive.c"
                                              ;continue;}
        if(!*start_released)continue;
        *start_released=
# 1601 "src/loader/vmu_native_passive.c" 3 4
                       0
# 1601 "src/loader/vmu_native_passive.c"
                            ;
        if(kui_native_return_quiesce()) {


            ((void (*)(void))(uintptr_t)0xa0000000UL)();
            for(;;) __asm__ volatile("nop");
        }
        *reboot_refused=
# 1608 "src/loader/vmu_native_passive.c" 3 4
                       1
# 1608 "src/loader/vmu_native_passive.c"
                           ;
    }
}
# 1 "src/loader/toy_suite_report_save.inc" 1




static void toy_report_string(char **at,const char *text) {
    while(*text)*(*at)++=*text++;
}
# 23 "src/loader/toy_suite_report_save.inc"
# 1 "include/kui/toy_wire_report.h" 1
# 344 "include/kui/toy_wire_report.h"
enum { KUI_TOY_WIRE_SHUT_AFTER = 3 };
# 354 "include/kui/toy_wire_report.h"
_Static_assert(KUI_TOY_WIRE_SHUT_AFTER >= 1 && KUI_TOY_WIRE_SHUT_AFTER <= 15,
    "the row has four bits of the report's word, and lies below every sector address");
# 381 "include/kui/toy_wire_report.h"
enum {
    KUI_WIRE_ROUTE_BASE = 1,
    KUI_WIRE_ROUTE_OTHER = 2,
    KUI_WIRE_ROUTE_HALF = 3,
    KUI_WIRE_ROUTE_RESIDENT = 4,
    KUI_WIRE_ROUTE_WORDS = 5,
    KUI_WIRE_ROUTE_VERIFY = 6,
    KUI_WIRE_ROUTE_FULL = 7
};
# 479 "include/kui/toy_wire_report.h"
enum {
    KUI_TOY_WIRE_STOP_CLOSE,
    KUI_TOY_WIRE_STOP_JUMP,
    KUI_TOY_WIRE_STOP_SECTOR,
    KUI_TOY_WIRE_STOP_FRAME,
    KUI_TOY_WIRE_STOP_FAULT,
    KUI_TOY_WIRE_STOPS
};
enum {
    KUI_TOY_WIRE_DROP_ERROR,
    KUI_TOY_WIRE_DROP_ENDED,
    KUI_TOY_WIRE_DROP_IDLE,
    KUI_TOY_WIRE_DROP_COMMAND,
    KUI_TOY_WIRE_DROP_WAITING,
    KUI_TOY_WIRE_DROP_OTHER,
    KUI_TOY_WIRE_DROPS
};

enum {
    KUI_TOY_WIRE_VISIT_SCI,
    KUI_TOY_WIRE_VISIT_TIMER,
    KUI_TOY_WIRE_VISIT_GAME,
    KUI_TOY_WIRE_VISITS
};



struct kui_wire_frame_note {
    uint32_t before;
    uint32_t after;




    uint32_t gap;
    uint32_t since_lost;


    uint32_t blocks;
};

struct kui_wire_counters {
    uint32_t starts;
    uint32_t segments;
    uint32_t cuts;
    uint32_t waits;
    uint32_t fulls;
    uint32_t bytes;
    uint32_t wait_ticks;
    uint32_t blocks;
    uint32_t rebuilt;
    uint32_t unsolved;
    uint32_t holed;
    uint32_t unchecked;
    uint32_t gap_idle;
    uint32_t gap_token;
    uint32_t bad_crc, lost_frame, ambiguous;

    uint32_t ticks;


    uint32_t frame_bit[2];
    uint32_t frame_kind;
    struct kui_wire_frame_note frame_note[2];






    uint32_t frame_end, frame_held, frame_twice;





    uint32_t again[2][3];


    uint32_t order, undecided;

};

enum kui_wire_order {
    KUI_WIRE_ORDER_TRY,
    KUI_WIRE_ORDER_LSB,
    KUI_WIRE_ORDER_SEEN,
    KUI_WIRE_ORDER_MSB,
    KUI_WIRE_ORDER_BACK
};




enum {
    KUI_WIRE_LOST_HANDLER = 1,
    KUI_WIRE_LOST_RUNNING = 2,
    KUI_WIRE_LOST_CHANGED = 3,
    KUI_WIRE_LOST_CONTROL = 4,
    KUI_WIRE_LOST_PARTLY = 5,
    KUI_WIRE_LOST_BASE = 6,
    KUI_WIRE_LOST_TABLE = 7
};



struct kui_wire_timers {


    uint32_t begun;






    uint32_t state;





    uint32_t lost[3];






    uint32_t first[2];
};

struct kui_toy_wire_report {
    uint32_t magic;
    struct kui_wire_counters n;
    uint32_t seek_blocks;
    uint32_t stops[KUI_TOY_WIRE_STOPS];
    uint32_t drops[KUI_TOY_WIRE_DROPS];
    uint32_t filled, filled_bytes;
    uint32_t most_lost;
    uint32_t refused;
    uint32_t check_bad;
    union {
        uint32_t parity;





        uint32_t shut;
    };
    uint32_t first_error, first_detail, timer_mode;
    uint32_t declined;


    uint32_t visit_calls[KUI_TOY_WIRE_VISITS], visit_ticks[KUI_TOY_WIRE_VISITS];




    uint32_t budget_ends;
# 657 "include/kui/toy_wire_report.h"
    uint16_t course_frames[12u], course_sectors[12u];



    uint32_t course_wait[12u], course_interrupt[12u];
    uint32_t course_game[12u];





    uint32_t updates, update_work, update_due;




    uint32_t idles, idle_work, idle_due;


    uint32_t deliver_calls, deliver_ticks;





    struct kui_toy_wire_player {
        uint32_t out, out_ticks, out_cycle, out_interrupt, skip, skip_ticks;
    } player[2];






    uint32_t buffer_capacity;
    uint32_t course_free[12u], course_pause[12u];
# 705 "include/kui/toy_wire_report.h"
    uint32_t light, edc, mends, mend_bad, light_bad;
# 719 "include/kui/toy_wire_report.h"
    uint32_t parse_ticks, feed_ticks, seek_ticks, publish_ticks;



    uint32_t service_ticks, check_ticks;


    uint32_t later;

    uint32_t skip_first;


    uint32_t stays;




    uint32_t halt_ticks;




    uint32_t other_windows, other_sectors;





    uint32_t large_requests, large_sectors, large_returned;





    uint32_t command_seen[2], queries;




    uint32_t visit_longest[KUI_TOY_WIRE_VISITS], deliver_longest;




    uint32_t stands;







    struct kui_wire_timers timers;

};
# 24 "src/loader/toy_suite_report_save.inc" 2







# 1 "include/kui/toy_cdda_mail.h" 1
# 27 "include/kui/toy_cdda_mail.h"
enum kui_toy_cdda_why {
    KUI_TOY_CDDA_WHY_NONE = 0u,
    KUI_TOY_CDDA_WHY_TRACK = 1u,
    KUI_TOY_CDDA_WHY_KIND = 2u,
    KUI_TOY_CDDA_WHY_UNMAPPED = 3u,
    KUI_TOY_CDDA_WHY_PIECES = 4u,
    KUI_TOY_CDDA_WHY_RANGE = 5u,
    KUI_TOY_CDDA_WHY_BEGIN = 6u,
    KUI_TOY_CDDA_WHY_FEED = 7u,
    KUI_TOY_CDDA_WHY_CARD = 8u
};

struct kui_toy_cdda_mail {
    uint32_t magic;





    uint32_t want_generation, want_track, want_lba, want_end;
    uint8_t want_blocks, seek_ok, yield_ok, reserved;





    uint32_t have_generation, card, why;
    uint32_t sink_offset, sink_bytes;
# 76 "include/kui/toy_cdda_mail.h"
    uint32_t blocks, rebuilt, rereads, seek_blocks, seek_waits, yields, declined;
    uint32_t data_halts, other_halts, external_halts, refused, seek_ticks;
    uint32_t first_error, first_detail;




    uint32_t visits, visit_ticks, heartbeats, longest, round_longest;

    struct kui_wire_counters wire;
    uint8_t sink[1024u];
};

_Static_assert(sizeof(struct kui_toy_cdda_mail) == 1312u && sizeof(struct kui_toy_cdda_mail) % 32u == 0u,
    "The shared block is whole cache lines, and the stage, the worker and the auxiliary agree on it");





static inline 
# 96 "include/kui/toy_cdda_mail.h" 3 4
             _Bool 
# 96 "include/kui/toy_cdda_mail.h"
                  kui_toy_cdda_mail_address(uint32_t address, uint32_t begin, uint32_t end) {
    return !(address & 31u) && address >= begin && address <= end &&
        end - address >= (uint32_t)sizeof(struct kui_toy_cdda_mail);
}


extern struct kui_toy_cdda_mail kui_toy_cdda_mail;
# 32 "src/loader/toy_suite_report_save.inc" 2
# 42 "src/loader/toy_suite_report_save.inc"
static uint32_t toy_cdda_cap(uint32_t value,uint32_t most) {
    return value>most?most:value;
}





static void toy_report_short(char **at,const char *end,const char *label,
    const uint32_t *values,unsigned count) {
    char row[104],*p=row;
    while(*label && p<row+40)*p++=*label++;
    *p++='\n';
    for(unsigned i=0;i<count && i<6u;i++) {
        if(i)*p++=' ';
        unsigned shift=32u;
        while(shift>4u && !(values[i]>>(shift-4u)))shift-=4u;
        for(;shift;shift-=4u)*p++="0123456789ABCDEF"[(values[i]>>(shift-4u))&15u];
    }
    *p++='\n';
    const uint32_t bytes=(uint32_t)(p-row);
    if(bytes>(uint32_t)(end-*at))return;
    memcpy(*at,row,bytes);
    *at+=bytes;
}


# 1 "include/kui/native_sdk_sci_late.h" 1
# 15 "include/kui/native_sdk_sci_late.h"
struct kui_native_sdk_sci_late_row {uint32_t bytes;uint8_t sha256[32];};
static const struct kui_native_sdk_sci_late_row kui_native_sdk_sci_late_rows[] __attribute__((__unused__))={


    {1670980u,{0x66,0x8d,0x4f,0x62,0x07,0xd1,0x16,0xb3,0xb3,0xf9,0x28,0x92,0x04,0x05,0xb4,0xfd,
        0x14,0x83,0xdf,0xaf,0x60,0xa3,0xf4,0x73,0xe3,0xfa,0x40,0x53,0x31,0x42,0x33,0x01}},


    {2064580u,{0xcf,0x06,0xad,0x94,0xdd,0x54,0xca,0x6d,0xec,0x5e,0x6c,0x41,0x61,0xcf,0x58,0x59,
               0x4b,0xec,0x1c,0xb6,0xfe,0x31,0xc8,0xae,0x9b,0x34,0xcf,0x3a,0x51,0x31,0x51,0x1d}},

    {1033152u,{0x35,0xd3,0x05,0x71,0x47,0x69,0xc5,0x0f,0xd2,0x2a,0xc3,0x07,0x7e,0x76,0x50,0xc3,
               0xc5,0x7c,0x84,0xa4,0x0c,0x65,0x16,0x60,0x85,0xe2,0xfc,0x6c,0x71,0xbf,0xe4,0x8a}},

    {1032768u,{0x41,0xd5,0xfb,0xc3,0xfc,0xb4,0xac,0x61,0x9a,0x79,0x67,0x0e,0x1f,0x0d,0x26,0x9e,
               0x3e,0x4e,0x67,0x36,0xa7,0xa1,0x78,0xf1,0xc7,0xf8,0x44,0x74,0x7c,0x2b,0x9e,0xcd}},

    {3712448u,{0x1c,0x4d,0xbf,0x14,0x5e,0x15,0xaf,0x17,0x20,0x7d,0x86,0x96,0xdc,0x77,0xf3,0xa8,
               0xde,0xc1,0x9a,0xf1,0x0f,0x37,0xb0,0x1f,0x4b,0xa9,0x5a,0x11,0x74,0xc5,0x1d,0x17}},

    {3755200u,{0xbe,0x0e,0xb2,0xe3,0x68,0x9d,0xa9,0x22,0xbf,0x01,0x51,0x4d,0x96,0x0f,0xfe,0xa3,
               0x05,0x68,0x9a,0xa6,0xbd,0x67,0x21,0xab,0x77,0x51,0x39,0xe9,0x90,0x78,0x06,0xa0}},
};
# 47 "include/kui/native_sdk_sci_late.h"
static inline 
# 47 "include/kui/native_sdk_sci_late.h" 3 4
             _Bool 
# 47 "include/kui/native_sdk_sci_late.h"
                  kui_native_sdk_sci_late_row(const uint8_t sha256[32],uint32_t bytes) {



    for(unsigned i=0;sha256 && i<sizeof(kui_native_sdk_sci_late_rows)/sizeof(kui_native_sdk_sci_late_rows[0]);i++)
        if(kui_native_sdk_sci_late_rows[i].bytes==bytes &&
           !memcmp(kui_native_sdk_sci_late_rows[i].sha256,sha256,32u))return 
# 53 "include/kui/native_sdk_sci_late.h" 3 4
                                                                            1
# 53 "include/kui/native_sdk_sci_late.h"
                                                                                ;
    return 
# 54 "include/kui/native_sdk_sci_late.h" 3 4
          0
# 54 "include/kui/native_sdk_sci_late.h"
               ;
}







enum {
    KUI_NATIVE_SDK_SCI_LATE_VECTOR,
    KUI_NATIVE_SDK_SCI_LATE_NORMAL,
    KUI_NATIVE_SDK_SCI_LATE_FPU,
    KUI_NATIVE_SDK_SCI_LATE_ORIGINAL,
    KUI_NATIVE_SDK_SCI_LATE_MAGIC_WORD,
    KUI_NATIVE_SDK_SCI_LATE_MARK,
    KUI_NATIVE_SDK_SCI_LATE_STATE,
    KUI_NATIVE_SDK_SCI_LATE_SPARE,
    KUI_NATIVE_SDK_SCI_LATE_WORDS
};






enum {
    KUI_NATIVE_SDK_SCI_LATE_ROLES = 1,
    KUI_NATIVE_SDK_SCI_LATE_STUB = 2,
    KUI_NATIVE_SDK_SCI_LATE_COMMON = 3,
    KUI_NATIVE_SDK_SCI_LATE_MARK_LOST = 4
};
static inline uint32_t kui_native_sdk_sci_late_mix(uint32_t mark,uint32_t word) {
    return ((mark<<5)|(mark>>27))^word;
}


static inline 
# 91 "include/kui/native_sdk_sci_late.h" 3 4
             _Bool 
# 91 "include/kui/native_sdk_sci_late.h"
                  kui_native_sdk_sci_late_early(uint32_t vector,uint32_t normal) {
    return (normal&0x1fffffffUL)==(vector&0x1fffffffUL)+0x34UL;
}
# 148 "include/kui/native_sdk_sci_late.h"
static inline 
# 148 "include/kui/native_sdk_sci_late.h" 3 4
             _Bool 
# 148 "include/kui/native_sdk_sci_late.h"
                  kui_native_sdk_sci_late_waits(
# 148 "include/kui/native_sdk_sci_late.h" 3 4
                                                _Bool 
# 148 "include/kui/native_sdk_sci_late.h"
                                                     unknown,int admitted,uint32_t image_bytes,
    uint32_t exec_bytes,const uint8_t sha256[32],
# 149 "include/kui/native_sdk_sci_late.h" 3 4
                                                _Bool 
# 149 "include/kui/native_sdk_sci_late.h"
                                                     vbr_valid,uint32_t sr) {
    return unknown && admitted==-1 && image_bytes==exec_bytes &&
        kui_native_sdk_sci_late_row(sha256,image_bytes) && vbr_valid &&
        (sr&0x400000f0UL)==0x400000f0UL;
}
# 70 "src/loader/toy_suite_report_save.inc" 2




static const struct kui_toy_wire_report *toy_wire_report_block(void) {
    const uint32_t lease=(config.lease.payload&0x1fffffffUL)|0x80000000UL;
    return (const void *)(uintptr_t)(lease+0x1a000UL +150528UL);
}
# 94 "src/loader/toy_suite_report_save.inc"
static void toy_report_wire(char **at,const char *end,const struct kui_native_ra_public *ra,
    const struct kui_sci_stream_stats *sd) {
    const struct kui_toy_wire_report *w=toy_wire_report_block();






    if(w->magic!=0x4b573638UL) {
        _Static_assert(sizeof(*w)<=sizeof(kui_toy_cdda_mail.sink),"the sink holds a stream report of zeros");
        memset(kui_toy_cdda_mail.sink,0,sizeof(*w));
        w=(const void *)kui_toy_cdda_mail.sink;
    }




    const uint32_t *ahead=ra->diagnostics.stage_result[KUI_NATIVE_RA_STAGE_NONE];
# 127 "src/loader/toy_suite_report_save.inc"
    (void)ahead;
# 175 "src/loader/toy_suite_report_save.inc"
    (void)sd;
# 201 "src/loader/toy_suite_report_save.inc"
    {
        const struct kui_wire_counters *n=&kui_toy_cdda_mail.wire;

        toy_report_short(at,end,"CD W BL AH CU",(uint32_t[]){
            toy_cdda_cap(n->bad_crc,0xffffu)|toy_cdda_cap(n->lost_frame,0xffffu)<<16,
            toy_cdda_cap(n->ambiguous,0xffffu)|toy_cdda_cap(n->holed,0xffffu)<<16,
            toy_cdda_cap(n->cuts,0xffffu)|toy_cdda_cap(n->fulls,0xffffu)<<16},3u);







    }
# 225 "src/loader/toy_suite_report_save.inc"
    {
        const struct kui_toy_cdda_drive *cd=&kui_toy_cdda_drive;
        toy_report_short(at,end,"CD P P2 PA RE END LAP",
            (uint32_t[]){cd->plays,cd->play2s,cd->pauses,cd->releases,cd->ends,cd->laps},6u);






        toy_report_short(at,end,"CD ST RD KEEP REF LOST PJ",
            (uint32_t[]){cd->state|(cd->generation&255u)<<8|(cd->repeat&255u)<<16|(cd->track&255u)<<24,
                cd->reads_in_play,cd->keeps,cd->refused,cd->lost,cd->projections},6u);
    }
# 315 "src/loader/toy_suite_report_save.inc"
    {
        const struct kui_toy_cdda_output *o=&kui_toy_cdda_output;
# 331 "src/loader/toy_suite_report_save.inc"
        toy_report_short(at,end,"CD O ST V ID RT N",
            (uint32_t[]){o->phase|o->why<<4|o->family<<8|toy_cdda_cap(o->rearms,15u)<<12|(o->why_detail&0xffffu)<<16,
                o->seen_version,o->seen_hash|o->channel[0]<<16|o->channel[1]<<24,o->back,
                o->frames|(1u|(o->spare?2u:0u))<<24},5u);
# 347 "src/loader/toy_suite_report_save.inc"
        toy_report_short(at,end,"CD O KEY RST UND CLK DRP TK",
            (uint32_t[]){o->keys,o->restarts,o->underruns,o->clock_faults,
                toy_cdda_cap(o->drops,0xffffu)|toy_cdda_cap(o->rekeys,0xffffu)<<16,
                toy_cdda_cap(o->takes,0xffffu)|toy_cdda_cap(o->fixes,0xffffu)<<16},6u);


        toy_report_short(at,end,"CD O HB KB SKIP",
            (uint32_t[]){o->heartbeats,o->bytes>>10,
                toy_cdda_cap(o->skipped_bl,255u)<<24|toy_cdda_cap(o->skipped_dma,255u)<<16|
                    toy_cdda_cap(o->timeouts,255u)<<8|toy_cdda_cap(o->faults,255u)},3u);
# 379 "src/loader/toy_suite_report_save.inc"
        toy_report_short(at,end,"CD O MX LOST",
            (uint32_t[]){o->mixer[0]|o->mixer[1]<<16,
                toy_cdda_cap(o->lends,255u)|toy_cdda_cap(o->lend.half[1],255u)<<8|
                    toy_cdda_cap(o->lost_guard,255u)<<16|toy_cdda_cap(o->skipped_stack,255u)<<24},2u);
# 405 "src/loader/toy_suite_report_save.inc"
    }
# 420 "src/loader/toy_suite_report_save.inc"
    {
        const struct kui_toy_cdda_mail *m=&kui_toy_cdda_mail;
        toy_report_short(at,end,"CD C BLK RB RR PIO WAIT YLD",
            (uint32_t[]){m->blocks,m->rebuilt,m->rereads,m->seek_blocks,m->seek_waits,m->yields},6u);
        toy_report_short(at,end,"CD C HD HO HX REF DCL ERR",
            (uint32_t[]){m->data_halts,m->other_halts,m->external_halts,
                toy_cdda_cap(m->refused,0xffffu)|(m->why&0xffffu)<<16,m->declined,
                (m->first_error&0xffffu)|(m->first_detail&0xffffu)<<16},6u);
        toy_report_short(at,end,"CD C VIS TICK HB LONG RND SEEK",
            (uint32_t[]){m->visits,m->visit_ticks,m->heartbeats,m->longest,m->round_longest,m->seek_ticks},6u);
    }
# 443 "src/loader/toy_suite_report_save.inc"
    toy_report_short(at,end,"CD T ON OFF ST LS COR CNT",
        (uint32_t[]){w->timers.begun&0xffffu,w->timers.begun>>16,w->timers.state,
            w->timers.lost[0],w->timers.lost[1],w->timers.lost[2]},6u);
    toy_report_short(at,end,"CD TF A B",(uint32_t[]){w->timers.first[0],w->timers.first[1]},2u);






    {
        const uint32_t *late=(const void *)(uintptr_t)(((config.lease.payload&0x1fffffffUL)|
            0x80000000UL)+0x11880UL +0u);
        if(late[KUI_NATIVE_SDK_SCI_LATE_MAGIC_WORD]==0x4c525431UL)
            toy_report_short(at,end,"CD RL ST",(uint32_t[]){late[KUI_NATIVE_SDK_SCI_LATE_STATE]},1u);
    }
# 475 "src/loader/toy_suite_report_save.inc"
    toy_report_short(at,end,0?"CD EC OW ER WT BAD ST SRC":"CD E OW ER WT BAD ST SRC",
        (uint32_t[]){w->other_windows,w->drops[KUI_TOY_WIRE_DROP_ERROR]+ra->stats.abandoned,
            w->drops[KUI_TOY_WIRE_DROP_WAITING],w->check_bad,w->shut,ra->suite_source},6u);
# 489 "src/loader/toy_suite_report_save.inc"
    const struct kui_toy_movie_present_trace *intro=&ra->present[1],*bumper=&ra->present[0];





    const 
# 495 "src/loader/toy_suite_report_save.inc" 3 4
         _Bool 
# 495 "src/loader/toy_suite_report_save.inc"
              movies=ra->demand.owner_verified!=0u;
    if(movies) {

    toy_report_short(at,end,"I SUBMIT CADENCE MAX AT",
        (uint32_t[]){intro->submitted,intro->on_time,intro->max_gap,intro->max_gap_frame},4u);
    toy_report_short(at,end,"I FIRST LAST SKIP EXIT SF",
        (uint32_t[]){intro->first_gap,intro->last_frame,ra->movie_exit[1].skipped_frames,
            ra->movie_exit[1].status,w->skip_first},5u);
    toy_report_short(at,end,"B SUBMIT CADENCE MAX AT",
        (uint32_t[]){bumper->submitted,bumper->on_time,bumper->max_gap,bumper->max_gap_frame},4u);


    for(unsigned n=0;n<(1?1u:2u);n++) {
        const struct kui_toy_wire_player *p=&w->player[1u-n];
        toy_report_short(at,end,n?"BP ON OT OC OI SN ST":"IP ON OT OC OI SN ST",
            (uint32_t[]){p->out,p->out_ticks,p->out_cycle,p->out_interrupt,p->skip,p->skip_ticks},6u);
    }

    }
# 589 "src/loader/toy_suite_report_save.inc"
    if(movies)

    toy_report_short(at,end,"BP ON OT OC OI SN ST",
        (uint32_t[]){w->player[0].out,w->player[0].out_ticks,w->player[0].out_cycle,
            w->player[0].out_interrupt,w->player[0].skip,w->player[0].skip_ticks},6u);

    (void)sd;
}
# 959 "src/loader/toy_suite_report_save.inc"
static void toy_report_format(char *text,const struct kui_native_ra_public *ra,
    const struct kui_sci_stream_stats *sd,unsigned test) {

    memset(text,' ',1024);
    char *at=text;
    toy_report_string(&at,"K-UI TOY COMMANDER REPORT\nTEST ");
# 983 "src/loader/toy_suite_report_save.inc"
    test=105u;
# 1008 "src/loader/toy_suite_report_save.inc"
    if(test>=100u) {
        *at++='1';
        test-=100u;
        *at++=(char)('0'+test/10u);
    } else if(test>=10u)*at++=(char)('0'+test/10u);
    *at++=(char)('0'+test%10u);

    toy_report_string(&at,"\nBUILD " "78b9fec622e6" "\nHEX / 781250 HZ\n");




    toy_report_wire(&at,text+1024 -12u,ra,sd);
# 1288 "src/loader/toy_suite_report_save.inc"
    memcpy(text+1024 -12u,"\nEND REPORT\n",12u);
}
# 1298 "src/loader/toy_suite_report_save.inc"
enum { TOY_PAGE_LINES=12u, TOY_PAGE_PLACES=50u };
static 
# 1299 "src/loader/toy_suite_report_save.inc" 3 4
      _Bool 
# 1299 "src/loader/toy_suite_report_save.inc"
           toy_report_screen_line(const char **text,const char *end,char row[TOY_PAGE_PLACES+1u]) {
    const char *at=*text;
    if(at>=end || *at==' ')return 
# 1301 "src/loader/toy_suite_report_save.inc" 3 4
                                 0
# 1301 "src/loader/toy_suite_report_save.inc"
                                      ;
    unsigned n=0u,space=0u;
    while(at+n<end && at[n]!='\n' && n<TOY_PAGE_PLACES) {
        if(at[n]==' ')space=n;
        row[n]=at[n];
        n++;
    }
    if(at+n<end && at[n]!='\n' && space)n=space;
    row[n]=0;
    at+=n;
    if(at<end && (*at=='\n' || *at==' '))at++;
    *text=at;
    return 
# 1313 "src/loader/toy_suite_report_save.inc" 3 4
          1
# 1313 "src/loader/toy_suite_report_save.inc"
              ;
}







static void toy_report_pages(const char *text,const struct retail_display_state *display,unsigned frames) {
    
# 1323 "src/loader/toy_suite_report_save.inc" 3 4
   _Bool 
# 1323 "src/loader/toy_suite_report_save.inc"
        start_released=
# 1323 "src/loader/toy_suite_report_save.inc" 3 4
                       0
# 1323 "src/loader/toy_suite_report_save.inc"
                            ,reboot_refused=
# 1323 "src/loader/toy_suite_report_save.inc" 3 4
                                            0
# 1323 "src/loader/toy_suite_report_save.inc"
                                                 ;
    const char *const end=text+1024 -12u;
    for(;;) {
        const char *at=text;
        while(at<end && *at!=' ') {
            char row[TOY_PAGE_PLACES+1u];
            retail_display_line("REPORT NOT SAVED / FILM EVERY PAGE");
            for(unsigned line=0u;line<TOY_PAGE_LINES && toy_report_screen_line(&at,end,row);line++)
                retail_display_line(row);
            retail_display_line(reboot_refused?"RESTART BUSY / TRY AGAIN OR POWER OFF":"START / REBOOT TO K-UI CD");
            toy_report_pause(frames,&start_released,&reboot_refused);
            retail_display_restore(display);
        }
    }
}


static 
# 1340 "src/loader/toy_suite_report_save.inc" 3 4
      _Bool 
# 1340 "src/loader/toy_suite_report_save.inc"
           toy_suite_save_report(const struct kui_native_ra_public *ra,
    const kui_retail_async_region_type *r) {
# 1350 "src/loader/toy_suite_report_save.inc"
    if(!state.armed || state.pending ||



       state.submitted!=state.completed || !reader_only() ||
       (current_sr()&0xf0u)!=0xf0u || !lease_valid() || !stack_valid())return 
# 1355 "src/loader/toy_suite_report_save.inc" 3 4
                                                                             0
# 1355 "src/loader/toy_suite_report_save.inc"
                                                                                  ;
    _Static_assert(sizeof(issued_chain_storage.bytes)>=3u*512,"terminal report workspace");




    toy_report_format((char *)issued_chain_storage.bytes,ra,&r->shared.stream.stats,config.toy_report.test);

    int (*lease)(kui_vmu_sd_transaction,void *)=(void *)(uintptr_t)config.sd_lease;
    return lease(kui_vmu_native_persistent_sd_transaction,&config.toy_report)==KUI_VMU_SD_LEASE_OK;
}
# 1612 "src/loader/vmu_native_passive.c" 2
# 1636 "src/loader/vmu_native_passive.c"
uint32_t kui_toy_exit_witness[2];



static const uint32_t *toy_exit_saved(void) {
    uint32_t sp=kui_toy_exit_witness[1],physical=sp&0x1fffffffUL;
    if(state.error!=0x100UL || (sp&3u) || physical<0x0c007f00UL ||
       physical>0x0c007fe0UL -40u) return 
# 1643 "src/loader/vmu_native_passive.c" 3 4
                                                ((void *)0)
# 1643 "src/loader/vmu_native_passive.c"
                                                    ;
    return (const uint32_t *)(uintptr_t)(physical|0xa0000000UL);
}

static void toy_exit_byte_rows(const uint8_t *bytes) {
    for(unsigned i=0u;i<128u;i+=20u) {
        char line[48],*out=line;
        for(unsigned k=i;k<i+20u && k<128u;k++) {
            *out++="0123456789ABCDEF"[bytes[k]>>4];
            *out++="0123456789ABCDEF"[bytes[k]&15u];
            if((k&3u)==3u) *out++=' ';
        }
        out[-1]=0;
        retail_display_line(line);
    }
}
# 1763 "src/loader/vmu_native_passive.c"
static 
# 1763 "src/loader/vmu_native_passive.c" 3 4
      _Bool 
# 1763 "src/loader/vmu_native_passive.c"
           toy_exit_stack_rows(unsigned page) {
    uint32_t sp=kui_toy_exit_witness[1];
    if(state.error!=0x100UL || !sp) return 
# 1765 "src/loader/vmu_native_passive.c" 3 4
                                                  0
# 1765 "src/loader/vmu_native_passive.c"
                                                       ;



    const uint32_t *saved=toy_exit_saved();
    if(saved) {






        uint32_t from=saved[5]+0x410UL,physical=from&0x1fffffffUL;
        
# 1778 "src/loader/vmu_native_passive.c" 3 4
       _Bool 
# 1778 "src/loader/vmu_native_passive.c"
            frame=!(from&3u) && physical>=0x0c000000UL &&
            physical<=0x0d000000UL -128u;
        if(page && frame) {
            from=*(const uint32_t *)(uintptr_t)((physical|0x80000000UL)+0x1cu)-32u;
            physical=from&0x1fffffffUL;
        }
        retail_display_values("GAME PR R14 R13 R12 R11",saved+2,5u);
        retail_display_values("R10 R9 R8 SP FROM",(uint32_t[5]){
            saved[7],saved[8],saved[9],sp,from},5u);
        if(!frame) retail_display_line("R12 NOT IN RAM");
        else if((from&3u) || physical<0x0c000000UL || physical>0x0d000000UL -128u)
            retail_display_values("LINE NOT IN RAM",(uint32_t[1]){from+32u},1u);
        else toy_exit_byte_rows((const uint8_t *)(uintptr_t)(physical|0x80000000UL));
        return 
# 1791 "src/loader/vmu_native_passive.c" 3 4
              1
# 1791 "src/loader/vmu_native_passive.c"
                  ;
    }
    retail_display_values("EXIT PR SP BYTES FROM",(uint32_t[3]){
        kui_toy_exit_witness[0],sp,page*128u},3u);
    if((sp&3u) || sp<0x8c000000UL || sp>0x8d000000UL -256u) {
        retail_display_line("EXIT SP OUT OF RAM");
        return 
# 1797 "src/loader/vmu_native_passive.c" 3 4
              1
# 1797 "src/loader/vmu_native_passive.c"
                  ;
    }
    const uint32_t *words=(const uint32_t *)(uintptr_t)(sp+page*128u);
    for(unsigned i=0u;i<32u;i+=5u) {
        char line[48],*out=line;
        for(unsigned k=i;k<i+5u && k<32u;k++) {
            uint32_t value=words[k];
            for(unsigned d=0u;d<8u;d++) *out++="0123456789ABCDEF"[(value>>(28u-4u*d))&15u];
            *out++=' ';
        }
        out[-1]=0;
        retail_display_line(line);
    }
    return 
# 1810 "src/loader/vmu_native_passive.c" 3 4
          1
# 1810 "src/loader/vmu_native_passive.c"
              ;
}

static void report(void) {



    kui_toy_cdda_output_terminal();





    if(kui_vmu_native_trace_enabled()) {
        const struct kui_vmu_native_trace_failure failure={
            state.runtime_result,state.fault_at,state.fault_value,state.fault_expect,
            state.source,state.bytes,issued_physical(),sizeof(issued_chain_storage.bytes),
            state.descriptors,state.nops,chain_frames};
        kui_vmu_native_trace_failure(&failure);
        kui_vmu_native_trace_report(state.error,state.runtime_result,state.fault_at,state.fault_value);
    }
# 1841 "src/loader/vmu_native_passive.c"
    struct retail_display_state display;memcpy(display.regs,config.display,sizeof(display.regs));
    retail_display_restore(&display);

    const kui_retail_async_region_type *movie_region=state.error==0x4fu?reader_capture_region():
# 1844 "src/loader/vmu_native_passive.c" 3 4
                                                                                               ((void *)0)
# 1844 "src/loader/vmu_native_passive.c"
                                                                                                   ;
    const struct kui_native_ra_exports *movie_aux=movie_region?reader_readahead_exports(movie_region):
# 1845 "src/loader/vmu_native_passive.c" 3 4
                                                                                                     ((void *)0)
# 1845 "src/loader/vmu_native_passive.c"
                                                                                                         ;
    if(movie_aux) {
        const struct kui_native_ra_public *ra=movie_aux->context;




        unsigned frames=(display.regs[8]>>16)>=600u?250u:300u;

        
# 1854 "src/loader/vmu_native_passive.c" 3 4
       _Bool 
# 1854 "src/loader/vmu_native_passive.c"
            saved=toy_suite_save_report(ra,movie_region);
        
# 1855 "src/loader/vmu_native_passive.c" 3 4
       _Bool 
# 1855 "src/loader/vmu_native_passive.c"
            start_released=
# 1855 "src/loader/vmu_native_passive.c" 3 4
                           0
# 1855 "src/loader/vmu_native_passive.c"
                                ,reboot_refused=
# 1855 "src/loader/vmu_native_passive.c" 3 4
                                                0
# 1855 "src/loader/vmu_native_passive.c"
                                                     ;

        if(!saved) {


            toy_report_format((char *)issued_chain_storage.bytes,ra,&movie_region->shared.stream.stats,66);
            toy_report_pages((const char *)issued_chain_storage.bytes,&display,frames);
        }


        for(unsigned page=0u;;page^=1u) {
            if(page)toy_storage_page(ra,movie_region);
            else toy_playback_page(ra);

            retail_display_line(saved?"REPORT SAVED TO SD":"SAVE FAILED / FILM BOTH PAGES");

            if(!page)

            retail_display_line(reboot_refused?"RESTART BUSY / TRY START AGAIN":"START / REBOOT TO K-UI CD");
            toy_report_pause(frames,&start_released,&reboot_refused);




            retail_display_restore(&display);
        }
# 1898 "src/loader/vmu_native_passive.c"
        for(;;) __asm__ volatile("nop");
    }



    for(unsigned exit_page=0u;;exit_page^=1u) {


    retail_display_values("FAULT CODE AT VALUE EXPECT RESULT",(uint32_t[5]){
        state.error,state.fault_at,state.fault_value,state.fault_expect,state.runtime_result},5u);

    retail_display_hex("HEAP RESTARTS",kui_native_heap_restart_block.count);
# 1960 "src/loader/vmu_native_passive.c"
    if(!toy_exit_saved())

    retail_display_values("FRAME PR SR COPY PR SR",(uint32_t[5]){
        state.frame_address,state.frame_pr,state.frame_sr,completion_frame.pr,completion_frame.sr},5u);

    if(!toy_exit_stack_rows(exit_page)) break;
    retail_display_line(exit_page?"PAGE 2 OF 2 / PHOTO BOTH / POWER OFF":"PAGE 1 OF 2 / PHOTO BOTH / POWER OFF");
    retail_display_pause(360u);
    retail_display_restore(&display);
    }

    retail_display_line("PHOTO / POWER OFF");
# 2002 "src/loader/vmu_native_passive.c"
    retail_display_line("IMAGE/JOURNAL ONLY");






    for(;;) __asm__ volatile("nop");



}
static void fail(uint32_t code) __attribute__((noreturn));
# 2023 "src/loader/vmu_native_passive.c"
void kui_vmu_native_runtime_fault(uint32_t kind,uint32_t value,uint32_t context1,uint32_t context2) {
    if(kui_vmu_native_trace_enabled()) kui_vmu_native_trace_report(kind,value,context1,context2);




    struct retail_display_state display;memcpy(display.regs,config.display,sizeof(display.regs));
    retail_display_restore(&display);
    retail_display_line("VMU FAILURE");
    
# 2032 "src/loader/vmu_native_passive.c" 3 4
   _Bool 
# 2032 "src/loader/vmu_native_passive.c"
        exception=(kind&0xffff0000UL)==0x00010000UL;
    
# 2033 "src/loader/vmu_native_passive.c" 3 4
   _Bool 
# 2033 "src/loader/vmu_native_passive.c"
        coherence=(kind&0xffff0000UL)==0x00020000UL;
    retail_display_line(exception?"EXCEPTION":
        coherence?"CACHE REFUSED":
        kind==1u?"ALLOCATION FAILED":"UNKNOWN");
    retail_display_hex("PHASE",18u);retail_display_hex("DETAIL",kind);
    retail_display_values(exception?"EXPEVT SPC SSR TEA":coherence?"CHECK AT VALUE EXPECT":
        "KIND VALUE CTX1 CTX2",(uint32_t[4]){
        (exception || coherence)?(kind&0xffffUL):kind,value,context1,context2},4u);
    retail_display_values("LEASE N HEAP N",(uint32_t[4]){
        config.lease.payload,config.lease.lease_bytes,config.lease.begin,config.lease.heap_bytes},4u);
    retail_display_line(exception?"NO SAVE":
        coherence?"NO TRANSFER":
        "REQUEST / SP");
    retail_display_line("PHOTO / POWER OFF");
    for(;;) __asm__ volatile("nop");

}
# 2078 "src/loader/vmu_native_passive.c"
static void fail(uint32_t code) {state.error=code;

    state.proof=0u;

    report();}






void kui_vmu_native_passive_report(void) {if(!state.error) state.error=0x100UL;

    state.proof=0u;



    report();}
int kui_vmu_native_passive_arm(const struct kui_vmu_native_passive_config *c,void *unused) {
    (void)unused;




    if(!c || c->version!=1u || c->bytes!=sizeof(*c) || state.armed || state.pending ||
       c->driver.version!=1u || c->driver.bytes!=sizeof(c->driver) ||
       !kui_vmu_native_family_valid(c->driver.family) || c->driver.requirements!=7u ||
       (c->layout.version!=1u &&
        c->layout.version!=2u



       ) || c->layout.bytes!=sizeof(c->layout) ||
       c->layout.tx_base!=c->tx_base || c->layout.rx_layout>KUI_VMU_NATIVE_RX_EXPLICIT48 ||
       c->lease.lease_bytes!=0x47000UL ||
       !ram(c->lease.payload,c->lease.lease_bytes,32u) ||
       ((uint32_t)(uintptr_t)&kui_vmu_native_worker_exports)!=(physical(c->lease.payload)|0xa0000000UL) ||
       ((uint32_t)(uintptr_t)stack_bottom)!=((uint32_t)(uintptr_t)&kui_vmu_native_worker_exports)+0x11000UL -0x7c0u || ((uint32_t)(uintptr_t)stack_top)!=((uint32_t)(uintptr_t)&kui_vmu_native_worker_exports)+0x11000UL ||
       !stack_valid() || c->runtime.version!=1u || c->runtime.bytes!=sizeof(c->runtime) ||
       !ram(c->runtime.lease_address,c->runtime.lease_bytes,32u) ||
       physical(c->runtime.lease_address)!=physical(c->lease.payload) || c->runtime.lease_bytes!=c->lease.lease_bytes ||
       c->runtime.lease_header_bytes!=32u || c->runtime.required_lease_bytes<0x11000UL ||
       c->runtime.required_lease_bytes>c->runtime.lease_bytes ||
       c->runtime.rx_layout>KUI_VMU_NATIVE_RX_EXPLICIT48 ||
       !ram(c->tx_base,2u*0x3000u,32u) || (c->tx_base&0xe0000000UL)!=0xa0000000UL ||
       kui_vmu_native_passive_resume!=c->driver.resume || kui_vmu_native_passive_consumer!=c->driver.consumer)
        return -1;





    memcpy(&config,c,sizeof(config));


    kui_vmu_native_passive_submit_pd109=kui_vmu_native_pd109(c->driver.family)?1u:0u;



    memset(&live_plan,0,sizeof(live_plan));
    memset(&controller_pair,0,sizeof(controller_pair));



    memset(&lifetime_plan,0,sizeof(lifetime_plan));
    hook_witness_ready=0u;hook_witness_count=0u;
    if(config.diagnostics>KUI_VMU_NATIVE_DIAGNOSTICS_READER_ONLY) {memset(&config,0,sizeof(config));return -2;}

    if(config.diagnostics!=KUI_VMU_NATIVE_DIAGNOSTICS_READER_ONLY) {
        memset(&config,0,sizeof(config));return -2;
    }
# 2159 "src/loader/vmu_native_passive.c"
    if(config.diagnostics==KUI_VMU_NATIVE_DIAGNOSTICS_READER_ONLY && !reader_only()) {
        memset(&config,0,sizeof(config));return -2;
    }

    if(!lease_valid()) {memset(&config,0,sizeof(config));return -2;}




    if(kui_vmu_native_readonly_release_resume!=config.lease.owner.release+20u) {
        memset(&config,0,sizeof(config));return -3;
    }




    if((config.driver.submit&3u)!=(kui_vmu_native_pd109(config.driver.family)?2u:0u) ||
       (config.lease.owner.initializer&3u) ||
       (config.lease.owner.release&3u)!=(((config.lease.owner.family)==7u)?2u:0u) ||
# 2190 "src/loader/vmu_native_passive.c"
       (config.sd_lease&1u) || config.sd_lease<0x8c004000UL ||
       config.sd_lease>=0x8c007800UL ||
       (config.low_terminal&1u) || config.low_terminal<0x8c004000UL ||
       config.low_terminal>=0x8c007800UL ||
       (config.low_heap_hook&1u) || config.low_heap_hook<0x8c004000UL ||
       config.low_heap_hook>=0x8c007800UL ||

       !kui_vmu_native_exit_shape_valid(&config.exits) ||
       (config.exits.family==5u &&
        !kui_vmu_native_terminal_dispatch_tagged(&config.exits)) ||
       config.exits.load!=config.driver.load_address || config.exits.image_bytes!=config.driver.image_bytes ||
       config.exits.image_bytes<12u || !ram(config.exits.load,config.exits.image_bytes,4u) ||
       !protect_sdk() ||



       ((void)persistent_lease,toy_cdda_slim_overlay_init())) {




        memset(&config,0,sizeof(config));return -3;
    }
    if(reader_only()) {


        const uint8_t *p=(const uint8_t *)(const void *)&config.durable;
        unsigned any=0u;for(size_t i=0u;i<sizeof(config.durable);i++) any|=p[i];
        if(any) {memset(&config,0,sizeof(config));return -3;}
        memset(&durable_card,0,sizeof(durable_card));
    }
    for(unsigned i=0;i<config.exits.count;i++) {
        uint32_t entry=config.exits.entries[i];
        if(!ram(entry,12u,2u) || physical(entry)<physical(config.exits.load) ||
           physical(entry)-physical(config.exits.load)>config.exits.image_bytes-12u) {
            memset(&config,0,sizeof(config));return -3;
        }
    }

    if(!kui_vmu_native_sdk_coherence_prepare(&config)) {memset(&config,0,sizeof(config));return -3;}

    if(!prepare_installed_hooks()) {memset(&config,0,sizeof(config));return -3;}

    if(!split_controller_geometry()) {memset(&config,0,sizeof(config));return -3;}
# 2249 "src/loader/vmu_native_passive.c"
    state.armed=1u;





    kui_vmu_native_trace_init(&config);

    return 0;
}




# 1 "src/loader/native_heap_restart_worker.inc" 1
# 13 "src/loader/native_heap_restart_worker.inc"
# 1 "include/kui/native_top_stack.h" 1





# 1 "include/kui/vmu_native_startup_stack.h" 1



# 1 "include/kui/retail_loader_layout.h" 1
# 5 "include/kui/vmu_native_startup_stack.h" 2
# 7 "include/kui/native_top_stack.h" 2
# 16 "include/kui/native_top_stack.h"
static inline 
# 16 "include/kui/native_top_stack.h" 3 4
             _Bool 
# 16 "include/kui/native_top_stack.h"
                  kui_native_stack_in(uint32_t sp,uint32_t low,uint32_t high) {
    uint32_t p=sp&0x1fffffffUL;
    return !(sp&3u) && p>=low && p<=high;
}


static inline 
# 22 "include/kui/native_top_stack.h" 3 4
             _Bool 
# 22 "include/kui/native_top_stack.h"
                  kui_native_owner_stack_ok(uint32_t sp,uint32_t begin,uint32_t bytes) {
    if(kui_native_stack_in(sp,((0x8c008000 & 0x1fffffff) + 0x100),(0x8c00f400 & 0x1fffffff)))
        return 
# 24 "include/kui/native_top_stack.h" 3 4
              1
# 24 "include/kui/native_top_stack.h"
                  ;
    uint32_t b=begin&0x1fffffffUL;
    return kui_native_stack_in(sp,((0x8cff0000 & 0x1fffffff) + 0x100),(0x8d000000 & 0x1fffffff)) &&
        b<=(0x8cff0000 & 0x1fffffffu) && bytes<=(0x8cff0000 & 0x1fffffffu)-b;
}







_Static_assert(0x100UL>=52u+4u &&
    (0x8cff0000 & 0x1fffffffu)<=((0x8cff0000 & 0x1fffffff) + 0x100)-0x100UL,
    "The reserve's margin must hold the hook's frame and include today's top window");
static inline 
# 39 "include/kui/native_top_stack.h" 3 4
             _Bool 
# 39 "include/kui/native_top_stack.h"
                  kui_native_top_stack_reserve_ok(uint32_t sp,uint32_t begin,uint32_t bytes) {
    uint32_t b=begin&0x1fffffffUL,p=sp&0x1fffffffUL;
    return kui_native_stack_in(sp,((0x8cff0000 & 0x1fffffff) + 0x100),(0x8d000000 & 0x1fffffff)) &&
        b<=p-0x100UL && bytes<=p-0x100UL -b;
}



struct kui_native_stack_window {uint32_t low,high;};
static inline struct kui_native_stack_window kui_native_putback_window(uint32_t sp) {
    if(kui_native_stack_in(sp,((0x8cff0000 & 0x1fffffff) + 0x100),(0x8d000000 & 0x1fffffff)))
        return (struct kui_native_stack_window){((0x8cff0000 & 0x1fffffff) + 0x100),(0x8d000000 & 0x1fffffff)};
    return (struct kui_native_stack_window){((0x8c008000 & 0x1fffffff) + 0x100),(0x8c00f400 & 0x1fffffff)};
}
# 14 "src/loader/native_heap_restart_worker.inc" 2
struct kui_native_heap_restart_block kui_native_heap_restart_block;



extern const char kui_native_heap_restart_return[];
# 33 "src/loader/native_heap_restart_worker.inc"
static void __attribute__((noreturn,noinline)) heap_restart_stop(uint32_t at,uint32_t value,
    uint32_t expected,uint32_t code) {
    state.fault_at=at;state.fault_value=value;state.fault_expect=expected;fail(code);
}
static void heap_restart_same(uint32_t at,uint32_t value,uint32_t expected,uint32_t code) {
    if(value!=expected) heap_restart_stop(at,value,expected,code);
}





enum {RS,RH,RH4,RR,RR4,RC,RN,RU,RM};

static const uint8_t heap_restart_one_block[]={4,(uint8_t)((RS)<<4|(RH)),(uint8_t)((RH)<<4|(RS)),(uint8_t)((RH4)<<4|(RN)),(uint8_t)((RC)<<4|(RS))};
static const uint8_t heap_restart_placeholder[]={5,(uint8_t)((RH4)<<4|(RU)),(uint8_t)((RR4)<<4|(RM)),(uint8_t)((RS)<<4|(RH)),(uint8_t)((RH)<<4|(RS)),(uint8_t)((RC)<<4|(RS))};
static const uint8_t heap_restart_leased[]={3,(uint8_t)((RS)<<4|(RS)),(uint8_t)((RC)<<4|(RS)),(uint8_t)((RH4)<<4|(RU))};
static const uint8_t heap_restart_installed[]={6,(uint8_t)((RS)<<4|(RR)),(uint8_t)((RR)<<4|(RS)),(uint8_t)((RR4)<<4|(RM)),(uint8_t)((RC)<<4|(RS)),(uint8_t)((RH)<<4|(RS)),(uint8_t)((RH4)<<4|(RU))};
static const uint8_t heap_restart_initialized[]={3,(uint8_t)((RH4)<<4|(RN)),(uint8_t)((RS)<<4|(RS)),(uint8_t)((RC)<<4|(RS))};

static void __attribute__((noinline)) heap_restart_words(const uint8_t *p,uint32_t code) {
    const struct kui_vmu_native_heap_lease *l=&config.lease;
    const uint32_t h=l->header,r=h+32u*l->units;
    const uint32_t v[]={l->owner.sentinel,h,h+4u,r,r+4u,l->owner.cursor_cell,
        l->heap_bytes/32u,l->units,l->remaining};
    for(unsigned n=*p++;n;n--,p++) {
        uint32_t value=0xffffffffUL
# 59 "src/loader/native_heap_restart_worker.inc"
                                ,at=v[*p>>4];
        if(!read_heap_proved(
# 60 "src/loader/native_heap_restart_worker.inc" 3 4
                            ((void *)0)
# 60 "src/loader/native_heap_restart_worker.inc"
                                ,at,&value)) value=0xffffffffUL
# 60 "src/loader/native_heap_restart_worker.inc"
                                                             ;
        heap_restart_same(at,value,v[*p&15u],code);
    }
}
uint32_t kui_native_heap_restart_step(uint32_t step,uint32_t a,uint32_t b,uint32_t c) {
    struct kui_native_heap_restart_block *k=&kui_native_heap_restart_block;
    const struct kui_vmu_native_heap_lease *l=&config.lease;
    const uint32_t placeholder=l->header+32u*l->units+32u;
    if(step==2u) {



        const uint32_t pr=(((const uint32_t *)(uintptr_t)(c))[4]),sp=c+48u;
# 82 "src/loader/native_heap_restart_worker.inc"
        const uint32_t got=(pr&1u)|physical(pr);
        heap_restart_same(c+16u,got==physical(k->pr2)?physical(k->pr):got,physical(k->pr),0x31u);



        heap_restart_same(4u,a,l->begin,0x31u);
        heap_restart_same(5u,b,l->heap_bytes,0x31u);
        if(!kui_native_owner_stack_ok(sp,a,b)) heap_restart_stop(15u,sp,((0x8cff0000 & 0x1fffffff) + 0x100),0x31u);
        heap_restart_same(0x10u,state.armed|state.error<<1,1u,0x31u);
        heap_restart_same(0x11u,installed_hooks_valid(),1u,0x31u);
        heap_restart_same(0x12u,lease_valid(),1u,0x31u);
        heap_restart_same(0x13u,stack_valid(),1u,0x31u);






        k->armed=l->payload;return 0u;
    }
    if(step==4u) {

        heap_restart_same((uint32_t)(uintptr_t)&k->armed,k->armed,0u,0x33u);
        heap_restart_words(heap_restart_one_block,0x33u);
        return l->heap_bytes-l->lease_bytes-64u;
    }
    if(step==5u) {

        heap_restart_same(0u,a,placeholder,0x34u);
        heap_restart_words(heap_restart_placeholder,0x34u);
        return l->lease_bytes;
    }
    if(step==6u) {

        heap_restart_same(0u,a,l->payload,0x35u);
        heap_restart_words(heap_restart_leased,0x35u);
        return placeholder;
    }

    heap_restart_same(0x12u,lease_valid(),1u,0x36u);
    heap_restart_words(heap_restart_installed,0x36u);
    k->count++;return 0u;
}


static 
# 127 "src/loader/native_heap_restart_worker.inc" 3 4
      _Bool 
# 127 "src/loader/native_heap_restart_worker.inc"
           __attribute__((noinline)) heap_restart_release(const struct kui_vmu_native_passive_frame *f) {
    struct kui_native_heap_restart_block *k=&kui_native_heap_restart_block;
    if(!k->armed) return 
# 129 "src/loader/native_heap_restart_worker.inc" 3 4
                        0
# 129 "src/loader/native_heap_restart_worker.inc"
                             ;
    const uint32_t payload=config.lease.payload;
    heap_restart_same(0x10u,k->armed,payload,0x32u);
    heap_restart_same(4u,f->r4,payload,0x32u);





    heap_restart_same(0x14u,physical(f->pr),
        physical(((uint32_t)(uintptr_t)kui_native_heap_restart_return)),0x32u);

    heap_restart_same(0x11u,installed_hooks_valid(),1u,0x32u);
    heap_restart_same(0x13u,stack_valid(),1u,0x32u);
    for(unsigned i=0;i<7u;i++) {
        uint32_t value=0xffffffffUL
# 144 "src/loader/native_heap_restart_worker.inc"
                                ;const uint32_t at=lifetime_plan.identity[i].address;
        if(!read_heap_proved(
# 145 "src/loader/native_heap_restart_worker.inc" 3 4
                            ((void *)0)
# 145 "src/loader/native_heap_restart_worker.inc"
                                ,at,&value)) value=0xffffffffUL
# 145 "src/loader/native_heap_restart_worker.inc"
                                                             ;
        heap_restart_same(at,value,lifetime_plan.identity[i].value,0x32u);
    }
    heap_restart_words(heap_restart_initialized,0x32u);
    k->armed=0u;return 
# 149 "src/loader/native_heap_restart_worker.inc" 3 4
                      1
# 149 "src/loader/native_heap_restart_worker.inc"
                          ;
}
# 1 "src/loader/native_heap_restart_free.inc" 1
# 16 "src/loader/native_heap_restart_free.inc"
static inline __attribute__((always_inline)) 
# 16 "src/loader/native_heap_restart_free.inc" 3 4
                                            _Bool 
# 16 "src/loader/native_heap_restart_free.inc"
                                                 heap_restart_free_body(
    const struct kui_vmu_native_lifetime_plan *p,kui_vmu_native_heap_read read,
    void *context,uint32_t initializations,uint32_t payload,
# 18 "src/loader/native_heap_restart_free.inc" 3 4
                                                           _Bool 
# 18 "src/loader/native_heap_restart_free.inc"
                                                                walk) {
    if(!kui_vmu_native_lifetime_identity_prepared_inline(p,read,context,initializations)) return 
# 19 "src/loader/native_heap_restart_free.inc" 3 4
                                                                                                0
# 19 "src/loader/native_heap_restart_free.inc"
                                                                                                     ;
    const uint32_t alias=p->alias,begin=p->begin,end=p->end;
    const uint32_t guard=p->lease_begin,guard_end=p->lease_end,sentinel=p->sentinel;
    uint32_t release_begin=0u,release_end=0u;
    if(payload) {
        uint32_t at=payload&0x1fffffffUL,units;
        if((payload&0xe0000000UL)!=alias || (at&31u) ||
           at<begin+32u || (at)>0x0d000000UL || at>end) return 
# 26 "src/loader/native_heap_restart_free.inc" 3 4
                                                                                  0
# 26 "src/loader/native_heap_restart_free.inc"
                                                                                       ;
        release_begin=at-32u;
        if((at>=guard && at<guard_end) ||
           !read(context,(release_begin|alias)+4u,&units) || !units ||
           units>(end-release_begin)/32u) return 
# 30 "src/loader/native_heap_restart_free.inc" 3 4
                                                0
# 30 "src/loader/native_heap_restart_free.inc"
                                                     ;
        release_end=release_begin+units*32u;
        if(release_begin<guard_end && guard<release_end) return 
# 32 "src/loader/native_heap_restart_free.inc" 3 4
                                                               0
# 32 "src/loader/native_heap_restart_free.inc"
                                                                    ;
        for(unsigned i=0;i<p->count;i++)
            if(release_begin<p->ranges[i].end && p->ranges[i].begin<release_end) return 
# 34 "src/loader/native_heap_restart_free.inc" 3 4
                                                                                       0
# 34 "src/loader/native_heap_restart_free.inc"
                                                                                            ;
    }
    if(!walk) return 
# 36 "src/loader/native_heap_restart_free.inc" 3 4
                    1
# 36 "src/loader/native_heap_restart_free.inc"
                        ;
    uint32_t node,cursor,previous_end=0u;
    if(!read(context,sentinel,&node) || !read(context,p->cursor,&cursor)) return 
# 38 "src/loader/native_heap_restart_free.inc" 3 4
                                                                                0
# 38 "src/loader/native_heap_restart_free.inc"
                                                                                     ;
    
# 39 "src/loader/native_heap_restart_free.inc" 3 4
   _Bool 
# 39 "src/loader/native_heap_restart_free.inc"
        cursor_seen=cursor==sentinel;
    for(unsigned i=0;i<1024u;i++) {
        if(node==sentinel) return cursor_seen;
        uint32_t at=node&0x1fffffffUL,area=node&0xe0000000UL,units,next;
        if((payload?(area!=alias):(area!=0u && area!=0x80000000UL &&
           area!=0xa0000000UL)) || (node&31u) || at<begin ||
           (at)>=0x0d000000UL || at>=end ||
           (previous_end && at<previous_end) || !read(context,node+4u,&units) ||
           !units || units>(end-at)/32u) return 
# 47 "src/loader/native_heap_restart_free.inc" 3 4
                                               0
# 47 "src/loader/native_heap_restart_free.inc"
                                                    ;
        uint32_t node_end=at+units*32u;
        if((at<guard_end && guard<node_end) ||
           (payload && at<release_end && release_begin<node_end) ||
           !read(context,node,&next)) return 
# 51 "src/loader/native_heap_restart_free.inc" 3 4
                                            0
# 51 "src/loader/native_heap_restart_free.inc"
                                                 ;
        if(node==cursor) cursor_seen=
# 52 "src/loader/native_heap_restart_free.inc" 3 4
                                    1
# 52 "src/loader/native_heap_restart_free.inc"
                                        ;
        previous_end=node_end;node=next;
    }
    return 
# 55 "src/loader/native_heap_restart_free.inc" 3 4
          0
# 55 "src/loader/native_heap_restart_free.inc"
               ;
}
# 152 "src/loader/native_heap_restart_worker.inc" 2




static inline __attribute__((always_inline)) 
# 156 "src/loader/native_heap_restart_worker.inc" 3 4
                                            _Bool 
# 156 "src/loader/native_heap_restart_worker.inc"
                                                 heap_restart_free_admitted(
    const struct kui_vmu_native_passive_frame *f) {
    const 
# 158 "src/loader/native_heap_restart_worker.inc" 3 4
         _Bool 
# 158 "src/loader/native_heap_restart_worker.inc"
              walk=!kui_native_heap_restart_block.slot;
    return state.armed && f && stack_valid() &&
        config.lease.owner.family!=2u &&
        kui_vmu_native_readonly_release_resume==config.lease.owner.release+20u &&
        (!walk || installed_hooks_valid()) &&
        heap_restart_free_body(&lifetime_plan,read_heap_proved,
# 163 "src/loader/native_heap_restart_worker.inc" 3 4
                                                              ((void *)0)
# 163 "src/loader/native_heap_restart_worker.inc"
                                                                  ,1u,f->r4,walk);
}
# 2264 "src/loader/vmu_native_passive.c" 2


void kui_vmu_native_readonly_release_check(const struct kui_vmu_native_passive_frame *f) {

    kui_vmu_native_trace_point(0x30u,f,state.submitted,state.completed);
    struct kui_vmu_native_profile_span span;
    if((!0 && !0 && !1 && config.diagnostics==KUI_VMU_NATIVE_DIAGNOSTICS_PROFILE)) diagnostic_begin(&span);

    state.fault_at=f?f->r4:0u;state.fault_value=state.fault_at;
    state.fault_expect=config.lease.payload;






    if((!f || !heap_restart_release(f)) && !heap_restart_free_admitted(f)) fail(0x30u);
# 2293 "src/loader/vmu_native_passive.c"
    if((!0 && !0 && !1 && config.diagnostics==KUI_VMU_NATIVE_DIAGNOSTICS_PROFILE)) diagnostic_end(KUI_VMU_NATIVE_PROFILE_FREE,&span);
    kui_vmu_native_trace_point(0x31u,f,state.submitted,state.completed);

}

static unsigned unit_index(uint32_t destination) {
    switch(destination&63u) {case 32:return 0u;case 1:return 1u;case 2:return 2u;
        case 4:return 3u;case 8:return 4u;case 16:return 5u;default:return 6u;}
}
static 
# 2302 "src/loader/vmu_native_passive.c" 3 4
      _Bool 
# 2302 "src/loader/vmu_native_passive.c"
           boundary_read(void *context,uint32_t address,unsigned width,uint32_t *value) {
    
# 2303 "src/loader/vmu_native_passive.c" 3 4
   _Bool 
# 2303 "src/loader/vmu_native_passive.c"
        ok=read_value(context,address,width,value);



    state.fault_at=address;state.fault_value=ok?*value:0xffffffffUL
# 2307 "src/loader/vmu_native_passive.c"
                                                                ;
    state.fault_expect=0xffffffffUL
# 2308 "src/loader/vmu_native_passive.c"
                                ;return ok;
}
static 
# 2310 "src/loader/vmu_native_passive.c" 3 4
      _Bool 
# 2310 "src/loader/vmu_native_passive.c"
           boundary(const struct kui_vmu_native_passive_frame *f,unsigned phase,unsigned bytes,
    struct kui_vmu_native_runtime_snapshot *snapshot) {
    ((void)0);
    struct kui_vmu_native_runtime_boundary b={phase,current_sr(),f->sr,f->pr,state.source,state.source,bytes};
    int r=kui_vmu_native_runtime_check(&config.driver,&config.runtime,&b,boundary_read,
# 2314 "src/loader/vmu_native_passive.c" 3 4
                                                                                      ((void *)0)
# 2314 "src/loader/vmu_native_passive.c"
                                                                                          ,snapshot);
    state.runtime_result=(uint32_t)r;
    return r==KUI_VMU_NATIVE_RUNTIME_VALID && snapshot->tx_base==config.tx_base;
}
static 
# 2318 "src/loader/vmu_native_passive.c" 3 4
      _Bool 
# 2318 "src/loader/vmu_native_passive.c"
           bind_runtime(struct kui_vmu_native_runtime_config *runtime) {
    ((void)0);
    struct kui_vmu_native_layout_diagnostic diagnostic;
    if(kui_vmu_native_layout_bind_checked(&config.layout,&config.driver,read_value,
# 2321 "src/loader/vmu_native_passive.c" 3 4
                                                                                  ((void *)0)
# 2321 "src/loader/vmu_native_passive.c"
                                                                                      ,
       runtime,&diagnostic)) return 
# 2322 "src/loader/vmu_native_passive.c" 3 4
                                   1
# 2322 "src/loader/vmu_native_passive.c"
                                       ;
    state.fault_at=diagnostic.address;state.fault_value=diagnostic.value;
    state.fault_expect=diagnostic.expected;state.runtime_result=0x10000u|diagnostic.code;
    return 
# 2325 "src/loader/vmu_native_passive.c" 3 4
          0
# 2325 "src/loader/vmu_native_passive.c"
               ;
}


static 
# 2329 "src/loader/vmu_native_passive.c" 3 4
      _Bool 
# 2329 "src/loader/vmu_native_passive.c"
           chain(unsigned bank,
# 2329 "src/loader/vmu_native_passive.c" 3 4
                               _Bool 
# 2329 "src/loader/vmu_native_passive.c"
                                    compare) {
    ((void)0);
    unsigned at=0u,count=0u,nops=0u;uint32_t hash=2166136261UL;
    for(unsigned entry=0;entry<256u && at<(0x1000UL/4u);entry++) {
        uint32_t control;
        if(!read_value(
# 2334 "src/loader/vmu_native_passive.c" 3 4
                      ((void *)0)
# 2334 "src/loader/vmu_native_passive.c"
                          ,(state.source+at*4u)|0xa0000000UL,4u,&control)) return 
# 2334 "src/loader/vmu_native_passive.c" 3 4
                                                                                          0
# 2334 "src/loader/vmu_native_passive.c"
                                                                                               ;
        unsigned words=control==0x700UL?1u:3u+(control&255u);
        state.fault_at=state.source+at*4u;state.fault_value=control;
        if(words>(0x1000UL/4u)-at || (control!=0x700UL && (control&~0x800300ffUL))) return 
# 2337 "src/loader/vmu_native_passive.c" 3 4
                                                                                                     0
# 2337 "src/loader/vmu_native_passive.c"
                                                                                                          ;
        for(unsigned i=0;i<words;i++) {
            uint32_t value;



            if(!i) value=control;
            else

            if(!read_value(
# 2346 "src/loader/vmu_native_passive.c" 3 4
                          ((void *)0)
# 2346 "src/loader/vmu_native_passive.c"
                              ,(state.source+(at+i)*4u)|0xa0000000UL,4u,&value)) return 
# 2346 "src/loader/vmu_native_passive.c" 3 4
                                                                                                0
# 2346 "src/loader/vmu_native_passive.c"
                                                                                                     ;
            if(compare) {if(value!=issued_chain_storage.chain_copy[at+i]) return 
# 2347 "src/loader/vmu_native_passive.c" 3 4
                                                         0
# 2347 "src/loader/vmu_native_passive.c"
                                                              ;} else issued_chain_storage.chain_copy[at+i]=value;

            if(!compare)

            hash=(hash^value)*16777619UL;
        }
        if(control==0x700UL) {++nops;at+=words;continue;}

        if(count==32u) return 
# 2355 "src/loader/vmu_native_passive.c" 3 4
                                                         0
# 2355 "src/loader/vmu_native_passive.c"
                                                              ;



        uint32_t rx=issued_chain_storage.chain_copy[at+1u],header=issued_chain_storage.chain_copy[at+2u];
        unsigned destination=(header>>8)&255u,sender=(header>>16)&255u;
        unsigned port=(control>>16)&3u,unit=unit_index(destination);
        uint32_t expected=unit<6u?config.runtime.rx_slots[bank*24u+port*6u+unit]:0u;
        if((header>>24)!=(control&255u) || (destination>>6)!=port || sender!=port*64u ||
           !expected || rx!=physical(expected) || !ram(rx,1024u,32u)) return 
# 2364 "src/loader/vmu_native_passive.c" 3 4
                                                                            0
# 2364 "src/loader/vmu_native_passive.c"
                                                                                 ;
        uint32_t begin=physical(config.lease.payload)-32u,end=physical(config.lease.payload)+config.lease.lease_bytes;
        if(rx<end && begin<rx+1024u) return 
# 2366 "src/loader/vmu_native_passive.c" 3 4
                                           0
# 2366 "src/loader/vmu_native_passive.c"
                                                ;
        for(unsigned i=0;i<count;i++) if(receivers[i]==rx) return 
# 2367 "src/loader/vmu_native_passive.c" 3 4
                                                                 0
# 2367 "src/loader/vmu_native_passive.c"
                                                                      ;
        if(compare) {if(receivers[count]!=rx) return 
# 2368 "src/loader/vmu_native_passive.c" 3 4
                                                    0
# 2368 "src/loader/vmu_native_passive.c"
                                                         ;} else receivers[count]=rx;

        if(!compare) {
            uint8_t *mapped=readonly_rx(rx,1024u);if(!mapped) return 
# 2371 "src/loader/vmu_native_passive.c" 3 4
                                                                    0
# 2371 "src/loader/vmu_native_passive.c"
                                                                         ;
            overlay_frames[count]=(struct kui_vmu_readonly_overlay_frame){
                .header=header,.payload0=words>3u?issued_chain_storage.chain_copy[at+3u]:0u,
                .payload1=words>4u?issued_chain_storage.chain_copy[at+4u]:0u,.rx_physical=rx,
                .rx_capacity=1024u,.rx_bytes=mapped,.write_payload=
# 2375 "src/loader/vmu_native_passive.c" 3 4
                                                                  ((void *)0)
# 2375 "src/loader/vmu_native_passive.c"
                                                                      };

            chain_frames[count]=(struct kui_vmu_volatile_chain_frame){.control=control,.rx=rx,.header=header,
                .payload0=words>3u?issued_chain_storage.chain_copy[at+3u]:0u,
                .payload=(const uint8_t *)(const void *)(issued_chain_storage.chain_copy+at+3u)};
            if(destination==2u && (header&255u)==12u && words==37u) {




                overlay_frames[count].write_payload=(const uint8_t *)(const void *)(issued_chain_storage.chain_copy+at+5u);
            }

        }

        ++count;at+=words;
        if(control&0x80000000UL) {
            if(compare) return at*4u==state.bytes && count==state.descriptors && nops==state.nops



                ;
            state.bytes=at*4u;state.descriptors=count;state.nops=nops;state.hash=hash;
            state.first_rx=receivers[0];return 
# 2398 "src/loader/vmu_native_passive.c" 3 4
                                              1
# 2398 "src/loader/vmu_native_passive.c"
                                                  ;
        }
    }
    return 
# 2401 "src/loader/vmu_native_passive.c" 3 4
          0
# 2401 "src/loader/vmu_native_passive.c"
               ;
}

static 
# 2404 "src/loader/vmu_native_passive.c" 3 4
      _Bool 
# 2404 "src/loader/vmu_native_passive.c"
           live_boundary(const struct kui_vmu_native_passive_frame *f,unsigned phase,
    uint32_t dma,unsigned bytes,struct kui_vmu_native_runtime_snapshot *snapshot) {
    ((void)0);
    struct kui_vmu_native_runtime_boundary b={phase,current_sr(),f->sr,f->pr,
        state.source,dma,bytes};
    int r;
    if(!live_plan.ready) {
        struct kui_vmu_native_layout_diagnostic diagnostic={0};
        ((void)0);
        r=kui_vmu_native_live_prepare(&live_plan,&config.layout,&config.driver,&config.runtime,
            &b,boundary_read,
# 2414 "src/loader/vmu_native_passive.c" 3 4
                            ((void *)0)
# 2414 "src/loader/vmu_native_passive.c"
                                ,snapshot,&diagnostic);





        if(r==KUI_VMU_NATIVE_RUNTIME_INVALID && diagnostic.code) {
            state.fault_at=diagnostic.address;state.fault_value=diagnostic.value;
            state.fault_expect=diagnostic.expected;state.runtime_result=0x10000u|diagnostic.code;
            return 
# 2423 "src/loader/vmu_native_passive.c" 3 4
                  0
# 2423 "src/loader/vmu_native_passive.c"
                       ;
        }
    } else r=kui_vmu_native_live_check(&live_plan,&config.driver,&b,boundary_read,
# 2425 "src/loader/vmu_native_passive.c" 3 4
                                                                                 ((void *)0)
# 2425 "src/loader/vmu_native_passive.c"
                                                                                     ,snapshot);
    state.runtime_result=(uint32_t)r;
    return r==KUI_VMU_NATIVE_RUNTIME_VALID && snapshot->tx_base==config.tx_base;
}
static 
# 2429 "src/loader/vmu_native_passive.c" 3 4
      _Bool 
# 2429 "src/loader/vmu_native_passive.c"
           filtered_boundary(const struct kui_vmu_native_passive_frame *f,
    struct kui_vmu_native_runtime_snapshot *snapshot) {
    return live_boundary(f,1u,issued_plan.output_physical,issued_plan.output_bytes,snapshot);
}
static 
# 2433 "src/loader/vmu_native_passive.c" 3 4
      _Bool 
# 2433 "src/loader/vmu_native_passive.c"
           physical_response_valid(unsigned i,uint32_t response) {
    uint32_t header=chain_frames[i].header;
    unsigned destination=(header>>8)&255u,port=destination&192u,cmd=header&255u;
    if(destination==2u) return 
# 2436 "src/loader/vmu_native_passive.c" 3 4
                                                          1
# 2436 "src/loader/vmu_native_passive.c"
                                                              ;
    if(response==0xffffffffUL
# 2437 "src/loader/vmu_native_passive.c"
                          ) return destination!=32u;
    if((destination&63u)!=32u) {
        unsigned code=response&255u,words=response>>24;
        if(((response>>8)&255u)!=port || ((response>>16)&255u)!=destination) return 
# 2440 "src/loader/vmu_native_passive.c" 3 4
                                                                                   0
# 2440 "src/loader/vmu_native_passive.c"
                                                                                        ;


        if(code==0xfcu || code==0xfdu || code==0xfeu) return !words;
        uint32_t function;
        if(cmd==1u || cmd==2u) {
            if(code!=(cmd==1u?5u:6u) || words!=(cmd==1u?28u:48u)) return 
# 2446 "src/loader/vmu_native_passive.c" 3 4
                                                                        0
# 2446 "src/loader/vmu_native_passive.c"
                                                                             ;
            return read_value(
# 2447 "src/loader/vmu_native_passive.c" 3 4
                             ((void *)0)
# 2447 "src/loader/vmu_native_passive.c"
                                 ,(receivers[i]+4u)|0xa0000000UL,4u,&function) && function;
        }
        if(destination==(3u-2u) && cmd==3u) return code==7u && !words;
        if(destination==(3u-2u) &&
           (cmd==10u || cmd==11u || cmd==12u || cmd==13u || cmd==14u)) {





            if(code==0xfbu) {
                return words==1u &&
                    read_value(
# 2459 "src/loader/vmu_native_passive.c" 3 4
                              ((void *)0)
# 2459 "src/loader/vmu_native_passive.c"
                                  ,(receivers[i]+4u)|0xa0000000UL,4u,&function) &&
                    function && !(function&0xc0ffffffUL);
            }
            if(cmd==12u || cmd==13u || cmd==14u) return code==7u && !words;
            if(code!=8u || words!=(cmd==10u?7u:130u) ||
               !read_value(
# 2464 "src/loader/vmu_native_passive.c" 3 4
                          ((void *)0)
# 2464 "src/loader/vmu_native_passive.c"
                              ,(receivers[i]+4u)|0xa0000000UL,4u,&function) ||
               function!=0x02000000UL) return 
# 2465 "src/loader/vmu_native_passive.c" 3 4
                                                     0
# 2465 "src/loader/vmu_native_passive.c"
                                                          ;
            return cmd==10u ||
                (read_value(
# 2467 "src/loader/vmu_native_passive.c" 3 4
                           ((void *)0)
# 2467 "src/loader/vmu_native_passive.c"
                               ,(receivers[i]+8u)|0xa0000000UL,4u,&function) &&
                 function==overlay_frames[i].payload1);
        }
        return cmd==9u && code==8u && words>=1u && words<=255u &&
            read_value(
# 2471 "src/loader/vmu_native_passive.c" 3 4
                      ((void *)0)
# 2471 "src/loader/vmu_native_passive.c"
                          ,(receivers[i]+4u)|0xa0000000UL,4u,&function) &&
            function==chain_frames[i].payload0;
    }
    unsigned expected=cmd==1u?5u:cmd==2u?6u:8u,words=cmd==1u?28u:cmd==2u?48u:3u;
    uint32_t function;
    return (response&255u)==expected && ((response>>8)&255u)==port &&
        ((response>>16)&224u)==(port|32u) && (response>>24)==words &&
        read_value(
# 2478 "src/loader/vmu_native_passive.c" 3 4
                  ((void *)0)
# 2478 "src/loader/vmu_native_passive.c"
                      ,(receivers[i]+4u)|0xa0000000UL,4u,&function) &&
        (cmd==9u?function==0x01000000UL:!!(function&0x01000000UL));
}
static 
# 2481 "src/loader/vmu_native_passive.c" 3 4
      _Bool 
# 2481 "src/loader/vmu_native_passive.c"
           persistent_storage_guard(void) {
    ((void)0);
    struct kui_vmu_native_runtime_config rebound=config.runtime;
    struct kui_vmu_native_runtime_snapshot snapshot;
    return state.armed && state.pending && state.submitted==state.completed+1u &&
        lease_valid() && stack_valid() && installed_hooks_valid() &&
        kui_vmu_native_passive_consumer==config.driver.consumer &&
        bind_runtime(&rebound) && !memcmp(&rebound,&config.runtime,sizeof(rebound)) &&
        boundary(&completion_frame,1u,state.bytes,&snapshot) && chain(snapshot.bank,
# 2489 "src/loader/vmu_native_passive.c" 3 4
                                                                                   1
# 2489 "src/loader/vmu_native_passive.c"
                                                                                       ) &&
        issued_plan.output_physical==issued_physical() &&
        !kui_vmu_volatile_chain_verify(&issued_plan,issued_chain_storage.bytes,sizeof(issued_chain_storage.bytes));
}




static 
# 2497 "src/loader/vmu_native_passive.c" 3 4
      _Bool 
# 2497 "src/loader/vmu_native_passive.c"
           context_reject(unsigned code,uint32_t address,uint32_t value,uint32_t expected) {


    return failure_witness(0x20000UL|code,address,value,expected);
}
static 
# 2502 "src/loader/vmu_native_passive.c" 3 4
      _Bool 
# 2502 "src/loader/vmu_native_passive.c"
           transfer_frame_valid(const struct kui_vmu_native_passive_frame *f,
    unsigned bank,unsigned phase) {



    unsigned mask=(f->sr>>4)&15u;
    if(!stack_valid()) {
        uint32_t sr=current_sr(),sp=current_sp(),low=active_stack_low();
        if(((sr>>4)&15u)!=15u) return context_reject(1u,0u,sr,0xf0u);
        if(sp<low+256u) return context_reject(2u,sp,sp,low+256u);
        if(sp>=low+0x7c0u)
            return context_reject(3u,sp,sp,low+0x7c0u);
        for(unsigned i=0;i<16u;i++) {
            uint32_t value=guard(sp,i);
            if(value!=0x4b535431UL) return context_reject(4u,low+i*4u,value,0x4b535431UL);
        }
        return context_reject(5u,sp,sr,0xf0u);
    }
    if(bank>1u) return context_reject(6u,0u,bank,1u);
    if(phase>1u) return context_reject(7u,0u,phase,1u);


    if(mask!=6u && mask!=15u && !kui_vmu_native_caller_level_server(config.driver.family))
        return context_reject(8u,0u,f->sr,0xf0u);
    uint32_t source=physical(config.tx_base)+bank*0x3000u;
    if(state.source!=source) return context_reject(9u,0u,state.source,source);
    if(!phase) {
        if((kui_vmu_native_pd109(config.driver.family)?(f)->r13:(f)->r12)!=1u)
            return context_reject(10u,0u,(kui_vmu_native_pd109(config.driver.family)?(f)->r13:(f)->r12),1u);
        if(!ram(f->r14,4u,4u) || physical(f->r14)!=physical(config.driver.manager_cell))
            return context_reject(11u,0u,f->r14,config.driver.manager_cell);
    } else if(!ram(f->pr,2u,2u) || physical(f->pr)!=physical(config.driver.completion_call)+4u)
        return context_reject(12u,0u,f->pr,config.driver.completion_call+4u);
    if(kui_vmu_native_passive_resume!=config.driver.resume)
        return context_reject(13u,0u,kui_vmu_native_passive_resume,config.driver.resume);
    if(kui_vmu_native_passive_consumer!=config.driver.consumer)
        return context_reject(14u,0u,kui_vmu_native_passive_consumer,config.driver.consumer);
    return 
# 2539 "src/loader/vmu_native_passive.c" 3 4
          1
# 2539 "src/loader/vmu_native_passive.c"
              ;
}
static 
# 2541 "src/loader/vmu_native_passive.c" 3 4
      _Bool 
# 2541 "src/loader/vmu_native_passive.c"
           transfer_sdk_context_valid(unsigned bank,unsigned phase) {






    const uint32_t shift=kui_vmu_native_manager_shift(config.driver.family);
    const uint32_t offsets[6]={0xfc0u-shift,0x10b0u-shift,0x10b4u-shift,0x10b8u-shift,0x10c4u-shift,0x10f4u-shift};
    const uint32_t values[6]={phase?0u:1u,state.source|0xa0000000UL,
        bank^phase,bank^phase,0u,0xa05f6c00UL};
    uint32_t manager,lock,value;
    if(!read_value(
# 2553 "src/loader/vmu_native_passive.c" 3 4
                  ((void *)0)
# 2553 "src/loader/vmu_native_passive.c"
                      ,config.driver.manager_cell,4u,&manager))
        return context_reject(0xb0u,config.driver.manager_cell,0xffffffffUL
# 2554 "src/loader/vmu_native_passive.c"
                                                                                   ,config.driver.manager_initial);
    if(physical(manager)!=physical(config.driver.manager_initial))
        return context_reject(0x30u,config.driver.manager_cell,manager,config.driver.manager_initial);
    uint32_t expected_lock=kui_vmu_native_lock_pointer(&config.driver);
    if(!read_value(
# 2558 "src/loader/vmu_native_passive.c" 3 4
                  ((void *)0)
# 2558 "src/loader/vmu_native_passive.c"
                      ,config.driver.lock_cell,4u,&lock))
        return context_reject(0xb1u,config.driver.lock_cell,0xffffffffUL
# 2559 "src/loader/vmu_native_passive.c"
                                                                                ,expected_lock);
    if(lock!=expected_lock) return context_reject(0x31u,config.driver.lock_cell,lock,expected_lock);
    if(!read_value(
# 2561 "src/loader/vmu_native_passive.c" 3 4
                  ((void *)0)
# 2561 "src/loader/vmu_native_passive.c"
                      ,lock,1u,&value)) return context_reject(0xb2u,lock,0xffffffffUL
# 2561 "src/loader/vmu_native_passive.c"
                                                                                   ,0x80u);
    if(value!=0x80u) return context_reject(0x32u,lock,value,0x80u);
    for(unsigned i=0;i<6u;i++) {
        if(!read_value(
# 2564 "src/loader/vmu_native_passive.c" 3 4
                      ((void *)0)
# 2564 "src/loader/vmu_native_passive.c"
                          ,manager+offsets[i],4u,&value))
            return context_reject(0xc0u+i,manager+offsets[i],0xffffffffUL
# 2565 "src/loader/vmu_native_passive.c"
                                                                      ,values[i]);
        if(value!=values[i]) return context_reject(0x40u+i,manager+offsets[i],value,values[i]);
    }
    return 
# 2568 "src/loader/vmu_native_passive.c" 3 4
          1
# 2568 "src/loader/vmu_native_passive.c"
              ;
}
static 
# 2570 "src/loader/vmu_native_passive.c" 3 4
      _Bool 
# 2570 "src/loader/vmu_native_passive.c"
           transfer_context_valid(const struct kui_vmu_native_passive_frame *f,
    unsigned bank,unsigned phase,uint32_t dma) {
    const uint32_t address[4]={0xa05f6c04UL,0xa05f6c10UL,
        0xa05f6c14UL,0xa05f6c18UL};
    const uint32_t expected[4]={dma,0u,1u,0u};
    if(!transfer_frame_valid(f,bank,phase)) return 
# 2575 "src/loader/vmu_native_passive.c" 3 4
                                                  0
# 2575 "src/loader/vmu_native_passive.c"
                                                       ;
    for(unsigned i=0;i<4u;i++) {
        uint32_t value;
        if(!read_value(
# 2578 "src/loader/vmu_native_passive.c" 3 4
                      ((void *)0)
# 2578 "src/loader/vmu_native_passive.c"
                          ,address[i],4u,&value))
            return context_reject(0xa0u+i,address[i],0xffffffffUL
# 2579 "src/loader/vmu_native_passive.c"
                                                              ,expected[i]);
        if(value!=expected[i]) return context_reject(0x20u+i,address[i],value,expected[i]);
    }
    return transfer_sdk_context_valid(bank,phase);
}
static 
# 2584 "src/loader/vmu_native_passive.c" 3 4
      _Bool 
# 2584 "src/loader/vmu_native_passive.c"
           persistent_context_guard(void) {
    unsigned bank=state.source==physical(config.tx_base)?0u:1u;
    if(!state.armed) return context_reject(0x50u,0u,state.armed,1u);
    if(!state.pending) return context_reject(0x51u,0u,state.pending,1u);
    if(state.submitted!=state.completed+1u)
        return context_reject(0x52u,0u,state.submitted,state.completed+1u);
    return transfer_context_valid(&completion_frame,bank,1u,state.source);
}
# 2606 "src/loader/vmu_native_passive.c"
static 
# 2606 "src/loader/vmu_native_passive.c" 3 4
      _Bool 
# 2606 "src/loader/vmu_native_passive.c"
           controller_pair_valid(void) {
    if(live_plan.self!=(uintptr_t)&live_plan || live_plan.ready!=0x4e4c5031UL ||
       live_plan.input_count>24u || controller_pair.bank>1u ||
       (controller_pair.pending!=NATIVE_CONTROLLER_STOPPED && (!controller_pair.count ||
        controller_pair.count>4u || controller_pair.parent>=controller_pair.count))) {
        uint32_t bad=(live_plan.self!=(uintptr_t)&live_plan) |
            ((live_plan.ready!=0x4e4c5031UL)<<1) | ((live_plan.input_count>24u)<<2) |
            ((controller_pair.bank>1u)<<3) |
            ((controller_pair.pending!=NATIVE_CONTROLLER_STOPPED)*
             (((!controller_pair.count)<<4) | ((controller_pair.count>4u)<<5) |
              ((controller_pair.parent>=controller_pair.count)<<6)));
        return failure_witness(0x40000UL|((0u)<<8)|(0x20u),((uint32_t)(uintptr_t)&live_plan),(bad),(0u));
    }
    return 
# 2619 "src/loader/vmu_native_passive.c" 3 4
          1
# 2619 "src/loader/vmu_native_passive.c"
              ;
}
static 
# 2621 "src/loader/vmu_native_passive.c" 3 4
      _Bool 
# 2621 "src/loader/vmu_native_passive.c"
           controller_layout_valid(void) {




    uint32_t value,manager;
    if(!read_value(
# 2627 "src/loader/vmu_native_passive.c" 3 4
                  ((void *)0)
# 2627 "src/loader/vmu_native_passive.c"
                      ,config.driver.manager_cell,4u,&manager))
        return failure_witness(0x40000UL|((0u)<<8)|(0x21u),(config.driver.manager_cell),(0xffffffffUL
# 2628 "src/loader/vmu_native_passive.c"
              ),(config.driver.manager_initial));
    if(!ram(manager,0x1100u,4u))
        return failure_witness(0x40000UL|((0u)<<8)|(0x22u),(config.driver.manager_cell),(manager),(config.driver.manager_initial));
    if(physical(manager)!=physical(config.driver.manager_initial))
        return failure_witness(0x40000UL|((0u)<<8)|(0x23u),(config.driver.manager_cell),(manager),(config.driver.manager_initial));





    const uint32_t shift=kui_vmu_native_manager_shift(config.driver.family);
    do { if(!read_value(
# 2639 "src/loader/vmu_native_passive.c" 3 4
   ((void *)0)
# 2639 "src/loader/vmu_native_passive.c"
   ,(manager+0xfc4u-shift),4u,&value)) return failure_witness(0x40000UL|(((0u))<<8)|(0x24u),((manager+0xfc4u-shift)),(0xffffffffUL
# 2639 "src/loader/vmu_native_passive.c"
   ),((live_plan.tx))); if(value!=(live_plan.tx)) return failure_witness(0x40000UL|(((0u))<<8)|(0x25u),((manager+0xfc4u-shift)),(value),((live_plan.tx))); } while(0);
    do { if(!read_value(
# 2640 "src/loader/vmu_native_passive.c" 3 4
   ((void *)0)
# 2640 "src/loader/vmu_native_passive.c"
   ,(manager+0xfc8u-shift),4u,&value)) return failure_witness(0x40000UL|(((1u))<<8)|(0x24u),((manager+0xfc8u-shift)),(0xffffffffUL
# 2640 "src/loader/vmu_native_passive.c"
   ),((live_plan.rx))); if(value!=(live_plan.rx)) return failure_witness(0x40000UL|(((1u))<<8)|(0x25u),((manager+0xfc8u-shift)),(value),((live_plan.rx))); } while(0);
    do { if(!read_value(
# 2641 "src/loader/vmu_native_passive.c" 3 4
   ((void *)0)
# 2641 "src/loader/vmu_native_passive.c"
   ,(manager+0x10a8u-shift),4u,&value)) return failure_witness(0x40000UL|(((2u))<<8)|(0x24u),((manager+0x10a8u-shift)),(0xffffffffUL
# 2641 "src/loader/vmu_native_passive.c"
   ),((live_plan.tx))); if(value!=(live_plan.tx)) return failure_witness(0x40000UL|(((2u))<<8)|(0x25u),((manager+0x10a8u-shift)),(value),((live_plan.tx))); } while(0);
    do { if(!read_value(
# 2642 "src/loader/vmu_native_passive.c" 3 4
   ((void *)0)
# 2642 "src/loader/vmu_native_passive.c"
   ,(manager+0x10acu-shift),4u,&value)) return failure_witness(0x40000UL|(((3u))<<8)|(0x24u),((manager+0x10acu-shift)),(0xffffffffUL
# 2642 "src/loader/vmu_native_passive.c"
   ),((live_plan.tx+0x3000u))); if(value!=(live_plan.tx+0x3000u)) return failure_witness(0x40000UL|(((3u))<<8)|(0x25u),((manager+0x10acu-shift)),(value),((live_plan.tx+0x3000u))); } while(0);
    if(kui_vmu_native_has_gun(config.driver.family))
        do { if(!read_value(
# 2644 "src/loader/vmu_native_passive.c" 3 4
       ((void *)0)
# 2644 "src/loader/vmu_native_passive.c"
       ,(live_plan.gun),4u,&value)) return failure_witness(0x40000UL|(((4u))<<8)|(0x24u),((live_plan.gun)),(0xffffffffUL
# 2644 "src/loader/vmu_native_passive.c"
       ),((0u))); if(value!=(0u)) return failure_witness(0x40000UL|(((4u))<<8)|(0x25u),((live_plan.gun)),(value),((0u))); } while(0);
    for(unsigned i=0;i<2u;i++) {
        uint32_t address=i?live_plan.timer2:live_plan.timer1;
        if(!read_value(
# 2647 "src/loader/vmu_native_passive.c" 3 4
                      ((void *)0)
# 2647 "src/loader/vmu_native_passive.c"
                          ,address,4u,&value))
            return failure_witness(0x40000UL|((5u+i)<<8)|(0x24u),(address),(0xffffffffUL
# 2648 "src/loader/vmu_native_passive.c"
                  ),(config.driver.load_address));
        if(!kui_vmu_native_timer_callback_owned(&config.driver,value))
            return failure_witness(0x40000UL|((5u+i)<<8)|(0x26u),(address),(value),(config.driver.load_address));
    }
    for(unsigned i=0;i<live_plan.input_count;i++)
        do { if(!read_value(
# 2653 "src/loader/vmu_native_passive.c" 3 4
       ((void *)0)
# 2653 "src/loader/vmu_native_passive.c"
       ,(live_plan.input_address[i]),4u,&value)) return failure_witness(0x40000UL|(((8u+i))<<8)|(0x24u),((live_plan.input_address[i])),(0xffffffffUL
# 2653 "src/loader/vmu_native_passive.c"
       ),((live_plan.input_value[i]))); if(value!=(live_plan.input_value[i])) return failure_witness(0x40000UL|(((8u+i))<<8)|(0x25u),((live_plan.input_address[i])),(value),((live_plan.input_value[i]))); } while(0);
    unsigned stopped=controller_pair.pending==NATIVE_CONTROLLER_STOPPED;
    unsigned count=stopped?48u:controller_pair.count;
    for(unsigned i=0;i<count;i++) {
        unsigned slot=i;
        if(!stopped) slot=controller_pair.bank*24u+((controller_pair.frames[i].header>>14)&3u)*6u;
        do { if(!read_value(
# 2659 "src/loader/vmu_native_passive.c" 3 4
       ((void *)0)
# 2659 "src/loader/vmu_native_passive.c"
       ,(manager+0xfe8u-shift+slot*4u),4u,&value)) return failure_witness(0x40000UL|(((32u+slot))<<8)|(0x24u),((manager+0xfe8u-shift+slot*4u)),(0xffffffffUL
# 2659 "src/loader/vmu_native_passive.c"
       ),((config.runtime.rx_slots[slot]))); if(value!=(config.runtime.rx_slots[slot])) return failure_witness(0x40000UL|(((32u+slot))<<8)|(0x25u),((manager+0xfe8u-shift+slot*4u)),(value),((config.runtime.rx_slots[slot]))); } while(0);
    }

    return 
# 2662 "src/loader/vmu_native_passive.c" 3 4
          1
# 2662 "src/loader/vmu_native_passive.c"
              ;
}
static 
# 2664 "src/loader/vmu_native_passive.c" 3 4
      _Bool 
# 2664 "src/loader/vmu_native_passive.c"
           controller_context_valid(const struct kui_vmu_native_passive_frame *f,unsigned phase) {
    return controller_pair_valid() &&
        transfer_context_valid(f,controller_pair.bank,phase,controller_pair.source) &&
        controller_layout_valid();
}
static 
# 2669 "src/loader/vmu_native_passive.c" 3 4
      _Bool 
# 2669 "src/loader/vmu_native_passive.c"
           controller_prepare(const struct kui_vmu_native_passive_frame *f) {



    if((config.diagnostics!=KUI_VMU_NATIVE_DIAGNOSTICS_NORMAL &&
        config.diagnostics!=KUI_VMU_NATIVE_DIAGNOSTICS_PROFILE && !reader_only()) || !live_plan.ready ||
       overlay.pending || !overlay.admitted || controller_pair.pending) return 
# 2675 "src/loader/vmu_native_passive.c" 3 4
                                                                              0
# 2675 "src/loader/vmu_native_passive.c"
                                                                                   ;
    controller_pair.count=controller_pair.nops=controller_pair.words=0u;
    controller_pair.source=state.source;controller_pair.parent=4u;
    if(state.source==physical(config.tx_base)) controller_pair.bank=0u;
    else if(state.source==physical(config.tx_base)+0x3000u) controller_pair.bank=1u;
    else return 
# 2680 "src/loader/vmu_native_passive.c" 3 4
               0
# 2680 "src/loader/vmu_native_passive.c"
                    ;
    unsigned at=0u,ports=0u;
    while(at<32u) {
        uint32_t control;
        if(!read_value(
# 2684 "src/loader/vmu_native_passive.c" 3 4
                      ((void *)0)
# 2684 "src/loader/vmu_native_passive.c"
                          ,(state.source+at*4u)|0xa0000000UL,4u,&control)) fail(0x46u);
        controller_pair.snapshot[at]=control;
        if(control==0x700UL) {++controller_pair.nops;++at;continue;}
        unsigned words=control&255u,width=3u+words;
        if((control&~0x800300ffUL) || words>1u ||
           width>32u -at || controller_pair.count==4u) return 
# 2689 "src/loader/vmu_native_passive.c" 3 4
                                                                                        0
# 2689 "src/loader/vmu_native_passive.c"
                                                                                             ;
        for(unsigned j=1u;j<width;j++)
            if(!read_value(
# 2691 "src/loader/vmu_native_passive.c" 3 4
                          ((void *)0)
# 2691 "src/loader/vmu_native_passive.c"
                              ,(state.source+(at+j)*4u)|0xa0000000UL,4u,
                &controller_pair.snapshot[at+j])) fail(0x46u);
        uint32_t rx=controller_pair.snapshot[at+1u],header=controller_pair.snapshot[at+2u];
        unsigned port=(control>>16)&3u,command=header&255u;
        uint32_t endpoint=0x00002000UL|(port<<14)|(port<<22);
        
# 2696 "src/loader/vmu_native_passive.c" 3 4
       _Bool 
# 2696 "src/loader/vmu_native_passive.c"
            condition=words==1u && header==(endpoint|0x01000009UL) &&
            controller_pair.snapshot[at+3u]==0x01000000UL;




        
# 2702 "src/loader/vmu_native_passive.c" 3 4
       _Bool 
# 2702 "src/loader/vmu_native_passive.c"
            query=port && !words && (command==1u || command==2u) && header==(endpoint|command);
        if((!condition && !query) || (ports&(1u<<port))) return 
# 2703 "src/loader/vmu_native_passive.c" 3 4
                                                               0
# 2703 "src/loader/vmu_native_passive.c"
                                                                    ;
        unsigned slot=controller_pair.bank*24u+port*6u;
        uint32_t expected=config.runtime.rx_slots[slot];
        if(!expected || rx!=physical(expected) || !ram(rx,1024u,32u)) return 
# 2706 "src/loader/vmu_native_passive.c" 3 4
                                                                            0
# 2706 "src/loader/vmu_native_passive.c"
                                                                                 ;
        controller_pair.frames[controller_pair.count].rx=rx;
        controller_pair.frames[controller_pair.count].header=header;
        if(!port) controller_pair.parent=controller_pair.count;
        ++controller_pair.count;ports|=1u<<port;at+=width;
        if(control&0x80000000UL) {
            if(!(ports&1u)) return 
# 2712 "src/loader/vmu_native_passive.c" 3 4
                                  0
# 2712 "src/loader/vmu_native_passive.c"
                                       ;
            controller_pair.words=at;
            if(!controller_context_valid(f,0u)) fail(0x46u);
            state.bytes=at*4u;state.descriptors=controller_pair.count;state.nops=controller_pair.nops;
            state.first_rx=controller_pair.frames[0].rx;state.rx_slots=live_plan.nonzero;
            controller_pair.pending=1u;state.pending=1u;++state.submitted;
            ++overlay.stats.prepared;return 
# 2718 "src/loader/vmu_native_passive.c" 3 4
                                           1
# 2718 "src/loader/vmu_native_passive.c"
                                               ;
        }
    }
    return 
# 2721 "src/loader/vmu_native_passive.c" 3 4
          0
# 2721 "src/loader/vmu_native_passive.c"
               ;
}
# 1 "src/loader/vmu_native_controller_shutdown.inc" 1





static 
# 6 "src/loader/vmu_native_controller_shutdown.inc" 3 4
      _Bool 
# 6 "src/loader/vmu_native_controller_shutdown.inc"
           controller_shutdown_span(uint32_t address,unsigned bytes) {
    uint32_t begin=physical(config.driver.load_address),at=physical(address);
    return (address&0xe0000000UL)==(config.driver.load_address&0xe0000000UL) &&
        ram(address,bytes,2u) && at>=begin && at-begin<=config.driver.image_bytes &&
        bytes<=config.driver.image_bytes-(at-begin);
}


static 
# 14 "src/loader/vmu_native_controller_shutdown.inc" 3 4
      _Bool 
# 14 "src/loader/vmu_native_controller_shutdown.inc"
           controller_shutdown_source_read(uint32_t address,unsigned width,uint32_t *value) {
    return read_value(
# 15 "src/loader/vmu_native_controller_shutdown.inc" 3 4
                     ((void *)0)
# 15 "src/loader/vmu_native_controller_shutdown.inc"
                         ,physical(address)|0xa0000000UL,width,value);
}
static 
# 17 "src/loader/vmu_native_controller_shutdown.inc" 3 4
      _Bool 
# 17 "src/loader/vmu_native_controller_shutdown.inc"
           controller_shutdown_literal(uint32_t pc,unsigned width,uint32_t *value) {
    uint32_t op,address;
    if(!controller_shutdown_span(pc,2u) || !controller_shutdown_source_read(pc,2u,&op)) return 
# 19 "src/loader/vmu_native_controller_shutdown.inc" 3 4
                                                                                              0
# 19 "src/loader/vmu_native_controller_shutdown.inc"
                                                                                                   ;
    address=width==4u?((pc+4u)&~3u)+4u*(op&255u):pc+4u+2u*(op&255u);
    return controller_shutdown_span(address,width) && controller_shutdown_source_read(address,width,value);
}
static 
# 23 "src/loader/vmu_native_controller_shutdown.inc" 3 4
      _Bool 
# 23 "src/loader/vmu_native_controller_shutdown.inc"
           controller_shutdown_source(void) {




    static const uint16_t body[]={

        0x2fe6,0x2fd6,0x2fc6,0x2fb6,0x2fa6,0x2f96,0x4f22,0xdd00,
        0x4d0b,0x0009,0xdb00,0x6903,0xde00,0xda00,0xa007,0xec01,

        0x4d0b,0x0009,0x6503,0x4b0b,0x6493,0x30a7,0x8905,0x9000,
        0x62e2,0x032e,0x5136,0x21c8,0x8bf2,

        0x9000,0xe400,0x62e2,0x032e,0x1346,0x63e2,0x023e,0x1245,
        0x63e2,0x023e,0x1244,0x63e2,0xd100,0x023e,0x9000,0x0216,
        0x9000,0x63e2,0xd100,0x023e,0x9000,0x0216,0x9000,0x63e2,
        0xd100,0x023e,0x4d0b,0x1211,

        0x9a00,0xa007,0x6903,0x4d0b,0x0009,0x6503,0x4b0b,0x6493,
        0x30a7,0x8905,0x9000,0x62e2,0x032e,0x5136,0x21c8,0x8bf2,
        0x4f26,0xe000,0x69f6,0x6af6,0x6bf6,0x6cf6,0x6df6,0x000b,0x6ef6
    };
    static const uint8_t longs[]={14u,20u,24u,26u,82u,94u,106u};
    static const struct {uint8_t offset;uint16_t value;} words[]={
        {46u,0x10f4u},{58u,0x10f4u},{86u,0x008cu},{90u,0x10f4u},
        {98u,0x0080u},{102u,0x10f4u},{114u,0x4268u},{134u,0x10f4u}
    };
    uint32_t entry=config.driver.consumer+0xa2u,value,timers[2];
    if(config.driver.family!=1u ||
       entry<config.driver.consumer || !controller_shutdown_span(entry,sizeof(body))) return 
# 52 "src/loader/vmu_native_controller_shutdown.inc" 3 4
                                                                                            0
# 52 "src/loader/vmu_native_controller_shutdown.inc"
                                                                                                 ;
    for(unsigned i=0;i<sizeof(body)/sizeof(body[0]);i++) {
        uint32_t expected=body[i];
        if(!controller_shutdown_source_read(entry+2u*i,2u,&value) ||
           (((expected&0xf000u)==0xd000u || (expected&0xf000u)==0x9000u)?
            (value&0xff00u)!=expected:value!=expected)) return 
# 57 "src/loader/vmu_native_controller_shutdown.inc" 3 4
                                                              0
# 57 "src/loader/vmu_native_controller_shutdown.inc"
                                                                   ;
    }
    for(unsigned i=0;i<sizeof(longs);i++) {
        if(!controller_shutdown_literal(entry+longs[i],4u,&value)) return 
# 60 "src/loader/vmu_native_controller_shutdown.inc" 3 4
                                                                         0
# 60 "src/loader/vmu_native_controller_shutdown.inc"
                                                                              ;
        if(i<2u) timers[i]=value;
        else {
            uint32_t expected=i==2u?config.driver.manager_cell:i==3u?100000u:
                i==4u?0x6155404fUL:i==5u?0xc3500000UL:0x0cff0000UL;
            if(value!=expected) return 
# 65 "src/loader/vmu_native_controller_shutdown.inc" 3 4
                                      0
# 65 "src/loader/vmu_native_controller_shutdown.inc"
                                           ;
        }
    }
    for(unsigned i=0;i<sizeof(words)/sizeof(words[0]);i++)
        if(!controller_shutdown_literal(entry+words[i].offset,2u,&value) || value!=words[i].value)
            return 
# 70 "src/loader/vmu_native_controller_shutdown.inc" 3 4
                  0
# 70 "src/loader/vmu_native_controller_shutdown.inc"
                       ;


    static const uint16_t timer[5]={0xd200,0xe0ff,0x6322,0x000b,0x3038};
    static const uint16_t difference[3]={0x6053,0x000b,0x3048};
    if(!controller_shutdown_span(timers[0],sizeof(timer)) ||
       !controller_shutdown_span(timers[1],sizeof(difference))) return 
# 76 "src/loader/vmu_native_controller_shutdown.inc" 3 4
                                                                      0
# 76 "src/loader/vmu_native_controller_shutdown.inc"
                                                                           ;
    for(unsigned i=0;i<5u;i++)
        if(!controller_shutdown_source_read(timers[0]+2u*i,2u,&value) ||
           (i?(value!=timer[i]):(value&0xff00u)!=timer[i])) return 
# 79 "src/loader/vmu_native_controller_shutdown.inc" 3 4
                                                                  0
# 79 "src/loader/vmu_native_controller_shutdown.inc"
                                                                       ;
    for(unsigned i=0;i<3u;i++)
        if(!controller_shutdown_source_read(timers[1]+2u*i,2u,&value) || value!=difference[i]) return 
# 81 "src/loader/vmu_native_controller_shutdown.inc" 3 4
                                                                                                     0
# 81 "src/loader/vmu_native_controller_shutdown.inc"
                                                                                                          ;
    return controller_shutdown_literal(timers[0],4u,&value) && value==0xffd8000cUL;
}



static 
# 87 "src/loader/vmu_native_controller_shutdown.inc" 3 4
      _Bool 
# 87 "src/loader/vmu_native_controller_shutdown.inc"
           controller_shutdown_mmio_read(unsigned index,uint32_t *value) {
    static const uint32_t addresses[]={0xa05f6c18UL,0xa05f6c14UL,
        0xa05f6c10UL,0xa05f6c80UL,0xa05f6c04UL};
    if(index>=sizeof(addresses)/sizeof(addresses[0])) return 
# 90 "src/loader/vmu_native_controller_shutdown.inc" 3 4
                                                            0
# 90 "src/loader/vmu_native_controller_shutdown.inc"
                                                                 ;



    *value=*(volatile const uint32_t *)(uintptr_t)addresses[index];return 
# 94 "src/loader/vmu_native_controller_shutdown.inc" 3 4
                                                                         1
# 94 "src/loader/vmu_native_controller_shutdown.inc"
                                                                             ;

}
static 
# 97 "src/loader/vmu_native_controller_shutdown.inc" 3 4
      _Bool 
# 97 "src/loader/vmu_native_controller_shutdown.inc"
           controller_shutdown_mmio_state(uint32_t source,uint32_t enabled) {



    static const uint32_t values[]={0u,0u,0u,0xc3500000UL,0x0cff0000UL};
    uint32_t value;
    for(unsigned i=0;i<5u;i++) {
        uint32_t mask=i==3u?0xffff130fUL:0xffffffffUL
# 104 "src/loader/vmu_native_controller_shutdown.inc"
                                                          ;
        uint32_t expected=i==1u?enabled:i==4u?source:values[i];
        if(!controller_shutdown_mmio_read(i,&value) || (value&mask)!=expected) return 
# 106 "src/loader/vmu_native_controller_shutdown.inc" 3 4
                                                                                     0
# 106 "src/loader/vmu_native_controller_shutdown.inc"
                                                                                          ;
    }
    return controller_shutdown_mmio_read(0u,&value) && !value;
}
static 
# 110 "src/loader/vmu_native_controller_shutdown.inc" 3 4
      _Bool 
# 110 "src/loader/vmu_native_controller_shutdown.inc"
           controller_shutdown_mmio(void) {
    return controller_shutdown_mmio_state(0x0cff0000UL,0u);
}





static 
# 118 "src/loader/vmu_native_controller_shutdown.inc" 3 4
      _Bool 
# 118 "src/loader/vmu_native_controller_shutdown.inc"
           controller_suspended(const struct kui_vmu_native_passive_frame *f,unsigned phase) {
    uint32_t enabled,source;
    if(!f || !state.armed || state.pending || state.submitted!=state.completed ||
       overlay.pending || !overlay.admitted || durable_card.faulted ||
       (!reader_only() && !durable_card.ready) ||
       !stack_valid() || !controller_shutdown_mmio_read(1u,&enabled)) fail(phase?0x47u:0x46u);
    if(enabled>1u || !controller_shutdown_mmio_read(4u,&source) ||
       (source!=physical(config.tx_base) && source!=physical(config.tx_base)+0x3000u))
        fail(phase?0x47u:0x46u);
    unsigned bank=source==physical(config.tx_base)?0u:1u;
    state.source=source;controller_pair.bank=bank;
    if(!controller_pair_valid() || !installed_hooks_valid() || !lease_valid() ||
       !controller_shutdown_source() || !controller_shutdown_mmio_state(source,enabled) ||
       !transfer_frame_valid(f,bank,phase) || !transfer_sdk_context_valid(bank,phase) ||
       !controller_layout_valid() || !chain(bank,
# 132 "src/loader/vmu_native_controller_shutdown.inc" 3 4
                                                0
# 132 "src/loader/vmu_native_controller_shutdown.inc"
                                                     ) || !chain(bank,
# 132 "src/loader/vmu_native_controller_shutdown.inc" 3 4
                                                                      1
# 132 "src/loader/vmu_native_controller_shutdown.inc"
                                                                          ) ||
       !controller_shutdown_mmio_state(source,enabled)) fail(phase?0x47u:0x46u);
    if(!phase && enabled==1u) {
        controller_pair.pending=NATIVE_CONTROLLER_IDLE;return 
# 135 "src/loader/vmu_native_controller_shutdown.inc" 3 4
                                                             0
# 135 "src/loader/vmu_native_controller_shutdown.inc"
                                                                  ;
    }
    return 
# 137 "src/loader/vmu_native_controller_shutdown.inc" 3 4
          1
# 137 "src/loader/vmu_native_controller_shutdown.inc"
              ;
}
static 
# 139 "src/loader/vmu_native_controller_shutdown.inc" 3 4
      _Bool 
# 139 "src/loader/vmu_native_controller_shutdown.inc"
           controller_shutdown_valid(const struct kui_vmu_native_passive_frame *f) {



    return state.runtime_result==0x20020UL &&
        state.fault_at==0xa05f6c04UL && state.fault_value==0x0cff0000UL &&
        controller_pair.pending==NATIVE_CONTROLLER_PREPARED && live_plan.ready &&
        controller_pair_valid() && installed_hooks_valid() && lease_valid() &&
        controller_shutdown_source() && controller_shutdown_mmio() &&
        transfer_frame_valid(f,controller_pair.bank,1u) &&
        transfer_sdk_context_valid(controller_pair.bank,1u) && controller_layout_valid() &&
        controller_shutdown_mmio();
}
# 2724 "src/loader/vmu_native_passive.c" 2
# 1 "src/loader/vmu_native_split_controller.inc" 1
# 12 "src/loader/vmu_native_split_controller.inc"
static 
# 12 "src/loader/vmu_native_split_controller.inc" 3 4
      _Bool 
# 12 "src/loader/vmu_native_split_controller.inc"
           split_separate(uint32_t a,uint32_t bytes,uint32_t b,uint32_t other) {
    return a+bytes<=b || b+other<=a;
}
static 
# 15 "src/loader/vmu_native_split_controller.inc" 3 4
      _Bool 
# 15 "src/loader/vmu_native_split_controller.inc"
           split_controller_geometry(void) {
    uint32_t tx=physical(config.tx_base),guard=physical(config.lease.payload)-32u;
    uint32_t guard_bytes=config.lease.lease_bytes+32u;
    if(config.lease.lease_bytes>0xffffffffUL 
# 18 "src/loader/vmu_native_split_controller.inc"
                                         -32u || physical(config.lease.payload)<32u ||
       !ram(config.driver.manager_cell,4u,4u) || !ram(config.driver.lock_cell,8u,4u) ||
       !ram(config.driver.manager_initial,0x1100u,4u) || !ram(config.driver.completion_slot,4u,4u) ||
       !ram(config.tx_base,2u*0x3000u,32u) ||
       !ram(guard,guard_bytes,1u) ||
       !split_separate(tx,2u*0x3000u,guard,guard_bytes)) return 
# 23 "src/loader/vmu_native_split_controller.inc" 3 4
                                                                                                  0
# 23 "src/loader/vmu_native_split_controller.inc"
                                                                                                       ;
    unsigned nonzero=0u;
    for(unsigned i=0u;i<48u;i++) {
        uint32_t raw=config.layout.rx_slots[i],rx=physical(raw);
        if(!raw) continue;
        if((raw&0xe0000000UL)!=0xa0000000UL || !ram(raw,1024u,32u) ||
           !split_separate(rx,1024u,guard,guard_bytes) ||
           !split_separate(rx,1024u,tx,2u*0x3000u) ||
           !split_separate(rx,1024u,physical(config.driver.manager_initial),0x1100u) ||
           !split_separate(rx,1024u,physical(config.driver.manager_cell),4u) ||
           !split_separate(rx,1024u,physical(config.driver.lock_cell),8u) ||
           !split_separate(rx,1024u,physical(config.driver.completion_slot),4u)) return 
# 34 "src/loader/vmu_native_split_controller.inc" 3 4
                                                                                       0
# 34 "src/loader/vmu_native_split_controller.inc"
                                                                                            ;
        for(unsigned j=0u;j<i;j++) if(config.layout.rx_slots[j] &&
            !split_separate(rx,1024u,physical(config.layout.rx_slots[j]),1024u)) return 
# 36 "src/loader/vmu_native_split_controller.inc" 3 4
                                                                                       0
# 36 "src/loader/vmu_native_split_controller.inc"
                                                                                            ;
        ++nonzero;
    }
    return nonzero!=0u;
}



static inline __attribute__((always_inline)) 
# 44 "src/loader/vmu_native_split_controller.inc" 3 4
                                            _Bool 
# 44 "src/loader/vmu_native_split_controller.inc"
                                                 split_controller_word(uint32_t address,uint32_t *value) {



    *value=*(volatile const uint32_t *)(uintptr_t)address;return 
# 48 "src/loader/vmu_native_split_controller.inc" 3 4
                                                                1
# 48 "src/loader/vmu_native_split_controller.inc"
                                                                    ;

}
static inline __attribute__((always_inline)) 
# 51 "src/loader/vmu_native_split_controller.inc" 3 4
                                            _Bool 
# 51 "src/loader/vmu_native_split_controller.inc"
                                                 split_controller_capture(
    const struct kui_vmu_native_passive_frame *f) {
    if(!f || !state.armed || state.pending || state.submitted!=state.completed ||
       (!1 && state.submitted>=180000u) ||
       controller_pair.pending || overlay.pending || !overlay.admitted ||
       kui_vmu_native_passive_resume!=config.driver.resume)
        return 
# 57 "src/loader/vmu_native_split_controller.inc" 3 4
              0
# 57 "src/loader/vmu_native_split_controller.inc"
                   ;
    uint32_t sp=current_sp(),low=active_stack_low();
    unsigned mask=(f->sr>>4)&15u;



    if(((current_sr()>>4)&15u)!=15u || sp<low+256u || sp>=low+0x7c0u ||
       (mask!=6u && mask!=15u && !kui_vmu_native_caller_level_server(config.driver.family)) ||
       (kui_vmu_native_pd109(config.driver.family)?(f)->r13:(f)->r12)!=1u ||
       !ram(f->r14,4u,4u) || physical(f->r14)!=physical(config.driver.manager_cell)) return 
# 66 "src/loader/vmu_native_split_controller.inc" 3 4
                                                                                           0
# 66 "src/loader/vmu_native_split_controller.inc"
                                                                                                ;
    uint32_t source,manager,lock,value;
    if(!split_controller_word(0xa05f6c04UL,&source)) return 
# 68 "src/loader/vmu_native_split_controller.inc" 3 4
                                                                   0
# 68 "src/loader/vmu_native_split_controller.inc"
                                                                        ;
    unsigned bank;
    if(source==physical(config.tx_base)) bank=0u;
    else if(source==physical(config.tx_base)+0x3000u) bank=1u;
    else return 
# 72 "src/loader/vmu_native_split_controller.inc" 3 4
               0
# 72 "src/loader/vmu_native_split_controller.inc"
                    ;
    if(!split_controller_word(f->r14,&manager) ||
       !ram(manager,0x1100u,4u) || physical(manager)!=physical(config.driver.manager_initial) ||
       !split_controller_word(config.driver.lock_cell,&lock) ||
       lock!=kui_vmu_native_lock_pointer(&config.driver) ||
       !read_value(
# 77 "src/loader/vmu_native_split_controller.inc" 3 4
                  ((void *)0)
# 77 "src/loader/vmu_native_split_controller.inc"
                      ,lock,1u,&value) || value!=0x80u) return 
# 77 "src/loader/vmu_native_split_controller.inc" 3 4
                                                               0
# 77 "src/loader/vmu_native_split_controller.inc"
                                                                    ;



    do { if(!split_controller_word((0xa05f6c18UL),&value) || value!=(0u)) return 
# 81 "src/loader/vmu_native_split_controller.inc" 3 4
   0
# 81 "src/loader/vmu_native_split_controller.inc"
   ; } while(0);
    do { if(!split_controller_word((0xa05f6c10UL),&value) || value!=(0u)) return 
# 82 "src/loader/vmu_native_split_controller.inc" 3 4
   0
# 82 "src/loader/vmu_native_split_controller.inc"
   ; } while(0);
    do { if(!split_controller_word((0xa05f6c14UL),&value) || value!=(1u)) return 
# 83 "src/loader/vmu_native_split_controller.inc" 3 4
   0
# 83 "src/loader/vmu_native_split_controller.inc"
   ; } while(0);

    const uint32_t shift=kui_vmu_native_manager_shift(config.driver.family);
    do { if(!split_controller_word((manager+0xfc0u-shift),&value) || value!=(1u)) return 
# 86 "src/loader/vmu_native_split_controller.inc" 3 4
   0
# 86 "src/loader/vmu_native_split_controller.inc"
   ; } while(0);
    do { if(!split_controller_word((manager+0x10b0u-shift),&value) || value!=(source|0xa0000000UL)) return 
# 87 "src/loader/vmu_native_split_controller.inc" 3 4
   0
# 87 "src/loader/vmu_native_split_controller.inc"
   ; } while(0);
    do { if(!split_controller_word((manager+0x10b4u-shift),&value) || value!=(bank)) return 
# 88 "src/loader/vmu_native_split_controller.inc" 3 4
   0
# 88 "src/loader/vmu_native_split_controller.inc"
   ; } while(0);
    do { if(!split_controller_word((manager+0x10b8u-shift),&value) || value!=(bank)) return 
# 89 "src/loader/vmu_native_split_controller.inc" 3 4
   0
# 89 "src/loader/vmu_native_split_controller.inc"
   ; } while(0);
    do { if(!split_controller_word((manager+0x10c4u-shift),&value) || value!=(0u)) return 
# 90 "src/loader/vmu_native_split_controller.inc" 3 4
   0
# 90 "src/loader/vmu_native_split_controller.inc"
   ; } while(0);
    do { if(!split_controller_word((manager+0x10f4u-shift),&value) || value!=(0xa05f6c00UL)) return 
# 91 "src/loader/vmu_native_split_controller.inc" 3 4
   0
# 91 "src/loader/vmu_native_split_controller.inc"
   ; } while(0);

    unsigned at=0u,ports=0u,count=0u;
    while(at<32u) {
        uint32_t control;
        if(!split_controller_word((source+at*4u)|0xa0000000UL,&control)) return 
# 96 "src/loader/vmu_native_split_controller.inc" 3 4
                                                                                       0
# 96 "src/loader/vmu_native_split_controller.inc"
                                                                                            ;
        controller_pair.snapshot[at]=control;
        if(control==0x700UL) {++at;continue;}
        unsigned words=control&255u,width=3u+words;
        if((control&~0x800300ffUL) || words>1u ||
           width>32u -at || count==4u) return 
# 101 "src/loader/vmu_native_split_controller.inc" 3 4
                                                                        0
# 101 "src/loader/vmu_native_split_controller.inc"
                                                                             ;
        for(unsigned j=1u;j<width;j++) if(!split_controller_word(
            (source+(at+j)*4u)|0xa0000000UL,&controller_pair.snapshot[at+j])) return 
# 103 "src/loader/vmu_native_split_controller.inc" 3 4
                                                                                            0
# 103 "src/loader/vmu_native_split_controller.inc"
                                                                                                 ;
        uint32_t rx=controller_pair.snapshot[at+1u],header=controller_pair.snapshot[at+2u];
        unsigned port=(control>>16)&3u,command=header&255u;
        uint32_t endpoint=0x00002000UL|(port<<14)|(port<<22);
        
# 107 "src/loader/vmu_native_split_controller.inc" 3 4
       _Bool 
# 107 "src/loader/vmu_native_split_controller.inc"
            query=!words && (command==1u || command==2u) && header==(endpoint|command);
        
# 108 "src/loader/vmu_native_split_controller.inc" 3 4
       _Bool 
# 108 "src/loader/vmu_native_split_controller.inc"
            condition=words==1u && header==(endpoint|0x01000009UL) &&
            controller_pair.snapshot[at+3u]==0x01000000UL;
        uint32_t expected=config.layout.rx_slots[bank*24u+port*6u];
        if((!query && !condition) || (ports&(1u<<port)) || !expected || rx!=physical(expected))
            return 
# 112 "src/loader/vmu_native_split_controller.inc" 3 4
                  0
# 112 "src/loader/vmu_native_split_controller.inc"
                       ;
        ports|=1u<<port;++count;at+=width;
        if(control&0x80000000UL) {
            if(!(ports&1u)) return 
# 115 "src/loader/vmu_native_split_controller.inc" 3 4
                                  0
# 115 "src/loader/vmu_native_split_controller.inc"
                                       ;
            controller_pair.source=source;controller_pair.bank=bank;controller_pair.words=at;
            controller_pair.count=0u;controller_pair.parent=4u;
            state.source=source;state.submit_sr=f->sr;
            __asm__ volatile("":::"memory");
            state.pending=1u;++state.submitted;
            __asm__ volatile("":::"memory");
            controller_pair.pending=NATIVE_CONTROLLER_CAPTURED;
            return 
# 123 "src/loader/vmu_native_split_controller.inc" 3 4
                  1
# 123 "src/loader/vmu_native_split_controller.inc"
                      ;
        }
    }
    return 
# 126 "src/loader/vmu_native_split_controller.inc" 3 4
          0
# 126 "src/loader/vmu_native_split_controller.inc"
               ;
}






static void __attribute__((noinline)) driver_restart(
    const struct kui_vmu_native_passive_frame *f) {

    if(!state.pending) return;
    uint32_t n=1u,at=(uint32_t)(uintptr_t)&state.armed,read=state.armed,expect=1u;
    if(!read) goto refuse;
    n=2u;at=(uint32_t)(uintptr_t)&state.submitted;read=state.submitted;expect=state.completed+1u;
    if(read!=expect) goto refuse;
    n=3u;at=(uint32_t)(uintptr_t)&overlay.pending;read=overlay.pending;expect=0u;
    if(read) goto refuse;
    n=4u;at=0u;expect=1u;
    if(!f) goto refuse;


    at=kui_vmu_native_pd109(config.driver.family)?13u:12u;
    read=(kui_vmu_native_pd109(config.driver.family)?(f)->r13:(f)->r12);



    if(read!=1u) goto refuse;
    at=14u;read=f->r14;expect=config.driver.manager_cell;
    if(!ram(read,4u,4u) || physical(read)!=physical(expect)) goto refuse;
    n=5u;at=read;read=0xffffffffUL
# 156 "src/loader/vmu_native_split_controller.inc"
                               ;expect=config.driver.manager_initial;
    if(!split_controller_word(at,&read) || !ram(read,0x1100u,4u) || physical(read)!=physical(expect))
        goto refuse;
    n=6u;at=read+0xfc0u-kui_vmu_native_manager_shift(config.driver.family);read=0xffffffffUL
# 159 "src/loader/vmu_native_split_controller.inc"
                                                                                         ;expect=1u;
    if(!split_controller_word(at,&read) || read!=expect) goto refuse;
    n=7u;at=0xa05f6c18UL;read=0xffffffffUL
# 161 "src/loader/vmu_native_split_controller.inc"
                                               ;expect=0u;
    if(!split_controller_word(at,&read) || read) goto refuse;
    controller_pair.pending=NATIVE_CONTROLLER_IDLE;state.pending=0u;++state.completed;
    ++driver_restarts;return;
refuse:
    failure_witness(0x70000UL +n,at,read,expect);
    __asm__ volatile("");
}

void __attribute__((noipa)) kui_vmu_native_passive_split_submit(
    const struct kui_vmu_native_passive_frame *f) {
    if(controller_pair.pending==NATIVE_CONTROLLER_STOPPED) {
        if(controller_suspended(f,0u)) return;


        kui_vmu_native_passive_submit(f);return;
    }

    driver_restart(f);







    if(!split_controller_capture(f)) kui_vmu_native_passive_submit(f);

}
static void split_controller_prepare_complete(const struct kui_vmu_native_passive_frame *f) {
    uint32_t source=controller_pair.source;
    unsigned bank=controller_pair.bank,words=controller_pair.words;
    if(controller_pair.pending!=NATIVE_CONTROLLER_CAPTURED || bank>1u || !words ||
       words>32u || source!=state.source ||
       source!=physical(config.tx_base)+bank*0x3000u)
        do { (void)failure_witness(0x40000UL|(((0u))<<8)|((0x30u)),((source)),((words)),((32u)));fail(0x47u); } while(0);
    if(!live_plan.ready) {
        struct kui_vmu_native_runtime_snapshot snapshot;
        if(!live_boundary(f,1u,source,words*4u,&snapshot)) fail(0x47u);
    }






    unsigned at=0u,count=0u,ports=0u,nops=0u,parent=4u;
    while(at<words) {
        uint32_t control=controller_pair.snapshot[at];
        if(control==0x700UL) {++nops;++at;continue;}
        unsigned payload=control&255u,width=payload+3u,port=(control>>16)&3u;
        if((control&~0x800300ffUL) || payload>1u || width>words-at ||
           count==4u || (ports&(1u<<port)))
            do { (void)failure_witness(0x40000UL|(((at))<<8)|((0x32u)),((source+at*4u)),((control)),((0u)));fail(0x47u); } while(0);
        uint32_t header=controller_pair.snapshot[at+2u],rx=controller_pair.snapshot[at+1u];
        uint32_t endpoint=0x00002000UL|(port<<14)|(port<<22);
        unsigned command=header&255u;
        if(payload? (header!=(endpoint|0x01000009UL) ||
                    controller_pair.snapshot[at+3u]!=0x01000000UL):
                   ((command!=1u && command!=2u) || header!=(endpoint|command)))
            do { (void)failure_witness(0x40000UL|(((at))<<8)|((0x33u)),((source+(at+2u)*4u)),((header)),((endpoint)));fail(0x47u); } while(0);
        unsigned slot=bank*24u+port*6u;
        uint32_t expected=config.runtime.rx_slots[slot];
        if(!expected || rx!=physical(expected) || expected!=config.layout.rx_slots[slot])
            do { (void)failure_witness(0x40000UL|(((slot))<<8)|((0x34u)),((source+(at+1u)*4u)),((rx)),((physical(expected))));fail(0x47u); } while(0);
        controller_pair.frames[count].rx=rx;controller_pair.frames[count].header=header;
        if(!port) parent=count;
        ++count;ports|=1u<<port;at+=width;
        if(control&0x80000000UL) {
            if(at!=words || parent==4u)
                do { (void)failure_witness(0x40000UL|(((at))<<8)|((0x35u)),((source+at*4u)),((at)),((words)));fail(0x47u); } while(0);
            controller_pair.count=count;controller_pair.nops=nops;controller_pair.parent=parent;
            state.bytes=words*4u;state.descriptors=count;state.nops=nops;
            state.first_rx=controller_pair.frames[0].rx;state.rx_slots=live_plan.nonzero;
            ++overlay.stats.prepared;controller_pair.pending=NATIVE_CONTROLLER_PREPARED;
            return;
        }
    }
    do { (void)failure_witness(0x40000UL|(((at))<<8)|((0x36u)),((source+at*4u)),((at)),((words)));fail(0x47u); } while(0);
}
# 2725 "src/loader/vmu_native_passive.c" 2
static 
# 2725 "src/loader/vmu_native_passive.c" 3 4
      _Bool 
# 2725 "src/loader/vmu_native_passive.c"
           controller_complete(const struct kui_vmu_native_passive_frame *f) {

    if(controller_pair.pending!=NATIVE_CONTROLLER_PREPARED)
        do { (void)failure_witness(0x40000UL|(((0u))<<8)|((1u)),(((uint32_t)(uintptr_t)&controller_pair.pending)),((controller_pair.pending)),((NATIVE_CONTROLLER_PREPARED)));fail(0x47u); } while(0)
                                                               ;

    if(!controller_pair.pending || controller_pair.source!=state.source ||
       !controller_pair.words || controller_pair.words>32u ||
       !controller_pair.count || controller_pair.count>4u ||
       controller_pair.parent>=controller_pair.count ||
       controller_pair.words*4u!=state.bytes || controller_pair.count!=state.descriptors ||
       overlay.pending || !overlay.admitted || (!reader_only() && !durable_card.ready) || durable_card.faulted) {
        uint32_t bad=(!controller_pair.pending) | ((controller_pair.source!=state.source)<<1) |
            ((!controller_pair.words)<<2) | ((controller_pair.words>32u)<<3) |
            ((!controller_pair.count)<<4) | ((controller_pair.count>4u)<<5) |
            ((controller_pair.parent>=controller_pair.count)<<6) |
            ((controller_pair.words*4u!=state.bytes)<<7) | ((controller_pair.count!=state.descriptors)<<8) |
            ((!!overlay.pending)<<9) | ((!overlay.admitted)<<10) | ((!durable_card.ready)<<11) |
            ((!!durable_card.faulted)<<12);
        do { (void)failure_witness(0x40000UL|(((0u))<<8)|((1u)),(((uint32_t)(uintptr_t)&controller_pair)),((bad)),((0u)));fail(0x47u); } while(0);
    }



    for(unsigned i=0;i<controller_pair.words;i++) {
        uint32_t value,address=(state.source+i*4u)|0xa0000000UL;
        if(!read_value(
# 2751 "src/loader/vmu_native_passive.c" 3 4
                      ((void *)0)
# 2751 "src/loader/vmu_native_passive.c"
                          ,address,4u,&value))
            do { (void)failure_witness(0x40000UL|(((i))<<8)|((2u)),((address)),((0xffffffffUL
# 2752 "src/loader/vmu_native_passive.c"
           )),((controller_pair.snapshot[i])));fail(0x47u); } while(0);
        if(value!=controller_pair.snapshot[i])
            do { (void)failure_witness(0x40000UL|(((i))<<8)|((3u)),((address)),((value)),((controller_pair.snapshot[i])));fail(0x47u); } while(0);
    }
    uint32_t parent_response=0u;
    
# 2757 "src/loader/vmu_native_passive.c" 3 4
   _Bool 
# 2757 "src/loader/vmu_native_passive.c"
        held=
# 2757 "src/loader/vmu_native_passive.c" 3 4
             0
# 2757 "src/loader/vmu_native_passive.c"
                  ;



    for(unsigned i=0;i<controller_pair.count;i++) {
        uint32_t response,function;uint32_t rx=controller_pair.frames[i].rx;
        unsigned port=(controller_pair.frames[i].header>>14)&3u;
        unsigned command=controller_pair.frames[i].header&255u;
        unsigned code=command==1u?5u:command==2u?6u:8u;
        unsigned words=command==1u?28u:command==2u?48u:3u;
        uint32_t address=rx|0xa0000000UL;
        if(!read_value(
# 2768 "src/loader/vmu_native_passive.c" 3 4
                      ((void *)0)
# 2768 "src/loader/vmu_native_passive.c"
                          ,address,4u,&response))
            do { (void)failure_witness(0x40000UL|(((i))<<8)|((4u)),((address)),((0xffffffffUL
# 2769 "src/loader/vmu_native_passive.c"
           )),((0u)));fail(0x47u); } while(0);
        if(response!=0xffffffffUL
# 2770 "src/loader/vmu_native_passive.c"
                              ) {
            unsigned actual=response&255u;
            if(port && command!=9u && (actual==0xfcu || actual==0xfdu || actual==0xfeu)) {



                uint32_t expected=0x00200000UL|(port<<14)|(port<<22)|actual;
                if(response!=expected) do { (void)failure_witness(0x40000UL|(((i))<<8)|((5u)),((address)),((response)),((expected)));fail(0x47u); } while(0);
            } else {
                uint32_t expected=(words<<24)|0x00200000UL|(port<<14)|(port<<22)|code;
                if((response&0xffe0ffffUL)!=expected)
                    do { (void)failure_witness(0x40000UL|(((i))<<8)|((6u)),((address)),((response)),((expected)));fail(0x47u); } while(0);
                if(!read_value(
# 2782 "src/loader/vmu_native_passive.c" 3 4
                              ((void *)0)
# 2782 "src/loader/vmu_native_passive.c"
                                  ,address+4u,4u,&function))
                    do { (void)failure_witness(0x40000UL|(((i))<<8)|((7u)),((address+4u)),((0xffffffffUL
# 2783 "src/loader/vmu_native_passive.c"
                   )),((command==9u?0x01000000UL:1u)));fail(0x47u); } while(0);

                if(command==9u?function!=0x01000000UL:
                   (!function || (!port && !(function&0x01000000UL))))



                    do { (void)failure_witness(0x40000UL|(((i))<<8)|((8u)),((address+4u)),((function)),((command==9u?0x01000000UL:1u)));fail(0x47u); } while(0);
            }
        } else if(!port) do { (void)failure_witness(0x40000UL|(((i))<<8)|((9u)),((address)),((response)),((0u)));fail(0x47u); } while(0);
        if(i==controller_pair.parent) {

            const uint32_t occupied=(uint32_t)2u<<16;
            if(!reader_only() && (response&occupied))
                do { (void)failure_witness(0x40000UL|(((i))<<8)|((10u)),((address)),((response)),((response&~occupied)));fail(0x47u); } while(0);
            parent_response=response;




            if((kui_vmu_native_caller_level_server(config.driver.family)

                || reader_only()

               ) && command==9u) {




                uint32_t controls;
                if(!read_value(
# 2813 "src/loader/vmu_native_passive.c" 3 4
                              ((void *)0)
# 2813 "src/loader/vmu_native_passive.c"
                                  ,address+8u,4u,&controls))
                    do { (void)failure_witness(0x40000UL|(((i))<<8)|((12u)),((address+8u)),((0xffffffffUL
# 2814 "src/loader/vmu_native_passive.c"
                   )),((0u)));fail(0x47u); } while(0);
                held=held_report_gesture(controls);



            }
        }
        if(!i) state.first_response=response;
        state.last_response=response;
    }
    if(!controller_context_valid(f,1u)) {
        if(!controller_shutdown_valid(f)) fail(0x47u);


        controller_pair.pending=NATIVE_CONTROLLER_STOPPED;state.pending=0u;++state.completed;
        return 
# 2829 "src/loader/vmu_native_passive.c" 3 4
              0
# 2829 "src/loader/vmu_native_passive.c"
                   ;
    }
# 2841 "src/loader/vmu_native_passive.c"
    uint8_t *parent=readonly_rx(controller_pair.frames[controller_pair.parent].rx,1024u);
    if(!parent) do { (void)failure_witness(0x40000UL|(((controller_pair.parent))<<8)|((11u)),((controller_pair.frames[controller_pair.parent].rx)),((0u)),((1024u)));fail(0x47u); } while(0)
                                                                   ;

    if(!reader_only()) {
        ((volatile uint8_t *)parent)[2]=(uint8_t)((parent_response>>16)|2u);
        ++overlay.stats.advertisements;
    }





    ++overlay.stats.completed;
    controller_pair.pending=0u;state.pending=0u;++state.completed;state.error=0u;

    toy_suite_finish_gesture(held);




    state.proof=durable_card.commits!=0u;



    return 
# 2866 "src/loader/vmu_native_passive.c" 3 4
          1
# 2866 "src/loader/vmu_native_passive.c"
              ;
}



void kui_vmu_native_passive_submit(const struct kui_vmu_native_passive_frame *f) {

    if(controller_pair.pending==NATIVE_CONTROLLER_STOPPED && controller_suspended(f,0u)) return;





    kui_vmu_native_trace_point(0x10u,f,state.submitted,state.completed);
    struct kui_vmu_native_profile_span span;
    if((!0 && !0 && !1 && config.diagnostics==KUI_VMU_NATIVE_DIAGNOSTICS_PROFILE))
        diagnostic_pair_begin(&span,f,KUI_VMU_NATIVE_PROFILE_SUBMIT);


    if(!state.armed || state.pending || state.submitted!=state.completed || !f || !stack_valid()) fail(1u);






    state.submit_sr=f->sr;

    if(!installed_hooks_valid()) fail(0x45u);

    if(!ram(f->r14,4u,4u) || physical(f->r14)!=physical(config.driver.manager_cell) ||
       (kui_vmu_native_pd109(config.driver.family)?(f)->r13:(f)->r12)!=1u) fail(2u);
    if(!poll_lease_valid()) fail(3u);

    if(kui_vmu_native_passive_resume!=config.driver.resume) {
        (void)failure_witness(0x50004UL,(uint32_t)(uintptr_t)&kui_vmu_native_passive_resume,
            kui_vmu_native_passive_resume,config.driver.resume);fail(3u);
    }
    if(kui_vmu_native_passive_consumer!=config.driver.consumer) {
        (void)failure_witness(0x50005UL,(uint32_t)(uintptr_t)&kui_vmu_native_passive_consumer,
            kui_vmu_native_passive_consumer,config.driver.consumer);fail(3u);
    }







    uint32_t source;
    if(!read_value(
# 2916 "src/loader/vmu_native_passive.c" 3 4
                  ((void *)0)
# 2916 "src/loader/vmu_native_passive.c"
                      ,0xa05f6c04UL,4u,&source) || source!=physical(source) ||
       !ram(source,0x3000u,32u)) fail(4u);
    state.source=source;




    if(live_plan.ready && controller_pair.pending==NATIVE_CONTROLLER_IDLE &&
       !overlay.pending && state.submitted==state.completed) {
        uint32_t enabled;
        if(!controller_shutdown_mmio_read(1u,&enabled)) fail(0x46u);
        if(!enabled) {
            controller_pair.pending=NATIVE_CONTROLLER_STOPPED;
            if(controller_suspended(f,0u)) return;
        }
    }
    if(controller_prepare(f)) {
        if((!0 && !0 && !1 && config.diagnostics==KUI_VMU_NATIVE_DIAGNOSTICS_PROFILE)) {
            ++diagnostic.fast_submit;diagnostic_end(KUI_VMU_NATIVE_PROFILE_SUBMIT,&span);
        }
        kui_vmu_native_trace_point(0x1fu,f,state.submitted,state.completed);
        return;
    }

    struct kui_vmu_native_runtime_snapshot snapshot;

    if(!live_boundary(f,0u,state.source,12u,&snapshot)) fail(5u);
    kui_vmu_native_trace_point(0x11u,f,state.submitted,state.completed);



    if(!chain(snapshot.bank,
# 2947 "src/loader/vmu_native_passive.c" 3 4
                           0
# 2947 "src/loader/vmu_native_passive.c"
                                )) fail(6u);

    if(reader_only()) {


        if(!transfer_context_valid(f,snapshot.bank,0u,state.source)) fail(0x40u);
        state.rx_slots=snapshot.rx_slots_nonzero;state.pending=1u;++state.submitted;
        return;
    }




    int prepared=KUI_VMU_OVERLAY_STATE;




    state.overlay_result=(uint32_t)prepared;if(prepared) fail(21u);





    uint32_t target=issued_physical();
    if(!target) {
        state.runtime_result=0x30001UL;
        state.fault_at=(uint32_t)(uintptr_t)issued_chain_storage.bytes;state.fault_value=0u;
        state.fault_expect=config.lease.payload;fail(0x40u);
    }
    int built=kui_vmu_volatile_chain_build_address(&issued_plan,chain_frames,state.descriptors,
        state.source,state.bytes,issued_chain_storage.bytes,sizeof(issued_chain_storage.bytes),target,2u);
    if(built) {
        state.runtime_result=0x30002UL;state.fault_at=state.source;
        state.fault_value=(uint32_t)built;state.fault_expect=0u;fail(0x40u);
    }
    int verified=kui_vmu_volatile_chain_verify(&issued_plan,issued_chain_storage.bytes,sizeof(issued_chain_storage.bytes));
    if(verified) {
        state.runtime_result=0x30003UL;state.fault_at=target;
        state.fault_value=(uint32_t)verified;state.fault_expect=0u;fail(0x40u);
    }
    if(!transfer_context_valid(f,snapshot.bank,0u,state.source)) fail(0x40u);
    kui_vmu_native_trace_point(0x12u,f,state.submitted,state.completed);
    if(config.diagnostics!=KUI_VMU_NATIVE_DIAGNOSTICS_RAW_CHAIN) write_mdstar(target);
    if(!transfer_context_valid(f,snapshot.bank,0u,
       config.diagnostics==KUI_VMU_NATIVE_DIAGNOSTICS_RAW_CHAIN?state.source:target)) fail(0x41u);



    state.rx_slots=snapshot.rx_slots_nonzero;state.pending=1u;

    ++state.submitted;




    if((!0 && !0 && !1 && config.diagnostics==KUI_VMU_NATIVE_DIAGNOSTICS_PROFILE)) {
        ++diagnostic.full_submit;diagnostic_end(KUI_VMU_NATIVE_PROFILE_SUBMIT,&span);
    }
    kui_vmu_native_trace_point(0x1fu,f,state.submitted,state.completed);

}
void kui_vmu_native_passive_complete(const struct kui_vmu_native_passive_frame *f) {

    if(controller_pair.pending==NATIVE_CONTROLLER_STOPPED && controller_suspended(f,1u)) return;





    kui_vmu_native_trace_point(0x20u,f,state.submitted,state.completed);
    struct kui_vmu_native_profile_span span;
    if((!0 && !0 && !1 && config.diagnostics==KUI_VMU_NATIVE_DIAGNOSTICS_PROFILE))
        diagnostic_pair_begin(&span,f,KUI_VMU_NATIVE_PROFILE_COMPLETE);


    if(!state.armed || !state.pending || state.submitted!=state.completed+1u || !f || !stack_valid()) fail(8u);



    state.complete_sr=f->sr;

    state.frame_address=(uint32_t)(uintptr_t)f;state.frame_pr=f->pr;state.frame_sr=f->sr;
    if(!installed_hooks_valid()) fail(0x45u);

    if(!poll_lease_valid()) fail(9u);


    if(controller_pair.pending==NATIVE_CONTROLLER_CAPTURED) split_controller_prepare_complete(f);
    else if(controller_pair.pending!=NATIVE_CONTROLLER_IDLE &&
            controller_pair.pending!=NATIVE_CONTROLLER_PREPARED) fail(0x47u);

    if(controller_pair.pending) {
        if(!controller_complete(f)) return;






        if(!kui_vmu_native_caller_level_server(config.driver.family) ||
           (controller_pair.frames[controller_pair.parent].header&255u)==9u)
            reader_cooperative_service();
# 3061 "src/loader/vmu_native_passive.c"
        if(!kui_vmu_native_caller_level_server(config.driver.family) ||
           (controller_pair.frames[controller_pair.parent].header&255u)==9u)
            kui_toy_cdda_consumer_heartbeat();




        if((!0 && !0 && !1 && config.diagnostics==KUI_VMU_NATIVE_DIAGNOSTICS_PROFILE))
            diagnostic_complete(&span,diagnostic_fast_gesture(),
# 3069 "src/loader/vmu_native_passive.c" 3 4
                                                               1
# 3069 "src/loader/vmu_native_passive.c"
                                                                   );
        kui_vmu_native_trace_point(0x2fu,f,state.submitted,state.completed);
        return;
    }






    struct kui_vmu_native_runtime_snapshot snapshot;

    if(reader_only()) {
        if(!live_boundary(f,1u,state.source,state.bytes,&snapshot) ||
           !chain(snapshot.bank,
# 3083 "src/loader/vmu_native_passive.c" 3 4
                               1
# 3083 "src/loader/vmu_native_passive.c"
                                   ) || !stack_valid() ||
           kui_vmu_native_passive_consumer!=config.driver.consumer) fail(0x42u);
        completion_frame=*f;
        if(!persistent_context_guard()) fail(0x43u);

        int pad_sample=-1;

        for(unsigned i=0u;i<state.descriptors;i++) {
            uint32_t response;



            if(!read_value(
# 3095 "src/loader/vmu_native_passive.c" 3 4
                          ((void *)0)
# 3095 "src/loader/vmu_native_passive.c"
                              ,receivers[i]|0xa0000000UL,4u,&response)) fail(0x44u);






            if(chain_frames[i].header==0x01002009UL &&
               chain_frames[i].payload0==0x01000000UL) {
                uint32_t function,controls;
                uint32_t address=receivers[i]|0xa0000000UL;
                pad_sample=(response&0xffe0ffffUL)==0x03200008UL &&
                    read_value(
# 3107 "src/loader/vmu_native_passive.c" 3 4
                              ((void *)0)
# 3107 "src/loader/vmu_native_passive.c"
                                  ,address+4u,4u,&function) && function==0x01000000UL &&
                    read_value(
# 3108 "src/loader/vmu_native_passive.c" 3 4
                              ((void *)0)
# 3108 "src/loader/vmu_native_passive.c"
                                  ,address+8u,4u,&controls) && held_report_gesture(controls);
            }

            if(!i) state.first_response=response;
            state.last_response=response;
        }
        if(!persistent_context_guard()) fail(0x43u);
        state.pending=0u;++state.completed;state.error=state.proof=0u;

        if(pad_sample>=0) toy_suite_finish_gesture(pad_sample!=0);







        if(pad_sample>=0) kui_toy_cdda_consumer_heartbeat();


        return;
    }
    if(issued_plan.source_physical!=state.source || issued_plan.source_bytes!=state.bytes ||
       issued_plan.frame_count!=state.descriptors || issued_plan.output_physical!=issued_physical() ||
       kui_vmu_volatile_chain_verify(&issued_plan,issued_chain_storage.bytes,sizeof(issued_chain_storage.bytes)) ||
       !(config.diagnostics==KUI_VMU_NATIVE_DIAGNOSTICS_RAW_CHAIN?
          live_boundary(f,1u,state.source,state.bytes,&snapshot):filtered_boundary(f,&snapshot)) ||
       !chain(snapshot.bank,
# 3135 "src/loader/vmu_native_passive.c" 3 4
                           1
# 3135 "src/loader/vmu_native_passive.c"
                               ) ||
       !stack_valid() ||
       kui_vmu_native_passive_consumer!=config.driver.consumer) fail(0x42u);


    kui_vmu_native_trace_point(0x21u,f,state.submitted,state.completed);
    if(config.diagnostics!=KUI_VMU_NATIVE_DIAGNOSTICS_RAW_CHAIN) write_mdstar(state.source);
    completion_frame=*f;
    if(!persistent_context_guard()) fail(0x43u);
    kui_vmu_native_trace_point(0x22u,f,state.submitted,state.completed);





    
# 3150 "src/loader/vmu_native_passive.c" 3 4
   _Bool 
# 3150 "src/loader/vmu_native_passive.c"
        capture_gesture=
# 3150 "src/loader/vmu_native_passive.c" 3 4
                        0
# 3150 "src/loader/vmu_native_passive.c"
                             ,held=
# 3150 "src/loader/vmu_native_passive.c" 3 4
                                   0
# 3150 "src/loader/vmu_native_passive.c"
                                        ;




    for(unsigned i=0;i<state.descriptors;i++) {
        uint32_t response;

        if(((chain_frames[i].header>>8)&255u)==2u) continue;

        if(!read_value(
# 3160 "src/loader/vmu_native_passive.c" 3 4
                      ((void *)0)
# 3160 "src/loader/vmu_native_passive.c"
                          ,receivers[i]|0xa0000000UL,4u,&response)) fail(12u);

        if(!physical_response_valid(i,response)) fail(0x44u);
        if(((chain_frames[i].header>>8)&255u)==32u && (chain_frames[i].header&255u)==9u &&
           (response&255u)==8u) {

            uint32_t controls;
            if(!read_value(
# 3167 "src/loader/vmu_native_passive.c" 3 4
                          ((void *)0)
# 3167 "src/loader/vmu_native_passive.c"
                              ,(receivers[i]+8u)|0xa0000000UL,4u,&controls)) fail(12u);
            held=held_report_gesture(controls);



        }
        if((!0 && !0 && !1 && config.diagnostics==KUI_VMU_NATIVE_DIAGNOSTICS_PROFILE) && ((chain_frames[i].header>>8)&255u)==32u &&
           (chain_frames[i].header&255u)==9u) {
            uint32_t controls;
            if(!read_value(
# 3176 "src/loader/vmu_native_passive.c" 3 4
                          ((void *)0)
# 3176 "src/loader/vmu_native_passive.c"
                              ,(receivers[i]+8u)|0xa0000000UL,4u,&controls)) fail(12u);



            capture_gesture=diagnostic_gesture(controls);
        }

        if(!i) state.first_response=response;
        state.last_response=response;
    }

    held_report=held?held_report+1u:0u;
    if(held_report>=180u) {



        fail(0x4fu);

    }
# 3203 "src/loader/vmu_native_passive.c"
    if(!persistent_context_guard()) fail(0x43u);





    kui_vmu_native_trace_point(0x23u,f,state.submitted,state.completed);


    int published=KUI_VMU_OVERLAY_STATE;
# 3222 "src/loader/vmu_native_passive.c"
    state.overlay_result=(uint32_t)published;if(published) fail(23u);

    if(durable_card.faulted || !persistent_context_guard()) fail(24u);





    state.pending=0u;++state.completed;state.error=0u;






    state.proof=durable_card.commits!=0u;



    kui_vmu_native_trace_point(0x2fu,f,state.submitted,state.completed);
    if((!0 && !0 && !1 && config.diagnostics==KUI_VMU_NATIVE_DIAGNOSTICS_PROFILE))
        diagnostic_complete(&span,capture_gesture,
# 3243 "src/loader/vmu_native_passive.c" 3 4
                                                 0
# 3243 "src/loader/vmu_native_passive.c"
                                                      );





    return;



}
