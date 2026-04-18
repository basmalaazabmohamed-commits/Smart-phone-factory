#include <iostream>
#include <vector>
#include <string>
#include <algorithm>
#include <iomanip>
#include <fstream>
#include <cmath>
#include <chrono>
#include <map>
#include <limits>
#include <ctime>
#include <thread>
#include <cfloat>
#include <climits>

using namespace std;

// Smartphone Component Structure
struct SmartphoneComponent {
    int id; // Unique identifier for the component
    string name; // Name of the component
    int quantity; // Quantity available in inventory
    double price; // Price per unit
};

// Production Line Class
class ProductionLine {
public:
    int id;
    string smartphoneModel;
    int dailyOutput;
    double defectRate;
    vector<SmartphoneComponent> requiredComponents;

    ProductionLine() : id(0), dailyOutput(0), defectRate(0.0) {}

    void displayDetails() const {
        cout << "Line ID: " << id << endl;
        cout << "Model: " << smartphoneModel << endl;
        cout << "Daily Output: " << dailyOutput << endl;
        cout << "Defect Rate: " << defectRate * 100 << "%" << endl;

        cout << "Required Components:" << endl;
        for (const auto& component : requiredComponents) {
            cout << "- " << component.name << ": "
                << component.quantity << " (Price: $"
                << component.price << ")" << endl;
        }
    }
};

// Inventory Management Class
class InventoryManager {
private:
    // Map from component ID to SmartphoneComponent struct
    map<int, SmartphoneComponent> inventoryById;
    // Map from component name to its ID for quick lookup
    map<string, int> nameToId;
    // Next available unique ID for a new component
    int nextComponentId = 1;

public:
    // Add a new component to the inventory
    void addComponent(const string& name, int quantity, double price) {
        int id = nextComponentId++; // Assign a unique ID
        SmartphoneComponent comp = { id, name, quantity, price }; // Create component struct
        inventoryById[id] = comp; // Store in ID map
        nameToId[name] = id; // Store name-to-ID mapping
    }

    // Update a component by its ID
    bool updateComponentById(int id, int quantity, double price) {
        auto it = inventoryById.find(id); // Find by ID
        if (it != inventoryById.end()) {
            it->second.quantity = quantity; // Update quantity
            it->second.price = price; // Update price
            return true; // Success
        }
        return false; // Not found
    }

    // Update a component by its name
    bool updateComponent(const string& name, int quantity, double price) {
        auto it = nameToId.find(name); // Find ID by name
        if (it != nameToId.end()) {
            return updateComponentById(it->second, quantity, price); // Update by ID
        }
        return false; // Not found
    }

    // Delete a component by its ID
    bool deleteComponentById(int id) {
        auto it = inventoryById.find(id); // Find by ID
        if (it != inventoryById.end()) {
            nameToId.erase(it->second.name); // Remove name mapping
            inventoryById.erase(it); // Remove from ID map
            return true; // Success
        }
        return false; // Not found
    }

    // Delete a component by its name
    bool deleteComponent(const string& name) {
        auto it = nameToId.find(name); // Find ID by name
        if (it != nameToId.end()) {
            return deleteComponentById(it->second); // Delete by ID
        }
        return false; // Not found
    }

    // Consume (use) components from inventory for production
    bool consumeComponents(const vector<SmartphoneComponent>& requiredComponents) {
        for (const auto& component : requiredComponents) {
            auto it = nameToId.find(component.name); // Find ID by name
            if (it == nameToId.end() || inventoryById[it->second].quantity < component.quantity) {
                cout << "Not enough in inventory for: " << component.name << endl; // Not enough
                return false;
            }
        }
        for (const auto& component : requiredComponents) {
            int id = nameToId[component.name]; // Get ID
            inventoryById[id].quantity -= component.quantity; // Deduct quantity
        }
        return true;
    }

    // Display all components in inventory as a table
    void displayInventory() {
        cout << "\n--- Inventory ---" << endl;
        cout << left << setw(6) << "ID" << setw(30) << "Component Name" << setw(12) << "Quantity" << setw(12) << "Price ($)" << endl;
        cout << string(60, '-') << endl;
        for (const auto& item : inventoryById) {
            const auto& component = item.second;
            cout << left << setw(6) << component.id
                << setw(30) << component.name
                << setw(12) << component.quantity
                << setw(12) << fixed << setprecision(2) << component.price << endl;
        }
    }

