#include <iostream>
#include <vector>
#include <queue>
#include <unordered_map>
#include <unordered_set>
#include <limits>
#include <string>
#include <cmath>
#include <algorithm>
#include <fstream>
#include <chrono>
#include <iomanip>

// Forward declarations
class Graph;
class RouteOptimizer;
struct Location;
struct Route;
struct Edge;

// Enums for different types of vehicles and priorities
enum class VehicleType {
    AMBULANCE,
    OXYGEN_CARRIER,
    MEDICAL_SUPPLY,
    EMERGENCY_RESPONSE
};

enum class Priority {
    LOW = 1,
    MEDIUM = 2,
    HIGH = 3,
    CRITICAL = 4
};

// Structure to represent a geographic location
struct Location {
    double latitude;
    double longitude;
    std::string name;
    std::string address;
    
    Location() : latitude(0.0), longitude(0.0), name(""), address("") {}
    Location(double lat, double lng, const std::string& n = "", const std::string& addr = "")
        : latitude(lat), longitude(lng), name(n), address(addr) {}
    
    // Calculate distance between two locations using Haversine formula
    double distanceTo(const Location& other) const {
        const double R = 6371.0; // Earth's radius in kilometers
        double lat1 = latitude * M_PI / 180.0;
        double lon1 = longitude * M_PI / 180.0;
        double lat2 = other.latitude * M_PI / 180.0;
        double lon2 = other.longitude * M_PI / 180.0;
        
        double dlat = lat2 - lat1;
        double dlon = lon2 - lon1;
        
        double a = sin(dlat/2) * sin(dlat/2) + cos(lat1) * cos(lat2) * sin(dlon/2) * sin(dlon/2);
        double c = 2 * atan2(sqrt(a), sqrt(1-a));
        
        return R * c; // Distance in kilometers
    }
    
    bool operator==(const Location& other) const {
        return (std::abs(latitude - other.latitude) < 1e-6 && 
                std::abs(longitude - other.longitude) < 1e-6);
    }
};

// Hash function for Location to use in unordered_map
struct LocationHash {
    std::size_t operator()(const Location& loc) const {
        return std::hash<double>()(loc.latitude) ^ (std::hash<double>()(loc.longitude) << 1);
    }
};

// Structure to represent an edge in the graph
struct Edge {
    int destination;
    double weight;
    double distance;
    double travelTime;
    std::string roadType;
    double trafficFactor;
    
    Edge(int dest, double w, double dist = 0.0, double time = 0.0, 
         const std::string& type = "road", double traffic = 1.0)
        : destination(dest), weight(w), distance(dist), travelTime(time), 
          roadType(type), trafficFactor(traffic) {}
};

// Node structure for Dijkstra's algorithm
struct DijkstraNode {
    int vertex;
    double distance;
    
    DijkstraNode(int v, double d) : vertex(v), distance(d) {}
    
    // Greater comparison for min-heap
    bool operator>(const DijkstraNode& other) const {
        return distance > other.distance;
    }
};

// Structure to represent a complete route
struct Route {
    std::vector<int> path;
    std::vector<Location> locations;
    double totalDistance;
    double totalTime;
    double totalCost;
    VehicleType vehicleType;
    Priority priority;
    std::string routeId;
    
    Route() : totalDistance(0.0), totalTime(0.0), totalCost(0.0), 
              vehicleType(VehicleType::AMBULANCE), priority(Priority::MEDIUM) {}
    
    void calculateMetrics() {
        // Calculate total metrics based on path
        totalDistance = 0.0;
        totalTime = 0.0;
        // Implementation would calculate actual metrics based on edges
    }
    
    void printRoute() const {
        std::cout << "\n=== Route Information ===" << std::endl;
        std::cout << "Route ID: " << routeId << std::endl;
        std::cout << "Vehicle Type: " << static_cast<int>(vehicleType) << std::endl;
        std::cout << "Priority: " << static_cast<int>(priority) << std::endl;
        std::cout << "Total Distance: " << std::fixed << std::setprecision(2) 
                  << totalDistance << " km" << std::endl;
        std::cout << "Estimated Time: " << std::fixed << std::setprecision(1) 
                  << totalTime << " minutes" << std::endl;
        std::cout << "Path: ";
        for (size_t i = 0; i < path.size(); ++i) {
            std::cout << path[i];
            if (i < path.size() - 1) std::cout << " -> ";
        }
        std::cout << std::endl;
    }
};

