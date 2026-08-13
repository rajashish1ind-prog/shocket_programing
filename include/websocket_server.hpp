#ifndef WEBSOCKET_SERVER_HPP
#define WEBSOCKET_SERVER_HPP

#include "system_metrics.hpp"
#include <string>
#include <vector>
#include <set>
#include <mutex>
#include <thread>
#include <atomic>

enum class ClientState {
    HTTP_HANDSHAKE,
    WEBSOCKET_OPEN,
    CLOSED
};

struct ClientSession {
    int fd;
    ClientState state = ClientState::HTTP_HANDSHAKE;
    std::string read_buffer;
};

class WebSocketServer {
public:
    WebSocketServer(int port, int interval_ms, const std::string& public_dir);
    ~WebSocketServer();

    bool start();
    void stop();

private:
    int port_;
    int interval_ms_;
    std::string public_dir_;
    int server_fd_ = -1;

    std::atomic<bool> running_{false};
    std::thread accept_thread_;
    std::thread ticker_thread_;

    std::vector<ClientSession> clients_;
    std::mutex clients_mutex_;

    SystemMetricsCollector collector_;

    void run_accept_loop();
    void run_ticker_loop();
    void handle_client_data(ClientSession& client);

    bool parse_and_process_http(ClientSession& client);
    void send_http_response(int fd, int code, const std::string& status, const std::string& content_type, const std::string& body);
    void serve_static_file(int fd, const std::string& path);

    std::string do_websocket_handshake(const std::string& sec_key);
    void broadcast_message(const std::string& message);
    void remove_closed_clients();
};

#endif // WEBSOCKET_SERVER_HPP
