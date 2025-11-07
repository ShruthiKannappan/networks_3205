/* 
    Chat_TCP_Server
    Authors :
        * Kumaresan (CS21B045)
        * Shruthi   (CS21B077)
*/

//Headers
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
#include <stdbool.h>
#include <stdatomic.h>
#include <errno.h>
#include<poll.h>

// Hash Defines
#define BUFFER_SIZE 1024
#define MAX_CLIENTS 1024
#define SAME_USERNAME -2
#define SLOT_FULL -1

// Data Structures
struct clientData
{
    char* userName;
    bool isAlive;
    pthread_t read_thread;
    pthread_t write_thread;
    int client_fd;
    int client_index;
    bool write_finished;
    bool read_finished;
    pthread_mutex_t write_to_client_lock ;
    
};

struct t_eventData{
    struct clientData * cd ;    
};

// Consts
const char welcome_message[BUFFER_SIZE] = "Welcome to AyonFanClub!!\nEnter Username: ";
const char chat_welcome_message[BUFFER_SIZE] = "You have joined the chatroom!!!XD\n";
const char rejection_full_message[BUFFER_SIZE] = "AyonFanClub is Full, Sorry\n";
const char rejection_sameName_message[BUFFER_SIZE] = "Username is already taken, Join with another username\n";
const char timeout_message[BUFFER_SIZE]= "U have been kicked out due to inactivity!!!";

// Globals and Locks and CVs
int timeout;
int server_fd;
struct sockaddr_in address;
int addrlen = sizeof(address);
int max_clients;
int port;
bool server_is_alive = true;
struct clientData* allClientData[MAX_CLIENTS];

char write_buffer[BUFFER_SIZE];
bool iswritebufferfull = false;


volatile int number_of_writes_finished=0;

volatile int number_of_active_users = 0;

pthread_cond_t write_buffer_full=PTHREAD_COND_INITIALIZER;
pthread_mutex_t write_buffer_full_lock = PTHREAD_MUTEX_INITIALIZER;

pthread_mutex_t broadcast_message_lock = PTHREAD_MUTEX_INITIALIZER;

int current_broadcast_user_id ;
volatile bool is_reset_done= true;

pthread_cond_t is_reset_done_cond_var = PTHREAD_COND_INITIALIZER;
pthread_mutex_t is_reset_done_cond_var_lock = PTHREAD_MUTEX_INITIALIZER;

pthread_cond_t read_done = PTHREAD_COND_INITIALIZER;
pthread_mutex_t read_done_lock = PTHREAD_MUTEX_INITIALIZER;

pthread_mutex_t all_client_data_access_lock = PTHREAD_MUTEX_INITIALIZER;

// Main Function Utilities
void sigint_handler(int signum);
void initializeSocket();
void createSocket();
void bindAndListen();
void* processClient(void * args);

// Setting Up Client
int findEmptySlot(struct clientData* allClientData[], char* username);
void* read_handler(void* args);
void* write_handler(void * args);
pthread_t setup_incoming_message_listener(struct clientData * cd);
pthread_t setup_outgoing_message_listener(struct clientData * cd);


// Client Thread Utilities
void create_new_client_entry(struct clientData * currentClient, char* userName, int clientsocket,int clientid);
void write_to_buffer(int client_index,char message[BUFFER_SIZE], char* userName, bool prefix);
void reset_buffer(struct clientData * cd);
void broadcast_to_all_users(struct clientData * cd, char message[],bool prefix);
void broadcast_user_joined(struct clientData * cd);
void list(struct clientData * cd);
void bye(struct clientData * cd);
void wait_till_write_buffer_is_full(struct clientData * cd);
void send_others_message_to_client(struct clientData * cd);
void update_and_signal_writeThreads(struct clientData * cd);
void wait_till_reset(struct clientData * cd);
void wait_till_read_done(struct clientData * cd);
void initializeClient(int* newclient_p, int client_id, char* username, char* client_ip);
void exit_client(struct clientData *cd);
void broadcast_user_left(struct clientData * cd);



