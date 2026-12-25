typedef int ptrdiff_t;
typedef unsigned int size_t;
typedef long int wchar_t;
typedef struct {
  long long __max_align_ll __attribute__((__aligned__(__alignof__(long long))));
  long double __max_align_ld __attribute__((__aligned__(__alignof__(long double))));
} max_align_t;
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
struct kui_loader_sd_bus {
    void *ctx;
    void (*begin)(void *ctx);
    void (*end)(void *ctx);
    void (*select)(void *ctx, _Bool selected);
    uint8_t (*transfer)(void *ctx, uint8_t data, _Bool slow);
    uint32_t (*ticks)(void *ctx);
    _Bool (*transfer_block)(void *ctx, const uint8_t *tx, uint8_t *rx,
                           size_t count, _Bool slow, uint16_t *crc_out);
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
    _Bool high_capacity;
    _Bool ready;
    _Bool slow;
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
    _Bool active;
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
    uint32_t blocks, polled, starts, kept, overruns;
    uint32_t crc_errors, token_errors, foreign;
    union {
        uint32_t repaired;
        uint32_t toy_resumed_blocks;
    };
    uint32_t ahead;
    uint32_t deferred;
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
    struct kui_sci_stream_stats stats;
};
enum kui_sci_stream_result kui_sci_stream_open(const struct kui_loader_sd *card,
    uint8_t *area0, uint8_t *area1, _Bool unknown);
enum kui_sci_stream_result kui_sci_stream_fetch(uint32_t lba, uint32_t token_limit, _Bool polled);
_Bool kui_sci_stream_busy(void);
_Bool kui_sci_stream_ready(uint32_t lba);
void kui_sci_stream_token_budget(_Bool bounded);
_Bool kui_sci_stream_token_pending(void);
enum kui_sci_stream_result kui_sci_stream_poll(_Bool interrupt);
enum kui_sci_stream_result kui_sci_stream_wait(void);
const uint8_t *kui_sci_stream_take(uint32_t lba, enum kui_sci_stream_result *result);
void kui_sci_stream_discard(void);
enum kui_sci_stream_result kui_sci_stream_stop(void);
const struct kui_sci_stream_stats *kui_sci_stream_stats(void);
enum kui_loader_sd_result kui_sci_sd_acquire(void);
void kui_sci_sd_release(void);
struct kui_sci_sd_port {
    uint32_t work, mode;
    uint16_t data;
    uint8_t smr, brr, scr, ptr, standby;
    _Bool acquired, fault, slow;
};
const struct kui_loader_sd_bus *kui_sci_sd_bus(void);
_Bool kui_sci_sd_healthy(void);
_Bool kui_sci_sd_faulted(void);
static void settle(unsigned n) {
    __asm__ __volatile__("1: dt %0\n\tbf 1b" : "+r"(n) : : "t", "memory");
}
static uint32_t physical(const void *area) { return (uint32_t)(uintptr_t)area & 0x1fffffffUL; }
static void purge(const void *area, unsigned bytes) {
    for(uintptr_t p = (uintptr_t)area; p < (uintptr_t)area + bytes; p += 32u)
        __asm__ __volatile__("ocbp @%0" : : "r"(p) : "memory");
}
static void fence(const void *area) {
    (void)*(volatile uint32_t *)(((uintptr_t)area & 0x1fffffffUL) | 0xa0000000UL);
}
typedef uint32_t alias_word __attribute__((__may_alias__));
enum { CLOSED, PAUSED, DMA=2u, LOST, RESUME
    , TOKEN_WAIT
    , STOP_WAIT, START_WAIT
};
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
int32_t kui_gd_service_dispatch(struct kui_gd_service *, uint32_t r4,
    uint32_t r5, uint32_t r6, uint32_t r7);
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
    _Bool scrambled;
    _Bool cd_image;
    _Bool compressed;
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
_Bool kui_game_image_name_supported(const char *name);
const char *kui_game_image_format_name(enum kui_game_image_format format);
enum kui_game_result kui_game_image_audio_info(const struct kui_game_image *image,
    struct kui_game_audio_info *out);
enum kui_game_result kui_game_image_check(const struct kui_game_image *image,
    uint32_t lba, uint32_t count, enum kui_game_sector_format format);
enum kui_game_result kui_game_image_read(const struct kui_game_image *image,
    uint32_t lba, uint32_t count, enum kui_game_sector_format format,
    void *out, size_t size);
const char *kui_game_result_name(enum kui_game_result result);
enum kui_storage_transport {
    KUI_STORAGE_SCIF = 0,
    KUI_STORAGE_SCI = 1,
    KUI_STORAGE_IDE = 2,
    KUI_STORAGE_AUTO = 3
};
enum kui_retail_reader { KUI_RETAIL_READER_STANDARD, KUI_RETAIL_READER_ASYNC,
    KUI_RETAIL_READER_ASYNC_EAGER };
typedef signed char __int8_t;
typedef unsigned char __uint8_t;
typedef short int __int16_t;
typedef short unsigned int __uint16_t;
typedef long int __int32_t;
typedef long unsigned int __uint32_t;
typedef long long int __int64_t;
typedef long long unsigned int __uint64_t;
typedef signed char __int_least8_t;
typedef unsigned char __uint_least8_t;
typedef short int __int_least16_t;
typedef short unsigned int __uint_least16_t;
typedef long int __int_least32_t;
typedef long unsigned int __uint_least32_t;
typedef long long int __int_least64_t;
typedef long long unsigned int __uint_least64_t;
typedef long long int __intmax_t;
typedef long long unsigned int __uintmax_t;
typedef int __intptr_t;
typedef unsigned int __uintptr_t;
typedef unsigned int wint_t;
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
typedef __uint32_t __mode_t;
__extension__ typedef long long _off64_t;
typedef _off_t __off_t;
typedef _off64_t __loff_t;
typedef long __key_t;
typedef long _fpos_t;
typedef unsigned int __size_t;
typedef signed int _ssize_t;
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
typedef unsigned long __ULong;

