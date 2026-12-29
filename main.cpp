#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <pthread.h>

#define ARDUINO_IP "192.168.1.50"
#define ARDUINO_PORT 8888
#define WEB_PORT 8080

void arduino_udp_gonder(const char* mesaj) {
    if (!mesaj) return;
    int sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    if (sockfd < 0) return;

    struct sockaddr_in servaddr;
    memset(&servaddr, 0, sizeof(servaddr));
    servaddr.sin_family = AF_INET;
    servaddr.sin_port = htons(ARDUINO_PORT);

    if (inet_pton(AF_INET, ARDUINO_IP, &servaddr.sin_addr) > 0) {
        sendto(sockfd, mesaj, strlen(mesaj), 0, (const struct sockaddr *)&servaddr, sizeof(servaddr));
    }
    close(sockfd);
}

void dosya_gonder(int client_fd, const char* yol, const char* content_type) {
    FILE* f = fopen(yol, "rb");
    if (!f) {
        const char* not_found = "HTTP/1.1 404 Not Found\r\nContent-Length: 9\r\nConnection: close\r\n\r\nBulunamadi";
        send(client_fd, not_found, strlen(not_found), 0);
        return;
    }

    fseek(f, 0, SEEK_END);
    long fsize = ftell(f);
    fseek(f, 0, SEEK_SET);

    if (fsize <= 0 || fsize > 2097152) {
        fclose(f);
        return;
    }

    char* data = (char*)malloc(fsize + 1);
    if (!data) {
        fclose(f);
        return;
    }

    fread(data, 1, fsize, f);
    fclose(f);

    char header[256];
    snprintf(header, sizeof(header),
             "HTTP/1.1 200 OK\r\nContent-Type: %s; charset=UTF-8\r\nContent-Length: %ld\r\nConnection: close\r\n\r\n",
             content_type, fsize);

    send(client_fd, header, strlen(header), 0);
    send(client_fd, data, fsize, 0);
    free(data);
}

void* web_sunucu_thread(void* arg) {
    int server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd < 0) return NULL;

    int opt = 1;
    setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    struct sockaddr_in address;
    memset(&address, 0, sizeof(address));
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY;
    address.sin_port = htons(WEB_PORT);

    if (bind(server_fd, (struct sockaddr*)&address, sizeof(address)) < 0) {
        close(server_fd);
        return NULL;
    }

    if (listen(server_fd, 5) < 0) {
        close(server_fd);
        return NULL;
    }

    char req[1024];
    while (1) {
        int client_fd = accept(server_fd, NULL, NULL);
        if (client_fd < 0) {
            usleep(100000);
            continue;
        }

        memset(req, 0, sizeof(req));
        int bytes = recv(client_fd, req, sizeof(req) - 1, 0);
        if (bytes > 0) {
            if (strstr(req, "GET /style.css")) {
                dosya_gonder(client_fd, "/app0/assets/style.css", "text/css");
            } else if (strstr(req, "GET /send")) {
                arduino_udp_gonder("ArduinoPs4:TETIKLENDI");
                const char* ok = "HTTP/1.1 200 OK\r\nContent-Length: 2\r\nConnection: close\r\n\r\nOK";
                send(client_fd, ok, strlen(ok), 0);
            } else {
                dosya_gonder(client_fd, "/app0/assets/index.html", "text/html");
            }
        }
        close(client_fd);
    }

    close(server_fd);
    return NULL;
}

int main(void) {
    pthread_t web_tid;
    if (pthread_create(&web_tid, NULL, web_sunucu_thread, NULL) == 0) {
        pthread_detach(web_tid);
    }

    long sayac = 0;
    char buffer[128];

    while (1) {
        long sonuc = (sayac * sayac) + 42;
        memset(buffer, 0, sizeof(buffer));
        snprintf(buffer, sizeof(buffer), "ArduinoPs4:%ld", sonuc);
        arduino_udp_gonder(buffer);

        sayac++;
        sleep(1);
    }

    return 0;
}
