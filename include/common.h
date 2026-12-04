#ifndef COMMON_H
#define COMMON_H

#define PORT 6000          // not 5000, macOS uses it for airplay
#define MAX_LINE 1024      // longest line we send/receive
#define MAX_NICK 16
#define MIN_PASSWORD 10
#define MAX_PASSWORD 20
#define USERS_FILE "users.txt"

// send a whole line / receive one line (without the '\n')
int send_line(int fd, const char text[]);
int recv_line(int fd, char buffer[], int size);

// safety checks
int is_valid_nick(const char nick[]);
int is_valid_password(const char password[]);
int is_safe_file_name(const char name[]);
void clean_text(char text[]);

// users.txt has one user per line: "nick hash"
unsigned long hash_password(const char password[]);
int find_user(const char nick[], unsigned long *hash);

#endif