typedef struct {
    void* owner;
    int nest;
    volatile int lock;
} __newlib_recursive_lock_t;
typedef volatile int __newlib_lock_t;
typedef unsigned long int _COND_T;
typedef __newlib_lock_t _LOCK_T;
typedef __newlib_recursive_lock_t _LOCK_RECURSIVE_T;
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
struct _atexit {
 struct _atexit *_next;
 int _ind;
 void (*_fns[32])(void);
        struct _on_exit_args _on_exit_args;
};
struct __sbuf {
 unsigned char *_base;
 int _size;
};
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
typedef struct __sFILE __FILE;
extern __FILE __sf[3];
struct _glue
{
  struct _glue *_next;
  int _niobs;
  __FILE *_iobs;
};
extern struct _glue __sglue;
struct _rand48 {
  unsigned short _seed[3];
  unsigned short _mult[3];
  unsigned short _add;
};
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
        } _reent;
    } _new;
  void (**_sig_func)(int);
};
extern struct _reent *_impure_ptr ;
extern struct _reent _impure_data ;
extern struct _atexit *__atexit;
extern struct _atexit __atexit0;
extern void (*__stdio_exit_handler) (void);
void _reclaim_reent (struct _reent *);
extern int _fwalk_sglue (struct _reent *, int (*)(struct _reent *, __FILE *),
    struct _glue *);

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
char *_strdup_r (struct _reent *, const char *);
char *_strndup_r (struct _reent *, const char *, size_t);
char * _strerror_r (struct _reent *, int, int, int *);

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
_Static_assert(160 == 160 &&
    160 == 160,
    "The native map record must match both decoder admission and resident capacity");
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
    union kui_retail_slot slots[160];
};
enum kui_game_result kui_retail_manifest_validate(const struct kui_retail_manifest *);
enum kui_game_result kui_retail_manifest_encode(const struct kui_retail_manifest *,
    uint8_t out[4096u]);
enum kui_game_result kui_retail_manifest_encode_capacity(const struct kui_retail_manifest *,
    uint8_t out[4096u], uint32_t async_slots);
enum kui_game_result kui_retail_manifest_decode(
    const uint8_t wire[4096u], struct kui_retail_manifest *);
uint32_t kui_retail_crc32(uint32_t previous, const void *, size_t);
typedef int (*kui_retail_read_block)(void *, uint32_t, uint8_t[512]);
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
_Static_assert(__builtin_offsetof (struct kui_retail_image, block) % 32u == 0,
               "retail sector must begin on its own cache line");
enum kui_game_result kui_retail_image_init(struct kui_retail_image *,
    const struct kui_retail_manifest *, kui_retail_read_block, void *);
enum kui_game_result kui_retail_image_check(const struct kui_retail_manifest *,
    uint32_t lba, uint32_t count, enum kui_game_sector_format);
enum kui_game_result kui_retail_image_check_validated(const struct kui_retail_manifest *,
    uint32_t lba, uint32_t count, enum kui_game_sector_format);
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
    struct kui_retail_gd_diagnostics diag;
};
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
int32_t kui_retail_gd_dispatch(struct kui_retail_gd *, uint32_t r4,
    uint32_t r5, uint32_t r6, uint32_t r7);
void kui_retail_gd_progress(struct kui_retail_gd *, uint32_t sectors, uint32_t error);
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
enum kui_loader_sd_result kui_retail_sd_init(struct kui_loader_sd *card);
enum kui_loader_sd_result kui_retail_sd_adopt(struct kui_loader_sd *card,
    const struct kui_loader_sd *prepared);
enum kui_loader_sd_result kui_retail_sd_read_run(struct kui_loader_sd *card,
    struct kui_loader_sd_stream *stream, uint32_t lba, uint32_t available,
    uint8_t out[512]);
enum kui_loader_sd_result kui_retail_sd_acquire(void);
void kui_retail_sd_release(void);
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
    _Bool (*dma_busy)(void *);
    void (*prepare)(void *);
    uint64_t (*now_us)(void *);
    void (*pause)(void *);
    _Bool (*activate)(void *);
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
    _Bool ready, lba48, write_cache, flush_supported;
    enum kui_ata_error error;
    uint64_t read_next_lba;
    uint8_t read_remaining, read_previous;
    _Bool read_active;
};
_Bool kui_ata_init(struct kui_ata *, const struct kui_ata_bus *);
_Bool kui_ata_read(struct kui_ata *, uint64_t lba, uint32_t count, void *data);
_Bool kui_ata_write(struct kui_ata *, uint64_t lba, uint32_t count, const void *data);
_Bool kui_ata_sync(struct kui_ata *);
_Bool kui_ata_read_run(struct kui_ata *, uint64_t lba, uint32_t available, void *data);
_Bool kui_ata_read_stop(struct kui_ata *);
void kui_ata_shutdown(struct kui_ata *);
const struct kui_ata_bus *kui_ata_native_bus(void);
struct kui_retail_storage {
    uint32_t transport;
    union { struct kui_loader_sd sd; struct kui_ata ata; } device;
    struct kui_loader_sd_stream stream;
};
static inline __attribute__((always_inline)) enum kui_loader_sd_result kui_retail_storage_init(struct kui_retail_storage *, uint32_t transport);
static inline __attribute__((always_inline)) enum kui_loader_sd_result kui_retail_storage_adopt(struct kui_retail_storage *, const struct kui_retail_storage *);
static inline __attribute__((always_inline)) enum kui_loader_sd_result kui_retail_storage_acquire(struct kui_retail_storage *);
static inline __attribute__((always_inline)) enum kui_loader_sd_result kui_retail_storage_read_run(struct kui_retail_storage *, uint32_t lba, uint32_t available, uint8_t out[512]);
static inline __attribute__((always_inline)) enum kui_loader_sd_result kui_retail_storage_stop(struct kui_retail_storage *);
static inline __attribute__((always_inline)) void kui_retail_storage_release(struct kui_retail_storage *);
static inline __attribute__((always_inline)) uint64_t kui_retail_storage_blocks(const struct kui_retail_storage *);
static inline __attribute__((always_inline)) const char *kui_retail_storage_name(uint32_t transport);
_Static_assert(1 >= KUI_STORAGE_SCIF &&
               1 <= KUI_STORAGE_IDE, "resident transport");
