#ifndef DB_H
#define DB_H

#include <mysql/mysql.h>
#include <string>
#include <vector>

MYSQL* connectDB();
bool registerUser(MYSQL* conn, const std::string& username, const std::string& password);
bool loginUser(MYSQL* conn, const std::string& username, const std::string& password);
void saveMessage(MYSQL* conn, const std::string& room, const std::string& username, const std::string& message);
std::vector<std::string> getRoomHistory(MYSQL* conn, const std::string& room, int limit = 10);

#endif
