#include <iostream>
#include <string>
#include <WS2tcpip.h>

int main()
{
    WSADATA data;
    int wsOk = WSAStartup(MAKEWORD(2, 2), &data);
    if (wsOk != 0)
    {
        std::cout << "Не удалось запустить WinSock: " << wsOk << std::endl;
        return 1;
    }

    SOCKET sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock == INVALID_SOCKET)
    {
        std::cout << "Не удалось создать сокет: " << WSAGetLastError() << std::endl;
        WSACleanup();
        return 1;
    }

    sockaddr_in server{};
    server.sin_family = AF_INET;
    server.sin_port = htons(54000);
    inet_pton(AF_INET, "127.0.0.1", &server.sin_addr);

    if (connect(sock, reinterpret_cast<sockaddr*>(&server), sizeof(server)) == SOCKET_ERROR)
    {
        std::cout << "Не удалось подключиться к серверу: " << WSAGetLastError() << std::endl;
        closesocket(sock);
        WSACleanup();
        return 1;
    }

    DWORD timeout = 5000;
    setsockopt(sock, SOL_SOCKET, SO_RCVTIMEO, reinterpret_cast<const char*>(&timeout), sizeof(timeout));

    std::cout << "TCP клиент подключен. Введите сообщение, exit для выхода." << std::endl;
    std::string message;
    bool running = true;
    while (running && std::getline(std::cin, message))
    {
        int sendOk = send(sock, message.c_str(), static_cast<int>(message.size()) + 1, 0);
        if (sendOk == SOCKET_ERROR)
        {
            std::cout << "Ошибка отправки: " << WSAGetLastError() << std::endl;
            break;
        }

        char buf[1024]{};
        int bytesIn = recv(sock, buf, sizeof(buf), 0);
        if (bytesIn <= 0)
        {
            if (bytesIn == SOCKET_ERROR && WSAGetLastError() == WSAETIMEDOUT)
            {
                std::cout << "Таймаут ожидания ответа." << std::endl;
            }
            else
            {
                std::cout << "Сервер отключился или произошла ошибка." << std::endl;
            }
            break;
        }

        std::string response(buf, bytesIn);
        if (!response.empty() && response.back() == '\0')
        {
            response.pop_back();
        }
        std::cout << "Ответ сервера: " << response << std::endl;
        if (message == "exit")
        {
            running = false;
        }
    }

    closesocket(sock);
    WSACleanup();
    std::cout << "TCP клиент завершил работу" << std::endl;
    return 0;
}