static inline uint32_t selected(const struct kui_retail_storage *s) {
    (void)s;
    return 1;
}
static inline _Bool supported(uint32_t transport) {
    return transport == 1;
}
static inline __attribute__((always_inline)) const char *kui_retail_storage_name(uint32_t transport) {
    (void)transport;
    return "SCI MICROSD";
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
        s->device.sd.ready = 0; r = KUI_LOADER_SD_TIMEOUT;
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
        s->device.sd.ready = 0;
        return KUI_LOADER_SD_TIMEOUT;
    }
    return r;
}
static inline __attribute__((always_inline)) void kui_retail_storage_release(struct kui_retail_storage *s) {
    if(selected(s) == KUI_STORAGE_SCIF) kui_retail_sd_release();
    else if(selected(s) == KUI_STORAGE_SCI) kui_sci_sd_release();
}
struct retail_display_state { uint32_t regs[14]; };
void retail_display_capture(struct retail_display_state *);
void retail_display_restore(const struct retail_display_state *);
void retail_display_line(const char *);
void retail_display_hex(const char *, uint32_t);
void retail_display_values(const char *legend, const uint32_t *values, unsigned count);
void retail_display_progress(uint32_t, uint32_t);
void retail_display_pause(uint32_t frames);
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
enum kui_armada_ce_vmu_loan_result kui_retail_async_vmu_loan_begin(
    struct kui_loader_sd *copied_card);
enum kui_armada_ce_vmu_loan_result kui_retail_async_vmu_loan_end(_Bool healthy);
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
enum kui_vmu_native_async_loan_result kui_retail_native_async_loan_begin(
    struct kui_loader_sd *copied_card);
enum kui_vmu_native_async_loan_result kui_retail_native_async_loan_end(_Bool healthy);
struct kui_retail_async_stats {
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
};
struct kui_retail_async_shared {
    struct kui_retail_gd service;
    struct kui_retail_storage card;
    struct retail_display_state display;
    struct kui_sci_stream_state stream;
    struct kui_sci_sd_port port;
};
struct kui_retail_async_region {
    uint32_t vector100[8];
    uint8_t area0[544u] __attribute__((aligned(32)));
    union { struct kui_retail_async engine; uint8_t gap_a[0x300u - 0x240u]; };
    uint32_t vector400[8];
    union { struct kui_retail_async_shared shared; uint8_t gap_b[0x500u - 0x320u]; };
    uint32_t vector600[16];
    uint8_t area1[544u] __attribute__((aligned(32)));
};
_Static_assert(__builtin_offsetof (struct kui_retail_async_region, area0) == 0x20u, "area0");
_Static_assert(__builtin_offsetof (struct kui_retail_async_region, engine) == 0x240u, "engine");
_Static_assert(__builtin_offsetof (struct kui_retail_async_region, vector400) == 0x300u, "vector 0x400");
_Static_assert(__builtin_offsetof (struct kui_retail_async_region, shared) == 0x320u, "shared");
_Static_assert(__builtin_offsetof (struct kui_retail_async_region, vector600) == 0x500u, "vector 0x600");
_Static_assert(__builtin_offsetof (struct kui_retail_async_region, area1) == 0x540u, "area1");
_Static_assert(sizeof(struct kui_retail_async) <= 0xc0u, "engine fits gap A");
_Static_assert(__builtin_offsetof (struct kui_retail_async, release) == 0 &&
               __builtin_offsetof (struct kui_retail_async_release, armed) == 8u &&
               __builtin_offsetof (struct kui_retail_async_release, depth) == 12u &&
               __builtin_offsetof (struct kui_retail_async_release, pending) == 16u &&
               __builtin_offsetof (struct kui_retail_async_release, rehooks) == 40u &&
               __builtin_offsetof (struct kui_retail_async_release, released) == 44u,
               "release frame offsets used by retail_resident.S");
_Static_assert(sizeof(struct kui_retail_async_shared) <= 0x1e0u, "shared fits gap B");
typedef struct kui_retail_async_region kui_retail_async_region_type;
extern kui_retail_async_region_type *kui_retail_async_region_storage;
void kui_retail_async_init(const struct kui_retail_manifest *);
void kui_retail_async_call(uint32_t function);
_Bool kui_retail_native_demand_wake(void);
void kui_retail_async_after(uint32_t function, int32_t result);
uint32_t kui_retail_async_irq(void);
void kui_retail_release_100(void);
void kui_retail_release_400(void);
void kui_retail_release_600(void);
void kui_retail_rehook(void);
struct __attribute__((__may_alias__)) toy_resume_meta {
    uint32_t token, lost;
};
_Static_assert(516u +sizeof(struct toy_resume_meta)<=544u,
    "Toy resume metadata must fit outside the wire bytes");
