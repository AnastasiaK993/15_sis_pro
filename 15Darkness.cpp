//сервер
#define WIN32_LEAN_AND_MEAN
#include <fstream>
#include <ctime>
#include <iostream>
#include <Windows.h>
#include <WS2tcpip.h>
#include <WinSock2.h>
#include <iphlpapi.h>
#include <vector>

#pragma comment(lib, "Ws2_32.lib")
#define DEFAULT_PORT "27015"
#define DEFAULT_BUFLEN 512
using namespace std;

struct Client {
    SOCKET socket;
    string name;
};

vector<Client> clients;
CRITICAL_SECTION cs;

void MsgServer(const string& soo) {
    cout << soo << endl;
}
void SendUserList(SOCKET clientSocket) {
    string list = "[SERVER] активные пользователи: ";
    EnterCriticalSection(&cs);
    for (int i = 0; i < clients.size(); i++) {
        list = list + clients[i].name + "\n";
    }
    LeaveCriticalSection(&cs);
    send(clientSocket, list.c_str(), (int)list.length(), 0);
}
void Message(string message, SOCKET except_socket = INVALID_SOCKET)
{
    EnterCriticalSection(&cs);

    for (int i = 0; i < (int)clients.size(); i++)
    {
        if (clients[i].socket != except_socket)
        {
            send(clients[i].socket, message.c_str(), message.length(), 0);
        }
    }

    LeaveCriticalSection(&cs);
}



DWORD WINAPI HClient(LPVOID param) {
    Client* client = (Client*)param;
    SOCKET clientSocket = client->socket;
    string clientName = client->name;
    char BUFLEN[DEFAULT_BUFLEN] = { 0 };

    while (true) {
        int bytes = recv(clientSocket, BUFLEN, DEFAULT_BUFLEN - 1, 0);
        if (bytes <= 0) {
            MsgServer("Client " + clientName + " соединение потеряно");
            break;
        }

        BUFLEN[bytes] = '\0';
        string message(BUFLEN);
        while (!message.empty() && (message.back() == '\n' || message.back() == '\r')) {
            message.pop_back();
        }

        if (!message.empty()) {
            MsgServer("[" + clientName + "] " + message);

            if (message[0] == '/') {
                if (message == "/users") {
                    SendUserList(clientSocket);
                }
                continue;
            }

            Message("[" + clientName + "] " + message, clientSocket);
        }
    }

    EnterCriticalSection(&cs);
    for (auto it = clients.begin(); it != clients.end(); ++it) { 
        if (it->socket == clientSocket) {
            clients.erase(it);
            break;
        }
    }
    LeaveCriticalSection(&cs);
    string leaveMsg = "[SERVER]: user \"" + clientName + "\" left the chat";
    MsgServer(leaveMsg);
    Message(leaveMsg);
    closesocket(clientSocket);
    delete client;
    return 0;
}

int main() {
    WSADATA wsaData; 
    WSAStartup(MAKEWORD(2, 2), &wsaData);
    setlocale(LC_ALL, "Russian");
    InitializeCriticalSection(&cs);

    struct addrinfo hints, * result;
    ZeroMemory(&hints, sizeof(hints));
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_protocol = IPPROTO_TCP;
    hints.ai_flags = AI_PASSIVE;

    getaddrinfo(NULL, DEFAULT_PORT, &hints, &result);
    SOCKET serverSocket = socket(result->ai_family, result->ai_socktype, result->ai_protocol);
    bind(serverSocket, result->ai_addr, (int)result->ai_addrlen);
    listen(serverSocket, SOMAXCONN); 


    MsgServer("Server started");
    freeaddrinfo(result); 
    while (true) {
        SOCKET clientSocket = accept(serverSocket, NULL, NULL); 
        char BUFLEN[DEFAULT_BUFLEN] = { 0 };
        recv(clientSocket, BUFLEN, DEFAULT_BUFLEN - 1, 0);
        BUFLEN[DEFAULT_BUFLEN - 1] = '\0';
        string name(BUFLEN);
        while (!name.empty() && (name.back() == '\n' || name.back() == '\r')) {
            name.pop_back();
        }

        EnterCriticalSection(&cs);
        Client* newClient = new Client();
        newClient->socket = clientSocket;
        newClient->name = name;
        if (clients.size() >= 256) {
            LeaveCriticalSection(&cs);
            const char* msg = "[SERVER] Server is full\n";
            send(clientSocket, msg, strlen(msg), 0);
            closesocket(clientSocket);
            delete newClient;
            continue;
        }
        clients.push_back(*newClient);

        LeaveCriticalSection(&cs);

        string joinMsg = "[SERVER]: user \"" + name + "\" has joined";
        MsgServer(joinMsg);
        Message(joinMsg, clientSocket);
        CreateThread(NULL, 0, HClient, newClient, 0, NULL);

    }

    DeleteCriticalSection(&cs);
    shutdown(serverSocket, SD_BOTH);
    closesocket(serverSocket);
    WSACleanup();
    return 0;
}