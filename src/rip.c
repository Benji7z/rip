#include "rip.h"
#include "http.h"
#include "extract.h"
#include "download.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(int argc, char **argv)
{
    char *html;
    MediaInfo info = {0};
    char out[256];

    if (argc < 2) {
        fprintf(stderr, "Usage: %s <URL>\n", argv[0]);
        return 1;
    }

    html = http_get(argv[1]);
    if (!html) {
        fprintf(stderr, "rip: failed to fetch %s\n", argv[1]);
        return 1;
    }

    if (strstr(argv[1], "youtube.com") || strstr(argv[1], "youtu.be")) {
        if (extract_youtube(argv[1], html, &info) != 0) {
            fprintf(stderr, "rip: could not extract YouTube media\n");
            free(html);
            return 1;
        }
    } else if (strstr(argv[1], "soundcloud.com")) {
        if (extract_soundcloud(argv[1], html, &info) != 0) {
            fprintf(stderr, "rip: could not extract SoundCloud media\n");
            free(html);
            return 1;
        }
    } else {
        fprintf(stderr, "rip: unsupported site\n");
        free(html);
        return 1;
    }

    free(html);

    snprintf(out, sizeof(out), "rip-output.%s", info.ext ? info.ext : "bin");

    if (download_media(&info, out) != 0) {
        fprintf(stderr, "rip: download failed\n");
        media_info_free(&info);
        return 1;
    }

    printf("rip: saved %s\n", info.title ? info.title : out);
    media_info_free(&info);
    return 0;
}

void media_info_free(MediaInfo *info)
{
    if (!info)
        return;
    free(info->url);
    free(info->title);
    free(info->ext);
    info->url = NULL;
    info->title = NULL;
    info->ext = NULL;
}
