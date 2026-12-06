#ifdef __GNUC__
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wconversion"
#pragma GCC diagnostic ignored "-Wshadow"
#pragma GCC diagnostic ignored "-Wsign-conversion"
#endif
#include <httplib.h>
#ifdef __GNUC__
#pragma GCC diagnostic pop
#endif

#include <algorithm>
#include <atomic>
#include <chrono>
#include <filesystem>
#include <iomanip>
#include <iostream>
#include <memory>
#include <mutex>
#include <nlohmann/json.hpp>
#include <string>
#include <thread>
#include <vector>

#include "sioms/web/ApiController.h"
#include "sioms/web/WebServer.h"

namespace {

using Clock = std::chrono::steady_clock;
using json = nlohmann::json;

double percentile(std::vector<double> values, double p) {
    if (values.empty()) return 0.0;
    std::sort(values.begin(), values.end());
    const std::size_t idx = static_cast<std::size_t>(p * static_cast<double>(values.size() - 1));
    return values[idx];
}

}  // namespace

int main() {
    using namespace sioms::web;

    const std::filesystem::path dir =
        std::filesystem::temp_directory_path() / "sioms_web_concurrent_bench";
    std::filesystem::remove_all(dir);
    std::filesystem::create_directories(dir);

    auto controller = std::make_shared<ApiController>(dir.string());
    WebServer server(controller, "");
    const int port = server.bindToPort("127.0.0.1", 0);
    if (port <= 0) {
        std::cerr << "Failed to bind web benchmark server\n";
        return 1;
    }
    std::thread serverThread([&]() { server.listenAfterBind(); });

    httplib::Client adminCli("127.0.0.1", port);
    auto loginRes = adminCli.Post("/api/login", R"({"username":"admin","password":"admin123"})",
                                  "application/json");
    const std::string token = json::parse(loginRes->body).at("token");
    const httplib::Headers auth = {{"Authorization", "Bearer " + token}};
    adminCli.Post("/api/change-password", auth,
                  R"({"oldPassword":"admin123","newPassword":"BenchPass#1"})", "application/json");

    // Seed 100 products + 1 contended low-stock product + 1 customer
    adminCli.Post("/api/customers", auth,
                  R"({"id":"C-WB","name":"Web Bench Cust","phone":"9000","email":"w@b.c","address":"City"})",
                  "application/json");
    for (int i = 0; i < 100; ++i) {
        adminCli.Post("/api/products", auth,
                      json({{"id", "PW" + std::to_string(i)},
                            {"type", "General"},
                            {"name", "Web Item " + std::to_string(i)},
                            {"category", "Tech"},
                            {"purchasePricePaise", 1000},
                            {"sellingPricePaise", 2000},
                            {"quantity", 500},
                            {"minStockLevel", 10}}).dump(),
                      "application/json");
    }
    adminCli.Post("/api/products", auth,
                  R"({"id":"PW_HOT","type":"General","name":"Contended Item","category":"Tech","purchasePricePaise":1000,"sellingPricePaise":2000,"quantity":25,"minStockLevel":5})",
                  "application/json");

    // 1. Concurrent GET /api/products (8 threads x 250 requests = 2,000 requests)
    constexpr int kThreads = 8;
    constexpr int kGetsPerThread = 250;
    std::vector<std::thread> getWorkers;
    std::vector<std::vector<double>> getLatencies(kThreads);
    std::atomic<int> getErrors{0};

    const auto getStart = Clock::now();
    for (int t = 0; t < kThreads; ++t) {
        getWorkers.emplace_back([&, t]() {
            httplib::Client cli("127.0.0.1", port);
            getLatencies[t].reserve(kGetsPerThread);
            for (int i = 0; i < kGetsPerThread; ++i) {
                const auto t0 = Clock::now();
                auto res = cli.Get("/api/products", auth);
                const auto t1 = Clock::now();
                if (!res || res->status != 200) {
                    ++getErrors;
                }
                getLatencies[t].push_back(
                    std::chrono::duration<double, std::milli>(t1 - t0).count());
            }
        });
    }
    for (auto& w : getWorkers) w.join();
    const auto getEnd = Clock::now();
    const double getTotalMs = std::chrono::duration<double, std::milli>(getEnd - getStart).count();
    const double getRps = (kThreads * kGetsPerThread) / (getTotalMs / 1000.0);
    std::vector<double> allGetMs;
    for (const auto& v : getLatencies) allGetMs.insert(allGetMs.end(), v.begin(), v.end());

    // 2. Concurrent POST /api/sales-orders/:id/confirm (200 draft orders across 8 threads,
    //    half targeting contended PW_HOT with only 25 units in stock!)
    constexpr int kTotalOrders = 200;
    for (int i = 0; i < kTotalOrders; ++i) {
        const std::string pid = (i % 2 == 0) ? "PW_HOT" : ("PW" + std::to_string(i % 100));
        adminCli.Post("/api/sales-orders", auth,
                      json({{"orderId", "SO-WB-" + std::to_string(i)},
                            {"customerId", "C-WB"},
                            {"items", {{{"productId", pid}, {"quantity", 1}}}},
                            {"confirmImmediately", false}}).dump(),
                      "application/json");
    }

    std::vector<std::thread> confWorkers;
    std::vector<std::vector<double>> confLatencies(kThreads);
    std::atomic<int> confOk{0};
    std::atomic<int> confConflict{0};
    std::atomic<int> confOtherErr{0};

    const auto confStart = Clock::now();
    for (int t = 0; t < kThreads; ++t) {
        confWorkers.emplace_back([&, t]() {
            httplib::Client cli("127.0.0.1", port);
            for (int i = t; i < kTotalOrders; i += kThreads) {
                const std::string path = "/api/sales-orders/SO-WB-" + std::to_string(i) + "/confirm";
                const auto t0 = Clock::now();
                auto res = cli.Post(path.c_str(), auth, "{}", "application/json");
                const auto t1 = Clock::now();
                if (!res) {
                    ++confOtherErr;
                } else if (res->status == 200) {
                    ++confOk;
                } else if (res->status == 409) {
                    ++confConflict;
                } else {
                    ++confOtherErr;
                }
                confLatencies[t].push_back(
                    std::chrono::duration<double, std::milli>(t1 - t0).count());
            }
        });
    }
    for (auto& w : confWorkers) w.join();
    const auto confEnd = Clock::now();
    const double confTotalMs =
        std::chrono::duration<double, std::milli>(confEnd - confStart).count();
    const double confRps = kTotalOrders / (confTotalMs / 1000.0);
    std::vector<double> allConfMs;
    for (const auto& v : confLatencies) allConfMs.insert(allConfMs.end(), v.begin(), v.end());

    // Verify zero negative-stock states across all products
    auto invRes = adminCli.Get("/api/inventory", auth);
    int negativeStockCount = 0;
    int hotRemaining = -1;
    if (invRes && invRes->status == 200) {
        const json ij = json::parse(invRes->body);
        for (const auto& p : ij.at("products")) {
            if (p.at("quantity").get<int>() < 0) ++negativeStockCount;
            if (p.at("id") == "PW_HOT") hotRemaining = p.at("quantity").get<int>();
        }
    }

    server.stop();
    serverThread.join();
    std::error_code ec;
    std::filesystem::remove_all(dir, ec);

    std::cout << std::fixed << std::setprecision(3);
    std::cout << "=== SIOMS WEB API CONCURRENT BENCHMARK ===\n";
    std::cout << "GET /api/products (" << (kThreads * kGetsPerThread) << " reqs, " << kThreads << " threads):\n";
    std::cout << "  Throughput (req/s)     : " << getRps << "\n";
    std::cout << "  p50 latency (ms)       : " << percentile(allGetMs, 0.50) << "\n";
    std::cout << "  p95 latency (ms)       : " << percentile(allGetMs, 0.95) << "\n";
    std::cout << "  Errors                 : " << getErrors.load() << "\n";
    std::cout << "POST /api/sales-orders/:id/confirm (" << kTotalOrders << " reqs, " << kThreads << " threads):\n";
    std::cout << "  Throughput (req/s)     : " << confRps << "\n";
    std::cout << "  p50 latency (ms)       : " << percentile(allConfMs, 0.50) << "\n";
    std::cout << "  p95 latency (ms)       : " << percentile(allConfMs, 0.95) << "\n";
    std::cout << "  Confirmed / 409 / Err  : " << confOk.load() << " / " << confConflict.load()
              << " / " << confOtherErr.load() << "\n";
    std::cout << "  Hot item remaining qty : " << hotRemaining << "\n";
    std::cout << "  Negative stock states  : " << negativeStockCount << "\n";

    return (getErrors.load() == 0 && confOtherErr.load() == 0 && negativeStockCount == 0 &&
            hotRemaining == 0)
               ? 0
               : 1;
}
