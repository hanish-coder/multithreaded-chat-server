#include <iostream>
#include <thread>
#include <vector>
#include <algorithm>
#include <mutex>
#include <string>
#include <map>
#include <deque>
#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>
#include <cstring>

std::vector<int> clients;
std::map<int, std::string> usernames;
std::map<int, std::string> user_rooms;
std::map<std::string, std::deque<std::string>> room_history;
std::mutex clients_mutex;

// Sirf same room walo ko broadcast karo
void broadcast_room(std::string message, int sender_fd, std::string room) {
    std::lock_guard<std::mutex> lock(clients_mutex);
    room_history[room].push_back(message);
    if (room_history[room].size() > 10) room_history[room].pop_front();
    for (int fd : clients) {
        if (fd != sender_fd && user_rooms[fd] == room) {
            send(fd, message.c_str(), message.size(), 0);
        }
    }
}

// Private message
void private_msg(std::string message, std::string target, int sender_fd) {
    std::lock_guard<std::mutex> lock(clients_mutex);
    for (auto& pair : usernames) {
        if (pair.second == target) {
            send(pair.first, message.c_str(), message.size(), 0);
            return;
        }
    }
    std::string err = "[Server]: User '" + target + "' not found.\n";
    send(sender_fd, err.c_str(), err.size(), 0);
}

// Online users list
std::string get_users_list() {
    std::string list = "\n--- Online Users ---\n";
    for (auto& pair : usernames) {
        std::string room = user_rooms[pair.first];
        list += "  • " + pair.second + " [" + (room.empty() ? "no room" : room) + "]\n";
    }
    list += "--------------------\n";
    return list;
}

void handle_client(int client_fd) {
    char buffer[1024];

    // Step 1: Username lo
    std::string ask = "Enter username: ";
    send(client_fd, ask.c_str(), ask.size(), 0);
    memset(buffer, 0, sizeof(buffer));
    recv(client_fd, buffer, sizeof(buffer), 0);
    std::string username(buffer);
    username.erase(username.find_last_not_of("\n\r ") + 1);

    {
        std::lock_guard<std::mutex> lock(clients_mutex);
        usernames[client_fd] = username;
        user_rooms[client_fd] = "";
    }

    std::cout << username << " joined!\n";
    std::string welcome = "[Server]: Welcome " + username + "! Type /join <roomname> to join a room.\n";
    send(client_fd, welcome.c_str(), welcome.size(), 0);

    // Step 2: Messages handle karo
    while (true) {
        memset(buffer, 0, sizeof(buffer));
        int bytes = recv(client_fd, buffer, sizeof(buffer), 0);

        if (bytes <= 0) {
            std::string room;
            {
                std::lock_guard<std::mutex> lock(clients_mutex);
                room = user_rooms[client_fd];
            }
            std::string leave_msg = "[Server]: " + username + " left the chat.\n";
            std::cout << username << " left.\n";
            if (!room.empty()) broadcast_room(leave_msg, client_fd, room);
            {
                std::lock_guard<std::mutex> lock(clients_mutex);
                clients.erase(std::find(clients.begin(), clients.end(), client_fd));
                usernames.erase(client_fd);
                user_rooms.erase(client_fd);
            }
            close(client_fd);
            break;
        }

        std::string msg(buffer);
        msg.erase(msg.find_last_not_of("\n\r ") + 1);
        std::string current_room;
        {
            std::lock_guard<std::mutex> lock(clients_mutex);
            current_room = user_rooms[client_fd];
        }

        // /join room command
        if (msg.substr(0, 6) == "/join ") {
            std::string new_room = msg.substr(6);

            // Purane room se leave notification
            if (!current_room.empty()) {
                std::string leave_msg = "[Server]: " + username + " left " + current_room + ".\n";
                broadcast_room(leave_msg, client_fd, current_room);
            }

            {
                std::lock_guard<std::mutex> lock(clients_mutex);
                user_rooms[client_fd] = new_room;
            }

            // Room history bhejo
            {
                std::lock_guard<std::mutex> lock(clients_mutex);
                if (!room_history[new_room].empty()) {
                    std::string history = "\n--- Last Messages in " + new_room + " ---\n";
                    for (auto& m : room_history[new_room]) history += m;
                    history += "--------------------------------\n";
                    send(client_fd, history.c_str(), history.size(), 0);
                }
            }

            std::string joined = "[Server]: You joined " + new_room + "!\n";
            send(client_fd, joined.c_str(), joined.size(), 0);
            std::string join_msg = "[Server]: " + username + " joined " + new_room + "!\n";
            broadcast_room(join_msg, client_fd, new_room);
        }
        // /users command
        else if (msg == "/users") {
            std::string list;
            {
                std::lock_guard<std::mutex> lock(clients_mutex);
                list = get_users_list();
            }
            send(client_fd, list.c_str(), list.size(), 0);
        }
        // @username private message
        else if (msg[0] == '@') {
            int space = msg.find(' ');
            if (space != std::string::npos) {
                std::string target = msg.substr(1, space - 1);
                std::string pm = "[PM from " + username + "]: " + msg.substr(space + 1) + "\n";
                private_msg(pm, target, client_fd);
                std::string confirm = "[PM to " + target + "]: " + msg.substr(space + 1) + "\n";
                send(client_fd, confirm.c_str(), confirm.size(), 0);
            }
        }
        // Normal message — room mein broadcast
        else {
            if (current_room.empty()) {
                std::string err = "[Server]: Pehle /join <roomname> se room join karo!\n";
                send(client_fd, err.c_str(), err.size(), 0);
            } else {
                std::string message = username + ": " + msg + "\n";
                std::cout << message;
                broadcast_room(message, client_fd, current_room);
            }
        }
    }
}

int main() {
    int server_fd = socket(AF_INET, SOCK_STREAM, 0);
    int opt = 1;
    setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
    sockaddr_in address;
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY;
    address.sin_port = htons(8080);
    bind(server_fd, (sockaddr*)&address, sizeof(address));
    listen(server_fd, 10);
    std::cout << "Multi-threaded chat server running on port 8080...\n";
    while (true) {
        int addrlen = sizeof(address);
        int client_fd = accept(server_fd, (sockaddr*)&address, (socklen_t*)&addrlen);
        std::cout << "New connection: fd=" << client_fd << "\n";
        {
            std::lock_guard<std::mutex> lock(clients_mutex);
            clients.push_back(client_fd);
        }
        std::thread t(handle_client, client_fd);
        t.detach();
    }
    close(server_fd);
    return 0;
}