int main(int argc, char *argv[] ) 
{
    if(argc != 4)   { printf("Wrong Number of Arguments\n1.Port\n2.Max_Clients\n3.Timeout\n"); exit(EXIT_FAILURE); }
    
    port = atoi(argv[1]);
    max_clients = atoi(argv[2]);
    timeout = atoi(argv[3]);

    initializeSocket();

    printf("Server listening on port %d\n", port);
    int* client_fd_p = malloc(sizeof(int));         //Initialize client_fd_pointer

    memset(allClientData,0,sizeof(struct clientData *)*max_clients);

    // Keep looking for join requests
    while(server_is_alive)
    {
        if ((*client_fd_p = accept(server_fd, (struct sockaddr *)&address, (socklen_t*)&(addrlen))) < 0) {
            perror("Acceptance failed\n");
            exit(EXIT_FAILURE);
        }
        
        pthread_t client_process;
        int* newclient = malloc(sizeof(int)); 
        *newclient = *client_fd_p;
        pthread_create(&client_process,NULL,&processClient,(void *)newclient);
    }
    close(server_fd);
    
    return 0;
}

void initializeSocket()
{
    createSocket();
    bindAndListen();
}

void createSocket()
{
    // SOCKET - Create TCP socket
    if ((server_fd = socket(AF_INET, SOCK_STREAM, 0)) == 0) {
        perror("Socket creation failed\n");
        exit(EXIT_FAILURE);
    }
    signal(SIGINT, sigint_handler);
}

void bindAndListen()
{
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
}

void create_new_client_entry(struct clientData * currentClient, char* username, int clientsocket,int clientid)
{
    atomic_fetch_add(&number_of_active_users, 1);
    currentClient->userName = malloc(sizeof(username));
    strcpy(currentClient->userName,username);
    currentClient->isAlive=true;
    currentClient->client_fd = clientsocket;
    currentClient->client_index = clientid;
    currentClient->read_finished= false;
    currentClient->write_finished= false;
    pthread_mutex_init(&currentClient->write_to_client_lock,NULL);
    
}
void* read_handler(void * args)
{
    struct clientData* cd = (struct clientData*) args;
    char message[BUFFER_SIZE];
    struct pollfd clientpoll;
    // Initializing Timer
    memset(&clientpoll,0,sizeof(struct pollfd));
    clientpoll.fd = cd->client_fd;
    clientpoll.events = POLLIN;
    broadcast_user_joined(cd);
    int ret;
    while(cd->isAlive)
    {
        ret = poll(&clientpoll,1,1000*timeout);
        if(ret == 0 )
        {
            printf("[TIMER LOGS: client %s has been timed out]\n",cd->userName);
            send(cd->client_fd,timeout_message,BUFFER_SIZE,0);
            bye(cd);
            break;
        }
        else if(ret<0)
        {
            perror("poll");
            break;
        }
        else if(clientpoll.revents & POLLIN)
        {
            if (recv(cd->client_fd, message, BUFFER_SIZE,0) > 0 && cd->isAlive)
            {
                if(strcmp(message,"\\list")==0) list(cd);
                else if(strcmp(message,"\\bye")==0) bye(cd);
                else broadcast_to_all_users(cd,message,true); //User sends a message in chat
            }
            else
            {
                bye(cd);
                break;
            }
        }
        memset(message,0,BUFFER_SIZE); 
    }
    printf("[%s finished the read handler ]\n",cd->userName);
    cd->read_finished=true;
    while(!cd->write_finished) ;
    exit_client(cd);
    pthread_exit(NULL);
}

void* write_handler(void * args)
{
    struct clientData* cd = (struct clientData*) args;
    send(cd->client_fd,chat_welcome_message,BUFFER_SIZE,0); //Sends Welcome Message
    
    while(cd->isAlive)
    {
        printf("[Write handler logs reached stage 1: %s]\n",cd->userName);
        wait_till_write_buffer_is_full(cd);
        printf("[Write handler logs reached stage 2: %s]\n",cd->userName);
        send_others_message_to_client(cd);
        printf("[Write handler logs reached stage 3: %s]\n",cd->userName);
        update_and_signal_writeThreads(cd);
        printf("[Write handler logs reached stage 4: %s]\n",cd->userName);
        wait_till_reset(cd);
        printf("[Write handler logs reached stage 5: %s]\n",cd->userName);
    }
    cd->write_finished = true;
    pthread_exit(NULL);
}

int findEmptySlot(struct clientData* allClientData[], char * username)
{
    for(int i=0; i<max_clients; i++)  if(allClientData[i] && allClientData[i]->isAlive && strcmp(allClientData[i]->userName,username)==0) return SAME_USERNAME;
    for(int i=0; i<max_clients; i++)  
    {
        if(allClientData[i] && allClientData[i]->isAlive) continue;
        return i;
    }
    return SLOT_FULL;
}

void sigint_handler(int signum) 
{
    printf("\nReceived SIGINT, closing server...\n");
    if (server_fd != -1) {
        close(server_fd); // Close server socket
    }
    exit(EXIT_SUCCESS);
}

