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
