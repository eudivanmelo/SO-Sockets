#include <iostream>
#include <string>
#include <vector>
#include <algorithm>
#include <thread>
#include <arpa/inet.h>
#include <netinet/in.h>
#include <unistd.h>
#include <cstring>

#define PORT 8081
#define MAX_CLIENTS 10
#define BUFFER_SIZE 1024

std::vector<int> clients;

void broadcast_message(const std::string &message, int sender_socket)
{
    for (int client : clients)
    {
        if (client != sender_socket)
        {
            std::string new_message = std::to_string(sender_socket) + ": " + message;
            send(client, new_message.c_str(), new_message.length(), 0);
        }
    }
}

void handle_client(int client_socket)
{
    char buffer[BUFFER_SIZE];
    int bytes_received;

    while (true)
    {
        memset(buffer, 0, BUFFER_SIZE);
        bytes_received = recv(client_socket, buffer, BUFFER_SIZE - 1, 0);

        if (bytes_received <= 0)
        {
            break;
        }

        std::string message(buffer, bytes_received);
        broadcast_message(message, client_socket);
    }

    clients.erase(std::remove(clients.begin(), clients.end(), client_socket), clients.end());

    close(client_socket);
}

int main()
{
    int server_socket, client_socket;
    sockaddr_in server_addr, client_addr;
    socklen_t addr_len = sizeof(client_addr);

    server_socket = socket(AF_INET, SOCK_STREAM, 0);
    if (server_socket == -1)
    {
        std::cerr << "Falha ao criar socket" << std::endl;
        return 1;
    }

    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port = htons(PORT);

    if (bind(server_socket, (sockaddr *)&server_addr, sizeof(server_addr)) == -1)
    {
        std::cerr << "Falha na configuracao" << std::endl;
        close(server_socket);
        return 1;
    }

    if (listen(server_socket, MAX_CLIENTS) == -1)
    {
        std::cerr << "Falha ao iniciar" << std::endl;
        close(server_socket);
        return 1;
    }

    std::cout << "Servidor iniciado na porta " << PORT << std::endl;
    std::cout << "Aguardando conexoes..." << std::endl;

    while (true)
    {
        client_socket = accept(server_socket, (sockaddr *)&client_addr, &addr_len);
        if (client_socket == -1)
        {
            std::cerr << "Falha ao aceitar conexao" << std::endl;
            continue;
        }

        if (clients.size() >= MAX_CLIENTS)
        {
            std::string msg = "Servidor cheio. Tente novamente mais tarde.\n";
            send(client_socket, msg.c_str(), msg.length(), 0);
            close(client_socket);
            continue;
        }
        clients.push_back(client_socket);

        std::cout << "Cliente conectado" << std::endl;
        std::thread(handle_client, client_socket).detach();
    }

    close(server_socket);
    return 0;
}
