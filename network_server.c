#include <sys/types.h>
#include <sys/socket.h>
#include <netdb.h>
#include <arpa/inet.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include <sys/sendfile.h>
#include <fcntl.h>

int main(int argc, char **argv){
    int s, new_s;
    struct addrinfo hints, *servinfo, *i;
    struct sockaddr_storage client_addr;
    socklen_t sin_size;
    int status;

    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_flags = AI_PASSIVE;

    //1. GET ADDRESS INFO
    if((status = getaddrinfo(NULL, argv[1], &hints, &servinfo)) != 0){
        fprintf(stderr, "getaddrinfo: %s\n", gai_strerror(status));
        exit(1);
    }

    //Iterate servinfo nodes
    for(i = servinfo; i != NULL; i = servinfo->ai_next){

        //2. INIT SOCKET
        if((s = socket(i->ai_family, i->ai_socktype, i->ai_protocol)) == -1){
            perror("server: socket\n");
            continue;
        }

        //3. BIND SOCKET
        if((bind(s, i->ai_addr, i->ai_addrlen)) == -1){
            close(s);
            perror("server: bind\n");
            continue;
        }

        break;
    }

    freeaddrinfo(servinfo);

    if(!i){
        fprintf(stderr, "server: failed to bind\n");
        exit(1);
    }

    if(listen(s, 1) == -1){
        perror("server: listen\n");
        exit(1);
    }

    printf("server: waiting for connections...\n");

    socklen_t addr_size = sizeof(client_addr);
    //4. ACCEPT CONNECTION
    new_s = accept(s, (struct sockaddr *)&client_addr, &addr_size);
    if(new_s == -1){
        perror("server: accept");
        exit(1);
    }

    char buffer[256] = {0};
    recv(new_s, buffer, 256, 0);
    char *fpath = buffer + 5;
    *strchr(fpath, ' ') = 0;
    int fd = open(fpath, O_RDONLY);

    //5. SEND FILE
    sendfile(new_s, fd, 0, 256);

    close(fd);
    close(s);
    close(new_s);
}