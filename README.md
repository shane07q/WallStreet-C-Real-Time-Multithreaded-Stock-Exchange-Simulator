# WallStreet-C: Real-Time Multithreaded Stock Exchange

**WallStreet-C** is a high-performance stock market simulation application built in C. It demonstrates advanced System Programming concepts, including TCP/IP networking, multithreading with POSIX threads (pthreads), and mutex synchronization. The system consists of a central server allowing multiple clients to connect and trade in real-time using either manual commands or an automated trading bot.

## 📋 Table of Contents
- [Features](#features)
- [Project Architecture](#project-architecture)
- [File Overview](#file-overview)
- [Prerequisites](#prerequisites)
- [Installation & Compilation](#installation--compilation)
- [Usage Guide](#usage-guide)
- [Communication Protocol](#communication-protocol)
- [Technical Details](#technical-details)

## ✨ Features
* **Real-Time Market Simulation:** The server simulates a volatile market using a random walk algorithm, broadcasting price updates to all connected clients instantly.
* **Multithreaded Server:** Handles multiple concurrent client connections, market data generation, and UI rendering simultaneously.
* **Dual-Mode Client:**
    * **Manual Mode:** Interactive CLI for users to buy and sell stocks manually.
    * **Bot Mode:** An automated high-frequency trading bot that executes random buy/sell strategies.
* **Thread-Safe Operations:** Uses `pthread_mutex` to protect shared resources (market data on the server, portfolio data on the client).
* **Rich TUI (Text User Interface):** Features a color-coded dashboard using ANSI escape sequences to display live stock prices, portfolio performance, and Profit/Loss (P&L) in real-time.

## 🏗 Project Architecture
The project follows a Client-Server model communicating over TCP sockets.

* **The Server:** Acts as the exchange. It maintains the "Order Book" and the "Market State." It spins up a new thread for every client that connects (`client_handler`) while simultaneously running a `market_engine` thread to fluctuate prices and a `dashboard_display` thread for the server-side logs.
* **The Client:** Acts as the trader. It runs three distinct threads:
    1.  **Listener:** Continually receives market data (`MD`) and trade confirmations (`FILL`) from the server.
    2.  **Trader:** Handles logic (either reading user input from `stdin` or generating bot commands).
    3.  **UI:** Refreshes the visual dashboard every 0.5 seconds.

## 📂 File Overview
* **`server.c`**: Contains the main exchange logic. It manages the `Stock` array, updates prices, handles incoming orders (`ORD`), and sends execution reports (`FILL`).
* **`client.c`**: The trading terminal. It manages a `Portfolio` struct, calculates average cost and total P&L, and sends orders to the server.
* **`common.h`**: Shared header file. Defines protocol constants (Port `8080`, Buffer Sizes), data structures (`Stock`, `Portfolio`), and ANSI color codes.
* **`Makefile`**: Compilation script configured with `-pthread` flags to support POSIX threads.

## ⚙ Prerequisites
* **Operating System:** Linux or macOS (POSIX-compliant OS).
* **Compiler:** GCC (GNU Compiler Collection).
* **Build Tool:** Make.

## 📦 Installation & Compilation
1.  **Clone/Download** the project files into a directory.
2.  **Compile** the source code using the provided `Makefile`:

```bash
make
