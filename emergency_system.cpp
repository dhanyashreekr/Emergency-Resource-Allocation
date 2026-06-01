#include "emergency_system.h"
#include <algorithm>
#include <sstream>
#include <cmath>
#include <ctime>
#include <iomanip>
//Algorithm and data structure implementations for the emergency dispatch system
//For every available vehicle that can handle the emergency type:
    //distance = √((x2 - x1)² + (y2 - y1)²)   ← Euclidean distance formula
    //track the vehicle with the smallest distance
//Dispatch that vehicle
// ─── Location ────────────────────────────────────────────────────────────────

double Location::distanceTo(const Location& other) const {
    double dx = x - other.x;
    double dy = y - other.y;
    return std::sqrt(dx * dx + dy * dy);
}

std::string Location::toString() const {
    std::ostringstream oss;
    oss << "(" << std::fixed << std::setprecision(1) << x << ", " << y << ")";
    return oss.str();
}

// ─── Vehicle ──────────────────────────────────────────────────────────────────

Vehicle::Vehicle(int id, const std::string& name, VehicleType type,
                 const Location& loc, int speed)
    : id(id), name(name), type(type), location(loc),
      status(VehicleStatus::AVAILABLE), speed(speed) {}

std::string Vehicle::vehicleTypeToString(VehicleType t) {
    switch (t) {
        case VehicleType::AMBULANCE:  return "Ambulance";
        case VehicleType::FIRE_TRUCK: return "Fire Truck";
        case VehicleType::POLICE_CAR: return "Police Car";
        default: return "Unknown";
    }
}

std::string Vehicle::statusToString(VehicleStatus s) {
    switch (s) {
        case VehicleStatus::AVAILABLE:   return "Available";
        case VehicleStatus::DISPATCHED:  return "Dispatched";
        case VehicleStatus::ON_SCENE:    return "On Scene";
        case VehicleStatus::RETURNING:   return "Returning";
        default: return "Unknown";
    }
}

nlohmann::json Vehicle::toJson() const {
    return {
        {"id",        id},
        {"name",      name},
        {"type",      vehicleTypeToString(type)},
        {"status",    statusToString(status)},
        {"speed",     speed},
        {"location",  {{"x", location.x}, {"y", location.y}}},
        {"assignedTo", assignedToRequestId}
    };
}

// ─── Ambulance ────────────────────────────────────────────────────────────────
//Inheritance from Vehicle, specialized for medical emergencies
Ambulance::Ambulance(int id, const std::string& name, const Location& loc)
    : Vehicle(id, name, VehicleType::AMBULANCE, loc, 80) {}

bool Ambulance::canHandle(EmergencyType et) const {
    return et == EmergencyType::MEDICAL || et == EmergencyType::ACCIDENT;
}

std::string Ambulance::getSpecialization() const { return "Medical Emergency"; }

// ─── FireTruck ────────────────────────────────────────────────────────────────

FireTruck::FireTruck(int id, const std::string& name, const Location& loc)
    : Vehicle(id, name, VehicleType::FIRE_TRUCK, loc, 60) {}

bool FireTruck::canHandle(EmergencyType et) const {
    return et == EmergencyType::FIRE || et == EmergencyType::ACCIDENT;
}

std::string FireTruck::getSpecialization() const { return "Fire & Rescue"; }

// ─── PoliceCar ────────────────────────────────────────────────────────────────

PoliceCar::PoliceCar(int id, const std::string& name, const Location& loc)
    : Vehicle(id, name, VehicleType::POLICE_CAR, loc, 100) {}

bool PoliceCar::canHandle(EmergencyType et) const { // Police cars can handle crime and accidents
    return et == EmergencyType::CRIME || et == EmergencyType::ACCIDENT;
}

std::string PoliceCar::getSpecialization() const { return "Law Enforcement"; }

// ─── EmergencyRequest ─────────────────────────────────────────────────────────

EmergencyRequest::EmergencyRequest(int id, EmergencyType type,
                                   const Location& loc,
                                   const std::string& description,
                                   int severity)
    : id(id), type(type), location(loc), description(description),
      severity(severity), status(RequestStatus::PENDING),
      assignedVehicleId(-1)
{
    std::time_t t = std::time(nullptr);
    std::ostringstream oss;
    oss << std::put_time(std::localtime(&t), "%H:%M:%S");
    timestamp = oss.str();
}

std::string EmergencyRequest::emergencyTypeToString(EmergencyType et) {
    switch (et) {
        case EmergencyType::MEDICAL:  return "Medical";
        case EmergencyType::FIRE:     return "Fire";
        case EmergencyType::CRIME:    return "Crime";
        case EmergencyType::ACCIDENT: return "Accident";
        default: return "Unknown";
    }
}

std::string EmergencyRequest::statusToString(RequestStatus rs) {
    switch (rs) {
        case RequestStatus::PENDING:    return "Pending";
        case RequestStatus::DISPATCHED: return "Dispatched";
        case RequestStatus::RESOLVED:   return "Resolved";
        default: return "Unknown";
    }
}

nlohmann::json EmergencyRequest::toJson() const {
    return {
        {"id",               id},
        {"type",             emergencyTypeToString(type)},
        {"description",      description},
        {"severity",         severity},
        {"status",           statusToString(status)},
        {"timestamp",        timestamp},
        {"assignedVehicleId", assignedVehicleId},
        {"location",         {{"x", location.x}, {"y", location.y}}}
    };
}

