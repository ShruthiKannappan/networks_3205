/* 
    HTTP_Server
    Authors :
        * Kumaresan (CS21B045)
        * Shruthi   (CS21B077)
*/

#include <sys/socket.h>     
#include <sys/types.h>      
#include <arpa/inet.h>      
#include <unistd.h>         
#include <signal.h>         
#include <stdlib.h>         
#include <stdio.h>          
#include <string.h>         
#include <errno.h>          
#include <fcntl.h>          
#include <sys/mman.h>       
#include <sys/types.h>      
#include <sys/stat.h>
#include <pthread.h>
#include <stdbool.h>

// #Defines
#define MAX_CLIENTS 1024
#define BUFFER_SIZE 1024
#define SMALL_BUFFER 16
#define GET 0
#define POST 1

// Structs
struct dir_filename
{
    char* dir;
    char* filename;
};

//Common MimeTypes
char* ext[SMALL_BUFFER] = {"avif","bmp","css","csv","doc","gif","htm","html","jpeg","jpg","js","json","png","pdf","txt","ico"};
char* contentType[SMALL_BUFFER] = {"image/avif","image/bmp","text/css","text/csv","application/msword","image/gif","text/html","text/html","image/jpeg","image/jpeg","text/javascript","application/json","image/png","application/pdf","text/plain","image/vnd.microsoft.icon"};

//Headers to send to clients
const char *header200 = "HTTP/1.1 200 OK\r\nContent-Type: %s\r\n\r\n";
const char *header404 = "HTTP/1.1 404 Not Found\nServer: CS241Serv v0.1\nContent-Type: text/html\n\n";
const char *postbody = "<h2>Number of characters: %d<br>Number of words: %d<br>Number of sentences: %d<br></h2>";
const char *header200_postMessage = "HTTP/1.1 200 OK\r\nContent-Type: text/html\r\n\r\n<h2>POST MESSAGE:<br><br></h2>";

//Socket Globals
int server_fd;
struct sockaddr_in address;
int addrlen = sizeof(address);
int port;
char path[BUFFER_SIZE];

//Utility Functions
void  initializeSocket();
void  createSocket();
void  bindAndListen();
void  sigint_handler(int signum);
void* client_request(void* args);
void  sigint_handler(int signum);
char* getExtsn(char* filename);
char* getMimeType(char* extsn);
void  send_404(int client_fd);
char* getfilename(char *request);
char* getreferer(char *request);
char* get_post_message(char *post_request);
int   get_no_chars(char* post_message);
int   get_no_sentences(char* post_message);
int   get_no_words(char* post_message);
int   get_type_request(char* request);
void  send_data_to_client(int client_fd, char* filename);
struct dir_filename* extract_file_dir_from_referer(char* referer);
bool  check_404_jpeg_edge_case(char* filename, char* referer);
bool  does_file_exist(char* filename);