// Graph class to represent the road network
class Graph {
private:
    int numVertices;
    std::vector<std::vector<Edge>> adjacencyList;
    std::unordered_map<int, Location> nodeLocations;
    std::unordered_map<Location, int, LocationHash> locationToNode;
    
public:
    Graph(int vertices = 1000) : numVertices(vertices) {
        adjacencyList.resize(numVertices);
    }
    
    void addEdge(int source, int destination, double weight, double distance = 0.0, 
                 double travelTime = 0.0, const std::string& roadType = "road", 
                 double trafficFactor = 1.0) {
        // Add edge with traffic consideration
        double adjustedWeight = weight * trafficFactor;
        adjacencyList[source].emplace_back(destination, adjustedWeight, distance, 
                                         travelTime, roadType, trafficFactor);
    }
    
    void addBidirectionalEdge(int source, int destination, double weight, 
                             double distance = 0.0, double travelTime = 0.0,
                             const std::string& roadType = "road", double trafficFactor = 1.0) {
        addEdge(source, destination, weight, distance, travelTime, roadType, trafficFactor);
        addEdge(destination, source, weight, distance, travelTime, roadType, trafficFactor);
    }
    
    void addLocation(int nodeId, const Location& location) {
        nodeLocations[nodeId] = location;
        locationToNode[location] = nodeId;
    }
    
    int getNodeId(const Location& location) const {
        auto it = locationToNode.find(location);
        return (it != locationToNode.end()) ? it->second : -1;
    }
    
    Location getLocation(int nodeId) const {
        auto it = nodeLocations.find(nodeId);
        return (it != nodeLocations.end()) ? it->second : Location();
    }
    
    const std::vector<Edge>& getAdjacentEdges(int vertex) const {
        return adjacencyList[vertex];
    }
    
    int getNumVertices() const { return numVertices; }
    
    // Update traffic conditions
    void updateTrafficFactor(int source, int destination, double newTrafficFactor) {
        for (auto& edge : adjacencyList[source]) {
            if (edge.destination == destination) {
                edge.trafficFactor = newTrafficFactor;
                // Recalculate weight based on original weight and new traffic factor
                edge.weight = (edge.weight / edge.trafficFactor) * newTrafficFactor;
                break;
            }
        }
    }
    
    void printGraphStats() const {
        int totalEdges = 0;
        for (const auto& edges : adjacencyList) {
            totalEdges += edges.size();
        }
        
        std::cout << "\n=== Graph Statistics ===" << std::endl;
        std::cout << "Vertices: " << numVertices << std::endl;
        std::cout << "Edges: " << totalEdges << std::endl;
        std::cout << "Locations: " << nodeLocations.size() << std::endl;
    }
};

// Route Optimizer class implementing Dijkstra's algorithm
class RouteOptimizer {
private:
    const Graph* graph;
    
    // Priority factors for different vehicle types
    std::unordered_map<VehicleType, double> vehiclePriorityFactors = {
        {VehicleType::AMBULANCE, 0.5},        // Highest priority - shortest routes
        {VehicleType::EMERGENCY_RESPONSE, 0.6},
        {VehicleType::OXYGEN_CARRIER, 0.8},
        {VehicleType::MEDICAL_SUPPLY, 1.0}    // Normal routing
    };
    
public:
    RouteOptimizer(const Graph* g) : graph(g) {}
    
