#ifndef EXTRACT_H
#define EXTRACT_H

#include "rip.h"

/* url  = the URL the user passed in
   html = the page fetched from that URL */
int extract_youtube(const char *url, const char *html, MediaInfo *info);
int extract_soundcloud(const char *url, const char *html, MediaInfo *info);

#endif
