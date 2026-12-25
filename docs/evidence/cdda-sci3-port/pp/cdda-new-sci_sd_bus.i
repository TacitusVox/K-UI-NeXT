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
static _Bool wait_flag(uint8_t flag);
static void delay(uint32_t count) {
    __asm__ __volatile__("1: dt %0\n\tbf 1b\n\t" : "+r"(count) : : "t", "memory");
}
enum kui_loader_sd_result kui_sci_sd_acquire(void) {
    if(((*kui_retail_async_region_storage).shared.port).acquired) return KUI_LOADER_SD_NOT_READY;
    uint8_t scr = (*(volatile uint8_t *)(uintptr_t)(0xffe00008UL)), status = (*(volatile uint8_t *)(uintptr_t)(0xffe00010UL));
    if((scr & 0xf4u) || (status & (0x40u | 0x38u))) {
        return KUI_LOADER_SD_UNSUPPORTED;
    }
    ((*kui_retail_async_region_storage).shared.port).scr = scr; ((*kui_retail_async_region_storage).shared.port).smr = (*(volatile uint8_t *)(uintptr_t)(0xffe00000UL)); ((*kui_retail_async_region_storage).shared.port).brr = (*(volatile uint8_t *)(uintptr_t)(0xffe00004UL));
    ((*kui_retail_async_region_storage).shared.port).ptr = (*(volatile uint8_t *)(uintptr_t)(0xffe00018UL));
    ((*kui_retail_async_region_storage).shared.port).standby = (*(volatile uint8_t *)(uintptr_t)(0xffc00004UL)) & 1u;
    ((*kui_retail_async_region_storage).shared.port).mode = (*(volatile uint32_t *)(uintptr_t)(0xff80002cUL)) & 0xc000UL; ((*kui_retail_async_region_storage).shared.port).data = (*(volatile uint16_t *)(uintptr_t)(0xff800030UL)) & 0x0080;
    if(((*kui_retail_async_region_storage).shared.port).standby) {
        ((*(volatile uint8_t *)(uintptr_t)(0xffc00004UL)) = (uint8_t)((*(volatile uint8_t *)(uintptr_t)(0xffc00004UL)) & ~1u));
        (void)(*(volatile uint8_t *)(uintptr_t)(0xffc00004UL));
    }
    ((*(volatile uint8_t *)(uintptr_t)(0xffe00008UL)) = (uint8_t)(0));
    ((*(volatile uint16_t *)(uintptr_t)(0xff800030UL)) = (uint16_t)((*(volatile uint16_t *)(uintptr_t)(0xff800030UL)) | 0x0080));
    ((*(volatile uint32_t *)(uintptr_t)(0xff80002cUL)) = (uint32_t)(((*(volatile uint32_t *)(uintptr_t)(0xff80002cUL)) & ~0xc000UL) | 0x4000UL));
    ((*(volatile uint8_t *)(uintptr_t)(0xffe00018UL)) = (uint8_t)(0)); ((*(volatile uint8_t *)(uintptr_t)(0xffe00000UL)) = (uint8_t)(0x80u));
    ((*(volatile uint8_t *)(uintptr_t)(0xffe00004UL)) = (uint8_t)(31));
    delay(1024u);
    ((*kui_retail_async_region_storage).shared.port).slow = 1; ((*kui_retail_async_region_storage).shared.port).fault = 0; ((*kui_retail_async_region_storage).shared.port).acquired = 1;
    return KUI_LOADER_SD_OK;
}
void kui_sci_sd_release(void) {
    if(!((*kui_retail_async_region_storage).shared.port).acquired) return;
    if(!((*kui_retail_async_region_storage).shared.port).fault) (void)wait_flag(0x04u);
    ((*(volatile uint8_t *)(uintptr_t)(0xffe00008UL)) = (uint8_t)(0));
    ((*(volatile uint16_t *)(uintptr_t)(0xff800030UL)) = (uint16_t)((*(volatile uint16_t *)(uintptr_t)(0xff800030UL)) | 0x0080));
    uint8_t status = (*(volatile uint8_t *)(uintptr_t)(0xffe00010UL));
    if(status & 0x40u) (void)(*(volatile uint8_t *)(uintptr_t)(0xffe00014UL));
    if(status & (0x40u | 0x38u)) ((*(volatile uint8_t *)(uintptr_t)(0xffe00010UL)) = (uint8_t)(status & ~(0x40u | 0x38u)));
    ((*(volatile uint8_t *)(uintptr_t)(0xffe00000UL)) = (uint8_t)(((*kui_retail_async_region_storage).shared.port).smr)); ((*(volatile uint8_t *)(uintptr_t)(0xffe00004UL)) = (uint8_t)(((*kui_retail_async_region_storage).shared.port).brr)); ((*(volatile uint8_t *)(uintptr_t)(0xffe00018UL)) = (uint8_t)(((*kui_retail_async_region_storage).shared.port).ptr));
    ((*(volatile uint32_t *)(uintptr_t)(0xff80002cUL)) = (uint32_t)(((*(volatile uint32_t *)(uintptr_t)(0xff80002cUL)) & ~0xc000UL) | ((*kui_retail_async_region_storage).shared.port).mode));
    ((*(volatile uint16_t *)(uintptr_t)(0xff800030UL)) = (uint16_t)(((*(volatile uint16_t *)(uintptr_t)(0xff800030UL)) & (uint16_t)~0x0080) | ((*kui_retail_async_region_storage).shared.port).data));
    ((*(volatile uint8_t *)(uintptr_t)(0xffe00008UL)) = (uint8_t)(((*kui_retail_async_region_storage).shared.port).scr));
    if((*(volatile uint8_t *)(uintptr_t)(0xffe00000UL))!=((*kui_retail_async_region_storage).shared.port).smr || (*(volatile uint8_t *)(uintptr_t)(0xffe00004UL))!=((*kui_retail_async_region_storage).shared.port).brr || (*(volatile uint8_t *)(uintptr_t)(0xffe00018UL))!=((*kui_retail_async_region_storage).shared.port).ptr ||
       (*(volatile uint8_t *)(uintptr_t)(0xffe00008UL))!=((*kui_retail_async_region_storage).shared.port).scr || ((*(volatile uint32_t *)(uintptr_t)(0xff80002cUL))&0xc000UL)!=((*kui_retail_async_region_storage).shared.port).mode ||
       ((*(volatile uint16_t *)(uintptr_t)(0xff800030UL))&0x0080)!=((*kui_retail_async_region_storage).shared.port).data) ((*kui_retail_async_region_storage).shared.port).fault=1;
    ((*(volatile uint8_t *)(uintptr_t)(0xffc00004UL)) = (uint8_t)(((*(volatile uint8_t *)(uintptr_t)(0xffc00004UL)) & ~1u) | ((*kui_retail_async_region_storage).shared.port).standby));
    if(((*(volatile uint8_t *)(uintptr_t)(0xffc00004UL))&1u)!=((*kui_retail_async_region_storage).shared.port).standby) ((*kui_retail_async_region_storage).shared.port).fault=1;
    ((*kui_retail_async_region_storage).shared.port).acquired = 0;
}
static void select_card(void *ctx, _Bool selected) {
    (void)ctx;
    if(((*kui_retail_async_region_storage).shared.port).acquired) {
        if(!selected && !((*kui_retail_async_region_storage).shared.port).fault) (void)wait_flag(0x04u);
        ((*(volatile uint16_t *)(uintptr_t)(0xff800030UL)) = (uint16_t)(selected ? (*(volatile uint16_t *)(uintptr_t)(0xff800030UL)) & (uint16_t)~0x0080 : (*(volatile uint16_t *)(uintptr_t)(0xff800030UL)) | 0x0080));
    }
}
static uint32_t reverse(uint32_t x) {
    uint32_t t = (x ^ (x >> 1)) & 0x55555555UL;
    x ^= t ^ (t << 1);
    t = (x ^ (x >> 2)) & 0x33333333UL;
    x ^= t ^ (t << 2);
    t = (x ^ (x >> 4)) & 0x0f0f0f0fUL;
    return x ^ t ^ (t << 4);
}
typedef uint32_t alias_word __attribute__((__may_alias__));
static inline __attribute__((always_inline)) uint16_t data_crc(uint16_t crc, uint8_t data) {
    uint32_t x = (crc >> 8) ^ data;
    x ^= x >> 4;
    return (uint16_t)((crc << 8) ^ (x << 12) ^ (x << 5) ^ x);
}
static _Bool wait_flag(uint8_t flag) {
    for(unsigned n = 0; n < 10000u; ++n) {
        uint8_t status = (*(volatile uint8_t *)(uintptr_t)(0xffe00010UL));
        if(status & 0x38u) break;
        if((status & flag) == flag) return 1;
    }
    ((*kui_retail_async_region_storage).shared.port).fault = 1;
    ((*(volatile uint8_t *)(uintptr_t)(0xffe00008UL)) = (uint8_t)(0));
    return 0;
}
static _Bool prepare(_Bool slow) {
    if(!((*kui_retail_async_region_storage).shared.port).acquired || ((*kui_retail_async_region_storage).shared.port).fault) return 0;
    if(((*kui_retail_async_region_storage).shared.port).slow != slow) {
        if(!wait_flag(0x04u)) return 0;
        ((*(volatile uint8_t *)(uintptr_t)(0xffe00008UL)) = (uint8_t)(0)); ((*(volatile uint8_t *)(uintptr_t)(0xffe00004UL)) = (uint8_t)(slow ? 31 : 0));
        delay(1024u);
        ((*kui_retail_async_region_storage).shared.port).slow = slow;
    }
    ((*(volatile uint8_t *)(uintptr_t)(0xffe00008UL)) = (uint8_t)(0x30u));
    return 1;
}
static uint8_t transfer(void *ctx, uint8_t data, _Bool slow) {
    (void)ctx;
    ((*kui_retail_async_region_storage).shared.port).work += slow ? 256u : 8u;
    if(!prepare(slow)) return 0xff;
    if(!wait_flag(0x80u)) return 0xff;
    ((*(volatile uint8_t *)(uintptr_t)(0xffe0000cUL)) = (uint8_t)(reverse(data)));
    ((*(volatile uint8_t *)(uintptr_t)(0xffe00010UL)) = (uint8_t)(0x7cu));
    if(!wait_flag(0x40u)) return 0xff;
    uint8_t received = (*(volatile uint8_t *)(uintptr_t)(0xffe00014UL));
    ((*(volatile uint8_t *)(uintptr_t)(0xffe00010UL)) = (uint8_t)(0xbcu));
    return reverse(received);
}
static uint32_t loan_ticks(void *ctx) { (void)ctx; return ((*kui_retail_async_region_storage).shared.port).work; }
static const struct kui_loader_sd_bus bus = {
    ((void *)0), ((void *)0), ((void *)0), select_card, transfer, loan_ticks, ((void *)0)
};
const struct kui_loader_sd_bus *kui_sci_sd_bus(void) { return &bus; }
_Bool kui_sci_sd_healthy(void) { return ((*kui_retail_async_region_storage).shared.port).acquired && !((*kui_retail_async_region_storage).shared.port).fault; }
_Bool kui_sci_sd_faulted(void) { return ((*kui_retail_async_region_storage).shared.port).fault; }
