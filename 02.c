#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <errno.h>
#include <signal.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <sys/select.h>

#define PORT 9090
#define MAX_CLIENTS  FD_SETSIZE
#define BUF_SIZE 1024

// l متغير يُعدّل فقط داخل معالج الإشارة 
volatile sig_atomic_t wasSigHup = 0;

// l معالج إشارة SIGHUP 
void sigHupHandler(int signo){wasSigHup = 1;}

int main(void){
    int listen_fd, client_fd;
    int clients[MAX_CLIENTS];
    int max_fd;
    struct sockaddr_in addr;
    fd_set readfds;
    char buffer[BUF_SIZE];

    // l1. إنشاء socket
    listen_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (listen_fd < 0) {
        perror("socket");
        exit(EXIT_FAILURE);
    }

    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(PORT);

    if (bind(listen_fd, (struct sockaddr*)&addr, sizeof(addr)) < 0) {
        perror("bind");
        close(listen_fd);
        exit(EXIT_FAILURE);
    }

    if (listen(listen_fd, 10) < 0) {
        perror("listen");
        close(listen_fd);
        exit(EXIT_FAILURE);
    }

    printf("Server listening on port %d\n", PORT);


    // l2. تسجيل معالج الإشارة 

    struct sigaction sa;
    sigemptyset(&sa.sa_mask);
    sa.sa_handler = sigHupHandler;
    sa.sa_flags = SA_RESTART;
    sigaction(SIGHUP, &sa, NULL);


   // l3. حظر الإشارة 

    sigset_t blockedMask, origMask;
    sigemptyset(&blockedMask);
    sigaddset(&blockedMask, SIGHUP);
    sigprocmask(SIG_BLOCK, &blockedMask, &origMask);

   // l تهيئة قائمة العملاء 
    for (int i = 0; i < MAX_CLIENTS; i++)
        clients[i] = -1;


   // l4. الحلقة الرئيسية 

    while (1) {
        FD_ZERO(&readfds);
        FD_SET(listen_fd, &readfds);
        max_fd = listen_fd;

        for (int i = 0; i < MAX_CLIENTS; i++) {
            if (clients[i] != -1) {
                FD_SET(clients[i], &readfds);
                if (clients[i] > max_fd)
                    max_fd = clients[i];
            }
        }

       // pselect: فك الحظر مؤقتاً 
        int ready = pselect(
            max_fd + 1,
            &readfds,
            NULL,
            NULL,
            NULL,
            &origMask
        );

        if (ready < 0) {
            if (errno == EINTR) {
                if (wasSigHup) {
                    printf("SIGHUP received\n");
                    wasSigHup = 0;
                }
                continue;
            } else {
                perror("pselect");
                break;
            }
        }

       // l اتصال جديد 
        if (FD_ISSET(listen_fd, &readfds)) {
            client_fd = accept(listen_fd, NULL, NULL);
            if (client_fd >= 0) {
                for (int i = 0; i < MAX_CLIENTS; i++) {
                    if (clients[i] == -1) {
                        clients[i] = client_fd;
                        printf("New client connected (fd=%d)\n", client_fd);
                        break;
                    }
                }
            }
        }

       // l بيانات من العملاء 
        for (int i = 0; i < MAX_CLIENTS; i++) {
            int fd = clients[i];
            if (fd != -1 && FD_ISSET(fd, &readfds)) {
                int n = read(fd, buffer, BUF_SIZE - 1);
                if (n <= 0) {
                    printf("Client disconnected (fd=%d)\n", fd);
                    close(fd);
                    clients[i] = -1;
                } else {
                    buffer[n] = '\0';
                    printf("Client %d: %s", fd, buffer);
                }
            }
        }
    }

    close(listen_fd);
    return 0;
}
