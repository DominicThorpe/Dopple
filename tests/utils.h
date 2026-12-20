#ifndef UTILS_H
#define UTILS_H

#define RESET   "\x1b[0m"
#define RED     "\x1b[31m"
#define GREEN   "\x1b[32m"
#define YELLOW  "\x1b[33m"
#define BOLD    "\x1b[1m"

typedef struct {
    unsigned int pass;
    unsigned int fail;
} Results;

#endif
