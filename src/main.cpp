#include "websocket_server.hpp"
#include <iostream>
#include <csignal>
#include <cstdlib>
#include <string>

static WebSocketServer* g_server = nullptr;

void signal_handler(int signal) {
    std::cout << "\n[SIGNAL] Signal " << signal << " received. Shutting down system resource monitor...\n";
    if (g_server) {
        g_server->stop();
    }
    exit(0);
}

int main(int argc, char* argv[]) {
    int port = 8080;
    int rate_ms = 100; // 10 Hz default
    std::string public_dir = "./public";

    for (int i = 1; i < argc; i++) {
        std::string arg = argv[i];
        if (arg == "--port" && i + 1 < argc) {
            port = std::atoi(argv[++i]);
        } else if (arg == "--rate" && i + 1 < argc) {
            rate_ms = std::atoi(argv[++i]);
        } else if (arg == "--public" && i + 1 < argc) {
            public_dir = argv[++i];
        } else if (arg == "--help" || arg == "-h") {
            std::cout << "Real-Time System Resource Monitor C++ Server\n"
                      << "Usage: " << argv[0] << " [options]\n"
                      << "Options:\n"
                      << "  --port <number>     Server port (default: 8080)\n"
                      << "  --rate <ms>         Broadcasting interval in ms (default: 100ms / 10Hz)\n"
                      << "  --public <path>     Static web files directory (default: ./public)\n"
                      << "  --help, -h          Show this help message\n";
            return 0;
        }
    }

    std::signal(SIGINT, signal_handler);
    std::signal(SIGTERM, signal_handler);

    WebSocketServer server(port, rate_ms, public_dir);
    g_server = &server;

    if (!server.start()) {
        std::cerr << "[FATAL] Could not start server.\n";
        return 1;
    }

    std::cout << "[INFO] System Monitor Server is running. Press Ctrl+C to terminate.\n";

    // Keep main thread alive
    while (true) {
        std::this_thread::sleep_for(std::chrono::seconds(1));
    }

    return 0;
}