    Route findShortestPath(int source, int destination, VehicleType vehicleType = VehicleType::AMBULANCE,
                          Priority priority = Priority::MEDIUM) {
        auto start = std::chrono::high_resolution_clock::now();
        
        std::vector<double> distances(graph->getNumVertices(), std::numeric_limits<double>::infinity());
        std::vector<int> predecessors(graph->getNumVertices(), -1);
        std::vector<bool> visited(graph->getNumVertices(), false);
        
        // Priority queue for Dijkstra's algorithm (min-heap)
        std::priority_queue<DijkstraNode, std::vector<DijkstraNode>, std::greater<DijkstraNode>> pq;
        
        // Initialize source
        distances[source] = 0.0;
        pq.emplace(source, 0.0);
        
        // Get priority factor for vehicle type
        double priorityFactor = vehiclePriorityFactors[vehicleType];
        
        while (!pq.empty()) {
            DijkstraNode current = pq.top();
            pq.pop();
            
            int u = current.vertex;
            
            if (visited[u]) continue;
            visited[u] = true;
            
            // Early termination if destination reached
            if (u == destination) break;
            
            // Process adjacent vertices
            for (const Edge& edge : graph->getAdjacentEdges(u)) {
                int v = edge.destination;
                double weight = edge.weight * priorityFactor; // Apply vehicle priority
                
                if (!visited[v] && distances[u] + weight < distances[v]) {
                    distances[v] = distances[u] + weight;
                    predecessors[v] = u;
                    pq.emplace(v, distances[v]);
                }
            }
        }
        
        auto end = std::chrono::high_resolution_clock::now();
        auto duration = std::chrono::duration_cast<std::chrono::microseconds>(end - start);
        
        // Reconstruct path
        Route result;
        result.vehicleType = vehicleType;
        result.priority = priority;
        result.routeId = "ROUTE_" + std::to_string(std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::system_clock::now().time_since_epoch()).count());
        
        if (distances[destination] == std::numeric_limits<double>::infinity()) {
            std::cout << "No path found from " << source << " to " << destination << std::endl;
            return result;
        }
        
        // Build path from destination to source
        std::vector<int> path;
        int current = destination;
        while (current != -1) {
            path.push_back(current);
            current = predecessors[current];
        }
        
        std::reverse(path.begin(), path.end());
        result.path = path;
        result.totalDistance = distances[destination];
        
        // Calculate additional metrics
        result.totalTime = result.totalDistance * 2.0; // Approximate 30 km/h average speed
        result.totalCost = result.totalDistance * 0.5;  // Approximate cost per km
        
        // Add location information
        for (int nodeId : path) {
            result.locations.push_back(graph->getLocation(nodeId));
        }
        
        std::cout << "Route calculation completed in " << duration.count() << " microseconds" << std::endl;
        
        return result;
    }
    
    Route findShortestPath(const Location& source, const Location& destination,
                          VehicleType vehicleType = VehicleType::AMBULANCE,
                          Priority priority = Priority::MEDIUM) {
        int sourceNode = graph->getNodeId(source);
        int destNode = graph->getNodeId(destination);
        
        if (sourceNode == -1 || destNode == -1) {
            std::cout << "Location not found in graph" << std::endl;
            return Route();
        }
        
        return findShortestPath(sourceNode, destNode, vehicleType, priority);
    }
    
    // Find alternative routes
    std::vector<Route> findAlternativeRoutes(int source, int destination, 
                                           VehicleType vehicleType = VehicleType::AMBULANCE,
                                           int numAlternatives = 3) {
        std::vector<Route> alternatives;
        
        // Find primary route
        Route primary = findShortestPath(source, destination, vehicleType);
        if (!primary.path.empty()) {
            alternatives.push_back(primary);
        }
        
        // For alternative routes, we could implement:
        // 1. K-shortest paths algorithm
        // 2. Route with different optimization criteria (fastest vs shortest)
        // 3. Routes avoiding certain nodes/edges
        
        // Simplified: Return the primary route for now
        // In a full implementation, you'd implement k-shortest paths
        
        return alternatives;
    }
};

// Medical Facility class to represent hospitals, clinics, oxygen suppliers
class MedicalFacility {
public:
    std::string id;
    std::string name;
    Location location;
    std::string facilityType; // "hospital", "clinic", "oxygen_supplier", "pharmacy"
    int capacity;
    std::vector<std::string> services;
    bool isActive;
    
