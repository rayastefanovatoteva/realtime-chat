/*
 * chat client
 * usage: ./client <nickname> [server ip] [port]
 *
 * main() reads what we type and sends it,
 * receive_messages() runs in a second thread and prints what arrives
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>
#include <arpa/inet.h>
#include <sys/socket.h>

#include "common.h"

int client_fd; // used by both threads

// runs in the second thread
void* receive_messages(void* arg)
{
    char buffer[MAX_LINE];
    char from[MAX_NICK + 1];
    char name[51];
    char file_name[100] = "";
    FILE *file = NULL; // the file we are receiving

    while (recv_line(client_fd, buffer, sizeof(buffer)) > 0) {
        clean_text(buffer);

        if (sscanf(buffer, "/file %16s %50s", from, name) == 2) {
            // someone sends us a file, save it as received_<name>
            if (is_safe_file_name(name)) {
                snprintf(file_name, sizeof(file_name), "received_%s", name);
                file = fopen(file_name, "w");
                printf("%s is sending you %s\n", from, name);
            }
        } else if (strncmp(buffer, "/data ", 6) == 0) {
            if (file != NULL) {
                fprintf(file, "%s\n", buffer + 6); // one line of the file
            }
        } else if (strcmp(buffer, "/endfile") == 0) {
            if (file != NULL) {
                fclose(file);
                file = NULL;
                printf("File saved as %s\n", file_name);
            }
        } else {
            printf("%s\n", buffer); // a normal message
        }
    }

    // connection closed
    if (file != NULL) {
        fclose(file);
    }
    printf("Disconnected from the server.\n");
    exit(0);
    return arg;
}

// /send <file>, sends a text file line by line
void send_file(const char file_name[], const char nick[])
{
    char line[900];
    char message[MAX_LINE];
    FILE *file;

    if (!is_safe_file_name(file_name)) {
        printf("Use a file in this folder, with only letters, digits, '.', '_' or '-'\n");
        return;
    }
    file = fopen(file_name, "r");
    if (file == NULL) {
        printf("Could not open %s\n", file_name);
        return;
    }

    snprintf(message, sizeof(message), "/file %s %s\n", nick, file_name);
    send_line(client_fd, message);

    while (fgets(line, sizeof(line), file) != NULL) {
        line[strcspn(line, "\n")] = '\0';
        snprintf(message, sizeof(message), "/data %s\n", line);
        send_line(client_fd, message);
    }

    send_line(client_fd, "/endfile\n");
    fclose(file);
    printf("File sent!\n");
}

int main(int argc, char *argv[])
{
    struct sockaddr_in server_addr;
    char buffer[MAX_LINE];
    char password[MAX_PASSWORD + 2];
    char ip[50] = "127.0.0.1";
    int port = PORT;
    pthread_t thread;

    if (argc < 2 || !is_valid_nick(argv[1])) {
        printf("Usage: %s <nickname> [server ip] [port]\n", argv[0]);
        printf("The nickname has 1-16 letters, digits, _ or -\n");
        return 1;
    }
    if (argc > 2) {
        strncpy(ip, argv[2], sizeof(ip) - 1);
    }
    if (argc > 3) {
        port = atoi(argv[3]);
        if (port < 1 || port > 65535) {
            printf("Invalid port: %s\n", argv[3]);
            return 1;
        }
    }

    /* 1. create a TCP socket */
    client_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (client_fd < 0) {
        printf("Error creating socket\n");
        return 1;
    }

    /* 2. server address */
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(port);
    if (inet_pton(AF_INET, ip, &server_addr.sin_addr) != 1) {
        printf("Invalid IP address: %s\n", ip);
        return 1;
    }

    /* 3. connect to the server */
    if (connect(client_fd, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        printf("Error connecting to server (is it running?)\n");
        close(client_fd);
        return 1;
    }

    /* 4. log in: "LOGIN <nick> <password>" */
    printf("Password: ");
    fflush(stdout);
    if (fgets(password, sizeof(password), stdin) == NULL) {
        close(client_fd);
        return 1;
    }
    password[strcspn(password, "\n")] = '\0';

    snprintf(buffer, sizeof(buffer), "LOGIN %s %s\n", argv[1], password);
    send_line(client_fd, buffer);

    if (recv_line(client_fd, buffer, sizeof(buffer)) <= 0 || strcmp(buffer, "OK") != 0) {
        clean_text(buffer);
        printf("Login failed. %s\n", buffer);
        close(client_fd);
        return 1;
    }
    printf("Logged in! Type /help to see the commands.\n");

    /* 5. thread that receives messages */
    pthread_create(&thread, NULL, receive_messages, NULL);

    /* 6. read what we type and send it */
    while (fgets(buffer, sizeof(buffer) - 1, stdin) != NULL) {
        // no '\n' = message too long (like in the registration lab)
        if (strchr(buffer, '\n') == NULL) {
            int c;
            while ((c = getchar()) != '\n' && c != EOF) {
                // throw away the rest of the line
            }
            printf("Message too long, not sent\n");
            continue;
        }

        if (strcmp(buffer, "/help\n") == 0) {
            printf("Commands:\n");
            printf("  /who           who is online\n");
            printf("  /history       the last 10 messages\n");
            printf("  /send <file>   send a text file to everyone\n");
            printf("  /quit          leave the chat\n");
        } else if (strncmp(buffer, "/send ", 6) == 0) {
            buffer[strcspn(buffer, "\n")] = '\0';
            send_file(buffer + 6, argv[1]);
        } else if (strcmp(buffer, "/quit\n") == 0) {
            break;
        } else {
            // messages and other commands go to the server as they are
            send_line(client_fd, buffer);
        }
    }

    /* 7. tell the server we leave and wait for the receive thread
          (it ends the program when the server closes the connection) */
    send_line(client_fd, "/quit\n");
    pthread_join(thread, NULL);
    return 0;
}
