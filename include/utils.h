#ifndef UTILS_H
#define UTILS_H

int my_strlen(const char *str);
void my_strcpy(char *dest, const char *src);
int my_strcmp(const char *str1, const char *str2);

void read_string(char *buffer, int max_length);
int parse_int(const char *str, int *result);
int parse_double(const char *str, double *result);
int has_comma(const char *str);
char to_lower_char(char c);
int my_str_contains_ci(const char *text, const char *pattern);

#endif