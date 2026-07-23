#include "db.h"
#include <openssl/sha.h>
#include <openssl/rand.h>
#include <iostream>
#include <sstream>
#include <iomanip>
#include <cstring>
#include <algorithm>

std::string generateSalt() {
    unsigned char buf[16];
    RAND_bytes(buf, sizeof(buf));
    std::ostringstream oss;
    for (int i = 0; i < 16; i++)
        oss << std::hex << std::setw(2) << std::setfill('0') << (int)buf[i];
    return oss.str();
}

std::string sha256(const std::string& input) {
    unsigned char hash[SHA256_DIGEST_LENGTH];
    SHA256((unsigned char*)input.c_str(), input.size(), hash);
    std::ostringstream oss;
    for (int i = 0; i < SHA256_DIGEST_LENGTH; i++)
        oss << std::hex << std::setw(2) << std::setfill('0') << (int)hash[i];
    return oss.str();
}

MYSQL* connectDB() {
    MYSQL* conn = mysql_init(nullptr);
    const char* pass = std::getenv("CHATDB_PASS");
    if (!pass) pass = "yourStrongPassword";

    if (!mysql_real_connect(conn, "localhost", "chatuser", pass,
                             "chatapp", 0, nullptr, 0)) {
        std::cerr << "DB connection failed: " << mysql_error(conn) << "\n";
        return nullptr;
    }
    return conn;
}

bool registerUser(MYSQL* conn, const std::string& username, const std::string& password) {
    std::string salt = generateSalt();
    std::string hash = sha256(password + salt);

    MYSQL_STMT* stmt = mysql_stmt_init(conn);
    const char* query = "INSERT INTO users (username, password_hash, salt) VALUES (?, ?, ?)";
    mysql_stmt_prepare(stmt, query, strlen(query));

    MYSQL_BIND bind[3];
    memset(bind, 0, sizeof(bind));

    bind[0].buffer_type = MYSQL_TYPE_STRING;
    bind[0].buffer = (void*)username.c_str();
    bind[0].buffer_length = username.size();

    bind[1].buffer_type = MYSQL_TYPE_STRING;
    bind[1].buffer = (void*)hash.c_str();
    bind[1].buffer_length = hash.size();

    bind[2].buffer_type = MYSQL_TYPE_STRING;
    bind[2].buffer = (void*)salt.c_str();
    bind[2].buffer_length = salt.size();

    mysql_stmt_bind_param(stmt, bind);
    bool success = (mysql_stmt_execute(stmt) == 0);
    mysql_stmt_close(stmt);
    return success;
}

bool loginUser(MYSQL* conn, const std::string& username, const std::string& password) {
    MYSQL_STMT* stmt = mysql_stmt_init(conn);
    const char* query = "SELECT password_hash, salt FROM users WHERE username = ?";
    mysql_stmt_prepare(stmt, query, strlen(query));

    MYSQL_BIND paramBind[1];
    memset(paramBind, 0, sizeof(paramBind));
    paramBind[0].buffer_type = MYSQL_TYPE_STRING;
    paramBind[0].buffer = (void*)username.c_str();
    paramBind[0].buffer_length = username.size();
    mysql_stmt_bind_param(stmt, paramBind);

    char storedHash[65] = {0};
    char storedSalt[33] = {0};
    MYSQL_BIND resultBind[2];
    memset(resultBind, 0, sizeof(resultBind));
    resultBind[0].buffer_type = MYSQL_TYPE_STRING;
    resultBind[0].buffer = storedHash;
    resultBind[0].buffer_length = sizeof(storedHash);
    resultBind[1].buffer_type = MYSQL_TYPE_STRING;
    resultBind[1].buffer = storedSalt;
    resultBind[1].buffer_length = sizeof(storedSalt);

    mysql_stmt_execute(stmt);
    mysql_stmt_bind_result(stmt, resultBind);

    bool found = (mysql_stmt_fetch(stmt) == 0);
    mysql_stmt_close(stmt);

    if (!found) return false;
    std::string computedHash = sha256(password + std::string(storedSalt));
    return computedHash == std::string(storedHash);
}

void saveMessage(MYSQL* conn, const std::string& room, const std::string& username, const std::string& message) {
    MYSQL_STMT* stmt = mysql_stmt_init(conn);
    const char* query = "INSERT INTO messages (room, username, message) VALUES (?, ?, ?)";
    mysql_stmt_prepare(stmt, query, strlen(query));

    MYSQL_BIND bind[3];
    memset(bind, 0, sizeof(bind));
    bind[0].buffer_type = MYSQL_TYPE_STRING;
    bind[0].buffer = (void*)room.c_str();
    bind[0].buffer_length = room.size();
    bind[1].buffer_type = MYSQL_TYPE_STRING;
    bind[1].buffer = (void*)username.c_str();
    bind[1].buffer_length = username.size();
    bind[2].buffer_type = MYSQL_TYPE_STRING;
    bind[2].buffer = (void*)message.c_str();
    bind[2].buffer_length = message.size();

    mysql_stmt_bind_param(stmt, bind);
    mysql_stmt_execute(stmt);
    mysql_stmt_close(stmt);
}

std::vector<std::string> getRoomHistory(MYSQL* conn, const std::string& room, int limit) {
    std::vector<std::string> history;

    MYSQL_STMT* stmt = mysql_stmt_init(conn);
    const char* query = "SELECT username, message FROM messages WHERE room = ? ORDER BY sent_at DESC LIMIT ?";
    mysql_stmt_prepare(stmt, query, strlen(query));

    MYSQL_BIND paramBind[2];
    memset(paramBind, 0, sizeof(paramBind));
    paramBind[0].buffer_type = MYSQL_TYPE_STRING;
    paramBind[0].buffer = (void*)room.c_str();
    paramBind[0].buffer_length = room.size();
    paramBind[1].buffer_type = MYSQL_TYPE_LONG;
    paramBind[1].buffer = (void*)&limit;
    mysql_stmt_bind_param(stmt, paramBind);

    mysql_stmt_execute(stmt);

    char userBuf[51] = {0};
    char msgBuf[1025] = {0};
    unsigned long msgLen = 0;
    MYSQL_BIND resultBind[2];
    memset(resultBind, 0, sizeof(resultBind));
    resultBind[0].buffer_type = MYSQL_TYPE_STRING;
    resultBind[0].buffer = userBuf;
    resultBind[0].buffer_length = sizeof(userBuf);
    resultBind[1].buffer_type = MYSQL_TYPE_STRING;
    resultBind[1].buffer = msgBuf;
    resultBind[1].buffer_length = sizeof(msgBuf);
    resultBind[1].length = &msgLen;

    mysql_stmt_bind_result(stmt, resultBind);

    while (mysql_stmt_fetch(stmt) == 0) {
        history.push_back(std::string(userBuf) + ": " + std::string(msgBuf, msgLen));
        memset(userBuf, 0, sizeof(userBuf));
        memset(msgBuf, 0, sizeof(msgBuf));
    }
    mysql_stmt_close(stmt);

    std::reverse(history.begin(), history.end());
    return history;
}