    MedicalFacility(const std::string& id, const std::string& name, const Location& loc,
                   const std::string& type, int cap = 100)
        : id(id), name(name), location(loc), facilityType(type), capacity(cap), isActive(true) {}
    
    void addService(const std::string& service) {
        services.push_back(service);
    }
    
    bool hasService(const std::string& service) const {
        return std::find(services.begin(), services.end(), service) != services.end();
    }
    
    void printInfo() const {
        std::cout << "\n=== Medical Facility ===" << std::endl;
        std::cout << "ID: " << id << std::endl;
        std::cout << "Name: " << name << std::endl;
        std::cout << "Type: " << facilityType << std::endl;
        std::cout << "Location: (" << location.latitude << ", " << location.longitude << ")" << std::endl;
        std::cout << "Capacity: " << capacity << std::endl;
        std::cout << "Status: " << (isActive ? "Active" : "Inactive") << std::endl;
        std::cout << "Services: ";
        for (const auto& service : services) {
            std::cout << service << " ";
        }
        std::cout << std::endl;
    }
};

// Emergency Request class
class EmergencyRequest {
public:
    std::string requestId;
    Location sourceLocation;
    Location destinationLocation;
    VehicleType requiredVehicle;
    Priority priority;
    std::string description;
    std::chrono::system_clock::time_point requestTime;
    bool isCompleted;
    
    EmergencyRequest(const Location& source, const Location& dest, VehicleType vehicle, 
                    Priority prio, const std::string& desc = "")
        : sourceLocation(source), destinationLocation(dest), requiredVehicle(vehicle),
          priority(prio), description(desc), isCompleted(false) {
        requestTime = std::chrono::system_clock::now();
        requestId = "REQ_" + std::to_string(std::chrono::duration_cast<std::chrono::milliseconds>(
            requestTime.time_since_epoch()).count());
    }
    
    void printRequest() const {
        std::cout << "\n=== Emergency Request ===" << std::endl;
        std::cout << "Request ID: " << requestId << std::endl;
        std::cout << "Vehicle Type: " << static_cast<int>(requiredVehicle) << std::endl;
        std::cout << "Priority: " << static_cast<int>(priority) << std::endl;
        std::cout << "Description: " << description << std::endl;
        std::cout << "Status: " << (isCompleted ? "Completed" : "Pending") << std::endl;
        std::cout << "Source: (" << sourceLocation.latitude << ", " << sourceLocation.longitude << ")" << std::endl;
        std::cout << "Destination: (" << destinationLocation.latitude << ", " << destinationLocation.longitude << ")" << std::endl;
    }
};

// Main Logistics System class
class LogisticsSystem {
private:
    Graph roadNetwork;
    RouteOptimizer optimizer;
    std::vector<MedicalFacility> facilities;
    std::vector<EmergencyRequest> requests;
    
public:
    LogisticsSystem() : roadNetwork(1000), optimizer(&roadNetwork) {
        initializeSystem();
    }
    
    void initializeMedicalFacilities() {
        // Add sample medical facilities
        MedicalFacility hospital1("H001", "NYC General Hospital", 
                                 Location(40.7128, -74.0060, "NYC Hospital"), "hospital", 500);
        hospital1.addService("emergency");
        hospital1.addService("icu");
        hospital1.addService("covid_treatment");
        facilities.push_back(hospital1);
        
        MedicalFacility hospital2("H002", "Central Medical Center", 
                                 Location(40.7614, -73.9776, "Central Hospital"), "hospital", 300);
        hospital2.addService("emergency");
        hospital2.addService("oxygen_therapy");
        facilities.push_back(hospital2);
        
        MedicalFacility oxygenSupplier("O001", "MedOx Supply Co", 
                                      Location(40.7505, -73.9934, "Oxygen Supplier"), "oxygen_supplier", 1000);
        oxygenSupplier.addService("oxygen_cylinders");
        oxygenSupplier.addService("concentrators");
        facilities.push_back(oxygenSupplier);
        
        MedicalFacility depot("D001", "Medical Supply Depot", 
                             Location(40.7282, -73.9942, "Medical Depot"), "supply_depot", 200);
        depot.addService("medical_equipment");
        depot.addService("pharmaceuticals");
        facilities.push_back(depot);
        
        std::cout << "Medical facilities initialized: " << facilities.size() << " facilities" << std::endl;
    }

public:
    // Process emergency request
    Route processEmergencyRequest(const EmergencyRequest& request) {
        std::cout << "\nProcessing emergency request: " << request.requestId << std::endl;
        
        Route optimalRoute = optimizer.findShortestPath(
            request.sourceLocation, 
            request.destinationLocation,
            request.requiredVehicle,
            request.priority
        );
        
        if (!optimalRoute.path.empty()) {
            std::cout << "Route found successfully!" << std::endl;
            optimalRoute.printRoute();
        } else {
            std::cout << "No route could be found for the request." << std::endl;
        }
        
        return optimalRoute;
    }
    
