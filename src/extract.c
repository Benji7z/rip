#define _POSIX_C_SOURCE 200809L
#include "extract.h"

#include <string.h>

static int set_info(MediaInfo *info, const char *url, const char *title, const char *ext)
{
    info->url = strdup(url);
    info->title = strdup(title);
    info->ext = strdup(ext);
    info->has_audio = 1;
    info->has_video = 0;
    return info->url && info->title && info->ext ? 0 : -1;
}

/* Placeholder extractors. Real sites obfuscate stream URLs and
   change their markup constantly, so these just return "not found"
   until you fill in the actual parsing logic. */
int extract_youtube(const char *html, MediaInfo *info)
{
    (void)html;
    (void)info;
    return -1;
}

int extract_soundcloud(const char *html, MediaInfo *info)
{
    (void)html;
    (void)info;
    return -1;
}
