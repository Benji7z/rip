#define _POSIX_C_SOURCE 200809L
#include "extract.h"

#include <string.h>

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
