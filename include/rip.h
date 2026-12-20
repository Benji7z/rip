#ifndef RIP_H
#define RIP_H

#include <stddef.h>

typedef struct {
    char *url;
    char *title;
    char *ext;
    int has_audio;
    int has_video;
} MediaInfo;

void media_info_free(MediaInfo *info);

#endif