static inline uint8_t *resume_area(unsigned area) {
    uintptr_t p=(uintptr_t)((*kui_retail_async_region_storage).shared.stream).area[area];
    p=(p&0x1fffffffUL)|0xa0000000UL;
    return (uint8_t *)p;
}
static inline volatile struct toy_resume_meta *resume_meta(unsigned area) {
    return (volatile struct toy_resume_meta *)(void *)(resume_area(area)+516u);
}
static inline _Bool resume_admitted(unsigned area) {
    uint32_t token=(*kui_retail_async_region_storage).engine.token;
    return token && (((*kui_retail_async_region_storage).shared.stream).toy_suite_active&8u) &&
        resume_meta(area)->token==token;
}
static uint8_t byte(uint8_t value) { return ((*kui_retail_async_region_storage).shared.stream).card->bus.transfer(((*kui_retail_async_region_storage).shared.stream).card->bus.ctx, value, 0); }
static void select(_Bool selected) { ((*kui_retail_async_region_storage).shared.stream).card->bus.select(((*kui_retail_async_region_storage).shared.stream).card->bus.ctx, selected); }
static uint32_t reverse(uint32_t x) {
    uint32_t t = (x ^ (x >> 1)) & 0x55555555UL;
    x ^= t ^ (t << 1);
    t = (x ^ (x >> 2)) & 0x33333333UL;
    x ^= t ^ (t << 2);
    t = (x ^ (x >> 4)) & 0x0f0f0f0fUL;
    return x ^ t ^ (t << 4);
}
static inline uint16_t crc16(uint16_t crc, uint8_t data) {
    uint32_t x = (crc >> 8) ^ data;
    x ^= x >> 4;
    return (uint16_t)((crc << 8) ^ (x << 12) ^ (x << 5) ^ x);
}
static inline __attribute__((always_inline)) uint32_t toy_crc16_word(uint32_t crc, uint32_t word) {
    const int shift4=-4, shift5=5, shift12=12;
    unsigned bytes=4;
    uint32_t index, term;
    __asm__("1: swap.b %[crc],%[index]\n\t"
            "xor %[word],%[index]\n\t"
            "extu.b %[index],%[index]\n\t"
            "mov %[index],%[term]\n\t"
            "shld %[shift4],%[term]\n\t"
            "xor %[term],%[index]\n\t"
            "mov %[index],%[term]\n\t"
            "shll8 %[crc]\n\t"
            "xor %[index],%[crc]\n\t"
            "shld %[shift12],%[term]\n\t"
            "shld %[shift5],%[index]\n\t"
            "xor %[term],%[crc]\n\t"
            "xor %[index],%[crc]\n\t"
            "dt %[bytes]\n\t"
            "bf/s 1b\n\t"
            "shlr8 %[word]"
            : [crc] "+&r"(crc), [word] "+&r"(word), [bytes] "+&r"(bytes),
              [index] "=&r"(index), [term] "=&r"(term)
            : [shift4] "r"(shift4), [shift5] "r"(shift5), [shift12] "r"(shift12)
            : "t");
    return crc;
}
static uint8_t crc7(const uint8_t *p) {
    unsigned c = 0;
    for(unsigned i = 0; i < 5; ++i) for(unsigned j = 0; j < 8; ++j) {
        c <<= 1;
        if(((p[i] >> (7u - j)) ^ (c >> 7)) & 1u) c ^= 9u;
    }
    return (uint8_t)((c << 1) | 1u);
}
static _Bool healthy(void) { return kui_sci_sd_healthy(); }
static _Bool channel_idle(void) { return !((*(volatile uint32_t *)(uintptr_t)(0xffa0001cUL)) & 7u) && ((*(volatile uint32_t *)(uintptr_t)(0xffa00040UL)) & 7u) == 1u; }
enum kui_sci_stream_result kui_sci_stream_open(const struct kui_loader_sd *card,
    uint8_t *area0, uint8_t *area1, _Bool unknown) {
    ((*kui_retail_async_region_storage).shared.stream).card = card;
    ((*kui_retail_async_region_storage).shared.stream).area[0] = area0; ((*kui_retail_async_region_storage).shared.stream).area[1] = area1;
    ((*kui_retail_async_region_storage).shared.stream).state = unknown ? LOST : CLOSED;
    ((*kui_retail_async_region_storage).shared.stream).ready[0] = ((*kui_retail_async_region_storage).shared.stream).ready[1] = 0; ((*kui_retail_async_region_storage).shared.stream).kept = 0; ((*kui_retail_async_region_storage).shared.stream).arrived = 0;
    ((*kui_retail_async_region_storage).shared.stream).sptr = (*(volatile uint8_t *)(uintptr_t)(0xffe0001cUL));
    select(0);
    (void)byte(0xff);
    if(!healthy() || (((*kui_retail_async_region_storage).shared.stream).sptr & 0x0au) || (*(volatile uint8_t *)(uintptr_t)(0xffe00008UL)) != 0x30u || (*(volatile uint8_t *)(uintptr_t)(0xffe00004UL)) != 0)
        return KUI_SCI_STREAM_RESET;
    return KUI_SCI_STREAM_OK;
}
_Bool kui_sci_stream_busy(void) {
    return ((*kui_retail_async_region_storage).shared.stream).state == DMA;
}
_Bool kui_sci_stream_ready(uint32_t lba) { return ((*kui_retail_async_region_storage).shared.stream).arrived == lba + 1u; }
void kui_sci_stream_token_budget(_Bool bounded) {
    ((*kui_retail_async_region_storage).shared.stream).token_bounded = bounded;
    ((*kui_retail_async_region_storage).shared.stream).token_budget = 64u;
}
_Bool kui_sci_stream_token_pending(void) { return ((*kui_retail_async_region_storage).shared.stream).state == TOKEN_WAIT; }
const struct kui_sci_stream_stats *kui_sci_stream_stats(void) { return &((*kui_retail_async_region_storage).shared.stream).stats; }
void kui_sci_stream_discard(void) {
    ((*kui_retail_async_region_storage).shared.stream).ready[0] = ((*kui_retail_async_region_storage).shared.stream).ready[1] = 0; ((*kui_retail_async_region_storage).shared.stream).kept = 0; ((*kui_retail_async_region_storage).shared.stream).arrived = 0;
}
static enum kui_sci_stream_result token(uint32_t limit) {
    if(((*kui_retail_async_region_storage).shared.stream).state != TOKEN_WAIT) {
        ((*kui_retail_async_region_storage).shared.stream).token_used = 0;
        ((*kui_retail_async_region_storage).shared.stream).state = TOKEN_WAIT;
    }
    uint32_t remaining = ((*kui_retail_async_region_storage).shared.stream).token_used<limit ? limit-((*kui_retail_async_region_storage).shared.stream).token_used : 0u, run = remaining;
    if(((*kui_retail_async_region_storage).shared.stream).token_bounded && run > ((*kui_retail_async_region_storage).shared.stream).token_budget) run = ((*kui_retail_async_region_storage).shared.stream).token_budget;
    uint32_t n = 0;
    uint8_t value = 0xff;
    while(n < run) {
        value = byte(0xff);
        ++n;
        if(value != 0xff) break;
    }
    ((*kui_retail_async_region_storage).shared.stream).token_used += n;
    if(((*kui_retail_async_region_storage).shared.stream).token_bounded) ((*kui_retail_async_region_storage).shared.stream).token_budget -= n;
    if(value == 0xfe) {
        for(unsigned k = 0; k < 64u && !((*(volatile uint8_t *)(uintptr_t)(0xffe00010UL)) & 0x04u); ++k) {}
        return KUI_SCI_STREAM_OK;
    }
    if(value == 0xff && n < remaining && healthy()) {
        select(0);
        if(!healthy()) {((*kui_retail_async_region_storage).shared.stream).state = LOST; return KUI_SCI_STREAM_RESET;}
        return KUI_SCI_STREAM_PENDING;
    }
    ((*kui_retail_async_region_storage).shared.stream).state = LOST;
    ++((*kui_retail_async_region_storage).shared.stream).stats.token_errors;
    return healthy() ? KUI_SCI_STREAM_TOKEN : KUI_SCI_STREAM_RESET;
}
static uint8_t command(const uint8_t packet[6], _Bool stop) {
    for(unsigned i = 0; i < 6; ++i) (void)byte(packet[i]);
    if(stop) (void)byte(0xff);
    uint8_t value = 0xff;
    for(unsigned i = 0; i < 20u && (value & 0x80u); ++i) value = byte(0xff);
    return value;
}
static enum kui_sci_stream_result command_ready(uint32_t limit) {
    while(((*kui_retail_async_region_storage).shared.stream).token_used<limit && (!((*kui_retail_async_region_storage).shared.stream).token_bounded || ((*kui_retail_async_region_storage).shared.stream).token_budget)) {
        uint8_t value=byte(0xff);
        ++((*kui_retail_async_region_storage).shared.stream).token_used;
        if(((*kui_retail_async_region_storage).shared.stream).token_bounded) --((*kui_retail_async_region_storage).shared.stream).token_budget;
        if(!healthy()) return KUI_SCI_STREAM_RESET;
        if(value==0xffu) return KUI_SCI_STREAM_OK;
    }
    return ((*kui_retail_async_region_storage).shared.stream).token_used<limit ? KUI_SCI_STREAM_PENDING : KUI_SCI_STREAM_COMMAND;
}
static enum kui_sci_stream_result stop_card(void) {
    static const uint8_t stop[6] = {0x4c, 0, 0, 0, 0, 0x61};
    if(((*kui_retail_async_region_storage).shared.stream).state==START_WAIT) {((*kui_retail_async_region_storage).shared.stream).state=CLOSED;return KUI_SCI_STREAM_OK;}
    select(1);
    if(((*kui_retail_async_region_storage).shared.stream).state!=STOP_WAIT) {
        ((*kui_retail_async_region_storage).shared.stream).stop_failed=(command(stop,1)&~0x04u)!=0u;
        ((*kui_retail_async_region_storage).shared.stream).state=STOP_WAIT;((*kui_retail_async_region_storage).shared.stream).token_used=0u;
    }
    enum kui_sci_stream_result result=command_ready(200000u +1u);
    select(0);
    if(result==KUI_SCI_STREAM_PENDING) return result;
    (void)byte(0xff);
    if(result==KUI_SCI_STREAM_OK && ((*kui_retail_async_region_storage).shared.stream).stop_failed) result=KUI_SCI_STREAM_COMMAND;
    ((*kui_retail_async_region_storage).shared.stream).state = result == KUI_SCI_STREAM_OK ? CLOSED : LOST;
    return healthy() ? result : KUI_SCI_STREAM_RESET;
}
static enum kui_sci_stream_result start(uint32_t lba, uint32_t limit) {
    uint32_t address = ((*kui_retail_async_region_storage).shared.stream).card->high_capacity ? lba : lba << 9;
    uint8_t packet[6] = {0x52, (uint8_t)(address >> 24), (uint8_t)(address >> 16),
        (uint8_t)(address >> 8), (uint8_t)address, 0};
    packet[5] = crc7(packet);
    select(1);
    if(((*kui_retail_async_region_storage).shared.stream).state!=START_WAIT) {((*kui_retail_async_region_storage).shared.stream).state=START_WAIT;((*kui_retail_async_region_storage).shared.stream).position=lba;((*kui_retail_async_region_storage).shared.stream).token_used=0u;}
    enum kui_sci_stream_result ready=command_ready(50000u);
    if(ready!=KUI_SCI_STREAM_OK) {
        select(0);
        if(ready!=KUI_SCI_STREAM_PENDING) ((*kui_retail_async_region_storage).shared.stream).state=CLOSED;
        return ready;
    }
    ((*kui_retail_async_region_storage).shared.stream).state = LOST;
    ++((*kui_retail_async_region_storage).shared.stream).stats.starts;
    uint8_t r1 = command(packet, 0);
    if(!healthy()) return KUI_SCI_STREAM_RESET;
    ((*kui_retail_async_region_storage).shared.stream).position = lba;
    return r1 ? KUI_SCI_STREAM_COMMAND : token(limit);
}
static enum kui_sci_stream_result module_reset(void) {
    uint8_t before = (*(volatile uint8_t *)(uintptr_t)(0xffc00004UL));
    if((before & 1u) || (*(volatile uint8_t *)(uintptr_t)(0xffe00008UL)) || ((*(volatile uint8_t *)(uintptr_t)(0xffe00010UL)) & (0x40u | 0x38u)) ||
       ((*(volatile uint8_t *)(uintptr_t)(0xffe0001cUL)) & 0x8au) != 0x82u || !((*(volatile uint16_t *)(uintptr_t)(0xff800030UL)) & 0x80u)) return KUI_SCI_STREAM_RESET;
    ((*(volatile uint8_t *)(uintptr_t)(0xffc00004UL)) = (uint8_t)(before | 1u));
    _Bool stopped = 0, resumed = 0;
    for(unsigned n = 0; n < 8u && !stopped; ++n) stopped = (*(volatile uint8_t *)(uintptr_t)(0xffc00004UL)) & 1u;
    settle(64);
    ((*(volatile uint8_t *)(uintptr_t)(0xffc00004UL)) = (uint8_t)((*(volatile uint8_t *)(uintptr_t)(0xffc00004UL)) & ~1u));
    for(unsigned n = 0; n < 8u && !resumed; ++n) resumed = !((*(volatile uint8_t *)(uintptr_t)(0xffc00004UL)) & 1u);
    if(!resumed || !stopped) return KUI_SCI_STREAM_RESET;
    settle(64);
    if((*(volatile uint8_t *)(uintptr_t)(0xffe00008UL)) || (*(volatile uint8_t *)(uintptr_t)(0xffe00000UL)) || (*(volatile uint8_t *)(uintptr_t)(0xffe00004UL)) != 0xffu || (*(volatile uint8_t *)(uintptr_t)(0xffe00018UL)) ||
       ((*(volatile uint8_t *)(uintptr_t)(0xffe00010UL)) & 0xfcu) != 0x84u || ((*(volatile uint8_t *)(uintptr_t)(0xffe0001cUL)) & 0x8au) != 0x82u) {
        ((*(volatile uint8_t *)(uintptr_t)(0xffe00008UL)) = (uint8_t)(0));
        return KUI_SCI_STREAM_RESET;
    }
    return KUI_SCI_STREAM_OK;
}
static enum kui_sci_stream_result handoff(_Bool overrun) {
    select(0);
    if(!healthy() || !((*(volatile uint16_t *)(uintptr_t)(0xff800030UL)) & 0x80u)) return KUI_SCI_STREAM_RESET;
    if(overrun) {
        enum kui_sci_stream_result result = module_reset();
        if(result != KUI_SCI_STREAM_OK) return result;
    }
    ((*(volatile uint8_t *)(uintptr_t)(0xffe00008UL)) = (uint8_t)(0)); ((*(volatile uint8_t *)(uintptr_t)(0xffe00018UL)) = (uint8_t)(0)); ((*(volatile uint8_t *)(uintptr_t)(0xffe00000UL)) = (uint8_t)(0x80u)); ((*(volatile uint8_t *)(uintptr_t)(0xffe00004UL)) = (uint8_t)(0));
    settle(64);
    ((*(volatile uint8_t *)(uintptr_t)(0xffe0001cUL)) = (uint8_t)(((*kui_retail_async_region_storage).shared.stream).sptr)); ((*(volatile uint8_t *)(uintptr_t)(0xffe00008UL)) = (uint8_t)(0x30u));
    uint8_t status = (*(volatile uint8_t *)(uintptr_t)(0xffe00010UL));
    if((*(volatile uint8_t *)(uintptr_t)(0xffe00008UL)) != 0x30u || (*(volatile uint8_t *)(uintptr_t)(0xffe00000UL)) != 0x80u || (*(volatile uint8_t *)(uintptr_t)(0xffe00004UL)) != 0 ||
       (status & (0x40u | 0x38u)) || (status & 0x84u) != 0x84u) return KUI_SCI_STREAM_RESET;
    return KUI_SCI_STREAM_OK;
}
static enum kui_sci_stream_result start_dma(uint32_t area, uint32_t offset) {
    ((*(volatile uint8_t *)(uintptr_t)(0xffe0001cUL)) = (uint8_t)(0x83u));
    if(((*(volatile uint8_t *)(uintptr_t)(0xffe0001cUL)) & 0x8au) != 0x82u) return KUI_SCI_STREAM_RESET;
    for(unsigned j = 0; j < 4; ++j) ((*kui_retail_async_region_storage).shared.stream).saved[j] = (*(volatile uint32_t *)(uintptr_t)(0xffa00010UL + 4u * j));
    ((*(volatile uint8_t *)(uintptr_t)(0xffe00008UL)) = (uint8_t)(0));
    ((*(volatile uint32_t *)(uintptr_t)(0xffa0001cUL)) = (uint32_t)(0));
    ((*(volatile uint32_t *)(uintptr_t)(0xffa00010UL)) = (uint32_t)(0xffe00014UL & 0x1fffffffUL));
    ((*(volatile uint32_t *)(uintptr_t)(0xffa00014UL)) = (uint32_t)(physical(((*kui_retail_async_region_storage).shared.stream).area[area]) + offset));
    ((*(volatile uint32_t *)(uintptr_t)(0xffa00018UL)) = (uint32_t)(513u - offset));
    ((*(volatile uint32_t *)(uintptr_t)(0xffa0001cUL)) = (uint32_t)(0x4911UL));
    ((*(volatile uint8_t *)(uintptr_t)(0xffe00008UL)) = (uint8_t)(0x50u));
    ((*kui_retail_async_region_storage).shared.stream).state = DMA;
    return KUI_SCI_STREAM_OK;
}
static enum kui_sci_stream_result receive(_Bool polled) {
    uint32_t area = ((*kui_retail_async_region_storage).shared.stream).fill ^ 1u;
    if(((*kui_retail_async_region_storage).shared.stream).kept == area + 1u) {
        if(((*kui_retail_async_region_storage).shared.stream).arrived) ((*kui_retail_async_region_storage).shared.stream).kept = 0;
        else area ^= 1u;
    }
    uint8_t *p = ((*kui_retail_async_region_storage).shared.stream).area[area];
    ((*kui_retail_async_region_storage).shared.stream).fill = area;
    ((*kui_retail_async_region_storage).shared.stream).arrived = 0;
    ((*kui_retail_async_region_storage).shared.stream).ready[area] = 0;
    settle(64);
    if(polled ||
       !channel_idle()) {
        {
            for(unsigned i = 0; i < 513u; ++i) p[i] = byte(0xff);
            ((*kui_retail_async_region_storage).shared.stream).rdr[area] = byte(0xff);
        }
        select(0);
        if(!healthy()) return KUI_SCI_STREAM_RESET;
        ((*kui_retail_async_region_storage).shared.stream).wire[area] = 0;
        ((*kui_retail_async_region_storage).shared.stream).ready[area] = 1;
        ((*kui_retail_async_region_storage).shared.stream).ready_lba[area] = ((*kui_retail_async_region_storage).shared.stream).position++;
        ((*kui_retail_async_region_storage).shared.stream).arrived = ((*kui_retail_async_region_storage).shared.stream).position;
        ((*kui_retail_async_region_storage).shared.stream).state = PAUSED;
        ++((*kui_retail_async_region_storage).shared.stream).stats.polled;
        return KUI_SCI_STREAM_OK;
    }
    purge(p, 544u);
    ((*kui_retail_async_region_storage).shared.stream).wire[area] = 1;
    return start_dma(area, 0);
}
enum kui_sci_stream_result kui_sci_stream_fetch(uint32_t lba, uint32_t token_limit, _Bool polled) {
    if(((*kui_retail_async_region_storage).shared.stream).state == DMA) return KUI_SCI_STREAM_BUSY;
    enum kui_sci_stream_result result;
    if(((*kui_retail_async_region_storage).shared.stream).state==RESUME) {
        const _Bool wake=(66 == 51 || (66 == 52) || (66 == 53 || (66 == 55 || (66 == 57 || (66 >= 60 && 66 <= 66)) || (66 == 58) || (66 == 59)) || (66 == 56)) || (66 == 54)) && (*kui_retail_async_region_storage).engine.in_irq==2u;
        if(((*kui_retail_async_region_storage).shared.stream).position==lba && resume_admitted(((*kui_retail_async_region_storage).shared.stream).fill)) {
            if(!(((*kui_retail_async_region_storage).shared.stream).toy_suite_active&16u)) return KUI_SCI_STREAM_PENDING;
            uint32_t lost=resume_meta(((*kui_retail_async_region_storage).shared.stream).fill)->lost;
            if(lost && lost<=512u && !polled && channel_idle()) {
                select(1);
                result=start_dma(((*kui_retail_async_region_storage).shared.stream).fill,lost);
                if(result!=KUI_SCI_STREAM_OK) {
                    select(0);
                    ((*kui_retail_async_region_storage).shared.stream).state=LOST;
                    if(wake)return KUI_SCI_STREAM_PENDING;
                }
                return result;
            }
        }
        if(wake)return KUI_SCI_STREAM_PENDING;
    }
    _Bool pending = ((*kui_retail_async_region_storage).shared.stream).state == TOKEN_WAIT && ((*kui_retail_async_region_storage).shared.stream).position == lba;
    if(!pending) ((*kui_retail_async_region_storage).shared.stream).token_polled = polled;
    else polled = ((*kui_retail_async_region_storage).shared.stream).token_polled;
    if(pending || (((*kui_retail_async_region_storage).shared.stream).state == PAUSED && ((*kui_retail_async_region_storage).shared.stream).position == lba)) {
        select(1);
        result = token(token_limit);
        if(result != KUI_SCI_STREAM_OK) {
            if(result != KUI_SCI_STREAM_PENDING)
                ((*kui_retail_async_region_storage).shared.stream).state = LOST;
            goto framing_result;
        }
    } else {
        if(((*kui_retail_async_region_storage).shared.stream).state != CLOSED
           && !(((*kui_retail_async_region_storage).shared.stream).state==START_WAIT && ((*kui_retail_async_region_storage).shared.stream).position==lba)
           && (result = stop_card()) != KUI_SCI_STREAM_OK) goto framing_result;
        result = start(lba, token_limit);
        if(result != KUI_SCI_STREAM_OK) goto framing_result;
    }
    ((*kui_retail_async_region_storage).shared.stream).position = lba;
    result = receive(polled);
    if(result != KUI_SCI_STREAM_OK) ((*kui_retail_async_region_storage).shared.stream).state = LOST;
framing_result:
    return result;
}
static enum kui_sci_stream_result
__attribute__((noipa,section(".toy_pio_payload")))
finish(_Bool later) {
    uint32_t area = ((*kui_retail_async_region_storage).shared.stream).fill, start = physical(((*kui_retail_async_region_storage).shared.stream).area[area]), control = 0, count = 1;
    ((*kui_retail_async_region_storage).shared.stream).state = LOST;
    if((*(volatile uint32_t *)(uintptr_t)(0xffa0001cUL)) & 2u)
        for(unsigned n = 0; n < 512u && !((*(volatile uint8_t *)(uintptr_t)(0xffe00010UL)) & 0x20u); ++n) {}
    ((*(volatile uint8_t *)(uintptr_t)(0xffe00008UL)) = (uint8_t)(0));
    fence(((*kui_retail_async_region_storage).shared.stream).area[area]);
    uint32_t address = (*(volatile uint32_t *)(uintptr_t)(0xffa00014UL));
    _Bool ours = (*(volatile uint32_t *)(uintptr_t)(0xffa00010UL)) == (0xffe00014UL & 0x1fffffffUL) && address >= start &&
        address <= start + 513u;
    if(ours) {
        ((*(volatile uint32_t *)(uintptr_t)(0xffa0001cUL)) = (uint32_t)((*(volatile uint32_t *)(uintptr_t)(0xffa0001cUL)) & ~5UL));
        (void)(*(volatile uint32_t *)(uintptr_t)(0xffa0001cUL));
        fence(((*kui_retail_async_region_storage).shared.stream).area[area]);
        control = (*(volatile uint32_t *)(uintptr_t)(0xffa0001cUL)); count = (*(volatile uint32_t *)(uintptr_t)(0xffa00018UL));
        ours = (*(volatile uint32_t *)(uintptr_t)(0xffa00014UL)) == start + 513u - count;
        if(ours) {
            ((*(volatile uint32_t *)(uintptr_t)(0xffa0001cUL)) = (uint32_t)(0));
            for(unsigned i = 0; i < 4; ++i) ((*(volatile uint32_t *)(uintptr_t)(0xffa00010UL + 4u * i)) = (uint32_t)(((*kui_retail_async_region_storage).shared.stream).saved[i]));
        }
    }
    uint8_t status = (*(volatile uint8_t *)(uintptr_t)(0xffe00010UL)), tail = 0;
    if(status & 0x40u) tail = (*(volatile uint8_t *)(uintptr_t)(0xffe00014UL));
    ((*(volatile uint8_t *)(uintptr_t)(0xffe00010UL)) = (uint8_t)(status & ~(0x40u | 0x38u)));
    enum kui_sci_stream_result result = handoff(status & 0x20u);
    if(result != KUI_SCI_STREAM_OK) return result;
    if(!ours) {
        ++((*kui_retail_async_region_storage).shared.stream).stats.foreign;
        return KUI_SCI_STREAM_BUSY;
    }
    if(count || !(control & 2u) || !(status & 0x40u)) {
        if((status&0x38u)==0x20u && (((*kui_retail_async_region_storage).shared.stream).toy_suite_active&8u) &&
           ((*kui_retail_async_region_storage).shared.stream).wire[area]==1u && (*kui_retail_async_region_storage).engine.token) {
            const uint32_t at=513u -count, held=(status&0x40u)!=0u, lost=at+held;
            if(lost<512u) {
                uint8_t *wire=resume_area(area);
                if(held)wire[at]=tail;
                wire[lost]=0u;
                resume_meta(area)->lost=lost+1u;
                resume_meta(area)->token=(*kui_retail_async_region_storage).engine.token;
                ((*kui_retail_async_region_storage).shared.stream).wire[area]|=8u;
                ((*kui_retail_async_region_storage).shared.stream).state=RESUME;
                return KUI_SCI_STREAM_PENDING;
            }
        }
        (void)later;
        ++((*kui_retail_async_region_storage).shared.stream).stats.overruns;
        return KUI_SCI_STREAM_OVERRUN;
    }
    ((*kui_retail_async_region_storage).shared.stream).ready[area] = 1;
    ((*kui_retail_async_region_storage).shared.stream).ready_lba[area] = ((*kui_retail_async_region_storage).shared.stream).position++;
    ((*kui_retail_async_region_storage).shared.stream).arrived = ((*kui_retail_async_region_storage).shared.stream).position;
    ((*kui_retail_async_region_storage).shared.stream).rdr[area] = tail;
    ((*kui_retail_async_region_storage).shared.stream).state = PAUSED;
    ++((*kui_retail_async_region_storage).shared.stream).stats.blocks;
    return KUI_SCI_STREAM_OK;
}
enum kui_sci_stream_result kui_sci_stream_poll(_Bool interrupt) {
    if(((*kui_retail_async_region_storage).shared.stream).state != DMA) return KUI_SCI_STREAM_OK;
    uint32_t control = (*(volatile uint32_t *)(uintptr_t)(0xffa0001cUL));
    if(!(control & 2u) && (control & 1u) && !((*(volatile uint8_t *)(uintptr_t)(0xffe00010UL)) & 0x20u) &&
       ((*(volatile uint32_t *)(uintptr_t)(0xffa00040UL)) & 7u) == 1u) return KUI_SCI_STREAM_PENDING;
    return finish(interrupt);
}
enum kui_sci_stream_result kui_sci_stream_wait(void) {
    for(uint32_t n = 0; n < 200000u; ++n) {
        enum kui_sci_stream_result result = kui_sci_stream_poll(0);
        if(result != KUI_SCI_STREAM_PENDING) return result;
    }
    return finish(0);
}
static int rebuild(uint32_t syndrome, uint32_t after) {
    for(uint32_t n=after*2u;n;--n)
        syndrome=(syndrome>>4)^((syndrome&15u)*0x1102u);
    uint32_t t = (syndrome ^ syndrome << 5) & 0xffu, x = t ^ t >> 4;
    return crc16(0, (uint8_t)x) == syndrome ? (int)x : -1;
}
const uint8_t *kui_sci_stream_take(uint32_t lba, enum kui_sci_stream_result *result) {
    for(unsigned i = 0; i < 2; ++i) {
        if(!((*kui_retail_async_region_storage).shared.stream).ready[i] || ((*kui_retail_async_region_storage).shared.stream).ready_lba[i] != lba) continue;
        ((*kui_retail_async_region_storage).shared.stream).ready[i] = 0;
        uint8_t *area = ((*kui_retail_async_region_storage).shared.stream).area[i];
        uint32_t lost=0u;
        if(((*kui_retail_async_region_storage).shared.stream).wire[i]&8u) {
            if(((*kui_retail_async_region_storage).shared.stream).arrived==lba+1u)((*kui_retail_async_region_storage).shared.stream).arrived=0u;
            if(!resume_admitted(i) || !(lost=resume_meta(i)->lost) || lost>512u) {
                *result=KUI_SCI_STREAM_CRC;
                return ((void *)0);
            }
        }
        uint8_t high = area[512], low = ((*kui_retail_async_region_storage).shared.stream).rdr[i];
        _Bool wire = ((*kui_retail_async_region_storage).shared.stream).wire[i] & 1u;
        uint32_t crc = 0;
        for(unsigned w = 0; w < 128u; ++w) {
            uint32_t word = ((alias_word *)area)[w];
            if(wire) ((alias_word *)area)[w] = word = reverse(word);
            crc = toy_crc16_word(crc, word);
        }
        crc = (uint16_t)crc;
        if(wire) {high = (uint8_t)reverse(high); low = (uint8_t)reverse(low);}
        uint16_t sent = (uint16_t)(high << 8 | low);
        if(lost) {
            int value=crc==sent?0:((low|1u)==0xffu?-1:rebuild(crc^sent,512u-lost));
            if(value<0) {
                ++((*kui_retail_async_region_storage).shared.stream).stats.crc_errors;
                *result=KUI_SCI_STREAM_CRC;
                return ((void *)0);
            }
            area[lost-1u]=(uint8_t)value;
            ++((*kui_retail_async_region_storage).shared.stream).stats.toy_resumed_blocks;
            *result=KUI_SCI_STREAM_OK;
            return area;
        }
        if(((uint32_t)crc ^ sent) | lost) {
            ++((*kui_retail_async_region_storage).shared.stream).stats.crc_errors;
            *result = KUI_SCI_STREAM_CRC;
            return ((void *)0);
        }
        ((*kui_retail_async_region_storage).shared.stream).kept = (uint8_t)(i + 1u);
        ((*kui_retail_async_region_storage).shared.stream).kept_lba = lba;
        *result = KUI_SCI_STREAM_OK;
        return area;
    }
    if(((*kui_retail_async_region_storage).shared.stream).kept && ((*kui_retail_async_region_storage).shared.stream).kept_lba == lba) {
        ++((*kui_retail_async_region_storage).shared.stream).stats.kept;
        *result = KUI_SCI_STREAM_OK;
        return ((*kui_retail_async_region_storage).shared.stream).area[((*kui_retail_async_region_storage).shared.stream).kept - 1u];
    }
    *result = KUI_SCI_STREAM_PENDING;
    return ((void *)0);
}
enum kui_sci_stream_result kui_sci_stream_stop(void) {
    ((*kui_retail_async_region_storage).shared.stream).token_bounded=0u;
    ((*kui_retail_async_region_storage).shared.stream).toy_suite_active &= (uint8_t)~(8u|16u);
    enum kui_sci_stream_result result = KUI_SCI_STREAM_OK;
    for(uint32_t n = 0; ((*kui_retail_async_region_storage).shared.stream).state == DMA && n < 200000u; ++n) {
        result = kui_sci_stream_poll(1);
        if(result != KUI_SCI_STREAM_PENDING) break;
    }
    if(((*kui_retail_async_region_storage).shared.stream).state == DMA) result = finish(1);
    if(result == KUI_SCI_STREAM_BUSY || result == KUI_SCI_STREAM_RESET) return result;
    ((*kui_retail_async_region_storage).shared.stream).ready[0] = ((*kui_retail_async_region_storage).shared.stream).ready[1] = 0;
    ((*kui_retail_async_region_storage).shared.stream).kept = 0; ((*kui_retail_async_region_storage).shared.stream).arrived = 0;
    return ((*kui_retail_async_region_storage).shared.stream).state == CLOSED ? KUI_SCI_STREAM_OK : stop_card();
}
