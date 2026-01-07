#ifndef COMMON_H
#define COMMON_H

#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <errno.h>
#include <signal.h>
#include <math.h>
#include <time.h>

// Network Configuration
#define PORT 8080
#define SERVER_IP "127.0.0.1"

// Limits
#define MAX_MSG 512
#define MAX_STOCKS 5
#define REFRESH_RATE_US 500000 // 0.5 seconds UI refresh

// ANSI Colors & Formatting
#define CLEAR_SCREEN "\033[H\033[J"
#define CURSOR_HOME "\033[H"
#define COLOR_GREEN "\033[1;32m"
#define COLOR_RED "\033[1;31m"
#define COLOR_YELLOW "\033[1;33m"
#define COLOR_BLUE "\033[1;34m"
#define COLOR_CYAN "\033[1;36m"
#define COLOR_RESET "\033[0m"
#define BOLD "\033[1m"

// Data Structures
typedef struct {
    char symbol[10];
    double price;
    double open_price;
    double high;
    double low;
    int volume;
    double percent_change;
} Stock;

#endif
