# Multi-Threaded Chat Server in C++

A real-time chat server built from scratch in C++ using socket programming and multithreading. Supports multiple chat rooms, private messaging, user authentication, and persistent chat history backed by MySQL.

## Features

- User authentication (register/login) with SHA-256 + per-user salt password hashing
- Persistent chat history stored in MySQL (survives server restarts)
- Multiple chat rooms (/join roomname)
- Private messaging (@username message)
- Online users list (/users)
- Join/Leave notifications
- Concurrent clients using multithreading
- Thread-safe shared data using mutex synchronization
- SQL injection protection via prepared statements throughout

## Technologies Used

- C++ (STL, threads, mutex)
- POSIX Sockets (TCP)
- MySQL (via libmysqlclient, prepared statements)
- OpenSSL (SHA-256 hashing, secure salt generation)
- pthreads

## Prerequisites

- Linux / WSL
- g++ compiler (C++17 or later)
- MySQL server
- libmysqlclient-dev and libssl-dev

Install dependencies (Ubuntu/WSL):

sudo apt update
sudo apt install mysql-server libmysqlclient-dev libssl-dev -y
sudo service mysql start

## Database Setup

Log into MySQL and run:

CREATE DATABASE chatapp;
CREATE USER 'chatuser'@'localhost' IDENTIFIED BY 'yourStrongPassword';
GRANT ALL PRIVILEGES ON chatapp.* TO 'chatuser'@'localhost';
FLUSH PRIVILEGES;
USE chatapp;

CREATE TABLE users (
    id INT AUTO_INCREMENT PRIMARY KEY,
    username VARCHAR(50) UNIQUE NOT NULL,
    password_hash CHAR(64) NOT NULL,
    salt CHAR(32) NOT NULL,
    created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP
);

CREATE TABLE messages (
    id INT AUTO_INCREMENT PRIMARY KEY,
    room VARCHAR(50) NOT NULL,
    username VARCHAR(50) NOT NULL,
    message TEXT NOT NULL,
    sent_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP,
    INDEX idx_room_time (room, sent_at)
);

## How to Run

Set your database password as an environment variable (never hardcode credentials):

export CHATDB_PASS='yourStrongPassword'

Compile:

g++ -std=c++17 -pthread server.cpp db.cpp -o server -lmysqlclient -lssl -lcrypto -I/usr/include/mysql
g++ -std=c++17 -pthread client.cpp -o client

Run:

Terminal 1: ./server
Terminal 2: ./client

## Commands

| Command | Description |
|---|---|
| REGISTER <user> <pass> | Create a new account |
| LOGIN <user> <pass> | Log into an existing account |
| /join roomname | Join a chat room (loads last 10 messages from history) |
| /users | See online users and their current room |
| @username msg | Send a private message |

## Architecture

- Each client connection is handled on a dedicated thread
- Each thread opens its own MySQL connection (MySQL C API connections aren't thread-safe to share), closed on client disconnect
- Mutex locks protect shared in-memory state (client list, usernames, room assignments)
- Broadcast sends messages only to clients in the same room
- Passwords are never stored in plaintext — SHA-256 hash + unique per-user salt
- All SQL queries use prepared statements to prevent injection
- Chat history persists in MySQL and is fetched per room on /join, indexed by (room, sent_at) for fast retrieval

## Author

Hanish Agarwal - https://github.com/hanish-coder
