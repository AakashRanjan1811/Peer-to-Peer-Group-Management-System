#include <iostream>
#include <cstring>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <netdb.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <fcntl.h> 
#include <thread>
#include <vector>

using namespace std;

#define BUFFER_SIZE 1024

void readThread(int sockFd,bool &flag) {
    char buffer[BUFFER_SIZE];
    vector<string> tokens;
    while (true) {
        memset(buffer, 0, BUFFER_SIZE);
        int valRead = recv(sockFd, buffer, sizeof(buffer)-1,0);
        if (valRead < 0) {
            if (valRead < 0) {
                if (errno == EWOULDBLOCK || errno == EAGAIN) {
                    this_thread::sleep_for(chrono::milliseconds(100));
                    continue;
                } else {
                    perror("Error while reading:");
                    flag = true;
                    break;
                }
            }
        } else if (valRead == 0) {
            cout << "Client disconnected\n";
            break;
        }
        if (strcmp(buffer, "exit") == 0) {
            cout << "Client requested to close connection.\n";
            flag = true;
            break;
        }
        cout << buffer;
    }
}

void writeThread(int sockFd,bool &flag) {
    char buffer[BUFFER_SIZE]; 
    while (true) {
        memset(buffer, 0, BUFFER_SIZE);
        cin.getline(buffer, BUFFER_SIZE - 1); 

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

int main(int argc, char *argv[]) {

    if (argc != 3) {
        cout<<"Invalid number of arguments: "<<"\n";
        exit(0);
    }

    int prtNo, valRead, sockFd;
    struct sockaddr_in serv_addr;
    struct hostent *server;
    char *buffer = new char[BUFFER_SIZE];
    string ipStr, cliIP;
    pair<thread,thread> threads;

    int ipFile = open(argv[2], O_RDONLY);
    if (ipFile < 0) {
        perror("Invalid file:");
        exit(1);
    }

    char ipBuffer[BUFFER_SIZE];
    ssize_t cnt = read(ipFile, ipBuffer, BUFFER_SIZE - 1);

    if (cnt < 0) {
        perror("IP address not readable:");
        close(ipFile);
        exit(1);
    }

    ipBuffer[cnt] = '\0';

    close(ipFile);

    string ipPort(ipBuffer);
    ipPort.erase(ipPort.find_last_not_of(" \n\r\t") + 1);

    if (ipPort.empty()) {
        perror("Server IP address:");
        exit(1);
    }
    size_t colonPos = ipPort.find(':');
    if (colonPos == string::npos) {
        cout<<"Invalid format for IP and port. Use <IP>:<PORT>";
        exit(1);
    }
    string ipAddress = ipPort.substr(0, colonPos);
    int port = stoi(ipPort.substr(colonPos + 1));

    ipStr = argv[1];
    colonPos = ipPort.find(':');
    if (colonPos == string::npos) {
        cout<<"Invalid format for IP and port. Use <IP>:<PORT>";
        exit(1);
    }
    cliIP = ipStr.substr(0, colonPos);
    prtNo = stoi(ipStr.substr(colonPos + 1));

    sockFd = socket(AF_INET, SOCK_STREAM, 0);
    if (sockFd < 0) {
        perror("Error opening socket");
        return 1;
    }

    // Set the socket to non-blocking mode
    // int flags = fcntl(sockFd, F_GETFL, 0);
    // if (flags == -1) {
    //     perror("Error getting socket flags:");
    //     exit(1);
    // }
    // if (fcntl(sockFd, F_SETFL, flags | O_NONBLOCK) == -1) {
    //     perror("Error setting non-blocking mode:");
    //     exit(1);
    // }

    memset(&serv_addr, 0, sizeof(serv_addr));
    serv_addr.sin_family = AF_INET;
    serv_addr.sin_port = htons(prtNo);
    if (inet_pton(AF_INET, cliIP.c_str(), &serv_addr.sin_addr) <= 0) {
        perror("Invalid address:");
        exit(1);
    }

    if(::bind(sockFd, (struct sockaddr *)&serv_addr, sizeof(serv_addr))<0){
        perror("Error while binding:");
        exit(1);
    }


    if (inet_pton(AF_INET, ipAddress.c_str(), &serv_addr.sin_addr) <= 0) {
        cout<< "Invalid address/ Address not supported" <<"\n";
        exit(0);
    }
    
    server = gethostbyname(ipAddress.c_str());
    if(server == NULL) {
        perror("No such host");
        exit(0);
    }
    memset(&serv_addr, 0, sizeof(serv_addr));
    serv_addr.sin_family = AF_INET;
    serv_addr.sin_port = htons(port);
    serv_addr.sin_addr.s_addr = INADDR_ANY;
    if (connect(sockFd, (struct sockaddr *)&serv_addr, sizeof(serv_addr)) < 0) {
        perror("Connection Failed");
        exit(0);
    }else
        cout<<"Connected to server\n";

    bool flag = false;
    threads = {thread (readThread, sockFd, ref(flag)),thread (writeThread, sockFd, ref(flag))};

    if (threads.first.joinable())
        threads.first.join();
    if (threads.second.joinable())
        threads.second.join();
    close(sockFd);
    return 0;
}