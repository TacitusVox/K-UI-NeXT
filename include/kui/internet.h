/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef KUI_INTERNET_H
#define KUI_INTERNET_H
#include "kui/apps.h"

struct kui_internet;
enum kui_internet_route {
    KUI_INTERNET_AUTO, KUI_INTERNET_BBA, KUI_INTERNET_W5500, KUI_INTERNET_WIFI, KUI_INTERNET_DREAMPI,
    KUI_INTERNET_ROUTE_COUNT
};
enum kui_http_result {
    KUI_HTTP_OK, KUI_HTTP_MISSING, KUI_HTTP_LIMITED, KUI_HTTP_STOPPED, KUI_HTTP_ERROR, KUI_HTTP_TOO_LARGE,
    KUI_HTTP_RANGE_IGNORED, KUI_HTTP_CONNECT_FAILED, KUI_HTTP_NOT_MODIFIED,
    /* Explicit upstream failure, before any bytes reached the caller. */
    KUI_HTTP_SERVER_ERROR,
    /* Socket released after an idle transfer. The sink may have partial data. */
    KUI_HTTP_IDLE_TIMEOUT,
    /* The caller's write refused the bytes: the card failed or is full.
     * KUI_HTTP_ERROR never means that. It is the website, TLS, DNS, the
     * connection or the memory for this one transfer. */
    KUI_HTTP_WRITE_FAILED
};
typedef bool (*kui_http_write_fn)(void *ctx, const void *data, size_t size);
typedef void (*kui_http_progress_fn)(void *ctx, uint32_t received, uint32_t total);

/* The exclusive Games I/O worker owns this session. Dial only when explicitly
 * selected. Automatic selection checks BBA, W5500 and the configured Wi-Fi
 * board. The SCI transports must leave an SCI storage card alone. */
struct kui_internet *kui_internet_open(enum kui_internet_route route, kui_log_fn log, kui_cancel_fn cancel, char problem[128]);
void kui_internet_close(struct kui_internet *session);
const char *kui_internet_adapter(const struct kui_internet *session);
const char *kui_internet_problem(const struct kui_internet *session);

/* Stream verified HTTPS to the caller; unknown total size is zero.
 * Redirect and error response bodies never reach write. A failed transfer
 * may have staged part of the body; callers discard it before retrying. */
enum kui_http_result kui_internet_get(struct kui_internet *session, const char *url, uint32_t limit,
    kui_http_write_fn write, void *write_ctx, kui_http_progress_fn progress, void *progress_ctx);
/* Optional status uses progress_ctx and elapsed seconds for this page attempt.
 * final_url may alias url. On an idle timeout it can identify a server
 * reached over TLS for a mirror lookup. Other failures leave it empty. */
enum kui_http_page_phase { KUI_HTTP_PAGE_CONNECT, KUI_HTTP_PAGE_WAIT, KUI_HTTP_PAGE_RECEIVE };
struct kui_http_page_stats {
    char host[48];
    uint32_t bytes,total;
    unsigned elapsed_ms,retries;
    bool reused;
};
struct kui_http_page_link;
struct kui_http_page {
    bool direct, retryable;
    char *final_url;
    size_t capacity;
    void (*status)(void *ctx, enum kui_http_page_phase phase, unsigned seconds);
    /* Optional, initially NULL handle owned by one book on the exclusive
     * session. Close before any other operation, including on cancellation. */
    struct kui_http_page_link **link;
    struct kui_http_page_stats *stats;
};
bool kui_internet_page_close(struct kui_http_page_link **link);
/* A page can time out on silence or too little progress. A last attempt
 * gives a slow but working connection longer to finish. */
enum kui_http_result kui_internet_get_manual_page(struct kui_internet *session, const char *url, uint32_t limit,
    kui_http_write_fn write, void *write_ctx, kui_http_progress_fn progress, void *progress_ctx,
    struct kui_http_page *page);
/* Bounded validators for the exact final HTTPS URL. Only keep them alongside
 * the verified local representation. A 304 never calls write. A successful
 * 200 or 304 sets received; an error preserves it. Either pointer may be NULL. */
struct kui_http_validators {
    char etag[128],modified[64];
    uint8_t resource[32];
};
enum kui_http_result kui_internet_get_conditional(struct kui_internet *session,const char *url,uint32_t limit,
    kui_http_write_fn write,void *write_ctx,kui_http_progress_fn progress,void *progress_ctx,
    const struct kui_http_validators *known,struct kui_http_validators *received);
/* Request the remainder of a known-size asset. For nonzero start, only a
 * matching 206 Content-Range can reach write. A server ignoring Range
 * returns KUI_HTTP_RANGE_IGNORED without delivering any response bytes. */
enum kui_http_result kui_internet_get_remainder(struct kui_internet *session, const char *url,
    uint32_t start, uint32_t size, kui_http_write_fn write, void *write_ctx,
    kui_http_progress_fn progress, void *progress_ctx);
/* Optional early stop for a caller that has verified a complete playable
 * prefix. After a successful write, complete(write_ctx) may finish the GET
 * without reading the rest of the origin asset. At most limit bytes reach
 * write, even when the origin advertises a much longer Content-Length. */
enum kui_http_result kui_internet_get_prefix(struct kui_internet *session, const char *url, uint32_t limit,
    kui_http_write_fn write, void *write_ctx, kui_http_progress_fn progress, void *progress_ctx,
    bool (*complete)(void *write_ctx));
#endif
