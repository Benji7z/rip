#define _POSIX_C_SOURCE 200809L
#include "http.h"

#include <stdlib.h>
#include <string.h>
#include <stdio.h>

#include <curl/curl.h>

struct mem {
    char *buf;
    size_t len;
    size_t cap;
};

static size_t write_cb(void *ptr, size_t size, size_t nmemb, void *userp)
{
    struct mem *m = userp;
    size_t realsize = size * nmemb;
    char *tmp;

    if (m->len + realsize + 1 > m->cap) {
        size_t newcap = m->cap ? m->cap * 2 : 4096;
        while (m->len + realsize + 1 > newcap)
            newcap *= 2;
        tmp = realloc(m->buf, newcap);
        if (!tmp)
            return 0;
        m->buf = tmp;
        m->cap = newcap;
    }

    memcpy(m->buf + m->len, ptr, realsize);
    m->len += realsize;
    m->buf[m->len] = '\0';
    return realsize;
}

char *http_get(const char *url)
{
    CURL *curl;
    CURLcode res;
    struct mem m = {0};

    curl = curl_easy_init();
    if (!curl)
        return NULL;

    curl_easy_setopt(curl, CURLOPT_URL, url);
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, write_cb);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &m);
    curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 1L);
    curl_easy_setopt(curl, CURLOPT_TIMEOUT, 30L);
    curl_easy_setopt(curl, CURLOPT_FAILONERROR, 1L);
    curl_easy_setopt(curl, CURLOPT_ACCEPT_ENCODING, "");
    curl_easy_setopt(curl, CURLOPT_USERAGENT,
                     "Mozilla/5.0 (X11; Linux x86_64; rv:128.0) Gecko/20100101 Firefox/128.0");

    res = curl_easy_perform(curl);
    if (res != CURLE_OK && getenv("RIP_DEBUG")) {
        long code = 0;
        curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &code);
        fprintf(stderr, "rip: debug: GET %s -> %s (HTTP %ld)\n",
                url, curl_easy_strerror(res), code);
    }
    curl_easy_cleanup(curl);

    if (res != CURLE_OK) {
        free(m.buf);
        return NULL;
    }

    return m.buf ? m.buf : strdup("");
}
