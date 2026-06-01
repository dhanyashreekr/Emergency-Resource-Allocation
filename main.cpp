//  main.cpp  –  REST API server for Emergency Resource Allocation System
//  Compile:
//    g++ -std=c++17 -O2 -o server main.cpp emergency_system.cpp -lpthread
//
//  Requires (header-only, drop in same folder):
//    httplib.h   → https://github.com/yhirose/cpp-httplib/releases  (single header)
//    nlohmann/json.hpp → https://github.com/nlohmann/json/releases  (single header)

#include "httplib.h"
#include "emergency_system.h"
#include <iostream>
#include <mutex>

static DispatchCenter g_center;
static std::mutex     g_mutex;

// ─── helpers ─────────────────────────────────────────────────────────────────

inline void cors(httplib::Response& res) {
    res.set_header("Access-Control-Allow-Origin",  "*");
    res.set_header("Access-Control-Allow-Methods", "GET, POST, OPTIONS");
    res.set_header("Access-Control-Allow-Headers", "Content-Type");
}

inline void json_ok(httplib::Response& res, const nlohmann::json& j) {
    cors(res);
    res.set_content(j.dump(), "application/json");
}

inline void json_err(httplib::Response& res, int code, const std::string& msg) {
    cors(res);
    res.status = code;
    res.set_content(nlohmann::json{{"error", msg}}.dump(), "application/json");
}

EmergencyType parseEmergencyType(const std::string& s) {
    if (s == "MEDICAL")  return EmergencyType::MEDICAL;
    if (s == "FIRE")     return EmergencyType::FIRE;
    if (s == "CRIME")    return EmergencyType::CRIME;
    if (s == "ACCIDENT") return EmergencyType::ACCIDENT;
    throw std::invalid_argument("Unknown emergency type: " + s);
}

// ─── main ────────────────────────────────────────────────────────────────────

int main() {
    httplib::Server svr;

    // ── CORS pre-flight ──────────────────────────────────────────────────────
    svr.Options(".*", [](const httplib::Request&, httplib::Response& res) {
        cors(res);
    });

    // ── GET /api/vehicles ────────────────────────────────────────────────────
    svr.Get("/api/vehicles", [](const httplib::Request&, httplib::Response& res) {
        std::lock_guard<std::mutex> lk(g_mutex);
        json_ok(res, g_center.getAllVehicles());
    });

    // ── GET /api/requests ────────────────────────────────────────────────────
    svr.Get("/api/requests", [](const httplib::Request&, httplib::Response& res) {
        std::lock_guard<std::mutex> lk(g_mutex);
        json_ok(res, g_center.getAllRequests());
    });

    // ── GET /api/stats ───────────────────────────────────────────────────────
    svr.Get("/api/stats", [](const httplib::Request&, httplib::Response& res) {
        std::lock_guard<std::mutex> lk(g_mutex);
        json_ok(res, g_center.getStats());
    });

    // ── GET /api/log ─────────────────────────────────────────────────────────
    svr.Get("/api/log", [](const httplib::Request&, httplib::Response& res) {
        std::lock_guard<std::mutex> lk(g_mutex);
        json_ok(res, g_center.getDispatchLog());
    });

    // ── POST /api/request ────────────────────────────────────────────────────
    // Body: { "type":"MEDICAL","x":3.5,"y":4.2,"description":"...","severity":3 }
    svr.Post("/api/request", [](const httplib::Request& req, httplib::Response& res) {
        try {
            auto body = nlohmann::json::parse(req.body);
            EmergencyType et = parseEmergencyType(body.at("type").get<std::string>());
            Location loc{ body.at("x").get<double>(), body.at("y").get<double>() };
            std::string desc = body.value("description", "No description");
            int sev  = body.value("severity", 3);

            std::lock_guard<std::mutex> lk(g_mutex);
            int id = g_center.submitRequest(et, loc, desc, sev);
            json_ok(res, {{"success", true}, {"requestId", id},
                          {"message", "Emergency request submitted."}});
        } catch (const std::exception& e) {
            json_err(res, 400, e.what());
        }
    });

    // ── POST /api/dispatch ───────────────────────────────────────────────────
    svr.Post("/api/dispatch", [](const httplib::Request&, httplib::Response& res) {
        std::lock_guard<std::mutex> lk(g_mutex);
        json_ok(res, g_center.dispatchNext());
    });

    // ── POST /api/resolve ────────────────────────────────────────────────────
    // Body: { "requestId": 2 }
    svr.Post("/api/resolve", [](const httplib::Request& req, httplib::Response& res) {
        try {
            auto body = nlohmann::json::parse(req.body);
            int rid = body.at("requestId").get<int>();
            std::lock_guard<std::mutex> lk(g_mutex);
            json_ok(res, g_center.resolveRequest(rid));
        } catch (const std::exception& e) {
            json_err(res, 400, e.what());
        }
    });

    std::cout << "Emergency Dispatch Server listening on http://0.0.0.0:8080\n";
    svr.listen("0.0.0.0", 8080);
}