int main(int argc, char *argv[] ) 
{
    if(argc != 3) { printf("Wrong Number of Arguments: \nF1.Port\n2.Dir\n"); exit(EXIT_FAILURE); }
    
    port = atoi(argv[1]);
    strcpy(path,"./");
    strcat(path,argv[2]);

    initializeSocket();

    printf("Server listening on port %d\n", port);

    int* client_fd_p = malloc(sizeof(int)); //Initialize client_fd_pointer
 
    // Keep looking for requests
    while(1)
    {
        if ((*client_fd_p = accept(server_fd, (struct sockaddr *)&address, (socklen_t*)&(addrlen))) < 0) {
            perror("Acceptance failed\n");
            exit(EXIT_FAILURE);
        }
        pthread_t handle_request; 
        pthread_create(&handle_request, NULL, &client_request, (void *)client_fd_p);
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
    if (listen(server_fd, MAX_CLIENTS) < 0) {
        perror("Listening failed\n");
        exit(EXIT_FAILURE);
    }
}

void* client_request(void* args)
{

    // Connect Client
    int client_fd = *(int *)args;
    char client_ip[INET_ADDRSTRLEN];
    inet_ntop(AF_INET, &(address.sin_addr), client_ip, INET_ADDRSTRLEN);
    printf("Client Connected : %s\n", client_ip);

    //Data Initialization
    char buffer[BUFFER_SIZE];
    
   
    //Get Request from client
    recv(client_fd, buffer, sizeof(buffer), 0);
    int type_request = get_type_request(buffer);
    if(type_request == GET)
    {
        //Get FileName
        char* filename = getfilename(buffer);
        char* referer = getreferer(buffer);
        printf("%s\n",buffer);

        if(referer != NULL)
        {
            extract_file_dir_from_referer(referer);
            if(check_404_jpeg_edge_case(filename,referer)) 
            {
                printf("$$$$$INSIDE EDGE CASE$$$$$$$");
                filename = "/images/404.jpg";
            }
        }
        

        //Default file
        if(strcmp(filename,"/")==0) filename = "/index.html";

        //Send Requested File to Client
        send_data_to_client(client_fd,filename);
    }
    else if(type_request == POST)
    {
        //Data Init
        char postmessage[BUFFER_SIZE];
        memset(postmessage,0,BUFFER_SIZE);
        
        //Send Header to Client
        strcpy(postmessage,header200_postMessage);
        send(client_fd,postmessage, BUFFER_SIZE, 0);
        memset(postmessage,0,BUFFER_SIZE);

        //Send Text Analysis to Client
        char *textdetails = get_post_message(buffer);
        sprintf(postmessage,postbody,get_no_chars(textdetails),get_no_words(textdetails),get_no_sentences(textdetails));
        send(client_fd,postmessage, BUFFER_SIZE, 0);
    }

    //CleanUp
    close(client_fd);
    pthread_exit(NULL);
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

char* getExtsn(char* filename)
{
    char *dot = strrchr(filename, '.'); // Find the last occurrence of '.'
    if (dot != NULL) {
        return (dot + 1); // Copy the substring after '.'
    } 
    else return ""; 
}

char* getMimeType(char* extsn)
{
    for(int i=0; i<SMALL_BUFFER; i++)
    {
        if(strcmp(ext[i],extsn)==0) return contentType[i];
    }
    return NULL;
}

void send_404(int client_fd)
{
    //Send Header
    send(client_fd,header404,strlen(header404),0);

    //Data Init
    char error_404[BUFFER_SIZE];
    memset(error_404,0,BUFFER_SIZE);
    strcat(error_404,path);
    strcat(error_404,"/404.html");
    FILE * fp = fopen(error_404,"rb");

    char fileContents[BUFFER_SIZE];
    memset(fileContents,0,BUFFER_SIZE);

    int bytes_read = fread(fileContents,1,BUFFER_SIZE,fp);
    while(bytes_read>0)
    {
        if(send(client_fd, fileContents, bytes_read, 0)!= bytes_read)
        {
            perror("Error writing to client_fd ");
            fclose(fp);
            close(client_fd);
            return;
        }
        bytes_read = fread(fileContents,1,BUFFER_SIZE,fp);
    }
}
char *getfilename(char *request)
{
    char * tempreq = (char *)malloc(BUFFER_SIZE*sizeof(char));
    memset(tempreq,0,BUFFER_SIZE);
    strcpy(tempreq,request);
    char* filename = strtok(tempreq," "); //String between first two spaces
    filename = strtok(NULL," ");
    return filename;
}
char *getreferer(char *request)
{
    char * tempreq = (char *)malloc(BUFFER_SIZE*sizeof(char));
    memset(tempreq,0,BUFFER_SIZE);
    strcpy(tempreq,request);
    char * ref = strtok(tempreq,"\r\n ");
    while(ref!= NULL && strcmp(ref,"Referer:")!=0) ref = strtok(NULL,"\r\n ");
    if(ref==NULL) return ref;
    ref = strtok(NULL,"\r\n ");
    return ref;
}
char *get_post_message(char *post_request)
{
    char* ptr = post_request;
    char* result_string;
    char dem[] = "%**%";
    char* first = strstr(post_request,dem);
    char* last =  NULL;
    if(first != NULL) while(ptr != NULL) {ptr = (char *)strstr(ptr+1,dem); if(ptr) last = ptr;}
    if(!first || !last) return NULL;
    first+=4;
    result_string = (char *)malloc((last-first)*sizeof(char));
    memset(result_string,0,sizeof(result_string));
    memcpy(result_string,first,last-first);
    return result_string;   
}

int get_no_chars(char* post_message)
{
    return strlen(post_message);
}
int get_no_sentences(char* post_message)
{
    char  temp_post_message[BUFFER_SIZE];
    memset(temp_post_message,0,BUFFER_SIZE);
    strcpy(temp_post_message,post_message);
    
    char * ref = strtok(temp_post_message,"\r\n");
    if(ref==NULL) return 0;
    int cnt = 1; 
    while(ref!=NULL)
    {
        ref = strtok(NULL,"\r\n");
        cnt++;
    } 
    return cnt-1;
}
int get_no_words(char* post_message)
{
    char  temp_post_message[BUFFER_SIZE];
    memset(temp_post_message,0,BUFFER_SIZE);
    strcpy(temp_post_message,post_message);
    
    char * ref = strtok(temp_post_message,"\r\n ");
    if(ref==NULL) return 0;
    int cnt = 1; 
    while(ref!=NULL)
    {
        ref = strtok(NULL,"\r\n ");
        cnt++;
    } 
    return cnt-1;
}

int get_type_request(char* request)
{
    if(request[0]=='G' && request[1]=='E' && request[2]=='T') return GET;
    if(request[0]=='P' && request[1]=='O' && request[2]=='S' && request[3]=='T') return POST;
    return -1;
}

void  send_data_to_client(int client_fd, char* filename)
{
    //Data Init
    char localPath[BUFFER_SIZE];
    memset(localPath,0,BUFFER_SIZE);
    strcat(localPath,path);
    strcat(localPath,filename);

    //Open  File
    FILE * fp = fopen(localPath,"rb");
    if(fp == NULL)
    {
        send_404(client_fd);
        close(client_fd);
        pthread_exit(NULL);
    }

    //More Data Init
    char new_header[BUFFER_SIZE];
    memset(new_header,0,BUFFER_SIZE);
    char fileContents[BUFFER_SIZE];
    memset(fileContents,0,BUFFER_SIZE);

    //Send Header 
    sprintf(new_header,header200,getMimeType(getExtsn(filename)));
    send(client_fd,new_header,strlen(new_header),0);

    // Send FileContents
    int bytes_read = fread(fileContents,1,BUFFER_SIZE,fp);
    while(bytes_read>0)
    {
        if(send(client_fd, fileContents, bytes_read, 0)!= bytes_read)
        {
            perror("Error writing to client_fd ");
            fclose(fp);
            close(client_fd);
            return;
        }
        bytes_read = fread(fileContents,1,BUFFER_SIZE,fp);
    }   
}

struct dir_filename* extract_file_dir_from_referer(char* referer)
{
    struct dir_filename* return_struct = (struct dir_filename*)(malloc(sizeof(struct dir_filename))); 
    char * tempreq = (char *)malloc(BUFFER_SIZE*sizeof(char));
    memset(tempreq,0,BUFFER_SIZE);
    strcpy(tempreq,referer);
    char* filename = strtok(tempreq,"/"); //String between first two spaces
    filename = strtok(NULL,"/");
    filename = strtok(NULL,"/");

    char* dir = (char *)malloc(BUFFER_SIZE*sizeof(char));
    char* old = (char *)malloc(BUFFER_SIZE*sizeof(char));
    char* whole_path = (char *)malloc(BUFFER_SIZE*sizeof(char));
    memset(dir,0,BUFFER_SIZE);
    memset(old,0,BUFFER_SIZE);
    memset(whole_path,0,BUFFER_SIZE);
    
    while(filename != NULL)
    {
        strcpy(old,filename);
        filename = strtok(NULL,"/");
        if(filename != NULL) 
        {
            strcat(dir,"/");
            strcat(dir,old);
        }
    }

    strcat(whole_path,dir);
    strcat(whole_path,"/");
    strcat(whole_path,old);

    return_struct->filename = whole_path;
    return_struct->dir = dir; 

    return return_struct;
}

bool check_404_jpeg_edge_case(char* filename, char* referer)
{
    struct dir_filename* struct_instance = extract_file_dir_from_referer(referer);
    char* ref_filename = struct_instance->filename;
    char* dir = struct_instance->dir;
    strcat(dir,"/images/404.jpg");

    if(!does_file_exist(ref_filename) && strcmp(dir,filename)==0) return true;
    return false;
}

bool does_file_exist(char* filename)
{
    //Data Init
    char localPath[BUFFER_SIZE];
    memset(localPath,0,BUFFER_SIZE);
    strcat(localPath,path);
    strcat(localPath,filename);

    //Open  File
    FILE * fp = fopen(localPath,"rb");
    if(fp == NULL) return false;
    return true;
}