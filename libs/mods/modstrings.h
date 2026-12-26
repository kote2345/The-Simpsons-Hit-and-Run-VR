#pragma once
#include <string.h>
#ifdef _WIN32
#define strcasecmp _stricmp
#define strncasecmp _strnicmp
#define strtok_r strtok_s
inline const char* strcasestr(const char* text, const char* part)
{
    size_t length = strlen(part);
    for (; *text; ++text)
        if (!_strnicmp(text, part, length)) return text;
    return nullptr;
}
#else
#include <strings.h>
#endif
