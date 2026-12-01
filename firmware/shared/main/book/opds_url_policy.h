/*
 * SPDX-FileCopyrightText: 2026 LumenOS contributors
 * SPDX-License-Identifier: Apache-2.0
 *
 * 中文：OPDS 请求的同源判断与重定向策略，纯 C，无 ESP 依赖，供主机测试。
 *
 * English: same-origin and redirect policy for OPDS requests; pure C with no ESP
 * dependency so host tests can include it.
 *
 * 冻结：不得跟随 HTTPS→HTTP 降级或非 http(s) 方案；凭据只发往配置的 OPDS 源。
 * Frozen: never follow HTTPS→HTTP downgrades or non-http(s) schemes; credentials
 * go only to the configured OPDS origin.
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <string.h>
#include <strings.h>

/// 重定向决定。/ Redirect decision.
typedef enum {
    OPDS_REDIRECT_REJECT = 0,   ///< 拒绝 / Refuse
    OPDS_REDIRECT_FOLLOW,       ///< 跟随，可带凭据 / Follow; credentials allowed
    OPDS_REDIRECT_FOLLOW_NO_AUTH, ///< 跟随，去掉凭据 / Follow without credentials
} opds_redirect_t;

typedef struct {
    bool https;
    const char *host;
    size_t host_len;
    unsigned port;
} opds_origin_t;

// 解析 scheme://[user@]host[:port]；失败返回 false。/ Parse the origin; false on failure.
static inline bool opds_parse_origin(const char *url, opds_origin_t *o) {
    if (!url || !o) return false;
    if (!strncasecmp(url, "https://", 8)) { o->https = true; url += 8; }
    else if (!strncasecmp(url, "http://", 7)) { o->https = false; url += 7; }
    else return false;
    size_t auth_len = strcspn(url, "/?#");
    const char *at = NULL;
    for (size_t i = 0; i < auth_len; ++i) if (url[i] == '@') at = url + i;
    if (at) { auth_len -= (size_t)(at + 1 - url); url = at + 1; }
    o->host = url;
    o->port = o->https ? 443u : 80u;
    size_t host_len = auth_len;
    for (size_t i = 0; i < auth_len; ++i) {
        if (url[i] == ':') {
            host_len = i;
            unsigned p = 0;
            for (size_t j = i + 1; j < auth_len; ++j) {
                if (url[j] < '0' || url[j] > '9' || p > 65535u) return false;
                p = p * 10u + (unsigned)(url[j] - '0');
            }
            if (i + 1 < auth_len) o->port = p;
            break;
        }
    }
    o->host_len = host_len;
    return host_len > 0;
}

// 同方案、同主机（不分大小写）、同端口。/ Same scheme, host (case-insensitive) and port.
static inline bool opds_same_origin(const char *a, const char *b) {
    opds_origin_t x, y;
    if (!opds_parse_origin(a, &x) || !opds_parse_origin(b, &y)) return false;
    return x.https == y.https && x.port == y.port && x.host_len == y.host_len &&
           !strncasecmp(x.host, y.host, x.host_len);
}

// 请求是否可以附带 OPDS 凭据：同源，或同主机升级到 HTTPS。
// Whether a request may carry the OPDS credentials: same origin, or the same host upgraded to HTTPS.
static inline bool opds_auth_allowed(const char *configured, const char *request) {
    if (opds_same_origin(configured, request)) return true;
    opds_origin_t c, r;
    if (!opds_parse_origin(configured, &c) || !opds_parse_origin(request, &r)) return false;
    return !c.https && r.https && r.port == 443u && c.host_len == r.host_len &&
           !strncasecmp(c.host, r.host, c.host_len);
}

// 判断一次重定向。/ Decide one redirect hop.
static inline opds_redirect_t opds_redirect_policy(const char *configured, const char *from, const char *to) {
    opds_origin_t f, t;
    if (!opds_parse_origin(from, &f) || !opds_parse_origin(to, &t)) return OPDS_REDIRECT_REJECT;
    if (f.https && !t.https) return OPDS_REDIRECT_REJECT;
    return opds_auth_allowed(configured, to) ? OPDS_REDIRECT_FOLLOW : OPDS_REDIRECT_FOLLOW_NO_AUTH;
}
