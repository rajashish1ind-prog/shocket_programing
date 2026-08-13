#ifndef SYSTEM_METRICS_HPP
#define SYSTEM_METRICS_HPP

#include <string>
#include <vector>
#include <cstdint>
#include <chrono>

struct CpuStats {
    double overall_percent = 0.0;
    std::vector<double> core_percents;
    uint32_t num_cores = 0;
};

struct RamStats {
    uint64_t total_mb = 0;
    uint64_t used_mb = 0;
    uint64_t free_mb = 0;
    uint64_t active_mb = 0;
    uint64_t wired_mb = 0;
    uint64_t compressed_mb = 0;
    double used_percent = 0.0;
};

struct NetworkStats {
    uint64_t rx_bytes = 0;
    uint64_t tx_bytes = 0;
    double rx_speed_kbps = 0.0;
    double tx_speed_kbps = 0.0;
};

struct DiskStats {
    std::string mount_point = "/";
    double total_gb = 0.0;
    double used_gb = 0.0;
    double free_gb = 0.0;
    double used_percent = 0.0;
    double read_speed_kbps = 0.0;
    double write_speed_kbps = 0.0;
};

struct ProcessInfo {
    int pid = 0;
    std::string name;
    double cpu_percent = 0.0;
    uint64_t memory_mb = 0;
};

struct SystemMetrics {
    std::string host_name;
    std::string os_name;
    std::string cpu_model;
    uint64_t uptime_seconds = 0;
    double load_1m = 0.0;
    double load_5m = 0.0;
    double load_15m = 0.0;

    CpuStats cpu;
    RamStats ram;
    NetworkStats network;
    DiskStats disk;
    std::vector<ProcessInfo> top_processes;
};

class SystemMetricsCollector {
public:
    SystemMetricsCollector();
    SystemMetrics collect();
    std::string collect_json();

private:
    // Internal state for computing deltas
    struct CpuTicks {
        uint64_t user = 0;
        uint64_t system = 0;
        uint64_t idle = 0;
        uint64_t nice = 0;
    };

    CpuTicks prev_total_cpu_;
    std::vector<CpuTicks> prev_core_cpu_;

    uint64_t prev_rx_bytes_ = 0;
    uint64_t prev_tx_bytes_ = 0;

    uint64_t prev_disk_read_bytes_ = 0;
    uint64_t prev_disk_write_bytes_ = 0;

    std::chrono::steady_clock::time_point last_sample_time_;
    bool first_sample_ = true;

    // Helper functions
    void init_static_info(SystemMetrics& metrics);
    void sample_cpu(SystemMetrics& metrics, double elapsed_sec);
    void sample_ram(SystemMetrics& metrics);
    void sample_network(SystemMetrics& metrics, double elapsed_sec);
    void sample_disk(SystemMetrics& metrics, double elapsed_sec);
    void sample_processes(SystemMetrics& metrics);
    void sample_system_telemetry(SystemMetrics& metrics);
};

#endif // SYSTEM_METRICS_HPP