    // Display a single component by its ID
    void displayComponentById(int id) {
        auto it = inventoryById.find(id);
        if (it != inventoryById.end()) {
            const auto& c = it->second;
            cout << left << setw(6) << "ID" << setw(30) << "Component Name" << setw(12) << "Quantity" << setw(12) << "Price ($)" << endl;
            cout << string(60, '-') << endl;
            cout << left << setw(6) << c.id << setw(30) << c.name << setw(12) << c.quantity << setw(12) << fixed << setprecision(2) << c.price << endl;
        }
        else {
            cout << "Component not found in inventory!" << endl;
        }
    }

    // Display a single component by its name
    void displayComponent(const string& name) {
        auto it = nameToId.find(name);
        if (it != nameToId.end()) {
            displayComponentById(it->second);
        }
        else {
            cout << "Component not found in inventory!" << endl;
        }
    }

    // Check if a component exists by name
    bool hasComponent(const string& name) {
        return nameToId.find(name) != nameToId.end();
    }

    // Get a component struct by name
    SmartphoneComponent getComponent(const string& name) {
        auto it = nameToId.find(name);
        if (it != nameToId.end())
            return inventoryById[it->second];
        return { 0, name, 0, 0.0 };
    }

    // Get all components as a vector
    vector<SmartphoneComponent> getAllComponents() {
        vector<SmartphoneComponent> all;
        for (const auto& item : inventoryById) all.push_back(item.second);
        return all;
    }
};

// Algorithm Base Class
class SchedulingAlgorithm {
public:
    virtual void runAlgorithm(vector<ProductionLine>& lines) = 0;
    virtual string getName() = 0;
    virtual ~SchedulingAlgorithm() {}
};

// Brute Force Algorithm
class BruteForceAlgorithm : public SchedulingAlgorithm {
public:
    void runAlgorithm(vector<ProductionLine>& lines) override {
        // Brute force: Try all possible permutations of production lines
        int n = lines.size();
        vector<int> bestOrder(n);
        double minTotalTime = numeric_limits<double>::max();

        vector<int> currentOrder(n);
        for (int i = 0; i < n; ++i) currentOrder[i] = i; // Initialize the current order vector with indices 0 to n-1

        do {
            double totalTime = calculateTotalTime(lines, currentOrder);
            if (totalTime < minTotalTime) {
                minTotalTime = totalTime;
                bestOrder = currentOrder;
            }
        } while (next_permutation(currentOrder.begin(), currentOrder.end()));

        cout << "Brute Force Optimal Order (Total Time: "
            << minTotalTime << " hours):" << endl;
        for (int index : bestOrder) {
            lines[index].displayDetails();
            cout << "---" << endl;
        }
    }

    string getName() override { return "Brute Force Algorithm"; }

private:
    double calculateTotalTime(const vector<ProductionLine>& lines,
        const vector<int>& order) const {
        double totalTime = 0;
        for (int index : order) {
            totalTime += lines[index].dailyOutput / 100.0;  // Simplified time calculation
        }
        return totalTime;
    }
};

// Dynamic Programming Algorithm (Held-Karp variant)
class DynamicProgrammingAlgorithm : public SchedulingAlgorithm {
public:
    void runAlgorithm(vector<ProductionLine>& lines) override {
        int n = lines.size();
        vector<vector<double>> dp(1 << n, vector<double>(n, numeric_limits<double>::max()));
        vector<vector<int>> path(1 << n, vector<int>(n, -1));

        // Initialize base cases
        for (int i = 0; i < n; ++i) {
            dp[1 << i][i] = lines[i].dailyOutput / 100.0;
        }

        // Fill DP table
        for (int mask = 1; mask < (1 << n); ++mask) {
            for (int i = 0; i < n; ++i) {
                if (!(mask & (1 << i))) continue;

                for (int j = 0; j < n; ++j) {
                    if (i == j || !(mask & (1 << j))) continue;

                    double newCost = dp[mask ^ (1 << i)][j] + lines[i].dailyOutput / 100.0;
                    if (newCost < dp[mask][i]) {
                        dp[mask][i] = newCost;
                        path[mask][i] = j;
                    }
                }
            }
        }

        // Find minimum cost path
        double minCost = numeric_limits<double>::max();
        int endNode = -1;
        for (int i = 0; i < n; ++i) {
            if (dp[(1 << n) - 1][i] < minCost) {
                minCost = dp[(1 << n) - 1][i];
                endNode = i;
            }
        }

        cout << "Dynamic Programming Optimal Order (Total Time: "
            << minCost << " hours):" << endl;
        reconstructPath(lines, path, (1 << n) - 1, endNode);
    }

