#define _WINSOCK_DEPRECATED_NO_WARNINGS
#include <iostream>
#include <string>
#include <thread>
#include <winsock2.h>

#pragma comment(lib, "ws2_32.lib")

void receiveMessages(SOCKET serverSocket) {
    char buffer[1024];
    while (true) {
        int bytesReceived = recv(serverSocket, buffer, sizeof(buffer) - 1, 0);
        if (bytesReceived <= 0) {
            std::cout << "\nСоединение с сервером потеряно.\n";
            break;
        }
        buffer[bytesReceived] = '\0';
        std::cout << "\n" << buffer << "\n>> ";
        std::cout.flush();
    }
}

int main() {
    setlocale(LC_ALL, "Russian");
    WSADATA wsaData;
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
        return 1;
    }

    SOCKET clientSocket = socket(AF_INET, SOCK_STREAM, 0);
    sockaddr_in clientService;
    clientService.sin_family = AF_INET;
    clientService.sin_addr.s_addr = inet_addr("127.0.0.1");
    clientService.sin_port = htons(12345);

    if (connect(clientSocket, (SOCKADDR*)&clientService, sizeof(clientService)) == SOCKET_ERROR) {
        std::cout << "Не удалось подключиться к серверу.\n";
        WSACleanup();
        return 1;
    }

    std::string nickname;
    std::cout << "Введите ваш ник для входа в чат: ";
    std::getline(std::cin, nickname);
    send(clientSocket, nickname.c_str(), nickname.length(), 0);

    std::thread receiveThread(receiveMessages, clientSocket);
    receiveThread.detach();

    std::string message;
    while (true) {
        std::cout << ">> ";
        std::getline(std::cin, message);
        if (message == "exit") break;
        if (!message.empty()) {
            send(clientSocket, message.c_str(), message.length(), 0);
        }
    }

    closesocket(clientSocket);
    WSACleanup();
    return 0;
}