    // Find nearest medical facility of a specific type
    MedicalFacility* findNearestFacility(const Location& location, const std::string& facilityType) {
        MedicalFacility* nearest = nullptr;
        double minDistance = std::numeric_limits<double>::infinity();
        
        for (auto& facility : facilities) {
            if (facility.facilityType == facilityType && facility.isActive) {
                double distance = location.distanceTo(facility.location);
                if (distance < minDistance) {
                    minDistance = distance;
                    nearest = &facility;
                }
            }
        }
        
        if (nearest) {
            std::cout << "Nearest " << facilityType << " found: " << nearest->name 
                      << " (Distance: " << std::fixed << std::setprecision(2) 
                      << minDistance << " km)" << std::endl;
        }
        
        return nearest;
    }
    
    // Update traffic conditions
    void updateTrafficConditions() {
        std::cout << "\nUpdating traffic conditions..." << std::endl;
        
        // Simulate traffic updates (in real system, this would come from traffic APIs)
        roadNetwork.updateTrafficFactor(0, 1, 1.5); // Heavy traffic
        roadNetwork.updateTrafficFactor(1, 4, 0.7); // Light traffic
        roadNetwork.updateTrafficFactor(2, 3, 1.3); // Moderate traffic
        
        std::cout << "Traffic conditions updated successfully" << std::endl;
    }
    
    // Generate comprehensive logistics report
    void generateLogisticsReport() {
        std::cout << "\n" << std::string(50, '=') << std::endl;
        std::cout << "COVID-19 LOGISTICS SYSTEM REPORT" << std::endl;
        std::cout << std::string(50, '=') << std::endl;
        
        // System status
        std::cout << "\nSYSTEM STATUS:" << std::endl;
        roadNetwork.printGraphStats();
        
        // Facility status
        std::cout << "\nMEDICAL FACILITIES:" << std::endl;
        for (const auto& facility : facilities) {
            std::cout << "- " << facility.name << " (" << facility.facilityType 
                      << ") - " << (facility.isActive ? "Active" : "Inactive") << std::endl;
        }
        
        // Request status
        std::cout << "\nEMERGENCY REQUESTS:" << std::endl;
        std::cout << "Total requests processed: " << requests.size() << std::endl;
        
        int completed = 0, pending = 0;
        for (const auto& request : requests) {
            if (request.isCompleted) completed++;
            else pending++;
        }
        
        std::cout << "Completed: " << completed << ", Pending: " << pending << std::endl;
    }
    
    // Add new emergency request
    void addEmergencyRequest(const EmergencyRequest& request) {
        requests.push_back(request);
        std::cout << "Emergency request added: " << request.requestId << std::endl;
    }
    