    string getName() override { return "Dynamic Programming Algorithm"; }

private:
    void reconstructPath(vector<ProductionLine>& lines,
        const vector<vector<int>>& path,
        int mask, int node) const {
        if (node == -1) return;

        int prevNode = path[mask][node];
        if (prevNode != -1) {
            reconstructPath(lines, path, mask ^ (1 << node), prevNode);
        }

        lines[node].displayDetails();
        cout << "---" << endl;
    }
};

// Greedy Algorithm (Nearest Neighbor)
class GreedyAlgorithm : public SchedulingAlgorithm {
public:
    void runAlgorithm(vector<ProductionLine>& lines) override {
        int n = lines.size();
        vector<bool> visited(n, false);
        vector<ProductionLine> optimalOrder;

        // Start with the line with highest daily output
        int start = distance(lines.begin(),
            max_element(lines.begin(), lines.end(),
                [](const ProductionLine& a, const ProductionLine& b) {
                    return a.dailyOutput < b.dailyOutput;
                }));

        visited[start] = true;
        optimalOrder.push_back(lines[start]);

        while (optimalOrder.size() < n) {
            int nextLine = findNearestUnvisitedLine(lines, visited);
            visited[nextLine] = true;
            optimalOrder.push_back(lines[nextLine]);
        }

        cout << "Greedy (Nearest Neighbor) Optimal Order:" << endl;
        for (const auto& line : optimalOrder) {
            line.displayDetails();
            cout << "---" << endl;
        }
    }

    string getName() override { return "Greedy (Nearest Neighbor) Algorithm"; }

private:
    int findNearestUnvisitedLine(const vector<ProductionLine>& lines,
        const vector<bool>& visited) const {
        int nearestLine = -1;
        double minDistance = numeric_limits<double>::max();

        for (size_t i = 0; i < lines.size(); ++i) {
            if (!visited[i]) {
                // Simple distance metric based on daily output
                double distance = abs(lines[i].dailyOutput - 500);  // 500 as reference point
                if (distance < minDistance) {
                    minDistance = distance;
                    nearestLine = i;
                }
            }
        }

        return nearestLine;
    }
};

// Factory Management System
class SmartphoneFactoryManagementSystem {
private:
    vector<ProductionLine> productionLines;
    InventoryManager inventoryManager;
    vector<unique_ptr<SchedulingAlgorithm>> algorithms;
    struct AlgoMetrics {
        string name;
        long long microseconds;
        int totalProduced;
        double totalCost;
        bool valid = false;
    };
    vector<AlgoMetrics> lastAlgoMetrics;

public:
    SmartphoneFactoryManagementSystem() {
        // Initialize algorithms
        algorithms.push_back(make_unique<BruteForceAlgorithm>());
        algorithms.push_back(make_unique<DynamicProgrammingAlgorithm>());
        algorithms.push_back(make_unique<GreedyAlgorithm>());

        // Initialize default inventory
        initializeDefaultInventory();
    }

