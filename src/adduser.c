/*
 * adds a user to users.txt so they can log in
 * usage: ./adduser <nickname>  (in the same folder as the server)
 */
#include <stdio.h>
#include <string.h>

#include "common.h"

int main(int argc, char *argv[])
{
    char password[MAX_PASSWORD + 2];
    unsigned long hash;
    FILE *file;

    if (argc != 2 || !is_valid_nick(argv[1])) {
        printf("Usage: %s <nickname>  (1-16 letters, digits, _ or -)\n", argv[0]);
        return 1;
    }
    if (find_user(argv[1], &hash)) {
        printf("%s is already registered\n", argv[1]);
        return 1;
    }

    printf("Enter a password for %s: ", argv[1]);
    if (fgets(password, sizeof(password), stdin) == NULL) {
        return 1;
    }
    password[strcspn(password, "\n")] = '\0';

    if (!is_valid_password(password)) {
        printf("Invalid password. It must have:\n");
        printf("  - between %d and %d characters\n", MIN_PASSWORD, MAX_PASSWORD);
        printf("  - at least one uppercase letter\n");
        printf("  - at least one lowercase letter\n");
        printf("  - at least one digit\n");
        return 1;
    }

    // save the nick and the hash, not the password
    file = fopen(USERS_FILE, "a");
    if (file == NULL) {
        printf("Error opening %s\n", USERS_FILE);
        return 1;
    }
    fprintf(file, "%s %lu\n", argv[1], hash_password(password));
    fclose(file);

    printf("User %s registered!\n", argv[1]);
    return 0;
}