    // Run simulation scenarios
    void runSimulationScenarios() {
        std::cout << "\n" << std::string(50, '=') << std::endl;
        std::cout << "RUNNING SIMULATION SCENARIOS" << std::endl;
        std::cout << std::string(50, '=') << std::endl;
        
        // Scenario 1: Ambulance emergency response
        std::cout << "\n--- Scenario 1: Ambulance Emergency Response ---" << std::endl;
        EmergencyRequest ambulanceRequest(
            Location(40.7589, -73.9851, "Emergency Location"),
            Location(40.7128, -74.0060, "NYC Hospital"),
            VehicleType::AMBULANCE,
            Priority::CRITICAL,
            "Patient needs immediate medical attention"
        );
        
        addEmergencyRequest(ambulanceRequest);
        ambulanceRequest.printRequest();
        Route ambulanceRoute = processEmergencyRequest(ambulanceRequest);
        
        // Scenario 2: Oxygen delivery
        std::cout << "\n--- Scenario 2: Oxygen Delivery ---" << std::endl;
        EmergencyRequest oxygenRequest(
            Location(40.7505, -73.9934, "Oxygen Supplier"),
            Location(40.7614, -73.9776, "Central Hospital"),
            VehicleType::OXYGEN_CARRIER,
            Priority::HIGH,
            "Hospital running low on oxygen supply"
        );
        
        addEmergencyRequest(oxygenRequest);
        oxygenRequest.printRequest();
        Route oxygenRoute = processEmergencyRequest(oxygenRequest);
        
        // Scenario 3: Medical supply delivery
        std::cout << "\n--- Scenario 3: Medical Supply Delivery ---" << std::endl;
        EmergencyRequest supplyRequest(
            Location(40.7282, -73.9942, "Medical Depot"),
            Location(40.7549, -73.9840, "Clinic"),
            VehicleType::MEDICAL_SUPPLY,
            Priority::MEDIUM,
            "PPE and medical equipment delivery"
        );
        
        addEmergencyRequest(supplyRequest);
        supplyRequest.printRequest();
        Route supplyRoute = processEmergencyRequest(supplyRequest);
        
        // Update traffic and recalculate
        std::cout << "\n--- Traffic Update Scenario ---" << std::endl;
        updateTrafficConditions();
        
        std::cout << "\nRecalculating ambulance route with updated traffic..." << std::endl;
        Route updatedAmbulanceRoute = processEmergencyRequest(ambulanceRequest);
        
        // Compare routes
        if (!ambulanceRoute.path.empty() && !updatedAmbulanceRoute.path.empty()) {
            std::cout << "\nRoute comparison:" << std::endl;
            std::cout << "Original route distance: " << std::fixed << std::setprecision(2) 
                      << ambulanceRoute.totalDistance << " km" << std::endl;
            std::cout << "Updated route distance: " << std::fixed << std::setprecision(2) 
                      << updatedAmbulanceRoute.totalDistance << " km" << std::endl;
            
            double improvement = ((ambulanceRoute.totalDistance - updatedAmbulanceRoute.totalDistance) 
                                / ambulanceRoute.totalDistance) * 100.0;
            std::cout << "Route improvement: " << std::fixed << std::setprecision(1) 
                      << improvement << "%" << std::endl;
        }
    }
    
    // Performance benchmark
    void runPerformanceBenchmark() {
        std::cout << "\n" << std::string(50, '=') << std::endl;
        std::cout << "PERFORMANCE BENCHMARK" << std::endl;
        std::cout << std::string(50, '=') << std::endl;
        
        const int numTests = 1000;
        auto startTime = std::chrono::high_resolution_clock::now();
        
        // Run multiple route calculations
        for (int i = 0; i < numTests; ++i) {
            optimizer.findShortestPath(0, 4, VehicleType::AMBULANCE, Priority::HIGH);
        }
        
        auto endTime = std::chrono::high_resolution_clock::now();
        auto totalTime = std::chrono::duration_cast<std::chrono::microseconds>(endTime - startTime);
        
        double averageTime = static_cast<double>(totalTime.count()) / numTests;
        
        std::cout << "Performance Results:" << std::endl;
        std::cout << "- Total tests: " << numTests << std::endl;
        std::cout << "- Total time: " << totalTime.count() << " microseconds" << std::endl;
        std::cout << "- Average time per route: " << std::fixed << std::setprecision(2) 
                  << averageTime << " microseconds" << std::endl;
        std::cout << "- Routes per second: " << static_cast<int>(1000000.0 / averageTime) << std::endl;
    }
    
