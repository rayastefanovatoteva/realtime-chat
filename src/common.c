#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <sys/socket.h>

#include "common.h"

int send_line(int fd, const char text[])
{
    int length = strlen(text);
    int sent = 0;

    // send() might not send everything at once
    while (sent < length) {
        int n = send(fd, text + sent, length - sent, 0);
        if (n < 0) {
            return -1;
        }
        sent = sent + n;
    }
    return 0;
}

// tcp can join two messages or cut one in half,
// so we read one char at a time until '\n'
int recv_line(int fd, char buffer[], int size)
{
    int length = 0;
    char c;

    while (1) {
        int n = recv(fd, &c, 1, 0);
        if (n <= 0) {
            return n; // 0 = closed, -1 = error
        }
        if (c == '\n') {
            break;
        }
        if (length < size - 1) { // too long lines get cut
            buffer[length] = c;
            length++;
        }
    }
    buffer[length] = '\0';
    return 1;
}

// 1-16 characters: letters, digits, '_' or '-'
int is_valid_nick(const char nick[])
{
    int length = strlen(nick);

    if (length < 1 || length > MAX_NICK) {
        return 0;
    }
    for (int i = 0; i < length; i++) {
        if (!isalnum(nick[i]) && nick[i] != '_' && nick[i] != '-') {
            return 0;
        }
    }
    return 1;
}

// same rules as the user registration lab
int is_valid_password(const char password[])
{
    int length = strlen(password);
    int has_upper = 0;
    int has_lower = 0;
    int has_digit = 0;

    if (length < MIN_PASSWORD || length > MAX_PASSWORD) {
        return 0;
    }
    for (int i = 0; i < length; i++) {
        if (isupper(password[i])) {
            has_upper = 1;
        } else if (islower(password[i])) {
            has_lower = 1;
        } else if (isdigit(password[i])) {
            has_digit = 1;
        } else if (password[i] == ' ') {
            return 0; // no spaces
        }
    }
    return has_upper && has_lower && has_digit;
}

// file names can't be like "../../something"
int is_safe_file_name(const char name[])
{
    int length = strlen(name);

    if (length < 1 || length > 50 || name[0] == '.') {
        return 0;
    }
    for (int i = 0; i < length; i++) {
        if (!isalnum(name[i]) && name[i] != '.' && name[i] != '_' && name[i] != '-') {
            return 0;
        }
    }
    return 1;
}

// remove control characters (like ESC) so nobody messes up our terminal
void clean_text(char text[])
{
    int j = 0;

    for (int i = 0; text[i] != '\0'; i++) {
        if (!iscntrl(text[i]) || text[i] == '\t') {
            text[j] = text[i];
            j++;
        }
    }
    text[j] = '\0';
}

// djb2 hash, users.txt keeps this number instead of the password
unsigned long hash_password(const char password[])
{
    unsigned long hash = 5381;

    for (int i = 0; password[i] != '\0'; i++) {
        hash = hash * 33 + password[i];
    }
    return hash;
}

// returns 1 and the saved hash if the user is in users.txt
int find_user(const char nick[], unsigned long *hash)
{
    FILE *file = fopen(USERS_FILE, "r");
    char name[MAX_NICK + 1];
    unsigned long saved_hash;

    if (file == NULL) {
        return 0;
    }
    while (fscanf(file, "%16s %lu", name, &saved_hash) == 2) {
        if (strcmp(name, nick) == 0) {
            *hash = saved_hash;
            fclose(file);
            return 1;
        }
    }
    fclose(file);
    return 0;
}
