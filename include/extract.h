#ifndef EXTRACT_H
#define EXTRACT_H

#include "rip.h"

int extract_youtube(const char *html, MediaInfo *info);
int extract_soundcloud(const char *html, MediaInfo *info);

#endif