pthread_t setup_incoming_message_listener(struct clientData * cd)
{
    pthread_t message_listener_id;
    if (pthread_create(&message_listener_id, NULL, read_handler,(void *) cd) != 0)
    {
        perror("[setup_incoming_message_listener] pthread_create\n");
        close(cd->client_fd);
        exit(EXIT_FAILURE);
    }
    return message_listener_id;
}

pthread_t setup_outgoing_message_listener(struct clientData * cd)
{
    pthread_t message_listener_id;
    if (pthread_create(&message_listener_id, NULL, write_handler, (void *) cd) != 0)
    {
        perror("[setup_outgoing_message_listener] pthread_create\n");
        close(cd->client_fd);
        exit(EXIT_FAILURE);
    }
    return message_listener_id;
}

void write_to_buffer(int client_index, char message[BUFFER_SIZE], char* userName, bool prefix)
{
    current_broadcast_user_id = client_index;
    is_reset_done = false;
    memset(write_buffer,0,BUFFER_SIZE);
    if(prefix)
    {
        printf("[%s sent message: \"%s\"]\n",userName,message);
        strcat(write_buffer,userName);
        strcat(write_buffer,": ");
    }
    strcat(write_buffer,message);
    iswritebufferfull = true;
}

void reset_buffer(struct clientData * cd)
{
    pthread_mutex_lock(&is_reset_done_cond_var_lock);
    memset(write_buffer,0,BUFFER_SIZE);
    number_of_writes_finished = 0;
    iswritebufferfull = false;
    is_reset_done = true;
    pthread_mutex_unlock(&is_reset_done_cond_var_lock);
}

void broadcast_to_all_users(struct clientData * cd, char message[], bool prefix)
{
    pthread_mutex_lock(&broadcast_message_lock);
    printf("[%s acquired the broadcast lock]\n",cd->userName);
    write_to_buffer(cd->client_index,message,cd->userName, prefix);
    printf("[Broadcast logs: write_buffer_full broadcast from user:%s]\n",cd->userName);
    pthread_cond_broadcast(&write_buffer_full);
    
    wait_till_read_done(cd);

    reset_buffer(cd);
    printf("[Broadcast logs: is_reset_done broadcast from user: %s]\n",cd->userName);
    pthread_cond_broadcast(&is_reset_done_cond_var);
    
    pthread_mutex_unlock(&broadcast_message_lock);   
    
}

void broadcast_user_joined(struct clientData * cd)
{
    char message[BUFFER_SIZE];
    memset(message,0,BUFFER_SIZE);
    strcat(message,"\t\t\t");
    strcat(message,cd->userName);
    strcat(message," has joined the chat!!");

    broadcast_to_all_users(cd,message,false);
}

void broadcast_user_left(struct clientData * cd)
{
    char message[BUFFER_SIZE];
    memset(message,0,BUFFER_SIZE);
    strcat(message,"\t\t\t");
    strcat(message,cd->userName);
    strcat(message," left the chat!!");

    broadcast_to_all_users(cd,message,false);
}

void broadcast_user_kicc(struct clientData * cd)
{
    char message[BUFFER_SIZE];
    memset(message,0,BUFFER_SIZE);
    strcat(message,"\t\t\t");
    strcat(message,cd->userName);
    strcat(message," has been kicked due to inactivity!!");
    broadcast_to_all_users(cd,message,false);
}

void wait_till_write_buffer_is_full(struct clientData * cd)
{ 
    pthread_mutex_lock(&write_buffer_full_lock);
    while(cd->isAlive && !iswritebufferfull)    
    {  
        printf("[Writer handler logs: write_buffer_full sleep! User :%s]\n",cd->userName); 
        pthread_cond_wait(&write_buffer_full,&write_buffer_full_lock);
    }
    pthread_mutex_unlock(&write_buffer_full_lock);
}

void send_others_message_to_client(struct clientData * cd)
{
    pthread_mutex_lock(&cd->write_to_client_lock);
    int bytes_in_buffer = sizeof(write_buffer);
    printf("[Broadcast message From user: %s Message: %s]\n",cd->userName,write_buffer);
    if(current_broadcast_user_id!=cd->client_index && send(cd->client_fd,write_buffer,bytes_in_buffer,0)!=bytes_in_buffer)
    {
        printf("[Error sending to username: %s]\n",cd->userName);
        cd->isAlive=false;
        pthread_mutex_unlock(&cd->write_to_client_lock);
        pthread_exit(NULL);
    }
    pthread_mutex_unlock(&cd->write_to_client_lock);
}

