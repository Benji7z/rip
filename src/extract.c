#define _POSIX_C_SOURCE 200809L
#include "extract.h"
#include "http.h"

#include <ctype.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <curl/curl.h>

#include "cJSON.h"

/* Overridable at compile time so the extractor can be tested against
   a local mock server (-DSC_API='"http://127.0.0.1:8099"' ...). */
#ifndef SC_API
#define SC_API "https://api-v2.soundcloud.com"
#endif
#ifndef SC_ASSET_PREFIX
#define SC_ASSET_PREFIX "https://a-v2.sndcdn.com/assets/"
#endif

#define SC_MAX_SCRIPTS   32
#define SC_CLIENT_ID_LEN 32

/* ---------- helpers ---------- */

static char *fmt_alloc(const char *fmt, ...) __attribute__((format(printf, 1, 2)));

static char *fmt_alloc(const char *fmt, ...)
{
    va_list ap, ap2;
    int n;
    char *s;

    va_start(ap, fmt);
    va_copy(ap2, ap);
    n = vsnprintf(NULL, 0, fmt, ap);
    va_end(ap);
    if (n < 0) {
        va_end(ap2);
        return NULL;
    }
    s = malloc((size_t)n + 1);
    if (s)
        vsnprintf(s, (size_t)n + 1, fmt, ap2);
    va_end(ap2);
    return s;
}

static char *url_escape(const char *s)
{
    CURL *curl = curl_easy_init();
    char *esc, *out = NULL;

    if (!curl)
        return NULL;
    esc = curl_easy_escape(curl, s, 0);
    if (esc) {
        out = strdup(esc);
        curl_free(esc);
    }
    curl_easy_cleanup(curl);
    return out;
}

/* ---------- SoundCloud ---------- */

/* SoundCloud's web player ships a public client_id inside its JS
   bundles, looks like:  client_id:"aBcD...(32 alphanumerics)..." */
static char *find_client_id(const char *js)
{
    const char *p = js;

    while ((p = strstr(p, "client_id")) != NULL) {
        const char *q;
        size_t n = 0;

        p += strlen("client_id");
        q = p;
        while (*q == ':' || *q == '=' || *q == '"' || *q == '\'' || *q == ' ')
            q++;
        while (isalnum((unsigned char)q[n]))
            n++;
        if (n == SC_CLIENT_ID_LEN)
            return strndup(q, n);
    }
    return NULL;
}

/* Collect the <script src="https://a-v2.sndcdn.com/assets/....js"> URLs
   from the track page and look through them for a client_id. The id is
   usually in one of the last bundles, so search backwards. */
static char *get_client_id(const char *html)
{
    char *urls[SC_MAX_SCRIPTS];
    int count = 0, i, j;
    const char *p = html;
    char *id = NULL;

    while (count < SC_MAX_SCRIPTS && (p = strstr(p, SC_ASSET_PREFIX)) != NULL) {
        const char *end = p;

        while (*end && *end != '"' && *end != '\'' && *end != '<' &&
               *end != '>' && *end != ' ')
            end++;

        if (end - p > 3 && strncmp(end - 3, ".js", 3) == 0) {
            char *u = strndup(p, (size_t)(end - p));
            int dup = 0;

            for (j = 0; u && j < count; j++)
                if (strcmp(urls[j], u) == 0)
                    dup = 1;
            if (u && !dup)
                urls[count++] = u;
            else
                free(u);
        }
        p = end;
    }

    for (i = count - 1; i >= 0 && !id; i--) {
        char *js = http_get(urls[i]);

        if (js) {
            id = find_client_id(js);
            free(js);
        }
    }

    for (i = 0; i < count; i++)
        free(urls[i]);
    return id;
}

static const char *str_of(const cJSON *obj, const char *key)
{
    const cJSON *v = cJSON_GetObjectItemCaseSensitive((cJSON *)obj, key);

    return cJSON_IsString(v) ? v->valuestring : NULL;
}

/* Pick the best non-preview transcoding: progressive (a plain file we
   can download with curl) beats HLS, and MP3 beats everything else. */