    void initializeDefaultInventory() {
        // Core Hardware Components
        inventoryManager.addComponent("SoC (Snapdragon 8 Gen 2)", 500, 80.0);
        inventoryManager.addComponent("RAM (LPDDR5)", 1000, 20.0);
        inventoryManager.addComponent("Storage (UFS 3.1)", 800, 25.0);
        inventoryManager.addComponent("Motherboard (PCB)", 600, 15.0);
        inventoryManager.addComponent("PMIC", 700, 5.0);
        inventoryManager.addComponent("RF Module", 700, 7.0);
        inventoryManager.addComponent("Connectors", 2000, 1.0);
        // Display Module
        inventoryManager.addComponent("Screen (OLED)", 700, 40.0);
        inventoryManager.addComponent("Touchscreen Digitizer", 700, 8.0);
        inventoryManager.addComponent("Cover Glass", 700, 6.0);
        inventoryManager.addComponent("Display Flex Cable", 700, 2.0);
        // Battery & Charging
        inventoryManager.addComponent("Lithium-ion Battery", 700, 12.0);
        inventoryManager.addComponent("BMS", 700, 3.0);
        inventoryManager.addComponent("Wireless Charging Coil", 500, 2.5);
        inventoryManager.addComponent("USB Port", 1000, 1.5);
        // Cameras
        inventoryManager.addComponent("Rear Camera (Sony IMX)", 700, 18.0);
        inventoryManager.addComponent("Front Camera", 700, 7.0);
        inventoryManager.addComponent("Camera Flex Cable", 700, 1.0);
        inventoryManager.addComponent("Flash/LED", 700, 0.5);
        // Connectivity
        inventoryManager.addComponent("Cellular Modem", 700, 10.0);
        inventoryManager.addComponent("Wi-Fi/Bluetooth Module", 700, 4.0);
        inventoryManager.addComponent("NFC Chip", 700, 1.2);
        inventoryManager.addComponent("GPS/GNSS Receiver", 700, 1.5);
        // Sensors
        inventoryManager.addComponent("Fingerprint Scanner", 700, 3.0);
        inventoryManager.addComponent("Face ID Sensor", 700, 4.0);
        inventoryManager.addComponent("Accelerometer", 700, 0.8);
        inventoryManager.addComponent("Gyroscope", 700, 0.8);
        inventoryManager.addComponent("Magnetometer", 700, 0.8);
        inventoryManager.addComponent("Proximity Sensor", 700, 0.5);
        inventoryManager.addComponent("Ambient Light Sensor", 700, 0.5);
        inventoryManager.addComponent("Barometer", 700, 0.7);
        inventoryManager.addComponent("IR Blaster", 400, 1.0);
        inventoryManager.addComponent("Heart Rate Monitor", 400, 1.5);
        // Audio
        inventoryManager.addComponent("Speakers", 700, 2.0);
        inventoryManager.addComponent("Microphones", 700, 1.0);
        inventoryManager.addComponent("3.5mm Jack", 400, 0.7);
        inventoryManager.addComponent("Vibration Motor", 700, 1.2);
        // Input/Output
        inventoryManager.addComponent("Buttons", 1000, 0.5);
        inventoryManager.addComponent("Touchscreen Controller", 700, 2.0);
        // Enclosure
        inventoryManager.addComponent("Frame (Aluminum)", 700, 6.0);
        inventoryManager.addComponent("Back Panel (Glass)", 700, 5.0);
        inventoryManager.addComponent("Waterproofing Kit", 700, 1.5);
        // Accessories
        inventoryManager.addComponent("Charger (20W)", 700, 7.0);
        inventoryManager.addComponent("Cable (USB-C)", 700, 2.0);
        inventoryManager.addComponent("Earphones", 700, 4.0);
        inventoryManager.addComponent("Protective Case", 700, 1.5);
        inventoryManager.addComponent("Screen Protector", 700, 1.0);
        inventoryManager.addComponent("SIM Eject Tool", 700, 0.2);
        inventoryManager.addComponent("Documentation", 700, 0.1);
        // Packaging
        inventoryManager.addComponent("Retail Box", 700, 1.0);
        inventoryManager.addComponent("Inner Trays", 700, 0.5);
        inventoryManager.addComponent("Branding Labels", 700, 0.2);
        // Manufacturing & Assembly
        inventoryManager.addComponent("Adhesives", 700, 0.3);
        inventoryManager.addComponent("Fasteners", 700, 0.2);
        inventoryManager.addComponent("Testing Equipment", 100, 10.0);
        inventoryManager.addComponent("Software License", 1000, 2.0);
        // Specialized Components
        inventoryManager.addComponent("Foldable Screen", 100, 60.0);
        inventoryManager.addComponent("Cooling System", 200, 5.0);
        inventoryManager.addComponent("Expandable Storage Slot", 300, 1.5);
        inventoryManager.addComponent("Dual SIM Tray", 400, 1.0);
    }

