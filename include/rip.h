#ifndef RIP_H
#define RIP_H

#include <stddef.h>

typedef struct {
    char *url;
    char *title;
    char *ext;
    int has_audio;
    int has_video;
    int hls;        /* url is an HLS playlist (.m3u8), needs ffmpeg */
} MediaInfo;

void media_info_free(MediaInfo *info);

#endif
