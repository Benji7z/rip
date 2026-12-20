#include "download.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <curl/curl.h>

static size_t write_file(void *ptr, size_t size, size_t nmemb, void *stream)
{
    return fwrite(ptr, size, nmemb, (FILE *)stream);
}

int download_media(const MediaInfo *info, const char *filename)
{
    CURL *curl;
    FILE *f;
    CURLcode res;

    if (!info || !info->url || !filename)
        return -1;

    f = fopen(filename, "wb");
    if (!f)
        return -1;

    curl = curl_easy_init();
    if (!curl) {
        fclose(f);
        return -1;
    }

    curl_easy_setopt(curl, CURLOPT_URL, info->url);
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, write_file);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, f);
    curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 1L);

    res = curl_easy_perform(curl);
    curl_easy_cleanup(curl);
    fclose(f);

    if (res != CURLE_OK) {
        remove(filename);
        return -1;
    }

    return 0;
}
