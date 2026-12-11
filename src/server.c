/*
 * chat server
 * usage: ./server [port]
 *
 * up to 10 users, each client gets its own thread.
 * only users in users.txt can log in (add them with ./adduser)
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <signal.h>
#include <pthread.h>
#include <arpa/inet.h>
#include <sys/socket.h>

#include "common.h"

#define MAX_CLIENTS 10
#define HISTORY_SIZE 10
#define HISTORY_FILE "chat_history.txt"
#define MAX_MESSAGE (MAX_LINE + 64) // a line + the nick in front

typedef struct {
    int fd;                  // -1 = free place
    char nick[MAX_NICK + 1]; // empty until logged in
} Client;

// shared by all threads, only use them with the mutex locked
Client clients[MAX_CLIENTS];
char history[HISTORY_SIZE][MAX_MESSAGE]; // the last 10 messages
int history_count = 0;
pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;

// send to everyone logged in except me
void send_to_others(int me, const char message[])
{
    for (int i = 0; i < MAX_CLIENTS; i++) {
        if (i != me && clients[i].fd != -1 && clients[i].nick[0] != '\0') {
            send_line(clients[i].fd, message);
        }
    }
}

// keeps only the last 10 messages
void add_to_history(const char message[])
{
    if (history_count == HISTORY_SIZE) {
        // full: move everything up one place, the oldest is lost
        for (int i = 1; i < HISTORY_SIZE; i++) {
            strcpy(history[i - 1], history[i]);
        }
        history_count--;
    }
    strcpy(history[history_count], message);
    history_count++;
}

// load old messages so the history survives a restart
void load_history(void)
{
    char message[MAX_MESSAGE];
    FILE *file = fopen(HISTORY_FILE, "r");

    if (file == NULL) {
        return; // no history yet
    }
    while (fgets(message, sizeof(message), file) != NULL) {
        add_to_history(message); // it already ends with '\n'
    }
    fclose(file);
}

void send_who_is_online(int fd)
{
    char message[MAX_MESSAGE] = "Online:";

    for (int i = 0; i < MAX_CLIENTS; i++) {
        if (clients[i].fd != -1 && clients[i].nick[0] != '\0') {
            strcat(message, " ");
            strcat(message, clients[i].nick);
        }
    }
    strcat(message, "\n");
    send_line(fd, message);
}

void send_history(int fd)
{
    send_line(fd, "--- last messages ---\n");
    for (int i = 0; i < history_count; i++) {
        send_line(fd, history[i]);
    }
    send_line(fd, "---------------------\n");
}

// client sends "LOGIN <nick> <password>", returns 1 if ok
int login(int me)
{
    char buffer[MAX_LINE];
    char nick[MAX_NICK + 1];
    char password[MAX_PASSWORD + 1];
    char message[MAX_MESSAGE];
    unsigned long saved_hash;
    int fd = clients[me].fd;

    if (recv_line(fd, buffer, sizeof(buffer)) <= 0) {
        return 0;
    }
    if (sscanf(buffer, "LOGIN %16s %20s", nick, password) != 2 || !is_valid_nick(nick)) {
        send_line(fd, "ERROR: wrong login message\n");
        return 0;
    }

    // does the user exist and is the password right?
    if (!find_user(nick, &saved_hash)) {
        send_line(fd, "ERROR: unknown user\n");
        return 0;
    }
    if (hash_password(password) != saved_hash) {
        send_line(fd, "ERROR: wrong password\n");
        return 0;
    }

    pthread_mutex_lock(&mutex);

    // same user can't log in twice
    for (int i = 0; i < MAX_CLIENTS; i++) {
        if (strcmp(clients[i].nick, nick) == 0) {
            pthread_mutex_unlock(&mutex);
            send_line(fd, "ERROR: you are already logged in\n");
            return 0;
        }
    }

    strcpy(clients[me].nick, nick);
    send_line(fd, "OK\n");
    send_who_is_online(fd);
    send_history(fd);

    snprintf(message, sizeof(message), "*** %s joined the chat\n", nick);
    send_to_others(me, message);

    pthread_mutex_unlock(&mutex);

    printf("%s logged in\n", nick);
    return 1;
}

void* client_thread(void* arg)
{
    int me = *(int*)arg; // our place in clients[]
    int fd = clients[me].fd;
    char buffer[MAX_LINE];
    char message[MAX_MESSAGE];
    FILE *file;

    free(arg);

    if (login(me) == 1) {
        while (recv_line(fd, buffer, sizeof(buffer)) > 0) {
            clean_text(buffer);

            if (strcmp(buffer, "/quit") == 0) {
                break;
            } else if (strcmp(buffer, "/who") == 0) {
                pthread_mutex_lock(&mutex);
                send_who_is_online(fd);
                pthread_mutex_unlock(&mutex);
            } else if (strcmp(buffer, "/history") == 0) {
                pthread_mutex_lock(&mutex);
                send_history(fd);
                pthread_mutex_unlock(&mutex);
            } else if (strncmp(buffer, "/file ", 6) == 0 || strncmp(buffer, "/data ", 6) == 0 ||
                       strcmp(buffer, "/endfile") == 0) {
                // part of a file, just pass it on
                snprintf(message, sizeof(message), "%s\n", buffer);
                pthread_mutex_lock(&mutex);
                send_to_others(me, message);
                pthread_mutex_unlock(&mutex);
            } else if (buffer[0] == '/') {
                send_line(fd, "Unknown command, type /help\n");
            } else if (buffer[0] != '\0') {
                // a normal message: "toiba: hello"
                snprintf(message, sizeof(message), "%s: %s\n", clients[me].nick, buffer);
                printf("%s", message);

                pthread_mutex_lock(&mutex);
                send_to_others(me, message);
                add_to_history(message);
                file = fopen(HISTORY_FILE, "a");
                if (file != NULL) {
                    fprintf(file, "%s", message);
                    fclose(file);
                }
                pthread_mutex_unlock(&mutex);
            }
        }
        printf("%s left\n", clients[me].nick);
    }

    // free the place and tell the others
    pthread_mutex_lock(&mutex);
    if (clients[me].nick[0] != '\0') {
        snprintf(message, sizeof(message), "*** %s left the chat\n", clients[me].nick);
        send_to_others(me, message);
    }
    clients[me].fd = -1;
    clients[me].nick[0] = '\0';
    pthread_mutex_unlock(&mutex);

    close(fd);
    return NULL;
}

int main(int argc, char *argv[])
{
    int server_fd, client_fd;
    int port = PORT;
    int yes = 1;
    struct sockaddr_in server_addr;
    pthread_t thread;
    FILE *users;

    if (argc > 1) {
        port = atoi(argv[1]);
        if (port < 1 || port > 65535) {
            printf("Invalid port: %s\n", argv[1]);
            return 1;
        }
    }

    users = fopen(USERS_FILE, "r");
    if (users == NULL) {
        printf("No users yet. Add one with: ./adduser <nickname>\n");
        return 1;
    }
    fclose(users);

    setbuf(stdout, NULL); // print straight away (also when output goes to a file)

    // if a client disappears send() returns an error instead of killing the server
    signal(SIGPIPE, SIG_IGN);

    for (int i = 0; i < MAX_CLIENTS; i++) {
        clients[i].fd = -1;
        clients[i].nick[0] = '\0';
    }
    load_history();

    /* 1. create the server socket (IPv4, TCP) */
    server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd < 0) {
        printf("Error creating socket\n");
        return 1;
    }
    // so we can restart the server on the same port straight away
    setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof(yes));

    /* 2. server address */
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(port);
    server_addr.sin_addr.s_addr = INADDR_ANY;

    /* 3. bind the socket to the port */
    if (bind(server_fd, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        printf("Error binding socket (is the port already used?)\n");
        close(server_fd);
        return 1;
    }

    /* 4. listen for connections */
    if (listen(server_fd, 5) < 0) {
        printf("Error listening\n");
        close(server_fd);
        return 1;
    }
    printf("Server is waiting for clients on port %d...\n", port);

    while (1) {
        /* 5. accept a client */
        client_fd = accept(server_fd, NULL, NULL);
        if (client_fd < 0) {
            printf("Error accepting client\n");
            continue;
        }

        /* 6. find a free place and start a thread for the client */
        int place = -1;
        pthread_mutex_lock(&mutex);
        for (int i = 0; i < MAX_CLIENTS; i++) {
            if (clients[i].fd == -1) {
                clients[i].fd = client_fd;
                place = i;
                break;
            }
        }
        pthread_mutex_unlock(&mutex);

        if (place == -1) {
            send_line(client_fd, "ERROR: the chat is full\n");
            close(client_fd);
            continue;
        }

        int *arg = malloc(sizeof(int)); // each thread gets its own copy
        if (arg == NULL) {
            printf("Error: out of memory\n");
            pthread_mutex_lock(&mutex);
            clients[place].fd = -1;
            pthread_mutex_unlock(&mutex);
            close(client_fd);
            continue;
        }
        *arg = place;
        pthread_create(&thread, NULL, client_thread, arg);
        pthread_detach(thread); // we don't join these threads, they clean up by themselves
    }

    /* 7. close (never reached, stop the server with ctrl+c) */
    close(server_fd);
    return 0;
}
