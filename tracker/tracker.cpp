#include <iostream>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include "globalVar.cpp"

#define BUFFER_SIZE 1024

using namespace std;


#include "clientMangement.cpp"
void readThread(int sockFd,bool &flag) {
    char buffer[BUFFER_SIZE];
    vector<string> tokens;
    while (!shutdownTracker) {
        memset(buffer, 0, BUFFER_SIZE);
        int valRead = read(sockFd, buffer, BUFFER_SIZE - 1);
        if (valRead < 0) {
            perror("Error while reading:");
        } else if (valRead == 0) {
            cout << "Client disconnected having " + to_string(sockFd) + "\n";
            break;
        }
        string response = executeCommand(buffer,sockFd);
        cout<<response;
        send(sockFd, response.c_str(), response.length(), 0);
        if (strcmp(buffer, "exit") == 0) {
            cout << "Client requested to close connection.\n";
            flag = true;
            break;
        }
    }
}

void writeThread(int sockFd,int trackerFd,bool &flag) {
    char buffer[BUFFER_SIZE]; 
    while (!shutdownTracker) {
        memset(buffer, 0, BUFFER_SIZE);
        cin.getline(buffer, BUFFER_SIZE - 1); 

        if(strcmp(buffer,"quit")==0){
            shutdownTracker = true;
            cout<<trackerFd<<":Tracker quitting\n";
            for(auto &it:cliThrds){
                int sockFd = it.first;
                cout<<flush;
                cout<<sockFd<<":Client quitting\n";
                string shutdownMessage = "Server is shutting down\n";
                if (sockFd != -1) {
                    send(sockFd, "exit", 4, 0); 
                    close(sockFd);  
                }
                // if(it.second.first.joinable())
                //     it.second.first.join();
                // if(it.second.second.joinable())
                //     it.second.second.join();
            }
            break;
        }

        int valWrite = write(sockFd, buffer, strlen(buffer));
        if (valWrite < 0) {
            perror("Error while writing:");
        }

        if (strcmp(buffer, "exit") == 0) {
            cout << "Server requested to close connection.\n";
            flag = true;
            break;
        }
    }
}

int main(int argc,char *argv[]){
    if(argc<2){
        perror("Port number is not provided!!!");
        exit(0);
    }
    int sockFd, newSockFd, prtNo, valRead;
    struct sockaddr_in serv_addr, cli_addr;
    socklen_t clientLen;

    sockFd =  socket(AF_INET, SOCK_STREAM,0);
    if(sockFd<0){
        perror("Error while starting server:");
    }

    prtNo = atoi(argv[1]);

    serv_addr.sin_family = AF_INET;
    serv_addr.sin_addr.s_addr = INADDR_ANY;
    serv_addr.sin_port = htons(prtNo);

    if(::bind(sockFd, (struct sockaddr *)&serv_addr, sizeof(serv_addr))<0){
        perror("Error while binding:");
    }

    listen(sockFd,5);
    clientLen = sizeof(cli_addr);

    cout << "Server is listening on port " << prtNo << "...\n";

    while(!shutdownTracker){
        newSockFd = accept(sockFd, (struct sockaddr *)&cli_addr, &clientLen);
        if(newSockFd<0){
            perror("Error while accepting:");
            close(sockFd);
        }else{
            cout<<"Connection established with client"<<" "<<ntohs(cli_addr.sin_port)<<"\n";
            bool flag = false;
            cliThrds[newSockFd]={thread(readThread, newSockFd, ref(flag)), thread(writeThread, newSockFd,sockFd, ref(flag))};
            if (flag)
                close(newSockFd);
            
        }
    }
    
    close(sockFd);
    for(auto &it:cliThrds){
        if(it.second.first.joinable())
            it.second.first.join();
        if(it.second.second.joinable())
            it.second.second.join();
    }

    return 0;
}