    // Interactive menu system
    void runInteractiveMenu() {
        int choice;
        do {
            std::cout << "\n" << std::string(50, '=') << std::endl;
            std::cout << "COVID-19 LOGISTICS MANAGEMENT SYSTEM" << std::endl;
            std::cout << std::string(50, '=') << std::endl;
            std::cout << "1. Process Emergency Request" << std::endl;
            std::cout << "2. Find Nearest Medical Facility" << std::endl;
            std::cout << "3. Update Traffic Conditions" << std::endl;
            std::cout << "4. Generate System Report" << std::endl;
            std::cout << "5. Run Simulation Scenarios" << std::endl;
            std::cout << "6. Performance Benchmark" << std::endl;
            std::cout << "7. Exit" << std::endl;
            std::cout << "Enter your choice (1-7): ";
            
            std::cin >> choice;
            
            switch (choice) {
                case 1: {
                    std::cout << "\nEnter source coordinates:" << std::endl;
                    double srcLat, srcLng, destLat, destLng;
                    std::cout << "Latitude: "; std::cin >> srcLat;
                    std::cout << "Longitude: "; std::cin >> srcLng;
                    std::cout << "Enter destination coordinates:" << std::endl;
                    std::cout << "Latitude: "; std::cin >> destLat;
                    std::cout << "Longitude: "; std::cin >> destLng;
                    
                    EmergencyRequest request(
                        Location(srcLat, srcLng, "Source"),
                        Location(destLat, destLng, "Destination"),
                        VehicleType::AMBULANCE,
                        Priority::HIGH,
                        "User-requested route"
                    );
                    
                    addEmergencyRequest(request);
                    processEmergencyRequest(request);
                    break;
                }
                case 2: {
                    double lat, lng;
                    std::string facilityType;
                    std::cout << "Enter location coordinates:" << std::endl;
                    std::cout << "Latitude: "; std::cin >> lat;
                    std::cout << "Longitude: "; std::cin >> lng;
                    std::cout << "Facility type (hospital/oxygen_supplier/supply_depot): ";
                    std::cin >> facilityType;
                    
                    Location searchLocation(lat, lng, "Search Location");
                    MedicalFacility* nearest = findNearestFacility(searchLocation, facilityType);
                    if (nearest) {
                        nearest->printInfo();
                    } else {
                        std::cout << "No facility of type '" << facilityType << "' found." << std::endl;
                    }
                    break;
                }
                case 3:
                    updateTrafficConditions();
                    break;
                case 4:
                    generateLogisticsReport();
                    break;
                case 5:
                    runSimulationScenarios();
                    break;
                case 6:
                    runPerformanceBenchmark();
                    break;
                case 7:
                    std::cout << "Exiting system. Thank you!" << std::endl;
                    break;
                default:
                    std::cout << "Invalid choice. Please try again." << std::endl;
            }
        } while (choice != 7);
    }
};

// Main function
int main() {
    std::cout << "COVID-19 Logistics and Supply Chain Management Application" << std::endl;
    std::cout << "=========================================================" << std::endl;
    std::cout << "Developed: April 2024 - May 2024" << std::endl;
    std::cout << "Features: Dijkstra's Algorithm, Route Optimization, ArcGIS Integration" << std::endl;
    std::cout << "=========================================================" << std::endl;
    
    try {
        // Initialize the logistics system
        LogisticsSystem system;
        
        // Run automatic simulation scenarios
        system.runSimulationScenarios();
        
        // Generate initial report
        system.generateLogisticsReport();
        
        // Run performance benchmark
        system.runPerformanceBenchmark();
        
        // Start interactive menu
        std::cout << "\nStarting interactive mode..." << std::endl;
        system.runInteractiveMenu();
        
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    }
    
    return 0;
}

// Additional utility functions for data export (JSON format for web interface)
namespace DataExport {
    
