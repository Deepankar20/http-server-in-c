#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/sendfile.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <errno.h>
#include <pthread.h>


int create_server_socket(){
    int sockfd = socket(AF_INET, SOCK_STREAM, 0);

    if(sockfd < 0){
        perror("socket error");
        return -1;
    }

    return sockfd;
}

int bind_socket(int fd, int port_number){
    if(fd < 0){
        perror("fd error");
        return -1;
    }

    int opt = 1;
    if (setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0) {
        perror("setsockopt SO_REUSEADDR failed");
        return -1;
    }

    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));

    addr.sin_family = AF_INET;
    addr.sin_port = htons(port_number);
    addr.sin_addr.s_addr = htonl(INADDR_ANY);

    if(bind(fd, (struct sockaddr *) &addr, sizeof(addr)) < 0){
        perror("error in binding");
        return -1;
    }

    return 0;
}

int start_listening(int fd){
    if(fd < 0){
        perror("fd error");
        return -1;
    }

    if(listen(fd, 128) < 0){
        perror("error in listening");
        return -1;
    }

    return 0;
}

int accept_client(int fd){
    if(fd < 0){
        perror("fd error");
        return -1;
    }

    struct sockaddr_in client_addr;
    socklen_t client_len = sizeof(client_addr);

    int client_fd = accept(fd, (struct sockaddr *)&client_addr, &client_len);

    if(client_fd < 0){
        perror("error in accepting");
        fprintf(stderr, "accept() failed: %s\n", strerror(errno));
        return -1;
    }

    return client_fd;
}

int handle_client(int client_fd){
    if(client_fd < 0){
        perror("fd error");
        return -1;
    }

    char buffer[4096];
    int SIZE = 4;

    int total = 0;


    while(1){

       ssize_t n = read(client_fd, buffer+total, sizeof(buffer) - total);

       if (n < 0) {
            perror("read error");
            return -1;
       }

       if (n == 0) {
            break;
       }
       
       total += n;

       if(strstr(buffer, "\r\n\r\n") != NULL){
        break;
       }

    }

    char *end_of_line = strstr(buffer, "\r\n");

    char request_line[1024];
    int len = end_of_line - buffer;
    strncpy(request_line, buffer, len);
    request_line[len] = '\0';

    char *method = strtok(request_line, " ");
    char *path   = strtok(NULL, " ");
    char *version = strtok(NULL, " ");

    struct Header {
        char key[128];
        char value[1024];
    };

    char *headers_start = end_of_line + 2;   // skip "\r\n"
    char header_line[1024];
    char *current = headers_start;

    struct Header headers[50];
    int header_count = 0;

    while (1) {
        char *next = strstr(current, "\r\n");

        if (!next) break;        
        if (next == current) {   
            break;
        }

        int header_len = next - current;
        strncpy(header_line, current, header_len);
        header_line[header_len] = '\0';

        char *colon = strchr(header_line, ':');
        if (colon) {
            *colon = '\0';

            char *key = header_line;
            char *value = colon + 1;

            while (*value == ' ') value++;

            strncpy(headers[header_count].key, key, sizeof(headers[header_count].key)-1);
            strncpy(headers[header_count].value, value, sizeof(headers[header_count].value)-1);

            header_count++;
        }

        current = next + 2;
    }



    return 0;
}

int main(){
    int server_fd = create_server_socket();
    if(server_fd < 0) return 1;

    if(bind_socket(server_fd, 3000) < 0) return 1;
    if(start_listening(server_fd) < 0) return 1;

    printf("Server running on http://localhost:3000 : \n");

    while(1){

        int client_fd = accept_client(server_fd);
        if(client_fd < 0) return 1;

        handle_client(client_fd);
        close(client_fd);
    }

    close(server_fd);
    return 0;
}



