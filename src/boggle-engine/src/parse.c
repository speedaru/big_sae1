#include <boggle/parse.h>
#include <ctype.h>
#include <limits.h>

bool bgl_parse_uint(const char* str, int* out) {
    if (!str || !out || !isdigit((unsigned char)*str)) {
        return false;
    }

    int value = 0;
    for (; *str; str++) {
        if (!isdigit((unsigned char)*str)) {
            return false;
        }

        int digit = *str - '0';
        if (value > (INT_MAX - digit) / 10) {
            return false;
        }
        value = value * 10 + digit;
    }

    *out = value;
    return true;
}