    // CRUD Operations for Production Lines
    void addProductionLine() {
        ProductionLine line;
        cout << "Enter Production Line ID: ";
        cin >> line.id;
        cin.ignore(); // clear buffer
        cout << "Enter Smartphone Model: ";
        getline(cin, line.smartphoneModel);
        cout << "Enter Daily Output: ";
        cin >> line.dailyOutput;
        cout << "Enter Defect Rate (0-1): ";
        cin >> line.defectRate;
        // Select components from inventory
        int componentCount;
        cout << "How many components required? ";
        cin >> componentCount;
        cin.ignore();
        vector<SmartphoneComponent> allComps = inventoryManager.getAllComponents();
        for (int i = 0; i < componentCount; ++i) {
            cout << "Select component number from the list below:\n";
            for (size_t j = 0; j < allComps.size(); ++j) {
                cout << j + 1 << ". " << allComps[j].name << " (Available: " << allComps[j].quantity << ", Price: $" << allComps[j].price << ")\n";
            }
            int compIdx, qty;
            cout << "Component number: ";
            cin >> compIdx;
            cout << "Required quantity: ";
            cin >> qty;
            SmartphoneComponent comp = allComps[compIdx - 1];
            comp.quantity = qty;
            line.requiredComponents.push_back(comp);
        }
        productionLines.push_back(line);
        cout << "Production line added successfully!" << endl;
    }

    void displayProductionLines() {
        if (productionLines.empty()) {
            cout << "No Production Lines Exist!" << endl;
            return;
        }

        for (const auto& line : productionLines) {
            line.displayDetails();
            cout << "---" << endl;
        }
    }

    void updateProductionLine() {
        int lineId;
        cout << "Enter Production Line ID to Update: ";
        cin >> lineId;
        auto it = find_if(productionLines.begin(), productionLines.end(),
            [lineId](const ProductionLine& line) { return line.id == lineId; });
        if (it != productionLines.end()) {
            cin.ignore(); // clear buffer
            cout << "Enter New Smartphone Model (current: "
                << it->smartphoneModel << "): ";
            getline(cin, it->smartphoneModel);
            cout << "Enter New Daily Output (current: "
                << it->dailyOutput << "): ";
            cin >> it->dailyOutput;
            cout << "Enter New Defect Rate (current: "
                << it->defectRate << "): ";
            cin >> it->defectRate;
            cout << "Production Line Updated Successfully!" << endl;
        }
        else {
            cout << "Production Line Not Found!" << endl;
        }
    }

    void deleteProductionLine() {
        int lineId;
        cout << "Enter Production Line ID to Delete: ";
        cin >> lineId;

        auto it = remove_if(productionLines.begin(), productionLines.end(),
            [lineId](const ProductionLine& line) { return line.id == lineId; });

        if (it != productionLines.end()) {
            productionLines.erase(it, productionLines.end());
            cout << "Production Line Deleted Successfully!" << endl;
        }
        else {
            cout << "Production Line Not Found!" << endl;
        }
    }

    double calculateUnitCost(const vector<SmartphoneComponent>& components) {
        double total = 0;
        for (const auto& c : components) total += c.price * c.quantity;
        return total;
    }

