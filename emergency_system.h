#pragma once
#include <string>
#include <vector>
#include <queue>
#include <memory>
#include <limits>
#include "nlohmann/json.hpp"

// ─── Enums ────────────────────────────────────────────────────────────────────

enum class VehicleType   { AMBULANCE, FIRE_TRUCK, POLICE_CAR };
enum class VehicleStatus { AVAILABLE, DISPATCHED, ON_SCENE, RETURNING };
enum class EmergencyType { MEDICAL, FIRE, CRIME, ACCIDENT };
enum class RequestStatus { PENDING, DISPATCHED, RESOLVED };

// ─── Location ─────────────────────────────────────────────────────────────────

struct Location {
    double x = 0.0, y = 0.0;
    double distanceTo(const Location& other) const;
    std::string toString() const;
};

// ─── Forward Declaration ──────────────────────────────────────────────────────

struct EmergencyRequest;

// ─── Vehicle (Base) ───────────────────────────────────────────────────────────

class Vehicle {
public:
    int id;
    std::string name;
    VehicleType type;
    Location location;
    VehicleStatus status;
    int speed;             // km/h
    int assignedToRequestId = -1;

    Vehicle(int id, const std::string& name, VehicleType type,
            const Location& loc, int speed);
    virtual ~Vehicle() = default;

    virtual bool canHandle(EmergencyType et) const = 0;
    virtual std::string getSpecialization() const = 0;

    nlohmann::json toJson() const;

    static std::string vehicleTypeToString(VehicleType t);
    static std::string statusToString(VehicleStatus s);
};

// ─── Derived Vehicle Classes ──────────────────────────────────────────────────

class Ambulance : public Vehicle {
public:
    Ambulance(int id, const std::string& name, const Location& loc);
    bool canHandle(EmergencyType et) const override;
    std::string getSpecialization() const override;
};

class FireTruck : public Vehicle {
public:
    FireTruck(int id, const std::string& name, const Location& loc);
    bool canHandle(EmergencyType et) const override;
    std::string getSpecialization() const override;
};

class PoliceCar : public Vehicle {
public:
    PoliceCar(int id, const std::string& name, const Location& loc);
    bool canHandle(EmergencyType et) const override;
    std::string getSpecialization() const override;
};

// ─── EmergencyRequest ─────────────────────────────────────────────────────────

struct EmergencyRequest {
    int id;
    EmergencyType type;
    Location location;
    std::string description;
    int severity;       // 1 (low) – 5 (critical)
    RequestStatus status;
    int assignedVehicleId;
    std::string timestamp;

    EmergencyRequest(int id, EmergencyType type, const Location& loc,
                     const std::string& description, int severity);

    nlohmann::json toJson() const;

    static std::string emergencyTypeToString(EmergencyType et);
    static std::string statusToString(RequestStatus rs);
};

// ─── DispatchCenter ───────────────────────────────────────────────────────────

class DispatchCenter {
public:
    DispatchCenter();

    void addVehicle(std::shared_ptr<Vehicle> v);

    // Returns request ID
    int submitRequest(EmergencyType type, const Location& loc,
                      const std::string& desc, int severity);

    // Dispatches next pending request; returns result JSON
    nlohmann::json dispatchNext();

    // Mark request as resolved, free vehicle
    nlohmann::json resolveRequest(int requestId);

    nlohmann::json getAllVehicles() const;
    nlohmann::json getAllRequests() const;
    nlohmann::json getStats() const;
    nlohmann::json getDispatchLog() const;

private:
    std::vector<std::shared_ptr<Vehicle>>         vehicles;
    std::vector<std::shared_ptr<EmergencyRequest>> requests;
    std::queue<std::shared_ptr<EmergencyRequest>>  requestQueue;
    nlohmann::json dispatchLog = nlohmann::json::array();

    int nextVehicleId;
    int nextRequestId;

    void seedDefaultVehicles();
};
