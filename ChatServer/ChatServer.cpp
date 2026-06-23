#define _WINSOCK_DEPRECATED_NO_WARNINGS
#include <iostream>
#include <vector>
#include <string>
#include <thread>
#include <chrono>
#include <ctime>
#include <iomanip>
#include <sstream>
#include <algorithm>
#include <winsock2.h>

#pragma comment(lib, "ws2_32.lib")

std::vector<SOCKET> clients;

std::string getCurrentTime() {
    auto now = std::chrono::system_clock::now();
    std::time_t now_c = std::chrono::system_clock::to_time_t(now);
    std::tm parts;
    localtime_s(&parts, &now_c);
    std::ostringstream oss;
    oss << std::put_time(&parts, "%H:%M:%S");
    return oss.str();
}

void handleClient(SOCKET clientSocket) {
    char buffer[1024];
    std::string nickname = "";

    int bytesReceived = recv(clientSocket, buffer, sizeof(buffer) - 1, 0);
    if (bytesReceived > 0) {
        buffer[bytesReceived] = '\0';
        nickname = std::string(buffer);
        std::cout << "[SERVER] " << nickname << " подключился к чату.\n";
    }
    else {
        closesocket(clientSocket);
        return;
    }

    while (true) {
        bytesReceived = recv(clientSocket, buffer, sizeof(buffer) - 1, 0);
        if (bytesReceived <= 0) {
            std::cout << "[SERVER] " << nickname << " покинул чат.\n";
            auto it = std::find(clients.begin(), clients.end(), clientSocket);
            if (it != clients.end()) clients.erase(it);
            closesocket(clientSocket);
            break;
        }

        buffer[bytesReceived] = '\0';
        std::string messageText(buffer);

        std::string formattedMessage = nickname + " [" + getCurrentTime() + "]: " + messageText;
        std::cout << formattedMessage << "\n";

        for (SOCKET sock : clients) {
            if (sock != clientSocket) {
                send(sock, formattedMessage.c_str(), formattedMessage.length(), 0);
            }
        }
    }
}

int main() {
    setlocale(LC_ALL, "Russian");
    WSADATA wsaData;
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
        return 1;
    }

    SOCKET serverSocket = socket(AF_INET, SOCK_STREAM, 0);
    sockaddr_in serverService;
    serverService.sin_family = AF_INET;
    serverService.sin_addr.s_addr = inet_addr("127.0.0.1");
    serverService.sin_port = htons(12345);

    bind(serverSocket, (SOCKADDR*)&serverService, sizeof(serverService));
    listen(serverSocket, SOMAXCONN);

    std::cout << "[SERVER] Запущен. Ожидание подключений...\n";

    while (true) {
        SOCKET acceptSocket = accept(serverSocket, NULL, NULL);
        if (acceptSocket != INVALID_SOCKET) {
            clients.push_back(acceptSocket);
            std::thread clientThread(handleClient, acceptSocket);
            clientThread.detach();
        }
    }

    closesocket(serverSocket);
    WSACleanup();
    return 0;
}