    void runProduction() {
        if (productionLines.empty()) {
            cout << "No production lines to run!" << endl;
            return;
        }
        cout << "Select scheduling algorithm:" << endl;
        for (size_t i = 0; i < algorithms.size(); ++i) {
            cout << i + 1 << ". " << algorithms[i]->getName() << endl;
        }
        cout << "0. Cancel" << endl;
        int choice;
        cout << "Enter your choice: ";
        cin >> choice;
        if (choice == 0) return;
        if (choice < 1 || choice > static_cast<int>(algorithms.size())) {
            cout << "Invalid choice!" << endl;
            return;
        }
        choice--;
        vector<ProductionLine> lines = productionLines;
        auto startTime = chrono::high_resolution_clock::now();
        algorithms[choice]->runAlgorithm(lines);
        auto endTime = chrono::high_resolution_clock::now();
        auto duration = chrono::duration_cast<chrono::microseconds>(endTime - startTime);
        long long totalMicroseconds = duration.count();
        long long hours = totalMicroseconds / (3600 * 1000000);
        long long minutes = (totalMicroseconds % (3600 * 1000000)) / (60 * 1000000);
        long long seconds = (totalMicroseconds % (60 * 1000000)) / 1000000;
        long long microseconds = totalMicroseconds % 1000000;
        cout << "\n--- Algorithm Performance Metrics ---" << endl;
        string timeStr;
        if (hours > 0) timeStr += to_string(hours) + (hours == 1 ? " hour " : " hours ");
        if (minutes > 0) timeStr += to_string(minutes) + (minutes == 1 ? " minute " : " minutes ");
        if (seconds > 0) timeStr += to_string(seconds) + (seconds == 1 ? " second " : " seconds ");
        if (microseconds > 0) timeStr += to_string(microseconds) + (microseconds == 1 ? " microsecond" : " microseconds");
        if (timeStr.empty()) timeStr = "Less than a microsecond";
        cout << "Execution time: " << timeStr << endl;
        if (totalMicroseconds < 1000) cout << "Performance: Ultra-Fast" << endl;
        else if (totalMicroseconds < 10000) cout << "Performance: Very Fast" << endl;
        else if (totalMicroseconds < 100000) cout << "Performance: Fast" << endl;
        else if (totalMicroseconds < 1000000) cout << "Performance: Moderate" << endl;
        else cout << "Performance: Slow" << endl;
        cout << "Algorithm: " << algorithms[choice]->getName() << endl;
        double totalCost = 0;
        int totalProduced = 0;
        for (auto& line : lines) {
            double unitCost = calculateUnitCost(line.requiredComponents);
            double lineCost = unitCost * line.dailyOutput;
            if (inventoryManager.consumeComponents(line.requiredComponents)) {
                cout << "Produced " << line.dailyOutput << " units of " << line.smartphoneModel << " (Defect Rate: " << line.defectRate * 100 << "%)" << endl;
                cout << "Unit cost: $" << unitCost << " | Total cost: $" << lineCost << endl;
                totalCost += lineCost;
                totalProduced += line.dailyOutput;
            }
        }
        cout << "\nTotal production cost: $" << totalCost << endl;
        cout << "Total units produced: " << totalProduced << endl;
        if (lastAlgoMetrics.size() < algorithms.size()) lastAlgoMetrics.resize(algorithms.size());
        lastAlgoMetrics[choice] = { algorithms[choice]->getName(), totalMicroseconds, totalProduced, totalCost, true };
    }

    void generateReports() {
        ofstream csvReport("production_report.csv");
        csvReport << "Line ID,Model,Daily Output,Defect Rate,Unit Cost,Total Cost\n";
        for (const auto& line : productionLines) {
            double unitCost = calculateUnitCost(line.requiredComponents);
            double totalCost = unitCost * line.dailyOutput;
            csvReport << line.id << ","
                << line.smartphoneModel << ","
                << line.dailyOutput << ","
                << line.defectRate * 100 << "%," << unitCost << "," << totalCost << "\n";
        }
        csvReport.close();
        ofstream textReport("production_report.txt");
        textReport << "=== Techno Star Smartphone Factory Report ===\n\n";
        textReport << "Production Lines Summary:\n";
        for (const auto& line : productionLines) {
            double unitCost = calculateUnitCost(line.requiredComponents);
            double totalCost = unitCost * line.dailyOutput;
            textReport << "Line ID: " << line.id << "\n"
                << "Model: " << line.smartphoneModel << "\n"
                << "Daily Output: " << line.dailyOutput << "\n"
                << "Defect Rate: " << line.defectRate * 100 << "%\n"
                << "Unit cost: $" << unitCost << "\n"
                << "Total cost: $" << totalCost << "\n\n";
        }
        textReport << "Inventory Status:\n";
        textReport << left << setw(30) << "Component Name" << setw(12) << "Quantity" << setw(12) << "Price ($)" << "\n";
        textReport << string(54, '-') << "\n";
        for (const auto& item : inventoryManager.getAllComponents()) {
            textReport << left << setw(30) << item.name
                << setw(12) << item.quantity
                << setw(12) << fixed << setprecision(2) << item.price << "\n";
        }
        textReport << "\nAlgorithm Analysis:\n";
        textReport << "Algorithm,Execution Time (us),Total Units Produced,Total Cost\n";
        long long bestTime = LLONG_MAX; int bestTimeIdx = -1;
        int bestUnits = -1, bestUnitsIdx = -1;
        double bestCost = DBL_MAX; int bestCostIdx = -1;
        for (size_t i = 0; i < lastAlgoMetrics.size(); ++i) {
            const auto& m = lastAlgoMetrics[i];
            if (!m.valid) continue;
            textReport << m.name << "," << m.microseconds << "," << m.totalProduced << "," << m.totalCost << "\n";
            if (m.microseconds < bestTime) { bestTime = m.microseconds; bestTimeIdx = i; }
            if (m.totalProduced > bestUnits) { bestUnits = m.totalProduced; bestUnitsIdx = i; }
            if (m.totalCost < bestCost) { bestCost = m.totalCost; bestCostIdx = i; }
        }
        textReport << "\nBest by Execution Time: " << (bestTimeIdx != -1 ? lastAlgoMetrics[bestTimeIdx].name : "N/A") << "\n";
        textReport << "Best by Total Units Produced: " << (bestUnitsIdx != -1 ? lastAlgoMetrics[bestUnitsIdx].name : "N/A") << "\n";
        textReport << "Best by Total Cost: " << (bestCostIdx != -1 ? lastAlgoMetrics[bestCostIdx].name : "N/A") << "\n";
        textReport << "\n* Metrics are updated after each production run.\n";
        textReport.close();
        cout << "Reports generated: production_report.csv and production_report.txt" << endl;
    }

