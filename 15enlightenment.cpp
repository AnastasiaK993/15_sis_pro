//клиент
#define WIN32_LEAN_AND_MEAN
#include <Windows.h>
#include <winsock2.h>
#include <WS2tcpip.h>
#include <iostream>
#include <string>

SOCKET clientSocket;
bool connected = true;
HANDLE Send_Mes_handle;


#pragma comment(lib, "Ws2_32.lib")
#define DEFAULT_PORT "27015"
#define DEFAULT_BUFLEN 512

using namespace std;


DWORD WINAPI Send_Mes(LPVOID param) {
    char buffer[DEFAULT_BUFLEN] = { 0 };

    while (connected) {
        int bytes = recv(clientSocket, buffer, DEFAULT_BUFLEN - 1, 0);

        if (bytes <= 0) {
            cout << "\n[расторжение с сервером]" << endl;
            connected = false;
            break;
        }

        buffer[bytes] = '\0';
        cout << buffer << endl;
        cout << "> ";
    }
    return 0;
}

int main(int argc, char* argv[]) {
    WSADATA wsaData;
    setlocale(0, "rus");
    WSAStartup(MAKEWORD(2, 2), &wsaData);
    string serverIP;
    serverIP=  "10.92.214.125";
    string username;

   /* if (argc >= 2) 
    {
        serverIP = argv[1];
    } 
    else 
    {
        cout << " IP: ";
        getline(cin, serverIP);
    }*/
    cout << "name: ";
    getline(cin, username);
    if (username.empty()) 
    {
        cout << "имя не может быть пустым" << endl;
        return 1;
    }

    struct addrinfo hints, * result;
    ZeroMemory(&hints, sizeof(hints));
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_protocol = IPPROTO_TCP;


    getaddrinfo(serverIP.c_str(), DEFAULT_PORT, &hints, &result); 

    clientSocket = socket(result->ai_family, result->ai_socktype, result->ai_protocol); 

    if (connect(clientSocket, result->ai_addr, (int)result->ai_addrlen) == SOCKET_ERROR) 
    { 
        cout << "не выходит подключиться" << endl;
        freeaddrinfo(result);
        WSACleanup();
        return 1;
    }
    freeaddrinfo(result);
    send(clientSocket, username.c_str(), username.length(), 0);
    cout << "команды="<< endl;
    cout << "/users - показать пользователей" << endl;
    cout << "/exit - выйти" << endl;
    Send_Mes_handle = CreateThread(NULL, 0, Send_Mes, NULL, 0, NULL);//фоново запускаю ожидание ввода соо
    string input;
    while (connected) {
        cout << "> ";
        getline(cin, input);
  if (!input.empty()) {
            int result = send(clientSocket, input.c_str(), input.length(), 0);
            if (result == SOCKET_ERROR) {
                cout << "пустая строка" << endl;
                break;
            }
        }
        if (input == "/exit") {
            cout << "выход" << endl;
            send(clientSocket, "/exit", 5, 0);// 5 длина сообщения ,0 это флаги
            break;
        }

    }

    connected = false;
    shutdown(clientSocket, SD_BOTH);
    closesocket(clientSocket);
    WaitForSingleObject(Send_Mes_handle, 2000);
    CloseHandle(Send_Mes_handle);
    WSACleanup();
    return 0;
}