static const cJSON *pick_transcoding(const cJSON *track)
{
    const cJSON *media = cJSON_GetObjectItemCaseSensitive((cJSON *)track, "media");
    const cJSON *list = cJSON_GetObjectItemCaseSensitive((cJSON *)media, "transcodings");
    const cJSON *t, *best = NULL;
    int best_score = -1;

    cJSON_ArrayForEach(t, list) {
        const cJSON *fmt = cJSON_GetObjectItemCaseSensitive((cJSON *)t, "format");
        const cJSON *snipped = cJSON_GetObjectItemCaseSensitive((cJSON *)t, "snipped");
        const char *proto = str_of(fmt, "protocol");
        const char *mime = str_of(fmt, "mime_type");
        int score = 0;

        if (!str_of(t, "url") || !proto || cJSON_IsTrue(snipped))
            continue;
        if (strcmp(proto, "progressive") == 0)
            score += 2;
        else if (strcmp(proto, "hls") != 0)
            continue;               /* unknown protocol, e.g. encrypted */
        if (mime && strstr(mime, "mpeg"))
            score += 1;
        if (score > best_score) {
            best = t;
            best_score = score;
        }
    }
    return best;
}

static const char *ext_for_mime(const char *mime)
{
    if (mime) {
        if (strstr(mime, "mpeg"))
            return "mp3";
        if (strstr(mime, "mp4"))
            return "m4a";
        if (strstr(mime, "opus") || strstr(mime, "ogg"))
            return "opus";
    }
    return "bin";
}

int extract_soundcloud(const char *url, const char *html, MediaInfo *info)
{
    char *client_id = NULL, *enc = NULL, *resolve_url = NULL;
    char *body = NULL, *stream_req = NULL, *stream_body = NULL;
    cJSON *track = NULL, *stream = NULL;
    const cJSON *best, *fmt;
    const char *kind, *title, *auth, *turl, *proto, *mime, *final_url;
    char sep;
    int rc = -1;

    client_id = get_client_id(html);
    if (!client_id) {
        fprintf(stderr, "rip: soundcloud: could not find a client_id in the page scripts\n");
        goto out;
    }

    /* 1. resolve the public URL to the track's API JSON */
    enc = url_escape(url);
    if (!enc)
        goto out;
    resolve_url = fmt_alloc("%s/resolve?url=%s&client_id=%s", SC_API, enc, client_id);
    if (!resolve_url)
        goto out;
    body = http_get(resolve_url);
    if (!body) {
        fprintf(stderr, "rip: soundcloud: resolve request failed (bad URL, private track, or client_id rejected)\n");
        goto out;
    }
    track = cJSON_Parse(body);
    if (!track) {
        fprintf(stderr, "rip: soundcloud: resolve returned invalid JSON\n");
        goto out;
    }
    kind = str_of(track, "kind");
    if (!kind || strcmp(kind, "track") != 0) {
        fprintf(stderr, "rip: soundcloud: only single tracks are supported (got '%s')\n",
                kind ? kind : "unknown");
        goto out;
    }

    /* 2. choose a transcoding (a way of getting the audio) */
    best = pick_transcoding(track);
    if (!best) {
        fprintf(stderr, "rip: soundcloud: no downloadable stream found (preview-only or region-locked?)\n");
        goto out;
    }
    fmt = cJSON_GetObjectItemCaseSensitive((cJSON *)best, "format");
    turl = str_of(best, "url");
    proto = str_of(fmt, "protocol");
    mime = str_of(fmt, "mime_type");
    title = str_of(track, "title");
    auth = str_of(track, "track_authorization");

    /* 3. ask that transcoding for the real, signed stream URL */
    sep = strchr(turl, '?') ? '&' : '?';
    if (auth)
        stream_req = fmt_alloc("%s%cclient_id=%s&track_authorization=%s",
                               turl, sep, client_id, auth);
    else
        stream_req = fmt_alloc("%s%cclient_id=%s", turl, sep, client_id);
    if (!stream_req)
        goto out;
    stream_body = http_get(stream_req);
    if (!stream_body) {
        fprintf(stderr, "rip: soundcloud: stream request failed\n");
        goto out;
    }
    stream = cJSON_Parse(stream_body);
    final_url = stream ? str_of(stream, "url") : NULL;
    if (!final_url) {
        fprintf(stderr, "rip: soundcloud: stream response had no url\n");
        goto out;
    }

    info->url = strdup(final_url);
    info->ext = strdup(ext_for_mime(mime));
    info->title = title ? strdup(title) : NULL;
    info->has_audio = 1;
    info->has_video = 0;
    info->hls = (strcmp(proto, "hls") == 0);
    if (!info->url || !info->ext) {
        media_info_free(info);
        goto out;
    }
    rc = 0;

out:
    cJSON_Delete(stream);
    cJSON_Delete(track);
    free(stream_body);
    free(stream_req);
    free(body);
    free(resolve_url);
    free(enc);
    free(client_id);
    return rc;
}

/* ---------- YouTube (not implemented yet) ---------- */

int extract_youtube(const char *url, const char *html, MediaInfo *info)
{
    (void)url;
    (void)html;
    (void)info;
    fprintf(stderr, "rip: youtube: not implemented yet\n");
    return -1;
}