    void inventoryMenu() {
        int choice;
        do {
            cout << "\n--- Inventory Management ---" << endl;
            cout << "1. Display Inventory" << endl;
            cout << "2. Add Component" << endl;
            cout << "3. Update Component" << endl;
            cout << "4. Delete Component" << endl;
            cout << "5. Display Component Details" << endl;
            cout << "6. Back" << endl;
            cout << "Enter your choice: ";
            cin >> choice;
            cin.ignore();
            if (choice == 1) {
                inventoryManager.displayInventory();
            }
            else if (choice == 2) {
                string name; int qty; double price;
                cout << "Component name: "; getline(cin, name);
                cout << "Quantity: "; cin >> qty;
                cout << "Price: "; cin >> price;
                inventoryManager.addComponent(name, qty, price);
                cout << "Added successfully!" << endl;
            }
            else if (choice == 3) {
                string name; int qty; double price;
                cout << "Component name: "; getline(cin, name);
                cout << "New quantity: "; cin >> qty;
                cout << "New price: "; cin >> price;
                if (inventoryManager.updateComponent(name, qty, price))
                    cout << "Updated successfully!" << endl;
                else cout << "Component not found!" << endl;
            }
            else if (choice == 4) {
                string name;
                cout << "Component name: "; getline(cin, name);
                if (inventoryManager.deleteComponent(name))
                    cout << "Deleted successfully!" << endl;
                else cout << "Component not found!" << endl;
            }
            else if (choice == 5) {
                string name;
                cout << "Component name: "; getline(cin, name);
                inventoryManager.displayComponent(name);
            }
        } while (choice != 6);
    }

    void mainMenu() {
        int choice;
        // Welcoming message
        cout << "\n==============================================\n";
        cout << "   Welcome to Techno Star Smartphone Factory!   " << endl;
        cout << "==============================================\n";
        cout << "This system helps you manage production lines, inventory, and scheduling algorithms for smartphone manufacturing.\n";
        do {
            cout << "\n=== Techno Star Management System ===\n";
            cout << "1. Add Production Line\n";
            cout << "2. Display Production Lines\n";
            cout << "3. Update Production Line\n";
            cout << "4. Delete Production Line\n";
            cout << "5. Inventory Management\n";
            cout << "6. Run Production\n";
            cout << "7. Generate Reports\n";
            cout << "8. Exit\n";
            cout << "Enter your choice: ";
            cin >> choice;
            switch (choice) {
            case 1: addProductionLine(); break;
            case 2: displayProductionLines(); break;
            case 3: updateProductionLine(); break;
            case 4: deleteProductionLine(); break;
            case 5: inventoryMenu(); break;
            case 6: runProduction(); break;
            case 7: generateReports(); break;
            case 8: cout << "Exiting...\n"; break;
            default: cout << "Invalid choice! Try again.\n";
            }
        } while (choice != 8);
    }
};

int main() {
    SmartphoneFactoryManagementSystem system;
    system.mainMenu();
    return 0;
}
