#include <stdio.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <sys/epoll.h>
#include <netinet/in.h>
#include <netinet/ip.h>
#include <string.h>
#include <errno.h>
#include <unistd.h>
#include <fcntl.h>


// Helper function for epolling, sets non-blocking, returns -1 on failure
static int setnonblocking(int fd) {
	int flags = fcntl(fd, F_GETFL, 0);
	if (flags == -1) return -1;
    return fcntl(fd, F_SETFL, flags | O_NONBLOCK);
}

int main() {
	// Disable output buffering
	setbuf(stdout, NULL);
	setbuf(stderr, NULL);
	
	// You can use print statements as follows for debugging, they'll be visible when running tests.
	printf("Logs from your program will appear here!\n");
    
	// Initializing const socket code
	const int CONNECTION_BACKLOG = 5, MAX_EVENTS = 5;

    // Initializing mutable socket code	
	int server_fd, epoll_fd, event_count, client_fd;
	socklen_t client_addr_len;
	struct sockaddr_in client_addr;
	struct epoll_event ev, events[MAX_EVENTS];
	
	server_fd = socket(AF_INET, SOCK_STREAM, 0);
	if (server_fd == -1) {
		printf("Socket creation failed: %s...\n", strerror(errno));
		return 1;
	}
	
	// Since the tester restarts your program quite often, setting SO_REUSEADDR
	// ensures that we don't run into 'Address already in use' errors
	int reuse = 1;
	if (setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse)) < 0) {
		printf("SO_REUSEADDR failed: %s \n", strerror(errno));
		return 1;
	}
	
	struct sockaddr_in serv_addr = { .sin_family = AF_INET ,
									 .sin_port = htons(6379),
									 .sin_addr = { htonl(INADDR_ANY) },
									};
	
	if (bind(server_fd, (struct sockaddr *) &serv_addr, sizeof(serv_addr)) != 0) {
		printf("Bind failed: %s \n", strerror(errno));
		return 1;
	}
	
	int connection_backlog = CONNECTION_BACKLOG;
	if (listen(server_fd, connection_backlog) != 0) {
		printf("Listen failed: %s \n", strerror(errno));
		return 1;
	}
    
	// epoll code to mutliplex several sockets/clients
	epoll_fd = epoll_create1(0);
	if (epoll_fd == -1) {
	    printf("epoll_create1: %s \n", strerror(errno));
		return 1;
	}

	ev.events = EPOLLIN;
	ev.data.fd = server_fd;
	if (epoll_ctl(epoll_fd, EPOLL_CTL_ADD, server_fd, &ev) == -1) {
		printf("epoll_ctl, listen_sock: %s \n", strerror(errno));
		return 1;
	}
    
	/* TODO: potentially remove if epoll takes care of logic away in main loop
	printf("Waiting for a client to connect...\n");
	client_addr_len = (socklen_t) sizeof(client_addr);
       
	
	// potential TODO: remove this and replace it with epolling logic
	int client_fd = accept(
		server_fd, 
		(struct sockaddr *) &client_addr,
		&client_addr_len
	);

	if (client_fd == -1) {
		printf("Accept failed: %s \n", strerror(errno));
		return 1;
	}
	printf("Client connected\n");
    */
	const char * response = "+PONG\r\n";
	// buffer to receieve incoming client input
	char buf[1024];

	// Main server loop
	while (1) {
		event_count = epoll_wait(epoll_fd, events, MAX_EVENTS, -1);
	
		if (event_count == -1) {
			printf("epoll_wait: %s \n", strerror(errno));
	        close(server_fd);
			return 1;
		}

		for(int n = 0; n < event_count; n++) {
           if (events[n].data.fd == server_fd) {
			   client_fd = accept(
							server_fd, 
							(struct sockaddr *) &client_addr,
							&client_addr_len
						   );

			   if (client_fd == -1) {
				   printf("Accept failed: %s \n", strerror(errno));
	               close(server_fd);
				   return 1;
			   }
			   if (setnonblocking(client_fd) == -1) {
				   printf("setnonblocking failed: %s \n", strerror(errno));
				   close(server_fd);
				   return 1;
			   }
			   ev.events = EPOLLIN | EPOLLET;
			   ev.data.fd = client_fd;
			   if (epoll_ctl(epoll_fd, EPOLL_CTL_ADD, client_fd, &ev) == -1) {
				   printf("epoll_ctl, client_fd: %s \n", strerror(errno));
	               close(server_fd);
				   return 1;
			   }

			   printf("Client %d connected\n", n); 

		   } else {
			   // TODO: handle registered clients
			   client_fd = events[n].data.fd;
			   ssize_t bytes_read = recv(client_fd, buf, sizeof(buf), 0);
			   if (bytes_read < 0) {
				   printf("Receive failed: %s \n", strerror(errno));
				   return 1;
			   } else if (bytes_read == 0) {
				   printf("Client %d closed the connection.\n", n);
			   } else if (send(client_fd, response, strlen(response), 0) < 0) {
				   printf("Pong failed: %s \n", strerror(errno));
			   }
		   }

		}
/* 
		ssize_t bytes_read = recv(client_fd, buf, sizeof(buf), 0);
		
		if (bytes_read < 0) {
            printf("Receive failed: %s \n", strerror(errno));
			return 1;
		} else if(bytes_read == 0) {
			printf("Client closed the connection.\n");

			if (listen(server_fd, connection_backlog) != 0) {
				printf("Listen failed: %s \n", strerror(errno));
				return 1;
			}
	
			client_fd = accept(
				server_fd, 
				(struct sockaddr *) &client_addr,
				&client_addr_len
			);
			
			if (client_fd == -1) {
				printf("Accept failed: %s \n", strerror(errno));
				close(server_fd);
				return 1;
		    } else {
				printf("Client Connected\n");
			}
	    } else if (send(client_fd, response, strlen(response), 0) < 0) {
		    printf("Pong failed: %s \n", strerror(errno));
		} */
	}
	close(server_fd);

	return 0;
}
