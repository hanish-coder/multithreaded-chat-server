# Multi-Threaded Chat Server in C++

A real-time chat server built from scratch in C++ using socket programming and multithreading. Supports multiple chat rooms, private messaging, and chat history.

## Features
- Multiple chat rooms (/join roomname)
- Private messaging (@username message)
- Online users list (/users)
- Chat history (last 10 messages)
- Join/Leave notifications
- Concurrent clients using multithreading
- Thread-safe shared data using mutex synchronization

## Technologies Used
- C++ (STL, threads, mutex)
- POSIX Sockets (TCP)
- pthreads

## How to Run

Prerequisites: Linux / WSL and g++ compiler

Compile:
g++ server.cpp -o server -lpthread
g++ client.cpp -o client -lpthread

Run:
Terminal 1: ./server
Terminal 2: ./client

## Commands
/join roomname  - Join a chat room
/users          - See online users
@username msg   - Send private message

## Architecture
- Each client gets a dedicated thread on connection
- Mutex locks protect shared client list
- Broadcast sends messages only to same room members
- Server stores last 10 messages per room as chat history

## Author
Hanish Agarwal - https://github.com/hanish-coder
