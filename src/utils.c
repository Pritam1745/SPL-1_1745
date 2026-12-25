#include <stdio.h>
#include <limits.h>
#include "../include/utils.h"

int my_strlen(const char *str) {
    int length = 0;
    while (str[length] != '\0')
     {
        length++;
    }
    return length;
}

void my_strcpy(char *dest, const char *src) {
    int i = 0;
    while (src[i] != '\0') {
        dest[i] = src[i];
        i++;
    }
    dest[i] = '\0';
}

int my_strcmp(const char *str1, const char *str2) {
    int i = 0;
    while (str1[i] != '\0' && str2[i] != '\0') {
        if (str1[i] != str2[i]) {
            return str1[i] - str2[i];
        }
        i++;
    }
    return str1[i] - str2[i];
}

void read_string(char *buffer, int max_length) {
    if (max_length <= 0) {
        return;
    }

    if (fgets(buffer, max_length, stdin) != NULL) {
        int len = my_strlen(buffer);
        if (len > 0 && buffer[len - 1] == '\n')
         {
            buffer[len - 1] = '\0';
            len--;
            if (len > 0 && buffer[len - 1] == '\r') {
                buffer[len - 1] = '\0';
            }
        } else {
            int ch;
            while ((ch = getchar()) != '\n' && ch != EOF) {
            }
        }
    } else {
        buffer[0] = '\0';
    }
}

int parse_int(const char *str, int *result) {
    if (str[0] == '\0') {
        return 0;
    }

    int value = 0;
    for (int i = 0; str[i] != '\0'; i++) {
        if (str[i] < '0' || str[i] > '9') {
            return 0;
        }
        int digit = str[i] - '0';
        if (value > (INT_MAX - digit) / 10) {
            return 0;
        }
        value = value * 10 + digit;
    }

    *result = value;
    return 1;
}

int parse_double(const char *str, double *result) {
    if (str[0] == '\0') {
        return 0;
    }

    double value = 0.0;
    double fraction = 1.0;
    int seen_dot = 0;
    int digit_count = 0;

    for (int i = 0; str[i] != '\0'; i++) {
        if (str[i] == '.') {
            if (seen_dot) {
                return 0;
            }
            seen_dot = 1;
            continue;
        }
        if (str[i] < '0' || str[i] > '9') {
            return 0;
        }
        digit_count++;
        int digit = str[i] - '0';
        if (!seen_dot) {
            value = value * 10.0 + digit;
        } else {
            fraction /= 10.0;
            value += digit * fraction;
        }
    }

    if (digit_count == 0) {
        return 0;
    }

    *result = value;
    return 1;
}

int has_comma(const char *str) {
    for (int i = 0; str[i] != '\0'; i++) {
        if (str[i] == ',') {
            return 1;
        }
    }
    return 0;
}

double string_to_double(const char *str) {
    double value = 0.0;
    if (!parse_double(str, &value)) {
        return 0.0;
    }
    return value;
}