    std::string routeToJson(const Route& route) {
        std::ostringstream json;
        json << std::fixed << std::setprecision(6);
        
        json << "{\n";
        json << "  \"routeId\": \"" << route.routeId << "\",\n";
        json << "  \"vehicleType\": " << static_cast<int>(route.vehicleType) << ",\n";
        json << "  \"priority\": " << static_cast<int>(route.priority) << ",\n";
        json << "  \"totalDistance\": " << route.totalDistance << ",\n";
        json << "  \"totalTime\": " << route.totalTime << ",\n";
        json << "  \"path\": [";
        
        for (size_t i = 0; i < route.path.size(); ++i) {
            json << route.path[i];
            if (i < route.path.size() - 1) json << ", ";
        }
        
        json << "],\n";
        json << "  \"coordinates\": [\n";
        
        for (size_t i = 0; i < route.locations.size(); ++i) {
            json << "    {\"lat\": " << route.locations[i].latitude 
                 << ", \"lng\": " << route.locations[i].longitude << "}";
            if (i < route.locations.size() - 1) json << ",";
            json << "\n";
        }
        
        json << "  ]\n";
        json << "}";
        
        return json.str();
    }
    
    void exportRouteToFile(const Route& route, const std::string& filename) {
        std::ofstream file(filename);
        if (file.is_open()) {
            file << routeToJson(route);
            file.close();
            std::cout << "Route exported to: " << filename << std::endl;
        } else {
            std::cerr << "Unable to open file for export: " << filename << std::endl;
        }
    }
}eSystem() {
        std::cout << "Initializing COVID-19 Logistics System..." << std::endl;
        
        // Initialize sample road network
        initializeSampleNetwork();
        
        // Add sample medical facilities
        initializeMedicalFacilities();
        
        std::cout << "System initialization completed!" << std::endl;
    }
    
private:
    void initializeSampleNetwork() {
        // Create a sample road network for demonstration
        // In real implementation, this would load from geographic data sources
        
        // Add sample locations (nodes)
        roadNetwork.addLocation(0, Location(40.7128, -74.0060, "NYC Hospital", "123 Main St"));
        roadNetwork.addLocation(1, Location(40.7589, -73.9851, "Emergency Location", "456 Broadway"));
        roadNetwork.addLocation(2, Location(40.7505, -73.9934, "Oxygen Supplier", "789 5th Ave"));
        roadNetwork.addLocation(3, Location(40.7282, -73.9942, "Medical Depot", "321 Park Ave"));
        roadNetwork.addLocation(4, Location(40.7614, -73.9776, "Central Hospital", "654 Madison Ave"));
        roadNetwork.addLocation(5, Location(40.7549, -73.9840, "Clinic", "987 Lexington Ave"));
        
        // Add roads (edges) with realistic weights (distances in km)
        roadNetwork.addBidirectionalEdge(0, 1, 5.2, 5.2, 10.0, "main_road", 1.0);
        roadNetwork.addBidirectionalEdge(0, 2, 3.8, 3.8, 8.0, "highway", 0.8);
        roadNetwork.addBidirectionalEdge(0, 3, 2.1, 2.1, 5.0, "main_road", 1.1);
        roadNetwork.addBidirectionalEdge(1, 2, 2.9, 2.9, 6.0, "main_road", 1.0);
        roadNetwork.addBidirectionalEdge(1, 4, 1.5, 1.5, 4.0, "highway", 0.9);
        roadNetwork.addBidirectionalEdge(1, 5, 1.8, 1.8, 4.5, "main_road", 1.0);
        roadNetwork.addBidirectionalEdge(2, 3, 4.2, 4.2, 9.0, "main_road", 1.2);
        roadNetwork.addBidirectionalEdge(2, 4, 2.7, 2.7, 6.5, "highway", 0.8);
        roadNetwork.addBidirectionalEdge(3, 4, 3.1, 3.1, 7.0, "main_road", 1.0);
        roadNetwork.addBidirectionalEdge(3, 5, 2.5, 2.5, 5.5, "main_road", 0.9);
        roadNetwork.addBidirectionalEdge(4, 5, 1.2, 1.2, 3.0, "local_road", 1.1);
        
        std::cout << "Sample road network initialized" << std::endl;
        roadNetwork.printGraphStats();
    }
    
    void initializ
