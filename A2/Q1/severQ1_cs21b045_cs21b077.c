/* 
    Music_TCP_Server
    Authors :
        * Kumaresan (CS21B045)
        * Shruthi   (CS21B077)
*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <pthread.h>
#include <signal.h>
#include <arpa/inet.h>
#include <stdatomic.h>

#define BUFFER_SIZE 4096

int server_fd;
int port;
struct sockaddr_in address;
int addrlen = sizeof(address);
char path[1024];
volatile int max_clients;
volatile int active_clients = 0;
pthread_mutex_t active_clients_lock = PTHREAD_MUTEX_INITIALIZER;

void remove_trailing_new_line(char *string)
{
    int string_length = strlen(string);
    string[string_length - 1] = '\0';
}

void sigint_handler(int signum) 
{
    printf("\nReceived SIGINT, closing server...\n");
    if (server_fd != -1) {
        close(server_fd); // Close server socket
    }
    close(server_fd);
    exit(EXIT_SUCCESS);
}

void* request(void* args)
{
    long int client_fd = (long int )args;
    int can_continue = 1;
    
    // Check Admission Control
    pthread_mutex_lock(&active_clients_lock);
    if(active_clients == max_clients) can_continue =0;
    else active_clients++;
    pthread_mutex_unlock(&active_clients_lock);
    
    // Send Client status
    char client_ip[INET_ADDRSTRLEN];
    inet_ntop(AF_INET, &(address.sin_addr), client_ip, INET_ADDRSTRLEN);
    if(can_continue==0) 
    {
        printf("Client : %s got rejected because server is full. Active users %d\n", client_ip,active_clients);
        close(client_fd);
        return NULL;
    }
    printf("Client Connected : %s Active users %d\n", client_ip,active_clients); 
    
    // Data Initialization
    char songId[2];
    char buffer[BUFFER_SIZE];
    char localPath[BUFFER_SIZE];

    // Receive SongID
    recv(client_fd, songId, sizeof(songId), 0); 
    songId[1] = '\0';
    printf("SongId :%s , IP : %s\n",songId,client_ip); //Ouput SongId to Server Log

    // Compute path of song requested
    strcpy(localPath,path);
    strcat(localPath,"/");
    strcat(localPath,songId);
    strcat(localPath,".mp3");

    printf("File : %s\n",localPath);

    // Open Song File    
    FILE * fp = fopen(localPath,"rb");
    if(fp == NULL)
    {
        printf("Error Opening File\n");
        pthread_mutex_lock(&active_clients_lock);
        active_clients--;
        pthread_mutex_unlock(&active_clients_lock);
        printf("Exiting from client:%s\n",client_ip);
        fclose(fp);
        close(client_fd);
        return NULL;
   }

    // Stream Song in Buffer size of 1024 bytes till EOF
    int bytes_read = fread(buffer,1,BUFFER_SIZE,fp);
    while(bytes_read>0)
    {
        if(send(client_fd, buffer, bytes_read, 0)!= bytes_read)
        {
            perror("Error writing to client_fd\n");
            pthread_mutex_lock(&active_clients_lock);
            active_clients--;
            pthread_mutex_unlock(&active_clients_lock);
            printf("Exiting from client:%s\n",client_ip);
            fclose(fp);
            close(client_fd);
            return NULL;
        }
        bytes_read = fread(buffer,1,BUFFER_SIZE,fp);
        // sleep(1);// to check if the simultaneous users is less than max clients

    }

    //CleanUp
    printf("done client\n");
    pthread_mutex_lock(&active_clients_lock);
    active_clients--;
    pthread_mutex_unlock(&active_clients_lock);
    printf("Exiting from client:%s\n",client_ip);
    fclose(fp);
    close(client_fd);
    return NULL;
}

int main(int argc, char *argv[] ) 
{
    if(argc != 4) { printf("Wrong Number of Arguments\n1.Port\n2.Dir\n3.Max_Clients\n"); exit(EXIT_FAILURE); }
    
    int port = atoi(argv[1]);
    strcpy(path,"./");
    strcat(path,argv[2]);
    max_clients = atoi(argv[3]);

    // SOCKET - Create TCP socket
    if ((server_fd = socket(AF_INET, SOCK_STREAM, 0)) == 0) {
        perror("Socket creation failed\n");
        exit(EXIT_FAILURE);
    }

    signal(SIGINT, sigint_handler);

    // Set server address details
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY;
    address.sin_port = htons(port);

    // BIND - Bind socket to address and port
    if (bind(server_fd, (struct sockaddr *)&address, sizeof(address)) < 0) {
        perror("Binding failed\n");
        exit(EXIT_FAILURE);
    }

    // LISTEN - Start listening for incoming connections
    if (listen(server_fd, max_clients) < 0) {
        perror("Listening failed\n");
        exit(EXIT_FAILURE);
    }

    printf("Server listening on port %d\n", port);
    long int client_fd_p; //Initialize client_fd_pointer
 
    // Keep looking for requests
    while(1)
    {
        if ((client_fd_p = accept(server_fd, (struct sockaddr *)&address, (socklen_t*)&(addrlen))) < 0) {
            perror("Acceptance failed\n");
            exit(EXIT_FAILURE);
        }
        pthread_t handle_request; 
        pthread_create(&handle_request, NULL, &request, (void *)client_fd_p);
     }
    close(server_fd);
    
    return 0;
}