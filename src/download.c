#define _POSIX_C_SOURCE 200809L
#include "download.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

#include <curl/curl.h>

static size_t write_file(void *ptr, size_t size, size_t nmemb, void *stream)
{
    return fwrite(ptr, size, nmemb, (FILE *)stream);
}

/* HLS = a playlist of many small segments. Let ffmpeg fetch and stitch
   them (-c copy: no re-encoding). */
static int download_hls(const char *url, const char *filename)
{
    pid_t pid;
    int status;

    /* the URL goes to ffmpeg as an argument: only allow http(s) */
    if (strncmp(url, "http://", 7) != 0 && strncmp(url, "https://", 8) != 0)
        return -1;

    pid = fork();
    if (pid < 0)
        return -1;
    if (pid == 0) {
        execlp("ffmpeg", "ffmpeg", "-y", "-loglevel", "error",
               "-i", url, "-c", "copy", filename, (char *)NULL);
        _exit(127);
    }

    if (waitpid(pid, &status, 0) < 0)
        return -1;
    if (!WIFEXITED(status) || WEXITSTATUS(status) != 0) {
        if (WIFEXITED(status) && WEXITSTATUS(status) == 127)
            fprintf(stderr, "rip: ffmpeg not found (needed for HLS streams)\n");
        remove(filename);
        return -1;
    }
    return 0;
}

int download_media(const MediaInfo *info, const char *filename)
{
    CURL *curl;
    FILE *f;
    CURLcode res;

    if (!info || !info->url || !filename)
        return -1;

    if (info->hls)
        return download_hls(info->url, filename);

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
    curl_easy_setopt(curl, CURLOPT_FAILONERROR, 1L);
    curl_easy_setopt(curl, CURLOPT_USERAGENT,
                     "Mozilla/5.0 (X11; Linux x86_64; rv:128.0) Gecko/20100101 Firefox/128.0");

    res = curl_easy_perform(curl);
    curl_easy_cleanup(curl);
    fclose(f);

    if (res != CURLE_OK) {
        remove(filename);
        return -1;
    }

    return 0;
}
