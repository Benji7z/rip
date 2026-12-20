# rip

# This project is not functional (yet)


A tiny command-line media downloader for YouTube and SoundCloud.

Written in C because I wanted to see how the sausage is made (spoiler:
the sausage is mostly obfuscated JavaScript and moving stream URLs).

## What it does

- Fetches a page
- Tries to find the media URL
- Downloads it to disk

## What it doesn't do (yet)

- Actually work on YouTube or SoundCloud without filling in the extractors
- Merge separate audio/video streams (you'll need ffmpeg for that)
- Handle playlists, cookies, age-gated content, etc.

## Build

```sh
make
```

Needs `libcurl` and `ffmpeg` (if you ever get around to muxing).

## Usage

```sh
./rip https://www.youtube.com/watch?v=...
./rip https://soundcloud.com/artist/track
```

## License

MIT