void update_and_signal_writeThreads(struct clientData * cd)
{
    //Update cnt of threads done reading and signal if all threads are done
    pthread_mutex_lock(&read_done_lock);
    number_of_writes_finished++;
    if(number_of_writes_finished >= number_of_active_users) pthread_cond_signal(&read_done);
    pthread_mutex_unlock(&read_done_lock);

}

void wait_till_reset(struct clientData * cd)
{
    pthread_mutex_lock(&is_reset_done_cond_var_lock);
    while(cd->isAlive && !is_reset_done)
    {
        printf("[Writer handler logs: is_reset_done sleep! User:%s]\n",cd->userName); 
        pthread_cond_wait(&is_reset_done_cond_var,&is_reset_done_cond_var_lock);    
    }
    pthread_mutex_unlock(&is_reset_done_cond_var_lock);
}

void wait_till_read_done(struct clientData * cd)
{
    pthread_mutex_lock(&read_done_lock);
    while(number_of_writes_finished<number_of_active_users) // wait for others to see finish writing
    {
        printf("[Wait Logs: Wait for read_done User: %s]\n",cd->userName);
        pthread_cond_wait(&read_done,&read_done_lock);
    }
    pthread_mutex_unlock(&read_done_lock);
}

void* processClient(void * args)
{
    //Resolve Client
    int *newclient_p = (int *)args;
    char client_ip[INET_ADDRSTRLEN];
    inet_ntop(AF_INET, &(address.sin_addr), client_ip, INET_ADDRSTRLEN);
    printf("[Client with IP Address: %s requested to join]\n",client_ip);
    
    //Send Welcome msg and wait for Username
    send(*newclient_p,welcome_message,sizeof(welcome_message),0);
    char username[BUFFER_SIZE];
    memset(username,0,BUFFER_SIZE);
    recv(*newclient_p, username, BUFFER_SIZE, 0);
    
    //Find a empty slot
    pthread_mutex_lock(&all_client_data_access_lock);
    int client_id = findEmptySlot(allClientData,username);
    pthread_mutex_unlock(&all_client_data_access_lock);

    //Full or Invalid Username
    if(client_id<0)
    {
        if(client_id==SLOT_FULL)send(*newclient_p,rejection_full_message,sizeof(rejection_full_message),0);
        else if(client_id ==SAME_USERNAME) send(*newclient_p,rejection_sameName_message,sizeof(rejection_sameName_message),0);
        close(*newclient_p); 
        pthread_exit(NULL);
    }

    initializeClient(newclient_p,client_id,username,client_ip);
}

void initializeClient(int* newclient_p, int client_id, char* username, char* client_ip)
{
    // Initialize Client
    allClientData[client_id] = malloc(sizeof(struct clientData));
    create_new_client_entry(allClientData[client_id],username,*newclient_p,client_id);
    printf("[Client IP %s joined as username \"%s\" in the chat]\n",client_ip,username);
    allClientData[client_id]->read_thread = setup_incoming_message_listener(allClientData[client_id]);
    allClientData[client_id]->write_thread = setup_outgoing_message_listener(allClientData[client_id]);
    memset(username,0,BUFFER_SIZE);
}

void list(struct clientData * cd)
{
    char listmessage[BUFFER_SIZE];
    memset(listmessage,0,BUFFER_SIZE);
    strcpy(listmessage,"List of Users in Chat:\n");
    pthread_mutex_lock(&all_client_data_access_lock);
    for(int i=0;i<max_clients;i++)
    {
        if(allClientData[i] && allClientData[i]->isAlive)
        {
            strcat(listmessage,allClientData[i]->userName);
            strcat(listmessage,"\n");       
        }
    }
    pthread_mutex_unlock(&all_client_data_access_lock);
    pthread_mutex_lock(&cd->write_to_client_lock);
    send(cd->client_fd,listmessage,BUFFER_SIZE,0);
    pthread_mutex_unlock(&cd->write_to_client_lock);
}
void bye(struct clientData * cd)
{
    broadcast_user_left(cd);
    printf("[%s requested to leave the chat]\n",cd->userName);
    cd->isAlive = false;
}
void kicc(struct clientData * cd)
{
    cd->isAlive = false;
    broadcast_user_kicc(cd);
    printf("[%s about to be kicced ]\n",cd->userName);    
}

void exit_client(struct clientData *cd)
{
    cd->isAlive = false;
    atomic_fetch_sub(&number_of_active_users,1);
    printf("[%s left the server]\n",cd->userName);
    close(cd->client_fd); 
    int cid = cd->client_index;
    allClientData[cid] = NULL;
}
