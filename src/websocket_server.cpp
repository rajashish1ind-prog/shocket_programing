#include "websocket_server.hpp"
#include <iostream>
#include <fstream>
#include <sstream>
#include <cstring>
#include <fcntl.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <poll.h>

#ifdef __APPLE__
#include <CommonCrypto/CommonDigest.h>
#endif

// Base64 encoding helper
static std::string base64_encode(const unsigned char* data, size_t length) {
    static const char table[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    std::string ret;
    ret.reserve(((length + 2) / 3) * 4);
    for (size_t i = 0; i < length; i += 3) {
        uint32_t b = (data[i] & 0xFC) >> 2;
        ret.push_back(table[b]);
        b = (data[i] & 0x03) << 4;
        if (i + 1 < length) {
            b |= (data[i + 1] & 0xF0) >> 4;
            ret.push_back(table[b]);
            b = (data[i + 1] & 0x0F) << 2;
            if (i + 2 < length) {
                b |= (data[i + 2] & 0xC0) >> 6;
                ret.push_back(table[b]);
                b = data[i + 2] & 0x3F;
                ret.push_back(table[b]);
            } else {
                ret.push_back(table[b]);
                ret.push_back('=');
            }
        } else {
            ret.push_back(table[b]);
            ret.push_back('=');
            ret.push_back('=');
        }
    }
    return ret;
}

// SHA-1 helper with fallback
#ifndef __APPLE__
static uint32_t left_rotate(uint32_t value, size_t count) {
    return (value << count) | (value >> (32 - count));
}
#endif

static std::vector<unsigned char> calculate_sha1(const std::string& input) {
    std::vector<unsigned char> hash(20, 0);
#ifdef __APPLE__
    CC_SHA1(input.data(), static_cast<CC_LONG>(input.size()), hash.data());
#else
    // Portable SHA-1 fallback
    uint32_t h0 = 0x67452301, h1 = 0xEFCDAB89, h2 = 0x98BADCFE, h3 = 0x10325476, h4 = 0xC3D2E1F0;
    std::vector<uint8_t> msg(input.begin(), input.end());
    uint64_t orig_len_bits = msg.size() * 8;
    msg.push_back(0x80);
    while ((msg.size() % 64) != 56) msg.push_back(0x00);
    for (int i = 7; i >= 0; i--) msg.push_back((orig_len_bits >> (i * 8)) & 0xFF);

    for (size_t chunk = 0; chunk < msg.size(); chunk += 64) {
        uint32_t w[80];
        for (int i = 0; i < 16; i++) {
            w[i] = (msg[chunk + i * 4] << 24) | (msg[chunk + i * 4 + 1] << 16) |
                   (msg[chunk + i * 4 + 2] << 8) | (msg[chunk + i * 4 + 3]);
        }
        for (int i = 16; i < 80; i++) {
            w[i] = left_rotate(w[i - 3] ^ w[i - 8] ^ w[i - 14] ^ w[i - 16], 1);
        }
        uint32_t a = h0, b = h1, c = h2, d = h3, e = h4;
        for (int i = 0; i < 80; i++) {
            uint32_t f = 0, k = 0;
            if (i < 20) { f = (b & c) | ((~b) & d); k = 0x5A827999; }
            else if (i < 40) { f = b ^ c ^ d; k = 0x6ED9EBA1; }
            else if (i < 60) { f = (b & c) | (b & d) | (c & d); k = 0x8F1BBCDC; }
            else { f = b ^ c ^ d; k = 0xCA62C1D6; }
            uint32_t temp = left_rotate(a, 5) + f + e + k + w[i];
            e = d; d = c; c = left_rotate(b, 30); b = a; a = temp;
        }
        h0 += a; h1 += b; h2 += c; h3 += d; h4 += e;
    }
    uint32_t final_h[5] = {h0, h1, h2, h3, h4};
    for (int i = 0; i < 5; i++) {
        hash[i * 4] = (final_h[i] >> 24) & 0xFF;
        hash[i * 4 + 1] = (final_h[i] >> 16) & 0xFF;
        hash[i * 4 + 2] = (final_h[i] >> 8) & 0xFF;
        hash[i * 4 + 3] = final_h[i] & 0xFF;
    }
#endif
    return hash;
}

WebSocketServer::WebSocketServer(int port, int interval_ms, const std::string& public_dir)
    : port_(port), interval_ms_(interval_ms), public_dir_(public_dir) {}

WebSocketServer::~WebSocketServer() {
    stop();
}

bool WebSocketServer::start() {
    server_fd_ = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd_ < 0) {
        std::cerr << "[ERROR] Failed to create socket\n";
        return false;
    }

    int opt = 1;
    setsockopt(server_fd_, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY;
    address.sin_port = htons(port_);

    if (bind(server_fd_, (struct sockaddr*)&address, sizeof(address)) < 0) {
        std::cerr << "[ERROR] Bind failed on port " << port_ << "\n";
        close(server_fd_);
        return false;
    }

    if (listen(server_fd_, 16) < 0) {
        std::cerr << "[ERROR] Listen failed\n";
        close(server_fd_);
        return false;
    }

    fcntl(server_fd_, F_SETFL, O_NONBLOCK);
    running_ = true;

    accept_thread_ = std::thread(&WebSocketServer::run_accept_loop, this);
    ticker_thread_ = std::thread(&WebSocketServer::run_ticker_loop, this);

    std::cout << "========================================================\n";
    std::cout << "🚀 Real-Time System Monitor C++ Server Active!\n";
    std::cout << "📡 Dashboard URL : http://localhost:" << port_ << "\n";
    std::cout << "⚡ Update Stream: " << (1000 / interval_ms_) << " Hz (" << interval_ms_ << " ms)\n";
    std::cout << "========================================================\n";

    return true;
}

void WebSocketServer::stop() {
    if (!running_) return;
    running_ = false;

    if (accept_thread_.joinable()) accept_thread_.join();
    if (ticker_thread_.joinable()) ticker_thread_.join();

    std::lock_guard<std::mutex> lock(clients_mutex_);
    for (auto& client : clients_) {
        if (client.fd >= 0) close(client.fd);
    }
    clients_.clear();

    if (server_fd_ >= 0) {
        close(server_fd_);
        server_fd_ = -1;
    }
    std::cout << "[INFO] Server stopped gracefully.\n";
}

void WebSocketServer::run_accept_loop() {
    while (running_) {
        std::vector<pollfd> fds;
        pollfd server_pfd{server_fd_, POLLIN, 0};
        fds.push_back(server_pfd);

        {
            std::lock_guard<std::mutex> lock(clients_mutex_);
            for (const auto& client : clients_) {
                if (client.state != ClientState::CLOSED) {
                    fds.push_back({client.fd, POLLIN, 0});
                }
            }
        }

        int ret = poll(fds.data(), fds.size(), 50);
        if (ret <= 0) continue;

        // Check new connection on server_fd_
        if (fds[0].revents & POLLIN) {
            sockaddr_in client_addr;
            socklen_t addrlen = sizeof(client_addr);
            int client_fd = accept(server_fd_, (struct sockaddr*)&client_addr, &addrlen);
            if (client_fd >= 0) {
                fcntl(client_fd, F_SETFL, O_NONBLOCK);
                std::lock_guard<std::mutex> lock(clients_mutex_);
                clients_.push_back({client_fd, ClientState::HTTP_HANDSHAKE, ""});
                std::cout << "[CLIENT] New connection established (fd=" << client_fd << ")\n";
            }
        }

        // Check data on client sockets
        {
            std::lock_guard<std::mutex> lock(clients_mutex_);
            for (size_t i = 1; i < fds.size(); i++) {
                if (fds[i].revents & (POLLIN | POLLHUP | POLLERR)) {
                    int c_fd = fds[i].fd;
                    for (auto& client : clients_) {
                        if (client.fd == c_fd && client.state != ClientState::CLOSED) {
                            handle_client_data(client);
                            break;
                        }
                    }
                }
            }
        }

        remove_closed_clients();
    }
}

void WebSocketServer::handle_client_data(ClientSession& client) {
    char buf[4096];
    ssize_t bytes = recv(client.fd, buf, sizeof(buf) - 1, 0);
    if (bytes <= 0) {
        client.state = ClientState::CLOSED;
        close(client.fd);
        return;
    }

    buf[bytes] = '\0';
    client.read_buffer.append(buf, bytes);

    if (client.state == ClientState::HTTP_HANDSHAKE) {
        if (client.read_buffer.find("\r\n\r\n") != std::string::npos) {
            parse_and_process_http(client);
        }
    } else if (client.state == ClientState::WEBSOCKET_OPEN) {
        // Read incoming frame (ping or close)
        uint8_t opcode = client.read_buffer[0] & 0x0F;
        if (opcode == 0x8) { // Close frame
            client.state = ClientState::CLOSED;
            close(client.fd);
        }
        client.read_buffer.clear();
    }
}

bool WebSocketServer::parse_and_process_http(ClientSession& client) {
    std::string req = client.read_buffer;
    client.read_buffer.clear();

    // Check for WebSocket upgrade
    size_t key_pos = req.find("Sec-WebSocket-Key: ");
    if (key_pos != std::string::npos) {
        size_t start = key_pos + 19;
        size_t end = req.find("\r\n", start);
        std::string sec_key = req.substr(start, end - start);

        std::string accept_val = do_websocket_handshake(sec_key);
        std::string resp =
            "HTTP/1.1 101 Switching Protocols\r\n"
            "Upgrade: websocket\r\n"
            "Connection: Upgrade\r\n"
            "Sec-WebSocket-Accept: " + accept_val + "\r\n\r\n";

        send(client.fd, resp.c_str(), resp.size(), 0);
        client.state = ClientState::WEBSOCKET_OPEN;
        std::cout << "[WEBSOCKET] Client upgraded successfully (fd=" << client.fd << ")\n";
        return true;
    }

    // Standard HTTP request parser
    std::istringstream iss(req);
    std::string method, path;
    iss >> method >> path;

    if (method == "GET" || method == "HEAD") {
        if (path == "/") path = "/index.html";
        serve_static_file(client.fd, path);
    } else {
        send_http_response(client.fd, 400, "Bad Request", "text/plain", "Bad Request");
    }

    client.state = ClientState::CLOSED;
    close(client.fd);
    return false;
}

std::string WebSocketServer::do_websocket_handshake(const std::string& sec_key) {
    std::string magic = "258EAFA5-E914-47DA-95CA-C5AB0DC85B11";
    std::string combined = sec_key + magic;
    std::vector<unsigned char> sha1 = calculate_sha1(combined);
    return base64_encode(sha1.data(), sha1.size());
}

void WebSocketServer::serve_static_file(int fd, const std::string& path) {
    std::string filepath = public_dir_ + path;
    std::ifstream file(filepath, std::ios::binary);

    if (!file.is_open()) {
        send_http_response(fd, 404, "Not Found", "text/html", "<h1>404 Not Found</h1>");
        return;
    }

    std::stringstream buffer;
    buffer << file.rdbuf();
    std::string content = buffer.str();

    std::string mime = "text/plain";
    if (path.rfind(".html") != std::string::npos) mime = "text/html; charset=utf-8";
    else if (path.rfind(".css") != std::string::npos) mime = "text/css";
    else if (path.rfind(".js") != std::string::npos) mime = "application/javascript";
    else if (path.rfind(".json") != std::string::npos) mime = "application/json";
    else if (path.rfind(".png") != std::string::npos) mime = "image/png";

    send_http_response(fd, 200, "OK", mime, content);
}

void WebSocketServer::send_http_response(int fd, int code, const std::string& status, const std::string& content_type, const std::string& body) {
    std::ostringstream resp;
    resp << "HTTP/1.1 " << code << " " << status << "\r\n"
         << "Content-Type: " << content_type << "\r\n"
         << "Content-Length: " << body.size() << "\r\n"
         << "Connection: close\r\n\r\n"
         << body;
    std::string str = resp.str();
    send(fd, str.c_str(), str.size(), 0);
}

void WebSocketServer::run_ticker_loop() {
    while (running_) {
        std::this_thread::sleep_for(std::chrono::milliseconds(interval_ms_));

        std::string json_payload = collector_.collect_json();
        broadcast_message(json_payload);
    }
}

void WebSocketServer::broadcast_message(const std::string& message) {
    // Construct WebSocket text frame (RFC 6455)
    std::vector<uint8_t> frame;
    size_t len = message.size();
    frame.push_back(0x81); // FIN = 1, Opcode = 1 (Text)

    if (len <= 125) {
        frame.push_back(static_cast<uint8_t>(len));
    } else if (len <= 65535) {
        frame.push_back(126);
        frame.push_back(static_cast<uint8_t>((len >> 8) & 0xFF));
        frame.push_back(static_cast<uint8_t>(len & 0xFF));
    } else {
        frame.push_back(127);
        for (int i = 7; i >= 0; i--) {
            frame.push_back(static_cast<uint8_t>((len >> (i * 8)) & 0xFF));
        }
    }
    frame.insert(frame.end(), message.begin(), message.end());

    std::lock_guard<std::mutex> lock(clients_mutex_);
    for (auto& client : clients_) {
        if (client.state == ClientState::WEBSOCKET_OPEN) {
            ssize_t sent = send(client.fd, frame.data(), frame.size(), 0);
            if (sent <= 0) {
                client.state = ClientState::CLOSED;
                close(client.fd);
            }
        }
    }
}

void WebSocketServer::remove_closed_clients() {
    std::lock_guard<std::mutex> lock(clients_mutex_);
    clients_.erase(
        std::remove_if(clients_.begin(), clients_.end(), [](const ClientSession& c) {
            return c.state == ClientState::CLOSED;
        }),
        clients_.end()
    );
}
