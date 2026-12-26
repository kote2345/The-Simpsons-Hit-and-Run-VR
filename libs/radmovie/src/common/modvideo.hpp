#pragma once
struct AVFormatContext;

// Custom AVIO keeps FFmpeg seeks inside a single packaged or Lua-generated file.
int OpenModVideo(AVFormatContext** context, const char* name, const char* fallback);
void CloseModVideo(AVFormatContext** context);