// ─── DispatchCenter ───────────────────────────────────────────────────────────

DispatchCenter::DispatchCenter() : nextVehicleId(1), nextRequestId(1) {
    seedDefaultVehicles();
}

void DispatchCenter::seedDefaultVehicles() {
    addVehicle(std::make_shared<Ambulance>(nextVehicleId++, "Ambulance-1", Location{2.0, 3.0}));
    addVehicle(std::make_shared<Ambulance>(nextVehicleId++, "Ambulance-2", Location{8.0, 1.0}));
    addVehicle(std::make_shared<FireTruck>(nextVehicleId++, "FireTruck-1", Location{5.0, 7.0}));
    addVehicle(std::make_shared<FireTruck>(nextVehicleId++, "FireTruck-2", Location{1.0, 9.0}));
    addVehicle(std::make_shared<PoliceCar>(nextVehicleId++, "Police-1",   Location{6.0, 2.0}));
    addVehicle(std::make_shared<PoliceCar>(nextVehicleId++, "Police-2",   Location{3.0, 6.0}));
    addVehicle(std::make_shared<PoliceCar>(nextVehicleId++, "Police-3",   Location{9.0, 8.0}));
}

void DispatchCenter::addVehicle(std::shared_ptr<Vehicle> v) {
    vehicles.push_back(v);
}

int DispatchCenter::submitRequest(EmergencyType type, const Location& loc,
                                  const std::string& desc, int severity) {
    auto req = std::make_shared<EmergencyRequest>(nextRequestId++, type, loc, desc, severity);
    requests.push_back(req);
    requestQueue.push(req);
    return req->id;
}

nlohmann::json DispatchCenter::dispatchNext() {
    while (!requestQueue.empty()) {
        auto req = requestQueue.front();
        requestQueue.pop();

        if (req->status != RequestStatus::PENDING) continue;

        // Find nearest available vehicle that can handle this type
        std::shared_ptr<Vehicle> best = nullptr;
        double bestDist = std::numeric_limits<double>::max();

        for (auto& v : vehicles) {
            if (v->status == VehicleStatus::AVAILABLE && v->canHandle(req->type)) {
                double d = v->location.distanceTo(req->location);
                if (d < bestDist) {
                    bestDist = d;
                    best = v;
                }
            }
        }

        if (best) {
            best->status = VehicleStatus::DISPATCHED;
            best->assignedToRequestId = req->id;
            req->status = RequestStatus::DISPATCHED;
            req->assignedVehicleId = best->id;

            double eta = (best->speed > 0) ? (bestDist / best->speed * 60.0) : 0;

            dispatchLog.push_back({
                {"requestId",   req->id},
                {"vehicleId",   best->id},
                {"vehicleName", best->name},
                {"distance",    bestDist},
                {"eta",         eta},
                {"type",        EmergencyRequest::emergencyTypeToString(req->type)},
                {"location",    {{"x", req->location.x}, {"y", req->location.y}}}
            });

            return {
                {"success", true},
                {"message", best->name + " dispatched to " + req->description},
                {"vehicle", best->toJson()},
                {"request", req->toJson()},
                {"distance", bestDist},
                {"eta",      eta}
            };
        } else {
            // No vehicle available — re-queue
            requestQueue.push(req);
            return {
                {"success", false},
                {"message", "No available vehicle for this emergency type. Request queued."},
                {"requestId", req->id}
            };
        }
    }
    return {{"success", false}, {"message", "No pending requests."}};
}

nlohmann::json DispatchCenter::resolveRequest(int requestId) {
    for (auto& req : requests) {
        if (req->id == requestId && req->status == RequestStatus::DISPATCHED) {
            req->status = RequestStatus::RESOLVED;
            for (auto& v : vehicles) {
                if (v->id == req->assignedVehicleId) {
                    v->status = VehicleStatus::AVAILABLE;
                    v->assignedToRequestId = -1;
                }
            }
            return {{"success", true}, {"message", "Request resolved."}, {"requestId", requestId}};
        }
    }
    return {{"success", false}, {"message", "Request not found or not dispatched."}};
}

nlohmann::json DispatchCenter::getAllVehicles() const {
    nlohmann::json arr = nlohmann::json::array();
    for (auto& v : vehicles) arr.push_back(v->toJson());
    return arr;
}

nlohmann::json DispatchCenter::getAllRequests() const {
    nlohmann::json arr = nlohmann::json::array();
    for (auto& r : requests) arr.push_back(r->toJson());
    return arr;
}

nlohmann::json DispatchCenter::getStats() const {
    int total = requests.size();
    int pending = 0, dispatched = 0, resolved = 0;
    for (auto& r : requests) {
        if (r->status == RequestStatus::PENDING)    pending++;
        if (r->status == RequestStatus::DISPATCHED) dispatched++;
        if (r->status == RequestStatus::RESOLVED)   resolved++;
    }
    int avail = 0;
    for (auto& v : vehicles) if (v->status == VehicleStatus::AVAILABLE) avail++;

    return {
        {"totalRequests",      total},
        {"pendingRequests",    pending},
        {"dispatchedRequests", dispatched},
        {"resolvedRequests",   resolved},
        {"totalVehicles",      (int)vehicles.size()},
        {"availableVehicles",  avail},
        {"queueSize",          (int)requestQueue.size()}
    };
}

nlohmann::json DispatchCenter::getDispatchLog() const {
    return dispatchLog;
}
