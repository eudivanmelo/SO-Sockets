#include <iostream>
#include <string>
#include <thread>
#include <arpa/inet.h>
#include <netinet/in.h>
#include <unistd.h>
#include <cstring>

#define PORT 8080
#define BUFFER_SIZE 1024

bool running = true;

void receive_messages(int sock) {
    char buffer[BUFFER_SIZE];
    int bytes_received;

    while (running) {
        memset(buffer, 0, BUFFER_SIZE);
        bytes_received = recv(sock, buffer, BUFFER_SIZE - 1, 0);

        if (bytes_received <= 0) {
            running = false;
            break;
        }

        std::cout << buffer;
        std::cout.flush();
    }
}

int main() {
    int sock;
    sockaddr_in server_addr;

    sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock == -1) {
        std::cerr << "Falha ao criar socket" << std::endl;
        return 1;
    }

    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(PORT);
    
    if (inet_pton(AF_INET, "127.0.0.1", &server_addr.sin_addr) <= 0) {
        std::cerr << "Endereco invalido" << std::endl;
        close(sock);
        return 1;
    }

    if (connect(sock, (sockaddr*)&server_addr, sizeof(server_addr)) == -1) {
        std::cerr << "Falha na conexao" << std::endl;
        close(sock);
        return 1;
    }

    std::cout << "Conectado ao servidor" << std::endl;
    std::cout << "Digite 'exit' para sair" << std::endl;

    std::thread receiver(receive_messages, sock);

    std::string message;
    while (running) {
        std::getline(std::cin, message);

        if (message == "exit") {
            running = false;
            break;
        }

        message += "\n";
        if (send(sock, message.c_str(), message.length(), 0) == -1) {
            running = false;
            break;
        }
    }

    close(sock);
    if (receiver.joinable()) {
        receiver.join();
    }

    return 0;
}
