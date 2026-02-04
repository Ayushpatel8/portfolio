#include <iostream>
#include <string>
#include <vector>
#include <fstream>
#include <limits>
#include <iomanip>
#include <sstream>
#include <cctype>
#include <algorithm> // Required for std::remove_if
#include <functional> // Required for std::function used in the selection template
#include <ctime>     // Required for time()
#include <cstdlib>   // Required for system()
#include <conio.h>   // Required for _getch() to mask password input

#ifdef _WIN32
#include <windows.h>
#endif

// ===================================================================================
// --- ANSI COLORS AND DESIGN CONSTANTS ---
// Simplified color scheme for clarity
// ===================================================================================

const std::string RESET = "\033[0m";
const std::string CONTRAST_COLOR = "\033[96m";   // Cyan for titles, headers, borders, and prompts
const std::string VALIDATION_COLOR = "\033[93m"; // Yellow for validation messages and errors

const int TERMINAL_WIDTH = 80;
const int BOX_WIDTH = 55;
const int LEFT_PADDING = (TERMINAL_WIDTH - BOX_WIDTH) / 2;
const std::string PADDING_STR = std::string(LEFT_PADDING, ' ');

// ===================================================================================
// --- GLOBAL CONSTANTS & ENUMS ---
// ===================================================================================

const std::string USERS_FILE = "users.txt";
const std::string CUSTOMERS_FILE = "customers.txt";
const std::string MECHANICS_FILE = "mechanics.txt"; 
const std::string VEHICLES_FILE = "vehicles.txt";
const std::string SERVICES_FILE = "services.txt";
const std::string PARTS_FILE = "parts.txt";
const std::string SERVICE_TYPES_FILE = "service_types.txt";
const std::string MESSAGES_FILE = "messages.txt"; // New file for storing messages

enum Role { ADMIN, MECHANIC, CUSTOMER, INVALID_ROLE };

// ===================================================================================
// --- UI & UTILITY FUNCTIONS ---
// ===================================================================================

void clearScreen() {
    #ifdef _WIN32
        system("cls");
    #else
        system("clear");
    #endif
}

void pauseScreen() {
    std::cout << CONTRAST_COLOR << "\n\n" << PADDING_STR << ">> Press Enter to continue..." << RESET;
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    std::cin.get();
}

int getValidatedChoice() {
    int choice;
    std::cout << CONTRAST_COLOR << "\n" << PADDING_STR << ">> Enter your choice: " << RESET;
    while (!(std::cin >> choice)) {
        std::cout << VALIDATION_COLOR << PADDING_STR << "   Invalid input. Please enter a number: " << RESET;
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    }
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    return choice;
}

std::string getPasswordInput() {
    std::string password;
    char ch;
    while (true) {
        ch = _getch(); 
        if (ch == 13) { // Enter key
            std::cout << std::endl;
            break;
        } else if (ch == 8) { // Backspace key
            if (!password.empty()) {
                password.pop_back();
                std::cout << "\b \b"; 
            }
        } else {
            password += ch;
            std::cout << '*';
        }
    }
    return password;
}

bool isValidUsernameFormat(const std::string& username) {
    if (username.empty()) return false;
    for (char c : username) {
        if (!std::isalnum(c) && c != '_') { 
            return false;
        }
    }
    return true;
}

bool isValidVehicleRegNumber(const std::string& reg) {
    if (reg.length() < 6 || reg.length() > 10) return false;
    for (char c : reg) {
        if (!std::isalnum(c)) return false;
    }
    return true;
}

bool isValidIndianPhoneNumber(const std::string& number) {
    if (number.length() != 10) return false;
    for (char const &c : number) {
        if (std::isdigit(c) == 0) return false;
    }
    char firstDigit = number[0];
    if (firstDigit < '6' || firstDigit > '9') return true;
    return true; 
}

std::string getValidatedPhoneNumber() {
    std::string contact;
    while (true) {
        std::cout << CONTRAST_COLOR << PADDING_STR << "Enter Contact No (10 digits): " << RESET;
        getline(std::cin, contact);
        if (isValidIndianPhoneNumber(contact)) {
            return contact;
        } else {
            std::cout << VALIDATION_COLOR << "\n" << PADDING_STR << "Invalid number. Please enter exactly 10 digits.\n" << RESET;
        }
    }
}

template<typename T>
T getValidatedNonNegativeNumericInput(const std::string& prompt) {
    T value;
    
    while (true) {
        std::cout << CONTRAST_COLOR << PADDING_STR << prompt << RESET;
        if (!(std::cin >> value)) {
            std::cout << VALIDATION_COLOR << "\n" << PADDING_STR << "Invalid input. Please enter a valid number.\n" << RESET;
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            continue;
        }
        if (value < 0) {
            std::cout << VALIDATION_COLOR << "\n" << PADDING_STR << "Value cannot be negative. Please enter a positive number or zero.\n" << RESET;
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            continue;
        }
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        return value;
    }
}

void printOptionInBox(const std::string& text) {
    std::cout << PADDING_STR << CONTRAST_COLOR << " | " << RESET << std::left << std::setw(BOX_WIDTH - 4) << text << CONTRAST_COLOR << "|\n" << RESET;
}

void printCentered(const std::string& text, bool has_color) {
    int text_length = text.length();
    if (has_color) {
        text_length -= (CONTRAST_COLOR.length() + RESET.length());
    }

    int padding = BOX_WIDTH - 2 - text_length;
    if (padding < 0) padding = 0;

    std::cout << PADDING_STR << CONTRAST_COLOR << " |" << RESET << std::string(padding / 2, ' ') << text << std::string(padding - (padding/2), ' ') << CONTRAST_COLOR << "|\n" << RESET;
}

void printHeader(const std::string& title) {
    clearScreen();
    std::string border_line = CONTRAST_COLOR + "+" + std::string(BOX_WIDTH - 2, '-') + "+" + RESET;

    std::cout << "\n" << PADDING_STR << border_line << "\n";
    printCentered(CONTRAST_COLOR + "MECHANIC MANAGEMENT SYSTEM" + RESET, true);
    std::cout << PADDING_STR << border_line << "\n";
    printCentered(CONTRAST_COLOR + title + RESET, true);
    std::cout << PADDING_STR << border_line << "\n";
}

void printTableLine(const std::vector<int>& widths, const std::string& padding = PADDING_STR) {
    std::cout << padding << CONTRAST_COLOR << "+";
    for (int w : widths) {
        std::cout << std::string(w + 2, '-') << "+";
    }
    std::cout << RESET << "\n";
}

void printRow(const std::vector<std::string>& columns, const std::vector<int>& widths, const std::string& padding = PADDING_STR) {
    std::cout << padding << CONTRAST_COLOR << "|";
    for (size_t i = 0; i < columns.size(); ++i) {
        std::string val = columns[i];
        if (i > 0 && val.length() > widths[i]) { 
            val = val.substr(0, widths[i]-3) + "..."; 
        } else if (i == 0 && val.length() > widths[i] + 5) {
            val = val.substr(0, widths[i]) + ">";
        }
        std::cout << RESET << " " << std::left << std::setw(widths[i]) << val << CONTRAST_COLOR << " |";
    }
    std::cout << RESET << "\n";
}

// ===================================================================================
// --- DATA MODELS (CLASSES) ---
// ===================================================================================

class Message {
private:
    std::string senderId;
    std::string receiverId;
    std::string content;
    std::string timestamp; // Simplified for this example

public:
    Message(const std::string& sender = "", const std::string& receiver = "", const std::string& msg = "")
        : senderId(sender), receiverId(receiver), content(msg) {
            // Simple timestamp generation
            time_t now = time(0);
            tm *ltm = localtime(&now);
            std::stringstream ss;
            ss << std::setw(2) << std::setfill('0') << ltm->tm_mday << "/"
               << std::setw(2) << std::setfill('0') << 1 + ltm->tm_mon << "/"
               << 1900 + ltm->tm_year;
            timestamp = ss.str();
        }
    
    // Constructor for loading from file with existing timestamp
    Message(const std::string& sender, const std::string& receiver, const std::string& msg, const std::string& time)
        : senderId(sender), receiverId(receiver), content(msg), timestamp(time) {}

    std::string getSenderId() const { return senderId; }
    std::string getReceiverId() const { return receiverId; }
    std::string getContent() const { return content; }
    std::string getTimestamp() const { return timestamp; }
};

class User {
protected:
    std::string id;
    std::string username;
    std::string password;
    Role role;
    std::string name;
    std::string contact;

public:
    User(const std::string& id = "", const std::string& username = "", const std::string& password = "",
         Role role = INVALID_ROLE, const std::string& name = "", const std::string& contact = "")
        : id(id), username(username), password(password), role(role), name(name), contact(contact) {}

    virtual ~User() {}

    std::string getId() const { return id; }
    std::string getUsername() const { return username; }
    std::string getPassword() const { return password; }
    Role getRole() const { return role; }
    std::string getName() const { return name; }
    std::string getContact() const { return contact; }

    void setPassword(const std::string& newPass) { password = newPass; }
    void setName(const std::string& newName) { name = newName; }
    void setContact(const std::string& newContact) { contact = newContact; }
    void setUsername(const std::string& newUname) { username = newUname; } 

    virtual std::vector<std::string> getDisplayDetails() const {
        std::vector<std::string> details;
        details.push_back(" ID      : " + id);
        details.push_back(" Name    : " + name);
        details.push_back(" Contact : " + contact);
        return details;
    }
};

class Customer : public User {
private:
    std::string address;
public:
    Customer(const std::string& id = "", const std::string& name = "", const std::string& contact = "", const std::string& address = "")
        : User(id, "", "", CUSTOMER, name, contact), address(address) {}

    std::string getAddress() const { return address; }
    void setAddress(const std::string& newAddress) { address = newAddress; }

    std::vector<std::string> getDisplayDetails() const override {
        auto details = User::getDisplayDetails();
        details.push_back(" Address : " + address);
        return details;
    }
};

class Mechanic : public User { 
private:
    double salary;
    double commission_rate;
public:
    Mechanic(const std::string& id = "", const std::string& name = "", const std::string& contact = "", double salary = 0.0, double commission_rate = 0.0)
        : User(id, "", "", MECHANIC, name, contact), salary(salary), commission_rate(commission_rate) {} 

    double getSalary() const { return salary; }
    double getCommissionRate() const { return commission_rate; }

    void setSalary(double newSalary) { salary = newSalary; }
    void setCommissionRate(double newRate) { commission_rate = newRate; }

    std::vector<std::string> getDisplayDetails() const override {
        auto details = User::getDisplayDetails();
        std::stringstream ss_salary, ss_comm;
        ss_salary << std::fixed << std::setprecision(2) << salary;
        ss_comm << std::fixed << std::setprecision(2) << commission_rate;

        details.push_back(" Salary  : Rs. " + ss_salary.str());
        details.push_back(" Comm Rate: " + ss_comm.str() + "%");
        return details;
    }
};

class Admin : public User { 
public:
    Admin(const std::string& id, const std::string& username, const std::string& password)
        : User(id, username, password, ADMIN, "Admin", "N/A") {} 
};

class ServiceType {
private:
    std::string name;
    double carRate;
    double bikeRate;

public:
    ServiceType(const std::string& n = "", double c = 0.0, double b = 0.0)
        : name(n), carRate(c), bikeRate(b) {}

    std::string getName() const { return name; }
    double getCarRate() const { return carRate; }
    double getBikeRate() const { return bikeRate; }

    void setName(const std::string& n) { name = n; }
    void setCarRate(double r) { carRate = r; }
    void setBikeRate(double r) { bikeRate = r; }

    std::string getDisplayString() const {
        std::stringstream ss;
        ss << std::left << std::setw(25) << name 
           << " | Car: " << std::setw(8) << carRate 
           << " | Bike: " << std::setw(8) << bikeRate;
        return ss.str();
    }
};

class Vehicle {
private:
    std::string owner_id;
    std::string reg_number;
    std::string make;
    std::string model;
    std::string type;

public:
    Vehicle(const std::string& owner_id = "", const std::string& reg_number = "", const std::string& make = "",
            const std::string& model = "", const std::string& type = "")
        : owner_id(owner_id), reg_number(reg_number), make(make), model(model), type(type) {}

    std::string getOwnerId() const { return owner_id; }
    std::string getRegNumber() const { return reg_number; }
    std::string getMake() const { return make; }
    std::string getModel() const { return model; }
    std::string getType() const { return type; }
};

class Part {
private:
    std::string part_name;
    double cost;
    double gst_rate;

public:
    Part(const std::string& name = "", double cost = 0.0, double gst = 0.0)
        : part_name(name), cost(cost), gst_rate(gst) {}

    std::string getName() const { return part_name; }
    double getCost() const { return cost; }
    double getGSTRate() const { return gst_rate; }

    void setCost(double newCost) { cost = newCost; }
    void setGSTRate(double newGst) { gst_rate = newGst; }

    std::string getDisplayString() const {
        std::stringstream ss;
        ss << std::left << std::setw(20) << part_name
           << " | Cost: " << std::setw(8) << std::fixed << std::setprecision(2) << cost
           << " | GST: " << std::setw(5) << gst_rate << "%";
        return ss.str();
    }
};

class Service {
private:
    std::string service_id;
    std::string customer_id;
    std::string reg_number;
    std::string mechanic_id; 
    std::string status;
    double estimated_cost;
    double labor_charge;
    std::vector<Part> parts_used;
    double total_bill;
    std::string issue_description; 

public:
    Service(const std::string& s_id = "", const std::string& c_id = "", const std::string& r_num = "",
            const std::string& mech_id = "", const std::string& status = "Pending", double est_cost = 0.0,
            const std::string& issue_desc = "")
        : service_id(s_id), customer_id(c_id), reg_number(r_num), mechanic_id(mech_id),
          status(status), estimated_cost(est_cost), labor_charge(0.0), total_bill(0.0), issue_description(issue_desc) {}

    std::string getServiceId() const { return service_id; }
    std::string getCustomerId() const { return customer_id; }
    std::string getRegNumber() const { return reg_number; }
    std::string getMechanicId() const { return mechanic_id; } 
    std::string getStatus() const { return status; }
    double getEstimatedCost() const { return estimated_cost; }
    double getLaborCharge() const { return labor_charge; }
    double getTotalBill() const { return total_bill; }
    std::string getIssueDescription() const { return issue_description; }
    const std::vector<Part>& getPartsUsed() const { return parts_used; }

    void setStatus(const std::string& newStatus) { status = newStatus; }
    void setMechanicId(const std::string& newMechanicId) { mechanic_id = newMechanicId; } 
    void setLaborCharge(double charge) { labor_charge = charge; }
    void addPart(const Part& part) { parts_used.push_back(part); }
    void setTotalBill(double bill) { total_bill = bill; }
    void setIssueDescription(const std::string& desc) { issue_description = desc; }
    void setEstimatedCost(double cost) { estimated_cost = cost; } 

    void calculateBill() {
        double total_parts_cost_base = 0.0;
        double total_parts_gst = 0.0;
        for (const auto& part : parts_used) {
            total_parts_cost_base += part.getCost();
            total_parts_gst += part.getCost() * (part.getGSTRate() / 100.0);
        }
        double service_subtotal = estimated_cost + labor_charge;
        double service_gst_rate = 18.0; 
        double total_service_gst = service_subtotal * (service_gst_rate / 100.0);
        total_bill = service_subtotal + total_service_gst + total_parts_cost_base + total_parts_gst;
    }
};

// ===================================================================================
// --- FUNCTION PROTOTYPES ---
// ===================================================================================

void registerCustomer(std::vector<User>& users, std::vector<Customer>& customers);

void adminModule(std::vector<User>& users, std::vector<Customer>& customers, 
                      std::vector<Mechanic>& mechanics, std::vector<Service>& services, 
                      std::vector<Part>& parts, std::vector<Vehicle>& vehicles, std::vector<ServiceType>& serviceTypes,
                      std::vector<Message>& messages);

void mechanicModule(const User& loggedInUser, std::vector<User>& users, std::vector<Customer>& customers,
                 std::vector<Mechanic>& mechanics, std::vector<Service>& services,
                 std::vector<Part>& parts, std::vector<Vehicle>& vehicles, const std::vector<ServiceType>& serviceTypes);

void customerModule(const User& loggedInUser, std::vector<User>& users, std::vector<Customer>& customers, 
                    std::vector<Service>& services, std::vector<Vehicle>& vehicles, const std::vector<ServiceType>& serviceTypes,
                    const std::vector<Message>& messages);

void updateCustomerProfile(const User& loggedInUser, std::vector<User>& users, std::vector<Customer>& customers);


// ===================================================================================
// --- FILE I/O OPERATIONS ---
// ===================================================================================

void saveUsers(const std::vector<User>& users) {
    std::ofstream file(USERS_FILE);
    if (!file) return;
    for (const auto& user : users) {
        file << user.getId() << "," << user.getUsername() << "," << user.getPassword() << "," << user.getRole() << "\n";
    }
}

void saveCustomers(const std::vector<Customer>& customers) {
    std::ofstream file(CUSTOMERS_FILE);
    if (!file) return;
    for (const auto& customer : customers) {
        file << customer.getId() << "," << customer.getName() << "," << customer.getContact() << "," << customer.getAddress() << "\n";
    }
}

void saveMechanics(const std::vector<Mechanic>& mechanics) { 
    std::ofstream file(MECHANICS_FILE); 
    if (!file) return;
    for (const auto& mech : mechanics) {
        file << mech.getId() << "," << mech.getName() << "," << mech.getContact() << "," << mech.getSalary() << "," << mech.getCommissionRate() << "\n";
    }
}

void saveVehicles(const std::vector<Vehicle>& vehicles) {
    std::ofstream file(VEHICLES_FILE);
    if (!file) return;
    for (const auto& vehicle : vehicles) {
        file << vehicle.getOwnerId() << "," << vehicle.getRegNumber() << "," << vehicle.getMake() << "," << vehicle.getModel() << "," << vehicle.getType() << "\n";
    }
}

void saveServices(const std::vector<Service>& services) {
    std::ofstream file(SERVICES_FILE);
    if (!file) return;
    for (const auto& service : services) {
        file << service.getServiceId() << "," << service.getCustomerId() << "," << service.getRegNumber() << ","
             << service.getMechanicId() << "," << service.getStatus() << "," << service.getEstimatedCost() << ","
             << service.getLaborCharge() << "," << service.getTotalBill() << ",";
        
        const auto& parts = service.getPartsUsed();
        for (size_t i = 0; i < parts.size(); ++i) {
            file << parts[i].getName() << "|" << parts[i].getCost() << "|" << parts[i].getGSTRate();
            if (i < parts.size() - 1) file << ";";
        }
        file << "," << service.getIssueDescription(); 
        file << "\n";
    }
}

void saveParts(const std::vector<Part>& parts) {
    std::ofstream file(PARTS_FILE);
    if (!file) return;
    for (const auto& part : parts) {
        file << part.getName() << "," << part.getCost() << "," << part.getGSTRate() << "\n";
    }
}

void saveServiceTypes(const std::vector<ServiceType>& types) {
    std::ofstream file(SERVICE_TYPES_FILE);
    if (!file) return;
    for (const auto& t : types) {
        file << t.getName() << "," << t.getCarRate() << "," << t.getBikeRate() << "\n";
    }
}

void saveMessages(const std::vector<Message>& messages) {
    std::ofstream file(MESSAGES_FILE);
    if (!file) return;
    for (const auto& m : messages) {
        // Simple Delimiter format: Sender|Receiver|Timestamp|Content
        // We assume content doesn't have pipes or newlines for simplicity
        file << m.getSenderId() << "|" << m.getReceiverId() << "|" << m.getTimestamp() << "|" << m.getContent() << "\n";
    }
}

std::vector<User> loadUsers() {
    std::vector<User> users;
    std::ifstream file(USERS_FILE);
    if (!file) return users;
    std::string line;
    while (getline(file, line)) {
        std::stringstream ss(line);
        std::string id, username, password, role_str;
        getline(ss, id, ',');
        getline(ss, username, ',');
        getline(ss, password, ',');
        getline(ss, role_str);
        if(!id.empty() && !username.empty() && !password.empty() && !role_str.empty()){
            try {
                Role role = static_cast<Role>(std::stoi(role_str));
                users.emplace_back(id, username, password, role);
            } catch (...) {}
        }
    }
    return users;
}

std::vector<Customer> loadCustomers() {
    std::vector<Customer> customers;
    std::ifstream file(CUSTOMERS_FILE);
    if (!file) return customers;
    std::string line;
    while (getline(file, line)) {
        std::stringstream ss(line);
        std::string id, name, contact, address;
        getline(ss, id, ',');
        getline(ss, name, ',');
        getline(ss, contact, ',');
        getline(ss, address);
        if(!id.empty() && !name.empty())
            customers.emplace_back(id, name, contact, address);
    }
    return customers;
}

std::vector<Mechanic> loadMechanics() { 
    std::vector<Mechanic> mechanics;
    std::ifstream file(MECHANICS_FILE); 
    if (!file) return mechanics;
    std::string line;
    while (getline(file, line)) {
        std::stringstream ss(line);
        std::string id, name, contact, salary_str, commission_str;
        getline(ss, id, ',');
        getline(ss, name, ',');
        getline(ss, contact, ',');
        getline(ss, salary_str, ',');
        getline(ss, commission_str);
        if(!id.empty() && !name.empty()){
            try {
                mechanics.emplace_back(id, name, contact, std::stod(salary_str), std::stod(commission_str));
            } catch (...) {}
        }
    }
    return mechanics;
}

std::vector<Vehicle> loadVehicles() {
    std::vector<Vehicle> vehicles;
    std::ifstream file(VEHICLES_FILE);
    if (!file) return vehicles;
    std::string line;
    while (getline(file, line)) {
        std::stringstream ss(line);
        std::string owner_id, reg_num, make, model, type;
        getline(ss, owner_id, ',');
        getline(ss, reg_num, ',');
        getline(ss, make, ',');
        getline(ss, model, ',');
        getline(ss, type);
        if(!owner_id.empty() && !reg_num.empty())
            vehicles.emplace_back(owner_id, reg_num, make, model, type);
    }
    return vehicles;
}

std::vector<Service> loadServices() {
    std::vector<Service> services;
    std::ifstream file(SERVICES_FILE);
    if (!file) return services;
    std::string line;
    while (getline(file, line)) {
        std::stringstream ss(line);
        std::string service_id, customer_id, reg_num, mechanic_id, status, est_cost_str, labor_charge_str, total_bill_str, parts_str, issue_desc;

        getline(ss, service_id, ',');
        getline(ss, customer_id, ',');
        getline(ss, reg_num, ',');
        getline(ss, mechanic_id, ','); 
        getline(ss, status, ',');
        getline(ss, est_cost_str, ',');
        getline(ss, labor_charge_str, ',');
        getline(ss, total_bill_str, ',');
        getline(ss, parts_str, ','); 
        getline(ss, issue_desc);

        if(service_id.empty()) continue;

        try {
            Service service(service_id, customer_id, reg_num, mechanic_id, status, std::stod(est_cost_str), issue_desc);
            service.setLaborCharge(std::stod(labor_charge_str));
            service.setTotalBill(std::stod(total_bill_str));

            std::stringstream part_ss(parts_str);
            std::string part_item;
            while(getline(part_ss, part_item, ';')){
                std::stringstream item_ss(part_item);
                std::string name, cost, gst;
                getline(item_ss, name, '|');
                getline(item_ss, cost, '|');
                getline(item_ss, gst);
                if(!name.empty()) service.addPart(Part(name, std::stod(cost), std::stod(gst)));
            }
            services.push_back(service);
        } catch (...) {}
    }
    return services;
}

std::vector<Part> loadParts() {
    std::vector<Part> parts;
    std::ifstream file(PARTS_FILE);
    if (!file) return parts;
    std::string line;
    while (getline(file, line)) {
        std::stringstream ss(line);
        std::string name, cost_str, gst_str;
        getline(ss, name, ',');
        getline(ss, cost_str, ',');
        getline(ss, gst_str);
        if(!name.empty())
            try {
                parts.emplace_back(name, std::stod(cost_str), std::stod(gst_str));
            } catch (...) {}
    }
    return parts;
}

std::vector<ServiceType> loadServiceTypes() {
    std::vector<ServiceType> types;
    std::ifstream file(SERVICE_TYPES_FILE);
    if (!file) return types;
    std::string line;
    while (getline(file, line)) {
        std::stringstream ss(line);
        std::string name, carRateStr, bikeRateStr;
        getline(ss, name, ',');
        getline(ss, carRateStr, ',');
        getline(ss, bikeRateStr);
        if(!name.empty()) {
            try {
                types.emplace_back(name, std::stod(carRateStr), std::stod(bikeRateStr));
            } catch (...) {}
        }
    }
    return types;
}

std::vector<Message> loadMessages() {
    std::vector<Message> messages;
    std::ifstream file(MESSAGES_FILE);
    if (!file) return messages;
    std::string line;
    while (getline(file, line)) {
        std::stringstream ss(line);
        std::string sender, receiver, timestamp, content;
        
        getline(ss, sender, '|');
        getline(ss, receiver, '|');
        getline(ss, timestamp, '|');
        getline(ss, content); 

        if(!sender.empty() && !receiver.empty()) {
            messages.emplace_back(sender, receiver, content, timestamp);
        }
    }
    return messages;
}

// ===================================================================================
// --- HELPER & BUSINESS LOGIC FUNCTIONS ---
// ===================================================================================

std::string generateNewId(const std::string& prefix, size_t currentSize) {
    return prefix + std::to_string(time(0) + currentSize);
}

double getStandardServiceRate(const std::string& description, const std::string& vehicleType, const std::vector<ServiceType>& types) {
    bool isCar = (vehicleType == "Car");
    for(const auto& t : types) {
        if (description.find(t.getName()) != std::string::npos) {
            return isCar ? t.getCarRate() : t.getBikeRate();
        }
    }
    return isCar ? 500.0 : 250.0;
}

void displayBill(const Service& service) {
    std::cout << PADDING_STR << CONTRAST_COLOR << "---------------- Bill Details ----------------" << RESET << "\n";
    std::cout << PADDING_STR << " Service ID      : " << service.getServiceId() << "\n";
    std::cout << PADDING_STR << " Vehicle Reg No  : " << service.getRegNumber() << "\n";
    std::cout << PADDING_STR << " Status          : " << service.getStatus() << "\n";
    if(!service.getIssueDescription().empty()) {
        std::cout << PADDING_STR << " Issue           : " << service.getIssueDescription() << "\n";
    }
    std::cout << PADDING_STR << CONTRAST_COLOR << "------------------------------------------" << RESET << "\n";
    std::cout << std::fixed << std::setprecision(2);

    std::cout << PADDING_STR << " Base Service Cost        : Rs. " << std::setw(10) << service.getEstimatedCost() << "\n";
    std::cout << PADDING_STR << " Additional Labor Charges : Rs. " << std::setw(10) << service.getLaborCharge() << "\n";

    double service_subtotal = service.getEstimatedCost() + service.getLaborCharge();
    double service_gst_amount = service_subtotal * (18.0 / 100.0);
    std::cout << PADDING_STR << " Service GST (18.0%)      : Rs. " << std::setw(10) << service_gst_amount << "\n";

    double total_parts_cost_base = 0;
    double total_parts_gst = 0;

    if(!service.getPartsUsed().empty()){
        std::cout << PADDING_STR << CONTRAST_COLOR << "---------------- Parts Used ----------------" << RESET << "\n";
        for(const auto& part : service.getPartsUsed()){
            double part_gst_amount = part.getCost() * (part.getGSTRate() / 100.0);
            std::cout << PADDING_STR << "  - " << std::left << std::setw(18) << part.getName()
                      << " Rs. " << std::right << std::setw(8) << part.getCost()
                      << " + " << std::setw(5) << part.getGSTRate() << "% GST\n";
            total_parts_cost_base += part.getCost();
            total_parts_gst += part_gst_amount;
        }
        std::cout << PADDING_STR << CONTRAST_COLOR << "------------------------------------------" << RESET << "\n";
        std::cout << PADDING_STR << " Total Parts Cost (Base)  : Rs. " << std::setw(10) << total_parts_cost_base << "\n";
        std::cout << PADDING_STR << " Total Parts GST          : Rs. " << std::setw(10) << total_parts_gst << "\n";
    }

    std::cout << PADDING_STR << CONTRAST_COLOR << "==========================================" << RESET << "\n";
    std::cout << PADDING_STR << CONTRAST_COLOR << " TOTAL BILL AMOUNT        : Rs. " << std::setw(10) << service.getTotalBill() << "\n" << RESET;
    std::cout << PADDING_STR << CONTRAST_COLOR << "==========================================" << RESET << "\n";
}

template<typename T, typename Formatter>
int getSelection(const std::vector<T>& list, const std::string& title, Formatter formatter, const std::string& back_label = "Back to Management Menu") {
    printHeader(title);
    if (list.empty()) {
        printOptionInBox("No records found.");
        std::cout << PADDING_STR << CONTRAST_COLOR << " +-----------------------------------------------------+" << RESET << "\n";
        pauseScreen();
        return 0; 
    }

    for (size_t i = 0; i < list.size(); ++i) {
        printOptionInBox(" " + std::to_string(i + 1) + ". " + formatter(list[i]));
    }

    printOptionInBox("---------------------------------------");
    printOptionInBox(" 0. " + back_label);
    std::cout << PADDING_STR << CONTRAST_COLOR << " +-----------------------------------------------------+" << RESET << "\n";

    int choice = getValidatedChoice();

    if (choice == 0) return 0;
    if (choice > 0 && choice <= (int)list.size()) return choice;

    std::cout << VALIDATION_COLOR << "\n" << PADDING_STR << "Invalid selection. Please try again.\n" << RESET;
    pauseScreen();
    return -1;
}

int displayCustomersForSelection(const std::vector<Customer>& list, const std::string& title) {
    return getSelection(list, title, [](const Customer& c){
        return "ID: " + c.getId() + " - Name: " + c.getName();
    }, "Back to Customer Management");
}

int displayMechanicsForSelection(const std::vector<Mechanic>& list, const std::string& title) { 
    return getSelection(list, title, [](const Mechanic& m){
        return "ID: " + m.getId() + " - Name: " + m.getName();
    }, "Back to Mechanic Management"); 
}

int displayPartsForSelection(const std::vector<Part>& list, const std::string& title) {
    return getSelection(list, title, [](const Part& p){
        return p.getDisplayString();
    }, "Back to Parts Management");
}

int displayServiceTypesForSelection(const std::vector<ServiceType>& list, const std::string& title) {
    return getSelection(list, title, [](const ServiceType& s){
        return s.getDisplayString();
    }, "Back to Service Management");
}


// ===================================================================================
// --- ADMIN CRUD MODULES ---
// ===================================================================================

void manageCustomers(std::vector<User>& users, std::vector<Customer>& customers, std::vector<Vehicle>& vehicles, std::vector<Service>& services) {
    int choice;
    do {
        printHeader("Customer Management");
        printOptionInBox(" 1. Add New Customer");
        printOptionInBox(" 2. View All Customers");
        printOptionInBox(" 3. Update Customer Details");
        printOptionInBox(" 4. Delete Customer");
        printOptionInBox(" 5. Back to Admin Menu"); 
        std::cout << PADDING_STR << CONTRAST_COLOR << " +-----------------------------------------------------+" << RESET << "\n";
        choice = getValidatedChoice();

        switch (choice) {
            case 1: { 
                printHeader("Add New Customer");
                std::string uname, pass, name, contact, address;

                bool usernameExists;
                do {
                    usernameExists = false;
                    std::cout << PADDING_STR << CONTRAST_COLOR << "Enter Username (Format: Admin_123, or '0' to cancel): " << RESET; 
                    getline(std::cin, uname);
                    if (uname == "0") break;

                    if (!isValidUsernameFormat(uname)) {
                        std::cout << VALIDATION_COLOR << PADDING_STR << "Invalid username format. Must be alphanumeric (A-z, 0-9) and underscore (_).\n" << RESET;
                        usernameExists = true; 
                        continue;
                    }
                    
                    for (const auto& user : users) {
                        if (user.getUsername() == uname) {
                            std::cout << VALIDATION_COLOR << PADDING_STR << "Username '" << uname << "' already taken. Please choose another.\n" << RESET;
                            usernameExists = true;
                            break;
                        }
                    }
                } while (usernameExists || uname.empty());
                if (uname == "0") break;

                std::cout << PADDING_STR << CONTRAST_COLOR << "Enter Password: " << RESET; 
                pass = getPasswordInput(); 
                std::cout << PADDING_STR << CONTRAST_COLOR << "Enter Full Name: " << RESET; getline(std::cin, name);
                contact = getValidatedPhoneNumber();
                std::cout << PADDING_STR << CONTRAST_COLOR << "Enter Address: " << RESET; getline(std::cin, address);

                if (uname.empty() || pass.empty() || name.empty()) {
                    std::cout << VALIDATION_COLOR << "\n" << PADDING_STR << "Username, Password, and Name cannot be empty. Customer not created.\n" << RESET;
                } else {
                    std::string id = generateNewId("C", customers.size());
                    users.emplace_back(id, uname, pass, CUSTOMER, name, contact); 
                    customers.emplace_back(id, name, contact, address);
                    saveUsers(users);
                    saveCustomers(customers);
                    std::cout << CONTRAST_COLOR << "\n" << PADDING_STR << "Customer " << name << " added successfully with ID: " << id << "\n" << RESET;
                }
                pauseScreen();
                break;
            }
            case 2: { 
                printHeader("All Customer Details");
                if (customers.empty()) {
                    printOptionInBox("No customer records found.");
                } else {
                    std::string tablePad = " "; 
                    std::vector<int> widths = {12, 14, 12, 10, 11, 25}; 
                    
                    printTableLine(widths, tablePad);
                    printRow({"ID", "Name", "Username", "Password", "Contact", "Address"}, widths, tablePad);
                    printTableLine(widths, tablePad);
                    for (const auto& cust : customers) {
                        std::string username = "N/A", password = "N/A";
                        for (const auto& user : users) {
                            if (user.getId() == cust.getId() && user.getRole() == CUSTOMER) {
                                username = user.getUsername();
                                password = user.getPassword(); 
                                break;
                            }
                        }
                        
                        printRow({cust.getId(), cust.getName(), username, password, cust.getContact(), cust.getAddress()}, widths, tablePad);
                    }
                    printTableLine(widths, tablePad);
                }
                pauseScreen();
                break;
            }
            case 3: { 
                int cust_choice;
                do {
                    cust_choice = displayCustomersForSelection(customers, "Select Customer to Update (0 to go back)");
                    if (cust_choice == 0) break; 
                    if (cust_choice == -1) break; 

                    if (cust_choice > 0) {
                        Customer& customerToUpdate = customers[cust_choice - 1];
                        std::string customerId = customerToUpdate.getId();
                        User* userToUpdate = nullptr;

                        for (auto& u : users) {
                            if (u.getId() == customerId) {
                                userToUpdate = &u;
                                break;
                            }
                        }

                        printHeader("Update Details for Customer ID: " + customerId);

                        if (userToUpdate) {
                            std::cout << CONTRAST_COLOR << "\n" << PADDING_STR << "--- Current Details ---\n" << RESET;
                            for(const auto& line : customerToUpdate.getDisplayDetails()) {
                                std::cout << PADDING_STR << " " << line << "\n";
                            }
                            std::cout << PADDING_STR << CONTRAST_COLOR << "-----------------------\n" << RESET;
                            std::cout << CONTRAST_COLOR << PADDING_STR << "Enter new details (leave blank to keep current value):\n" << RESET;

                            std::string newName, newAddress, newPassword;
                            std::cout << PADDING_STR << "New Name: "; getline(std::cin, newName);

                            std::cout << PADDING_STR << "Update Contact Number? (y/n): ";
                            char changeContact;
                            std::cin >> changeContact;
                            std::cin.ignore();
                            std::string newContact = "";
                            if (tolower(changeContact) == 'y') {
                                newContact = getValidatedPhoneNumber();
                            }

                            std::cout << PADDING_STR << "New Address: "; getline(std::cin, newAddress);
                            
                            std::cout << PADDING_STR << "New Password (enter to change): "; 
                            getline(std::cin, newPassword); 

                            if (!newName.empty()) { customerToUpdate.setName(newName); userToUpdate->setName(newName); }
                            if (!newContact.empty()) { customerToUpdate.setContact(newContact); userToUpdate->setContact(newContact); }
                            if (!newAddress.empty()) { customerToUpdate.setAddress(newAddress); }
                            if (!newPassword.empty()) { userToUpdate->setPassword(newPassword); }

                            saveCustomers(customers);
                            saveUsers(users);
                            std::cout << CONTRAST_COLOR << "\n" << PADDING_STR << "Customer details updated successfully.\n" << RESET;
                        } else {
                            std::cout << VALIDATION_COLOR << "\n" << PADDING_STR << "Error: Associated user account not found.\n" << RESET;
                        }
                        pauseScreen();
                    }
                } while (cust_choice != 0 && cust_choice != -1); 
                break;
            }
            case 4: { 
                int cust_choice;
                do {
                    cust_choice = displayCustomersForSelection(customers, "Select Customer to DELETE (0 to go back)");
                    if (cust_choice == 0) break; 
                    if (cust_choice == -1) break; 

                    if (cust_choice > 0) {
                        Customer& customerToDelete = customers[cust_choice - 1];
                        std::string customerId = customerToDelete.getId();

                        char confirm;
                        std::cout << PADDING_STR << VALIDATION_COLOR << "This will delete the customer (" << customerId << "), their vehicles, and service history.\n";
                        std::cout << PADDING_STR << CONTRAST_COLOR << "Are you sure? (y/n): " << RESET;
                        std::cin >> confirm;
                        std::cin.ignore();

                        if (tolower(confirm) == 'y') {
                            auto user_it = std::remove_if(users.begin(), users.end(), [&](const User& u){ return u.getId() == customerId && u.getRole() == CUSTOMER; });
                            users.erase(user_it, users.end());

                            auto veh_it = std::remove_if(vehicles.begin(), vehicles.end(), [&](const Vehicle& v){ return v.getOwnerId() == customerId; });
                            vehicles.erase(veh_it, vehicles.end());

                            auto serv_it = std::remove_if(services.begin(), services.end(), [&](const Service& s){ return s.getCustomerId() == customerId; });
                            services.erase(serv_it, services.end());

                            customers.erase(customers.begin() + (cust_choice - 1));

                            saveUsers(users);
                            saveCustomers(customers);
                            saveVehicles(vehicles);
                            saveServices(services);
                            std::cout << CONTRAST_COLOR << "\n" << PADDING_STR << "Customer " << customerId << " and all associated data deleted.\n" << RESET;
                        } else {
                            std::cout << CONTRAST_COLOR << "\n" << PADDING_STR << "Deletion cancelled.\n" << RESET;
                        }
                        pauseScreen();
                        break; 
                    }
                } while (cust_choice != 0);
                break;
            }
            case 5:
                break;
            default:
                std::cout << VALIDATION_COLOR << "\n" << PADDING_STR << "Invalid choice. Please try again.\n" << RESET;
                pauseScreen();
        }
    } while (choice != 5);
}


void manageMechanics(std::vector<User>& users, std::vector<Mechanic>& mechanics, std::vector<Service>& services) { 
    int choice;
    do {
        printHeader("Mechanic Management"); 
        printOptionInBox(" 1. Add New Mechanic"); 
        printOptionInBox(" 2. View All Mechanics"); 
        printOptionInBox(" 3. Update Mechanic Details"); 
        printOptionInBox(" 4. Delete Mechanic"); 
        printOptionInBox(" 5. Back to Admin Menu"); 
        std::cout << PADDING_STR << CONTRAST_COLOR << " +-----------------------------------------------------+" << RESET << "\n";
        choice = getValidatedChoice();

        switch (choice) {
            case 1: { 
                printHeader("Add New Mechanic"); 
                std::string uname, pass, name;
                double salary = 0.0, commission = 0.0;
                
                bool usernameExists;
                do {
                    usernameExists = false;
                    std::cout << PADDING_STR << CONTRAST_COLOR << "Enter Username (Format: Admin_123, or '0' to cancel): " << RESET; 
                    getline(std::cin, uname);
                    if (uname == "0") break; 

                    if (!isValidUsernameFormat(uname)) {
                        std::cout << VALIDATION_COLOR << PADDING_STR << "Invalid username format. Must be alphanumeric (A-z, 0-9) and underscore (_).\n" << RESET;
                        usernameExists = true; 
                        continue;
                    }

                    for (const auto& user : users) {
                        if (user.getUsername() == uname) {
                            std::cout << VALIDATION_COLOR << PADDING_STR << "Username '" << uname << "' already taken. Please choose another.\n" << RESET;
                            usernameExists = true;
                            break;
                        }
                    }
                } while (usernameExists || uname.empty());
                if (uname == "0") break;

                std::cout << PADDING_STR << CONTRAST_COLOR << "Enter Password: " << RESET; 
                pass = getPasswordInput(); 
                std::cout << PADDING_STR << CONTRAST_COLOR << "Enter Full Name: " << RESET; getline(std::cin, name);
                std::string contact = getValidatedPhoneNumber();

                salary = getValidatedNonNegativeNumericInput<double>("Enter Salary: ");
                commission = getValidatedNonNegativeNumericInput<double>("Enter Commission Rate (%): ");

                if (uname.empty() || pass.empty() || name.empty()) {
                     std::cout << VALIDATION_COLOR << "\nUsername, Password, and Name cannot be empty. Mechanic not created.\n" << RESET; 
                } else {
                    std::string id = generateNewId("M", mechanics.size()); 
                    users.emplace_back(id, uname, pass, MECHANIC, name, contact); 
                    mechanics.emplace_back(id, name, contact, salary, commission);
                    saveUsers(users);
                    saveMechanics(mechanics); 
                    std::cout << CONTRAST_COLOR << "\n" << PADDING_STR << "Mechanic " << name << " added successfully with ID: " << id << "\n" << RESET;
                }
                pauseScreen();
                break;
            }
            case 2: { 
                printHeader("All Mechanic Details"); 
                if (mechanics.empty()) {
                    printOptionInBox("No mechanic records found.");
                } else {
                    std::string tablePad = " ";

                    std::vector<int> widths = {12, 14, 12, 10, 11, 10, 6}; 
                    
                    printTableLine(widths, tablePad);
                    printRow({"ID", "Name", "Username", "Password", "Contact", "Salary", "Comm%"}, widths, tablePad);
                    printTableLine(widths, tablePad);
                    for (const auto& mech : mechanics) {
                        std::string username = "N/A", password = "N/A";
                        for (const auto& user : users) {
                            if (user.getId() == mech.getId() && user.getRole() == MECHANIC) {
                                username = user.getUsername();
                                password = user.getPassword(); 
                                break;
                            }
                        }

                        std::stringstream ss_salary, ss_comm;
                        ss_salary << std::fixed << std::setprecision(2) << mech.getSalary();
                        ss_comm << std::fixed << std::setprecision(2) << mech.getCommissionRate();
                        
                        printRow({mech.getId(), mech.getName(), username, password, mech.getContact(), ss_salary.str(), ss_comm.str()}, widths, tablePad);
                    }
                    printTableLine(widths, tablePad);
                }
                pauseScreen();
                break;
            }
            case 3: { 
                int mech_choice; 
                do {
                    mech_choice = displayMechanicsForSelection(mechanics, "Select Mechanic to Update (0 to go back)"); 
                    if (mech_choice == 0) break;
                    if (mech_choice == -1) break; 

                    if (mech_choice > 0) { 
                        Mechanic& mechToUpdate = mechanics[mech_choice - 1];
                        std::string mechId = mechToUpdate.getId();
                        User* userToUpdate = nullptr;

                        for(auto& u : users) { if(u.getId() == mechId) { userToUpdate = &u; break; } }

                        printHeader("Update Details for Mechanic ID: " + mechId);

                        if (userToUpdate) {
                            std::cout << CONTRAST_COLOR << "\n" << PADDING_STR << "--- Current Details ---\n" << RESET;
                            for(const auto& line : mechToUpdate.getDisplayDetails()) {
                                std::cout << PADDING_STR << " " << line << "\n";
                            }
                            std::cout << PADDING_STR << CONTRAST_COLOR << "-----------------------\n" << RESET;
                            std::cout << CONTRAST_COLOR << PADDING_STR << "Enter new details (leave blank to keep current value):\n" << RESET;

                            std::string newName, newPassword;
                            std::cout << PADDING_STR << "New Name: "; getline(std::cin, newName);

                            std::cout << PADDING_STR << "Update Contact Number? (y/n): ";
                            char changeContact;
                            std::cin >> changeContact;
                            std::cin.ignore();
                            std::string newContact = "";
                            if (tolower(changeContact) == 'y') {
                                newContact = getValidatedPhoneNumber();
                            }

                            std::cout << PADDING_STR << "New Salary (leave blank to skip): ";
                            std::string newSalaryStr;
                            getline(std::cin, newSalaryStr);
                            
                            std::cout << PADDING_STR << "New Commission Rate (%) (leave blank to skip): "; 
                            std::string newCommStr;
                            getline(std::cin, newCommStr);
                            
                            std::cout << PADDING_STR << "New Password (enter to change): "; 
                            getline(std::cin, newPassword);

                            if (!newName.empty()) { mechToUpdate.setName(newName); userToUpdate->setName(newName); }
                            if (!newContact.empty()) { mechToUpdate.setContact(newContact); userToUpdate->setContact(newContact); }
                            
                            try {
                                if (!newSalaryStr.empty()) { 
                                    double newSalary = std::stod(newSalaryStr);
                                    if (newSalary < 0) {
                                        std::cout << VALIDATION_COLOR << PADDING_STR << "Salary cannot be negative. Value kept unchanged.\n" << RESET;
                                    } else {
                                        mechToUpdate.setSalary(newSalary);
                                    }
                                }
                                if (!newCommStr.empty()) { 
                                    double newComm = std::stod(newCommStr);
                                    if (newComm < 0) {
                                        std::cout << VALIDATION_COLOR << PADDING_STR << "Commission cannot be negative. Value kept unchanged.\n" << RESET;
                                    } else {
                                        mechToUpdate.setCommissionRate(newComm);
                                    }
                                }
                            } catch (...) {
                                 std::cout << VALIDATION_COLOR << PADDING_STR << "Warning: Invalid numeric input for salary/commission. Values kept unchanged.\n" << RESET;
                            }
                            if (!newPassword.empty()) { userToUpdate->setPassword(newPassword); }

                            saveMechanics(mechanics);
                            saveUsers(users);
                            std::cout << CONTRAST_COLOR << "\n" << PADDING_STR << "Mechanic details updated successfully.\n" << RESET;
                        } else {
                            std::cout << VALIDATION_COLOR << "\n" << PADDING_STR << "Error: Associated user account not found.\n" << RESET;
                        }
                        pauseScreen();
                    }
                } while (mech_choice != 0 && mech_choice != -1);
                break;
            }
            case 4: { 
                int mech_choice;
                do {
                    mech_choice = displayMechanicsForSelection(mechanics, "Select Mechanic to DELETE (0 to go back)");
                    if (mech_choice == 0) break;
                    if (mech_choice == -1) break;

                    if (mech_choice > 0) {
                        Mechanic& mechToDelete = mechanics[mech_choice - 1];
                        std::string mechId = mechToDelete.getId();

                        if (mechId == "A01" || mechToDelete.getName() == "Admin") { 
                            std::cout << VALIDATION_COLOR << "\n" << PADDING_STR << "Cannot delete the primary Admin account.\n" << RESET; 
                            pauseScreen();
                            break;
                        }

                        char confirm;
                        std::cout << PADDING_STR << VALIDATION_COLOR << "This will delete the mechanic and re-assign their services to 'Pending'.\n";
                        std::cout << PADDING_STR << CONTRAST_COLOR << "Are you sure? (y/n): " << RESET;
                        std::cin >> confirm;
                        std::cin.ignore();

                        if (tolower(confirm) == 'y') {
                            auto user_it = std::remove_if(users.begin(), users.end(), [&](const User& u){ return u.getId() == mechId && u.getRole() == MECHANIC; });
                            users.erase(user_it, users.end());
                            mechanics.erase(mechanics.begin() + (mech_choice - 1));

                            for (auto& service : services) {
                                if (service.getMechanicId() == mechId) {
                                    service.setMechanicId("");
                                    service.setStatus("Pending");
                                }
                            }

                            saveUsers(users);
                            saveMechanics(mechanics);
                            saveServices(services);
                            std::cout << CONTRAST_COLOR << "\n" << PADDING_STR << "Mechanic " << mechId << " deleted and their services are now pending.\n" << RESET;
                        } else {
                            std::cout << CONTRAST_COLOR << "\n" << PADDING_STR << "Deletion cancelled.\n" << RESET;
                        }
                        pauseScreen();
                        break;
                    }
                } while (mech_choice != 0);
                break;
            }
            case 5:
                break;
            default:
                std::cout << VALIDATION_COLOR << "\n" << PADDING_STR << "Invalid choice. Please try again.\n" << RESET;
                pauseScreen();
        }
    } while (choice != 5);
}

void manageParts(std::vector<Part>& parts) {
    int choice;
    do {
        printHeader("Parts Inventory Management");
        printOptionInBox(" 1. Add New Part");
        printOptionInBox(" 2. View All Parts");
        printOptionInBox(" 3. Update Part Details");
        printOptionInBox(" 4. Delete Part");
        printOptionInBox(" 5. Back to Admin Menu"); 
        std::cout << PADDING_STR << CONTRAST_COLOR << " +-----------------------------------------------------+" << RESET << "\n";
        choice = getValidatedChoice();

        switch (choice) {
            case 1: { 
                printHeader("Add New Part");
                std::string name;
                
                std::cout << PADDING_STR << CONTRAST_COLOR << "Enter Part Name (or '0' to cancel): " << RESET; 
                getline(std::cin, name);
                if (name == "0") break; 

                double cost = getValidatedNonNegativeNumericInput<double>("Enter Cost (pre-GST): ");
                double gst = getValidatedNonNegativeNumericInput<double>("Enter GST Rate (%): ");

                if (name.empty()) {
                    std::cout << VALIDATION_COLOR << "\n" << PADDING_STR << "Part Name cannot be empty.\n" << RESET;
                } else {
                    parts.emplace_back(name, cost, gst);
                    saveParts(parts);
                    std::cout << CONTRAST_COLOR << "\n" << PADDING_STR << "Part '" << name << "' added successfully.\n" << RESET;
                }
                pauseScreen();
                break;
            }
            case 2: { 
                printHeader("All Available Parts");
                if (parts.empty()) {
                    printOptionInBox("No parts found in inventory.");
                } else {
                    std::vector<int> widths = {25, 10, 8}; 
                    printTableLine(widths);
                    printRow({"Part Name", "Cost", "GST %"}, widths);
                    printTableLine(widths);
                    for (const auto& part : parts) {
                        std::stringstream ss_cost, ss_gst;
                        ss_cost << std::fixed << std::setprecision(2) << part.getCost();
                        ss_gst << std::fixed << std::setprecision(2) << part.getGSTRate();
                        printRow({part.getName(), ss_cost.str(), ss_gst.str()}, widths);
                    }
                    printTableLine(widths);
                }
                pauseScreen();
                break;
            }
            case 3: { 
                int part_choice;
                do {
                    part_choice = displayPartsForSelection(parts, "Select Part to Update (0 to go back)");
                    if (part_choice == 0) break;
                    if (part_choice == -1) break;

                    if (part_choice > 0) {
                        Part& partToUpdate = parts[part_choice - 1];

                        printHeader("Update Details for Part: " + partToUpdate.getName());

                        std::cout << CONTRAST_COLOR << "\n" << PADDING_STR << "--- Current Details ---\n" << RESET;
                        std::cout << PADDING_STR << " " << partToUpdate.getDisplayString() << "\n";
                        std::cout << PADDING_STR << CONTRAST_COLOR << "-----------------------\n" << RESET;
                        std::cout << CONTRAST_COLOR << PADDING_STR << "Enter new details (leave blank to keep current value):\n" << RESET;

                        std::string newCostStr, newGstStr;
                        std::cout << PADDING_STR << "New Cost: "; getline(std::cin, newCostStr);
                        std::cout << PADDING_STR << "New GST Rate (%): "; getline(std::cin, newGstStr);

                        try {
                            if (!newCostStr.empty()) {
                                double newCost = std::stod(newCostStr);
                                if (newCost < 0) {
                                    std::cout << VALIDATION_COLOR << PADDING_STR << "Cost cannot be negative. Value kept unchanged.\n" << RESET;
                                } else {
                                    partToUpdate.setCost(newCost);
                                }
                            }
                            if (!newGstStr.empty()) {
                                double newGst = std::stod(newGstStr);
                                if (newGst < 0) {
                                    std::cout << VALIDATION_COLOR << PADDING_STR << "GST rate cannot be negative. Value kept unchanged.\n" << RESET;
                                } else {
                                    partToUpdate.setGSTRate(newGst);
                                }
                            }
                            saveParts(parts);
                            std::cout << CONTRAST_COLOR << "\n" << PADDING_STR << "Part details updated successfully.\n" << RESET;
                        } catch (const std::invalid_argument& e) {
                            std::cout << VALIDATION_COLOR << "\n" << PADDING_STR << "Invalid numeric input. Update cancelled.\n" << RESET;
                        }
                        pauseScreen();
                        break;
                    }
                } while (part_choice != 0);
                break;
            }
            case 4: { 
                int part_choice;
                do {
                    part_choice = displayPartsForSelection(parts, "Select Part to DELETE (0 to go back)");
                    if (part_choice == 0) break;
                    if (part_choice == -1) break;

                    if (part_choice > 0) {
                        std::string partName = parts[part_choice - 1].getName();
                        char confirm;
                        std::cout << PADDING_STR << VALIDATION_COLOR << "Are you sure you want to delete '" << partName << "'? (y/n): " << RESET;
                        std::cin >> confirm;
                        std::cin.ignore();

                        if (tolower(confirm) == 'y') {
                            parts.erase(parts.begin() + (part_choice - 1));
                            saveParts(parts);
                            std::cout << CONTRAST_COLOR << "\n" << PADDING_STR << "Part deleted successfully.\n" << RESET;
                        } else {
                            std::cout << CONTRAST_COLOR << "\n" << PADDING_STR << "Deletion cancelled.\n" << RESET;
                        }
                        pauseScreen();
                        break;
                    }
                } while (part_choice != 0);
                break;
            }
            case 5:
                break;
            default:
                std::cout << VALIDATION_COLOR << "\n" << PADDING_STR << "Invalid choice. Please try again.\n" << RESET;
                pauseScreen();
        }
    } while (choice != 5);
}

void manageServiceTypes(std::vector<ServiceType>& serviceTypes) {
    int choice;
    do {
        printHeader("Service Type Management");
        printOptionInBox(" 1. Add New Service Type");
        printOptionInBox(" 2. View All Services");
        printOptionInBox(" 3. Update Service Details");
        printOptionInBox(" 4. Delete Service");
        printOptionInBox(" 5. Back to Admin Menu");
        std::cout << PADDING_STR << CONTRAST_COLOR << " +-----------------------------------------------------+" << RESET << "\n";
        choice = getValidatedChoice();

        switch(choice) {
            case 1: {
                printHeader("Add New Service Type");
                std::string name;
                std::cout << PADDING_STR << CONTRAST_COLOR << "Enter Service Name: " << RESET;
                getline(std::cin, name);
                
                if (name.empty()) {
                    std::cout << VALIDATION_COLOR << "\n" << PADDING_STR << "Name cannot be empty.\n" << RESET;
                } else {
                    double carRate = getValidatedNonNegativeNumericInput<double>("Enter Standard Rate for Car: ");
                    double bikeRate = getValidatedNonNegativeNumericInput<double>("Enter Standard Rate for Bike: ");
                    
                    serviceTypes.emplace_back(name, carRate, bikeRate);
                    saveServiceTypes(serviceTypes);
                    std::cout << CONTRAST_COLOR << "\n" << PADDING_STR << "Service '" << name << "' added successfully.\n" << RESET;
                }
                pauseScreen();
                break;
            }
            case 2: {
                printHeader("All Service Types");
                if (serviceTypes.empty()) {
                    printOptionInBox("No services found.");
                } else {
                    std::vector<int> widths = {25, 12, 12};
                    printTableLine(widths);
                    printRow({"Service Name", "Car Rate", "Bike Rate"}, widths);
                    printTableLine(widths);
                    for(const auto& s : serviceTypes) {
                        std::stringstream c, b;
                        c << std::fixed << std::setprecision(2) << s.getCarRate();
                        b << std::fixed << std::setprecision(2) << s.getBikeRate();
                        printRow({s.getName(), c.str(), b.str()}, widths);
                    }
                    printTableLine(widths);
                }
                pauseScreen();
                break;
            }
            case 3: {
                int s_choice;
                do {
                    s_choice = displayServiceTypesForSelection(serviceTypes, "Select Service to Update (0 to go back)");
                    if (s_choice > 0) {
                        ServiceType& st = serviceTypes[s_choice - 1];
                        printHeader("Update: " + st.getName());
                        std::cout << CONTRAST_COLOR << PADDING_STR << "Current Car Rate: " << st.getCarRate() << "\n" << RESET;
                        std::cout << CONTRAST_COLOR << PADDING_STR << "Current Bike Rate: " << st.getBikeRate() << "\n" << RESET;
                        
                        std::string newName, newCarStr, newBikeStr;
                        std::cout << PADDING_STR << "New Name (leave blank to keep): "; getline(std::cin, newName);
                        std::cout << PADDING_STR << "New Car Rate (leave blank to keep): "; getline(std::cin, newCarStr);
                        std::cout << PADDING_STR << "New Bike Rate (leave blank to keep): "; getline(std::cin, newBikeStr);
                        
                        if(!newName.empty()) st.setName(newName);
                        if(!newCarStr.empty()) {
                            try { st.setCarRate(std::stod(newCarStr)); } catch(...) {}
                        }
                        if(!newBikeStr.empty()) {
                            try { st.setBikeRate(std::stod(newBikeStr)); } catch(...) {}
                        }
                        saveServiceTypes(serviceTypes);
                        std::cout << CONTRAST_COLOR << "\n" << PADDING_STR << "Updated successfully.\n" << RESET;
                        pauseScreen();
                        break;
                    }
                } while (s_choice != 0 && s_choice != -1);
                break;
            }
            case 4: {
                int s_choice;
                do {
                    s_choice = displayServiceTypesForSelection(serviceTypes, "Select Service to DELETE (0 to go back)");
                    if (s_choice > 0) {
                        char confirm;
                        std::cout << PADDING_STR << VALIDATION_COLOR << "Delete '" << serviceTypes[s_choice-1].getName() << "'? (y/n): " << RESET;
                        std::cin >> confirm;
                        std::cin.ignore();
                        if(tolower(confirm) == 'y') {
                            serviceTypes.erase(serviceTypes.begin() + (s_choice - 1));
                            saveServiceTypes(serviceTypes);
                            std::cout << CONTRAST_COLOR << "\n" << PADDING_STR << "Deleted.\n" << RESET;
                        }
                        pauseScreen();
                        break;
                    }
                } while (s_choice != 0 && s_choice != -1);
                break;
            }
            case 5: break;
            default:
                std::cout << VALIDATION_COLOR << "\n" << PADDING_STR << "Invalid choice.\n" << RESET;
                pauseScreen();
        }
    } while (choice != 5);
}

void registerCustomer(std::vector<User>& users, std::vector<Customer>& customers) {
    printHeader("New Customer Registration");
    std::string uname, pass, name, contact, address;

    bool usernameExists;
    do {
        usernameExists = false;
        std::cout << PADDING_STR << CONTRAST_COLOR << "Choose Username (Format: Admin_123): " << RESET;
        getline(std::cin, uname);

        if (uname.empty()) {
            std::cout << VALIDATION_COLOR << PADDING_STR << "Username cannot be empty. Please try again.\n" << RESET;
            continue;
        }

        if (!isValidUsernameFormat(uname)) {
            std::cout << VALIDATION_COLOR << PADDING_STR << "Invalid username format. Must be alphanumeric (A-z, 0-9) and underscore (_).\n" << RESET;
            usernameExists = true; 
            continue;
        }


        for (const auto& user : users) {
            if (user.getUsername() == uname) {
                std::cout << VALIDATION_COLOR << PADDING_STR << "Username '" << uname << "' already taken. Please choose another.\n" << RESET;
                usernameExists = true;
                break;
            }
        }
    } while (usernameExists || uname.empty());

    std::cout << PADDING_STR << CONTRAST_COLOR << "Choose Password: " << RESET; 
    pass = getPasswordInput();
    std::cout << PADDING_STR << CONTRAST_COLOR << "Enter Full Name: " << RESET; getline(std::cin, name);
    contact = getValidatedPhoneNumber(); 
    std::cout << PADDING_STR << CONTRAST_COLOR << "Enter Address: " << RESET; getline(std::cin, address);

    if (pass.empty() || name.empty()) {
        std::cout << VALIDATION_COLOR << "\nPassword and Name cannot be empty. Registration cancelled.\n" << RESET;
    } else {
        std::string id = generateNewId("C", customers.size());
        users.emplace_back(id, uname, pass, CUSTOMER, name, contact);
        customers.emplace_back(id, name, contact, address);
        saveUsers(users);
        saveCustomers(customers);
        std::cout << CONTRAST_COLOR << "\n" << PADDING_STR << "Registration successful!\n";
        std::cout << PADDING_STR << "Your Customer ID is: " << id << ". Please use your new username/password to login.\n" << RESET;
    }
    pauseScreen();
}

// ===================================================================================
// --- USER MODULES (MENUS & ACTIONS) ---
// ===================================================================================

void adminModule(std::vector<User>& users, std::vector<Customer>& customers, 
                      std::vector<Mechanic>& mechanics, std::vector<Service>& services,
                      std::vector<Part>& parts, std::vector<Vehicle>& vehicles, std::vector<ServiceType>& serviceTypes,
                      std::vector<Message>& messages) {
    int choice;
    do {
        printHeader("Admin Dashboard"); 
        printOptionInBox(" 1. Manage Customers");
        printOptionInBox(" 2. Manage Mechanics"); 
        printOptionInBox(" 3. Manage Parts Inventory");
        printOptionInBox(" 4. Manage Service Types"); 
        printOptionInBox(" 5. Financial Reports & Messaging"); 
        printOptionInBox(" 6. Logout");
        std::cout << PADDING_STR << CONTRAST_COLOR << " +-----------------------------------------------------+" << RESET << "\n";

        choice = getValidatedChoice();

        switch (choice) {
            case 1:
                manageCustomers(users, customers, vehicles, services);
                break;
            case 2:
                manageMechanics(users, mechanics, services); 
                break;
            case 3:
                manageParts(parts);
                break;
            case 4:
                manageServiceTypes(serviceTypes); 
                break;
            case 5: 
            {
                int finChoice;
                do {
                    printHeader("Financial & Messaging Hub");
                    printOptionInBox(" 1. Financial Summary Report");
                    printOptionInBox(" 2. Manage Paid Bills (Send Thanks)");
                    printOptionInBox(" 3. Manage Unpaid Bills (Send Reminder)");
                    printOptionInBox(" 4. Back to Admin Dashboard");
                    std::cout << PADDING_STR << CONTRAST_COLOR << " +-----------------------------------------------------+" << RESET << "\n";
                    finChoice = getValidatedChoice();

                    if (finChoice == 1) { 
                        printHeader("Financial Summary");
                        double total_revenue = 0.0, total_parts_cost = 0.0, total_salaries_cost = 0.0;
                        double pending_revenue = 0.0; 

                        for (const auto& service : services) {
                            if (service.getStatus() == "Paid") { 
                                total_revenue += service.getTotalBill();
                                for(const auto& part : service.getPartsUsed()) {
                                    total_parts_cost += part.getCost(); 
                                }
                            } else if (service.getStatus() == "Billing") {
                                pending_revenue += service.getTotalBill();
                            }
                        }
                        for (const auto& mech : mechanics) {
                            total_salaries_cost += mech.getSalary();
                        }

                        double total_expenses = total_parts_cost + total_salaries_cost;
                        double total_profit = total_revenue - total_expenses;

                        std::stringstream ss_rev, ss_parts, ss_sal, ss_exp, ss_prof, ss_pend;
                        ss_rev << std::fixed << std::setprecision(2) << total_revenue;
                        ss_parts << std::fixed << std::setprecision(2) << total_parts_cost;
                        ss_sal << std::fixed << std::setprecision(2) << total_salaries_cost;
                        ss_exp << std::fixed << std::setprecision(2) << total_expenses;
                        ss_prof << std::fixed << std::setprecision(2) << total_profit;
                        ss_pend << std::fixed << std::setprecision(2) << pending_revenue;

                        printOptionInBox(" Realized Revenue (Paid)     : Rs. " + ss_rev.str());
                        printOptionInBox(" Pending Revenue (Unpaid)    : Rs. " + ss_pend.str());
                        printOptionInBox(" ---------------------------------------");
                        printOptionInBox(" Expenses: Parts Cost        : Rs. " + ss_parts.str());
                        printOptionInBox(" Expenses: Mechanic Salaries : Rs. " + ss_sal.str()); 
                        printOptionInBox(" =======================================");
                        printOptionInBox(" TOTAL EXPENSES              : Rs. " + ss_exp.str());
                        printOptionInBox(" NET PROFIT (Realized)       : Rs. " + ss_prof.str());
                        std::cout << PADDING_STR << CONTRAST_COLOR << " +-----------------------------------------------------+" << RESET << "\n";
                        pauseScreen();
                    } 
                    else if (finChoice == 2) { 
                        printHeader("Paid Bills - Send Thanks");
                        std::vector<Service*> paidServices;
                        for(auto& s : services) {
                            if(s.getStatus() == "Paid") paidServices.push_back(&s);
                        }

                        if(paidServices.empty()) {
                            std::cout << PADDING_STR << CONTRAST_COLOR << "No paid bills found.\n" << RESET;
                        } else {
                            std::vector<int> widths = {5, 12, 15, 12};
                            printTableLine(widths);
                            printRow({"No.", "Serv ID", "Cust ID", "Amount"}, widths);
                            printTableLine(widths);
                            int c=1;
                            for(auto* s : paidServices) {
                                std::stringstream amt; amt << std::fixed << std::setprecision(2) << s->getTotalBill();
                                printRow({std::to_string(c++), s->getServiceId(), s->getCustomerId(), amt.str()}, widths);
                            }
                            printTableLine(widths);

                            std::cout << PADDING_STR << "Select # to send message (0 back): ";
                            int sel = getValidatedChoice();
                            if(sel > 0 && sel <= (int)paidServices.size()) {
                                Service* s = paidServices[sel-1];
                                std::string custName = "Customer";
                                std::string custContact = "";
                                for(const auto& u : users) {
                                    if(u.getId() == s->getCustomerId()) { custName = u.getName(); custContact = u.getContact(); break; }
                                }
                                std::cout << CONTRAST_COLOR << "\n" << PADDING_STR << ">> Message Sent to " << custName << " (" << custContact << "):\n";
                                std::cout << PADDING_STR << "   \"Thanks for your payment! Please visit again.\"\n" << RESET;
                                
                                // Actually save the message
                                messages.emplace_back("ADMIN", s->getCustomerId(), "Thanks for your payment! Please visit again.");
                                saveMessages(messages);
                            }
                        }
                        pauseScreen();
                    }
                    else if (finChoice == 3) { 
                        printHeader("Unpaid Bills - Send Reminder");
                        std::vector<Service*> unpaidServices;
                        for(auto& s : services) {
                            if(s.getStatus() == "Billing") unpaidServices.push_back(&s);
                        }

                        if(unpaidServices.empty()) {
                            std::cout << PADDING_STR << CONTRAST_COLOR << "No unpaid bills found.\n" << RESET;
                        } else {
                            std::vector<int> widths = {5, 12, 15, 12};
                            printTableLine(widths);
                            printRow({"No.", "Serv ID", "Cust ID", "Amount"}, widths);
                            printTableLine(widths);
                            int c=1;
                            for(auto* s : unpaidServices) {
                                std::stringstream amt; amt << std::fixed << std::setprecision(2) << s->getTotalBill();
                                printRow({std::to_string(c++), s->getServiceId(), s->getCustomerId(), amt.str()}, widths);
                            }
                            printTableLine(widths);

                            std::cout << PADDING_STR << "Select # to send reminder (0 back): ";
                            int sel = getValidatedChoice();
                            if(sel > 0 && sel <= (int)unpaidServices.size()) {
                                Service* s = unpaidServices[sel-1];
                                std::string custName = "Customer";
                                std::string custContact = "";
                                for(const auto& u : users) {
                                    if(u.getId() == s->getCustomerId()) { custName = u.getName(); custContact = u.getContact(); break; }
                                }
                                
                                std::string date;
                                std::cout << PADDING_STR << "Enter Due Date (DD/MM/YYYY): ";
                                std::cin >> date; 
                                std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n'); 

                                std::string msg = "It's a request to pay your bill till " + date + ".";
                                std::cout << CONTRAST_COLOR << "\n" << PADDING_STR << ">> Message Sent to " << custName << " (" << custContact << "):\n";
                                std::cout << PADDING_STR << "   \"" << msg << "\"\n" << RESET;

                                // Actually save the message
                                messages.emplace_back("ADMIN", s->getCustomerId(), msg);
                                saveMessages(messages);
                            }
                        }
                        pauseScreen();
                    }

                } while (finChoice != 4);
                break;
            }
            case 6:
                std::cout << CONTRAST_COLOR << "\n" << PADDING_STR << "Logging out Admin...\n" << RESET; 
                break;
            default:
                std::cout << VALIDATION_COLOR << "\n" << PADDING_STR << "Invalid choice. Please try again.\n" << RESET;
                pauseScreen();
        }
    } while (choice != 6);
}

void updateMechanicProfile(const User& loggedInUser, std::vector<User>& users, std::vector<Mechanic>& mechanics) {
    printHeader("Update My Profile");

    User* userToUpdate = nullptr;
    Mechanic* mechToUpdate = nullptr;

    for (auto& u : users) {
        if (u.getId() == loggedInUser.getId()) {
            userToUpdate = &u;
            break;
        }
    }
    for (auto& m : mechanics) {
        if (m.getId() == loggedInUser.getId()) {
            mechToUpdate = &m;
            break;
        }
    }

    if (!userToUpdate || !mechToUpdate) {
        std::cout << VALIDATION_COLOR << PADDING_STR << "Error: Profile not found.\n" << RESET;
        pauseScreen();
        return;
    }

    std::cout << CONTRAST_COLOR << "\n" << PADDING_STR << "--- Current Details ---\n" << RESET;
    auto details = mechToUpdate->getDisplayDetails();
    for (const auto& line : details) {
        std::cout << PADDING_STR << " " << line << "\n";
    }
    
    std::cout << PADDING_STR << CONTRAST_COLOR << "---------------------------\n" << RESET;
    std::cout << PADDING_STR << "Enter 1 to Update Profile, 0 to Go Back: ";
    int action;
    while(!(std::cin >> action) || (action != 0 && action != 1)) {
        std::cin.clear(); 
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << VALIDATION_COLOR << PADDING_STR << "Invalid input. Enter 1 or 0: " << RESET;
    }
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n'); 

    if (action == 0) return; 

    std::cout << CONTRAST_COLOR << PADDING_STR << "Enter new details (leave blank to keep current):\n" << RESET;

    std::string newName, newPassword;
    std::cout << PADDING_STR << "New Name: "; getline(std::cin, newName);

    std::cout << PADDING_STR << "Update Contact Number? (y/n): ";
    char changeContact;
    std::cin >> changeContact;
    std::cin.ignore();
    std::string newContact = "";
    if (tolower(changeContact) == 'y') {
        newContact = getValidatedPhoneNumber();
    }

    std::cout << PADDING_STR << "New Password (enter to change): ";
    getline(std::cin, newPassword);

    if (!newName.empty()) { mechToUpdate->setName(newName); userToUpdate->setName(newName); }
    if (!newContact.empty()) { mechToUpdate->setContact(newContact); userToUpdate->setContact(newContact); }
    if (!newPassword.empty()) { userToUpdate->setPassword(newPassword); }

    saveUsers(users);
    saveMechanics(mechanics);
    std::cout << CONTRAST_COLOR << "\n" << PADDING_STR << "Profile updated successfully.\n" << RESET;
    pauseScreen();
}

void mechanicModule(const User& loggedInUser, std::vector<User>& users, std::vector<Customer>& customers,
                 std::vector<Mechanic>& mechanics, std::vector<Service>& services,
                 std::vector<Part>& parts, std::vector<Vehicle>& vehicles, const std::vector<ServiceType>& serviceTypes) { 
    int choice;
    do {
        printHeader("Mechanic Dashboard"); 
        std::cout << CONTRAST_COLOR << "\n" << PADDING_STR << " Welcome, " << loggedInUser.getName() << " (" << loggedInUser.getId() << ")\n\n" << RESET;
        printOptionInBox(" 1. View & Process Service Requests");
        printOptionInBox(" 2. Update Job Progress");
        printOptionInBox(" 3. Finalize Bill for a Service");
        printOptionInBox(" 4. Add New Customer (for walk-ins)");
        printOptionInBox(" 5. View My Served Customers"); 
        printOptionInBox(" 6. My Completed Jobs & Earnings"); 
        printOptionInBox(" 7. Update My Profile"); 
        printOptionInBox(" 8. Logout");
        std::cout << PADDING_STR << CONTRAST_COLOR << " +-----------------------------------------------------+" << RESET << "\n";

        choice = getValidatedChoice();

        switch (choice) {
            case 1: 
            {
                printHeader("Pending Service Requests");
                bool found = false;
                std::vector<int> widths = {5, 10, 12, 15, 10}; 
                
                std::vector<Service*> pendingServices;
                for (auto& service : services) {
                    if (service.getStatus() == "Pending") {
                        pendingServices.push_back(&service);
                        found = true;
                    }
                }

                if (!found) {
                    std::cout << PADDING_STR << CONTRAST_COLOR << "No pending service requests.\n" << RESET;
                } else {
                    printTableLine(widths);
                    printRow({"No.", "Service ID", "Cust ID", "Vehicle Reg", "Status"}, widths);
                    printTableLine(widths);
                    
                    int counter = 1;
                    for (const auto& service_ptr : pendingServices) {
                        printRow({std::to_string(counter++), service_ptr->getServiceId(), service_ptr->getCustomerId(), service_ptr->getRegNumber(), service_ptr->getStatus()}, widths);
                    }
                    printTableLine(widths);

                    std::cout << PADDING_STR << CONTRAST_COLOR << "\nEnter Request Number to accept/reject (0 to go back): " << RESET;
                    int selectNum = getValidatedChoice();

                    if (selectNum == 0) break; 

                    if (selectNum > 0 && selectNum <= (int)pendingServices.size()) {
                        Service* service = pendingServices[selectNum - 1]; 
                        
                        std::cout << PADDING_STR << CONTRAST_COLOR << "Selected Service: " << service->getServiceId() << "\n";
                        if (!service->getIssueDescription().empty()) {
                            std::cout << PADDING_STR << "Issue Description: " << service->getIssueDescription() << "\n";
                        }

                        std::cout << PADDING_STR << "1. Accept\n" << PADDING_STR << "2. Reject\n" << PADDING_STR << "Enter action (1 or 2): " << RESET;
                        int action = getValidatedChoice();
                        
                        if (action == 1) {
                            service->setStatus("In Progress");
                            service->setMechanicId(loggedInUser.getId()); 
                            std::cout << CONTRAST_COLOR << PADDING_STR << "Service " << service->getServiceId() << " accepted and is now 'In Progress'.\n" << RESET;
                        } else if (action == 2) {
                            service->setStatus("Rejected");
                            std::cout << CONTRAST_COLOR << PADDING_STR << "Service " << service->getServiceId() << " has been rejected.\n" << RESET;
                        } else {
                            std::cout << VALIDATION_COLOR << PADDING_STR << "Invalid action. Status remains Pending.\n" << RESET;
                        }
                        saveServices(services);
                    } else {
                        std::cout << VALIDATION_COLOR << PADDING_STR << "Invalid number selected.\n" << RESET;
                    }
                }
                pauseScreen();
                break;
            }
            case 2: 
            {
                  printHeader("Update Job Progress");
                  bool found = false;
                  std::vector<int> widths = {5, 10, 12, 20}; 

                  std::vector<Service*> inProgressServices;
                  for (auto& service : services) {
                      if (service.getMechanicId() == loggedInUser.getId() && (service.getStatus() == "In Progress" || service.getStatus() == "Waiting for Parts" || service.getStatus() == "Completed")) { 
                          inProgressServices.push_back(&service);
                          found = true;
                      }
                  }

                  if(!found) {
                      std::cout << PADDING_STR << CONTRAST_COLOR << "No active services assigned to you.\n" << RESET;
                  } else {
                      printTableLine(widths);
                      printRow({"No.", "Service ID", "Vehicle Reg", "Current Status"}, widths);
                      printTableLine(widths);
                      
                      int counter = 1;
                      for (const auto& service_ptr : inProgressServices) {
                          printRow({std::to_string(counter++), service_ptr->getServiceId(), service_ptr->getRegNumber(), service_ptr->getStatus()}, widths);
                      }
                      printTableLine(widths);

                      std::cout << PADDING_STR << CONTRAST_COLOR << "\nEnter Job Number to update (0 to go back): " << RESET;
                      int selectNum = getValidatedChoice();

                      if (selectNum == 0) break; 

                      if (selectNum > 0 && selectNum <= (int)inProgressServices.size()) {
                          Service* service = inProgressServices[selectNum - 1];
                          
                          std::cout << PADDING_STR << CONTRAST_COLOR << "Selected Service: " << service->getServiceId() << "\n";
                          std::cout << PADDING_STR << CONTRAST_COLOR << "Enter new status (e.g., 'Waiting for Parts', 'Completed'): " << RESET;
                          std::string newStatus;
                          getline(std::cin, newStatus);
                          service->setStatus(newStatus);
                          saveServices(services);
                          std::cout << CONTRAST_COLOR << PADDING_STR << "Status updated.\n" << RESET;
                      } else {
                          std::cout << VALIDATION_COLOR << PADDING_STR << "Invalid job number.\n" << RESET;
                      }
                  }
                  pauseScreen();
                  break;
            }
            case 3: 
            {
                printHeader("Generate Bill");
                bool found = false;
                std::vector<int> widths = {5, 10, 12, 20}; 
                std::vector<Service*> billableServices;

                for (auto& service : services) {
                    if (service.getMechanicId() == loggedInUser.getId() && 
                       (service.getStatus() != "Billing" && service.getStatus() != "Pending" && service.getStatus() != "Rejected" && service.getStatus() != "Paid")) {
                        billableServices.push_back(&service);
                        found = true;
                    }
                }
                if(!found){
                    std::cout << PADDING_STR << CONTRAST_COLOR << "No services ready for billing (must be 'Completed' or similar).\n" << RESET;
                } else {
                    printTableLine(widths);
                    printRow({"No.", "Service ID", "Vehicle Reg", "Current Status"}, widths);
                    printTableLine(widths);
                    
                    int counter = 1;
                    for (const auto& service_ptr : billableServices) {
                        printRow({std::to_string(counter++), service_ptr->getServiceId(), service_ptr->getRegNumber(), service_ptr->getStatus()}, widths);
                    }
                    printTableLine(widths);

                    std::cout << PADDING_STR << CONTRAST_COLOR << "\nEnter Job Number to generate bill for (0 to go back): " << RESET;
                    int selectNum = getValidatedChoice();

                    if (selectNum == 0) break; 

                    if (selectNum > 0 && selectNum <= (int)billableServices.size()) {
                        Service* service = billableServices[selectNum - 1]; 
                        
                        std::string vehicleType = "Car"; 
                        for(const auto& v : vehicles) {
                            if(v.getRegNumber() == service->getRegNumber()) {
                                vehicleType = v.getType();
                                break;
                            }
                        }

                        double standardRate = getStandardServiceRate(service->getIssueDescription(), vehicleType, serviceTypes);
                        service->setEstimatedCost(standardRate);
                        
                        std::cout << CONTRAST_COLOR << "\n" << PADDING_STR << "--- Billing Details ---\n" << RESET;
                        std::cout << PADDING_STR << "Vehicle Type detected: " << vehicleType << "\n";
                        std::cout << PADDING_STR << "Service Description: " << service->getIssueDescription() << "\n";
                        std::cout << PADDING_STR << "Applied Base Standard Charge: Rs. " << std::fixed << std::setprecision(2) << standardRate << "\n";

                        double labor = getValidatedNonNegativeNumericInput<double>("Enter any additional labor charges: ");
                        service->setLaborCharge(labor);

                        char addParts;
                        do {
                            std::cout << PADDING_STR << CONTRAST_COLOR << "Add a part to the bill? (y/n): " << RESET;
                            std::cin >> addParts;
                            std::cin.ignore();
                            if(tolower(addParts) == 'y'){
                                int part_choice = displayPartsForSelection(parts, "Select a Part to Add (0 to cancel)");
                                if (part_choice > 0) { 
                                    service->addPart(parts[part_choice - 1]);
                                    std::cout << CONTRAST_COLOR << PADDING_STR << parts[part_choice-1].getName() << " added.\n" << RESET;
                                } else if (part_choice == 0) {
                                    break; 
                                } else if (part_choice == -1) { 
                                    break; 
                                }
                            }
                        } while(tolower(addParts) == 'y');

                        service->calculateBill();
                        service->setStatus("Billing");
                        saveServices(services);
                        displayBill(*service);
                    } else {
                        std::cout << VALIDATION_COLOR << PADDING_STR << "Invalid job number.\n" << RESET;
                    }
                }
                pauseScreen();
                break;
            }
            case 4: 
            {
                registerCustomer(users, customers);
                break;
            }
            case 5: 
            {
                printHeader("My Served Customers");
                std::vector<std::string> servedCustIds;
                for (const auto& service : services) {
                    if (service.getMechanicId() == loggedInUser.getId()) {
                        bool exists = false;
                        for(const auto& id : servedCustIds) { if(id == service.getCustomerId()) exists = true; }
                        if(!exists) servedCustIds.push_back(service.getCustomerId());
                    }
                }

                if(servedCustIds.empty()) {
                    std::cout << PADDING_STR << CONTRAST_COLOR << "No customers served yet.\n" << RESET;
                } else {
                    std::vector<int> widths = {12, 15, 12, 25};
                    printTableLine(widths);
                    printRow({"Cust ID", "Name", "Contact", "Address"}, widths);
                    printTableLine(widths);
                    
                    for(const auto& custId : servedCustIds) {
                        for(const auto& c : customers) {
                            if(c.getId() == custId) {
                                printRow({c.getId(), c.getName(), c.getContact(), c.getAddress()}, widths);
                                break;
                            }
                        }
                    }
                    printTableLine(widths);
                }
                pauseScreen();
                break;
            }
            case 6: 
            {
                printHeader("My Completed Jobs & Earnings");
                double totalEarnings = 0.0;
                double totalCommission = 0.0;
                double myCommRate = 0.0;

                for(const auto& m : mechanics) {
                    if(m.getId() == loggedInUser.getId()) {
                        myCommRate = m.getCommissionRate();
                        break;
                    }
                }

                std::vector<int> widths = {10, 15, 12, 12};
                printTableLine(widths);
                printRow({"Serv ID", "Cust Name", "Bill Amt", "My Comm"}, widths);
                printTableLine(widths);

                bool found = false;
                for (const auto& service : services) {
                    if (service.getMechanicId() == loggedInUser.getId() && service.getStatus() == "Paid") {
                        found = true;
                        std::string custName = "Unknown";
                        for(const auto& c : customers) {
                            if(c.getId() == service.getCustomerId()) {
                                custName = c.getName();
                                break;
                            }
                        }

                        double bill = service.getTotalBill();
                        double comm = bill * (myCommRate / 100.0);
                        
                        totalEarnings += bill;
                        totalCommission += comm;

                        std::stringstream ss_bill, ss_comm;
                        ss_bill << std::fixed << std::setprecision(2) << bill;
                        ss_comm << std::fixed << std::setprecision(2) << comm;

                        printRow({service.getServiceId(), custName, ss_bill.str(), ss_comm.str()}, widths);
                    }
                }
                printTableLine(widths);

                if(!found) {
                    std::cout << PADDING_STR << CONTRAST_COLOR << "No completed (paid) jobs found.\n" << RESET;
                } else {
                    std::cout << "\n" << PADDING_STR << CONTRAST_COLOR << "Total Revenue Generated : Rs. " << std::fixed << std::setprecision(2) << totalEarnings << "\n";
                    std::cout << PADDING_STR << "Total Commission Earned : Rs. " << std::fixed << std::setprecision(2) << totalCommission << " (" << myCommRate << "%)\n" << RESET;
                }
                pauseScreen();
                break;
            }
            case 7: 
            {
                updateMechanicProfile(loggedInUser, users, mechanics);
                break;
            }
            case 8:
                std::cout << CONTRAST_COLOR << "\n" << PADDING_STR << "Logging out...\n" << RESET;
                break;
            default:
                std::cout << VALIDATION_COLOR << "\n" << PADDING_STR << "Invalid choice. Please try again.\n" << RESET;
                pauseScreen();
        }
    } while (choice != 8);
}

void updateCustomerProfile(const User& loggedInUser, std::vector<User>& users, std::vector<Customer>& customers) {
    printHeader("Update My Profile");

    User* userToUpdate = nullptr;
    Customer* customerToUpdate = nullptr;

    for (auto& u : users) {
        if (u.getId() == loggedInUser.getId()) {
            userToUpdate = &u;
            break;
        }
    }
    for (auto& c : customers) {
        if (c.getId() == loggedInUser.getId()) {
            customerToUpdate = &c;
            break;
        }
    }

    if (!userToUpdate || !customerToUpdate) {
        std::cout << VALIDATION_COLOR << PADDING_STR << "Error: Could not find your profile details.\n" << RESET;
        pauseScreen();
        return;
    }

    std::cout << CONTRAST_COLOR << "\n" << PADDING_STR << "--- Your Current Details ---\n" << RESET;
    for (const auto& line : customerToUpdate->getDisplayDetails()) {
        std::cout << PADDING_STR << " " << line << "\n";
    }
    
    std::cout << PADDING_STR << CONTRAST_COLOR << "---------------------------\n" << RESET;
    std::cout << PADDING_STR << "Enter 1 to Update Profile, 0 to Go Back: ";
    int action;
    while(!(std::cin >> action) || (action != 0 && action != 1)) {
        std::cin.clear(); 
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << VALIDATION_COLOR << PADDING_STR << "Invalid input. Enter 1 or 0: " << RESET;
    }
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n'); 

    if (action == 0) return; 

    std::cout << CONTRAST_COLOR << PADDING_STR << "Enter new details (leave blank to keep current value):\n" << RESET;

    std::string newName, newAddress, newPassword;
    std::cout << PADDING_STR << "New Name: ";
    getline(std::cin, newName);

    std::cout << PADDING_STR << "Update Contact Number? (y/n): ";
    char changeContact;
    std::cin >> changeContact;
    std::cin.ignore();
    std::string newContact = "";
    if (tolower(changeContact) == 'y') {
        newContact = getValidatedPhoneNumber();
    }

    std::cout << PADDING_STR << "New Address: ";
    getline(std::cin, newAddress);

    std::cout << PADDING_STR << "New Password (enter to change): ";
    getline(std::cin, newPassword);

    if (!newName.empty()) {
        customerToUpdate->setName(newName);
        userToUpdate->setName(newName);
    }
    if (!newContact.empty()) {
        customerToUpdate->setContact(newContact);
        userToUpdate->setContact(newContact);
    }
    if (!newAddress.empty()) {
        customerToUpdate->setAddress(newAddress);
    }
    if (!newPassword.empty()) {
        userToUpdate->setPassword(newPassword);
    }

    saveUsers(users);
    saveCustomers(customers);

    std::cout << CONTRAST_COLOR << "\n" << PADDING_STR << "Your profile has been updated successfully.\n" << RESET;
    pauseScreen();
}

void customerModule(const User& loggedInUser, std::vector<User>& users, std::vector<Customer>& customers, 
                    std::vector<Service>& services, std::vector<Vehicle>& vehicles, const std::vector<ServiceType>& serviceTypes,
                    const std::vector<Message>& messages) {
    int choice;
    do {
        printHeader("Customer Dashboard");
        std::cout << CONTRAST_COLOR << "\n" << PADDING_STR << " Welcome, " << loggedInUser.getName() << "!\n\n" << RESET;
        printOptionInBox(" 1. Book a New Service");
        printOptionInBox(" 2. Track My Services");
        printOptionInBox(" 3. View My Bills & Pay");
        printOptionInBox(" 4. Update My Profile");
        printOptionInBox(" 5. Inbox / Messages"); // NEW
        printOptionInBox(" 6. Logout");
        std::cout << PADDING_STR << CONTRAST_COLOR << " +-----------------------------------------------------+" << RESET << "\n";

        choice = getValidatedChoice();

        switch (choice) {
            case 1: 
            {
                printHeader("Book a New Service");

                std::string type;
                std::cout << PADDING_STR << CONTRAST_COLOR << "Select Vehicle Type:\n" << RESET;
                printOptionInBox(" 1. Car");
                printOptionInBox(" 2. Bike");
                printOptionInBox(" 0. Back to Dashboard");
                int typeChoice = getValidatedChoice();

                if (typeChoice == 0) break;
                if (typeChoice == 1) type = "Car";
                else if (typeChoice == 2) type = "Bike";
                else {
                    std::cout << VALIDATION_COLOR << PADDING_STR << "Invalid selection. Aborting.\n" << RESET;
                    pauseScreen();
                    break;
                }

                std::vector<std::string> carMakes = {"Maruti Suzuki", "Hyundai", "Tata Motors", "Mahindra", "Honda", "Toyota", "Kia", "Ford", "Volkswagen", "Renault", "Skoda", "MG"};
                std::vector<std::string> bikeMakes = {"Hero MotoCorp", "Honda", "TVS", "Bajaj", "Royal Enfield", "Yamaha", "Suzuki", "KTM", "Jawa", "Ather", "Ola", "Revolt"};
                std::vector<std::string>& selectedMakes = (type == "Car") ? carMakes : bikeMakes;

                std::string make;
                printHeader("Select " + type + " Manufacturer");
                for (size_t i = 0; i < selectedMakes.size(); ++i) {
                    printOptionInBox(" " + std::to_string(i + 1) + ". " + selectedMakes[i]);
                }
                printOptionInBox(" " + std::to_string(selectedMakes.size() + 1) + ". Other (Enter Manually)");
                printOptionInBox(" 0. Cancel");
                
                int makeChoice = getValidatedChoice();
                if (makeChoice == 0) break;
                
                if (makeChoice > 0 && makeChoice <= (int)selectedMakes.size()) {
                    make = selectedMakes[makeChoice - 1];
                } else if (makeChoice == (int)selectedMakes.size() + 1) {
                    std::cout << PADDING_STR << CONTRAST_COLOR << "Enter Manufacturer Name: " << RESET;
                    std::getline(std::cin >> std::ws, make); 
                } else {
                    std::cout << VALIDATION_COLOR << PADDING_STR << "Invalid selection.\n" << RESET;
                    pauseScreen();
                    break;
                }

                std::string model;
                std::cout << PADDING_STR << CONTRAST_COLOR << "Enter Vehicle Model (e.g., City, Swift): " << RESET;
                std::getline(std::cin >> std::ws, model);

                std::string reg_num;
                while(true) {
                    std::cout << PADDING_STR << CONTRAST_COLOR << "Enter Registration Number (e.g., MH12AB1234): " << RESET;
                    std::getline(std::cin, reg_num);
                    
                    if (isValidVehicleRegNumber(reg_num)) break;
                    std::cout << VALIDATION_COLOR << PADDING_STR << "Invalid Format. Use alphanumeric characters, 6-10 length.\n" << RESET;
                }

                printHeader("Select Service Type");
                std::string serviceCategory;
                
                if (serviceTypes.empty()) {
                    serviceCategory = "General Service (Default)";
                } else {
                    for (size_t i = 0; i < serviceTypes.size(); ++i) {
                        std::stringstream ss;
                        ss << serviceTypes[i].getName();
                        if (type == "Car") ss << " (~Rs. " << serviceTypes[i].getCarRate() << ")";
                        else ss << " (~Rs. " << serviceTypes[i].getBikeRate() << ")";
                        
                        printOptionInBox(" " + std::to_string(i + 1) + ". " + ss.str());
                    }
                    printOptionInBox(" 0. Cancel");

                    int servChoice = getValidatedChoice();
                    if (servChoice == 0) break;

                    if (servChoice > 0 && servChoice <= (int)serviceTypes.size()) {
                        serviceCategory = serviceTypes[servChoice - 1].getName();
                    } else {
                        std::cout << VALIDATION_COLOR << PADDING_STR << "Invalid selection.\n" << RESET;
                        pauseScreen();
                        break;
                    }
                }

                std::string detail_desc;
                std::cout << PADDING_STR << CONTRAST_COLOR << "Add specific details/issues (optional): " << RESET;
                std::getline(std::cin >> std::ws, detail_desc);
                
                std::string final_issue = "[" + serviceCategory + "] " + detail_desc;

                if (reg_num.empty() || make.empty() || model.empty()) {
                    std::cout << VALIDATION_COLOR << "\n" << PADDING_STR << "Vehicle details cannot be empty. Service not booked.\n" << RESET;
                } else {
                    std::string serviceId = generateNewId("S", services.size());
                    services.emplace_back(serviceId, loggedInUser.getId(), reg_num, "", "Pending", 0.0, final_issue); 

                    bool vehicleExists = false;
                    for(const auto& v : vehicles) {
                        if (v.getRegNumber() == reg_num) {
                            vehicleExists = true;
                            break;
                        }
                    }
                    if(!vehicleExists) {
                        vehicles.emplace_back(loggedInUser.getId(), reg_num, make, model, type);
                        saveVehicles(vehicles);
                    }

                    saveServices(services);
                    std::cout << CONTRAST_COLOR << "\n" << PADDING_STR << "Service booked successfully! Your Service ID is: " << serviceId << "\n";
                    std::cout << PADDING_STR << "A mechanic will review your request shortly.\n" << RESET; 
                }
                pauseScreen();
                break;
            }
            case 2: 
            {
                printHeader("Track My Service Requests");
                bool found = false;
                std::vector<int> widths = {10, 12, 20};

                for (const auto& service : services) {
                    if (service.getCustomerId() == loggedInUser.getId()) found = true;
                }

                if (!found) {
                    std::cout << PADDING_STR << CONTRAST_COLOR << "You have not booked any services.\n" << RESET;
                } else {
                    printTableLine(widths);
                    printRow({"Service ID", "Vehicle Reg", "Current Status"}, widths);
                    printTableLine(widths);
                    for (const auto& service : services) {
                        if (service.getCustomerId() == loggedInUser.getId()) {
                            printRow({service.getServiceId(), service.getRegNumber(), service.getStatus()}, widths);
                        }
                    }
                    printTableLine(widths);
                }
                pauseScreen();
                break;
            }
            case 3: 
            {
                while (true) {
                    printHeader("My Bills & Payments");
                    std::vector<Service*> payableServices;
                    bool found = false;
                    
                    for (auto& service : services) {
                        if (service.getCustomerId() == loggedInUser.getId() && service.getStatus() == "Billing") {
                            payableServices.push_back(&service);
                            found = true;
                        }
                    }

                    if (!found) {
                        std::cout << PADDING_STR << CONTRAST_COLOR << "No pending bills to pay.\n" << RESET;
                        pauseScreen();
                        break; 
                    } else {
                        std::vector<int> widths = {5, 12, 15, 12, 15};
                        printTableLine(widths);
                        printRow({"No.", "Service ID", "Vehicle Reg", "Amount", "Status"}, widths);
                        printTableLine(widths);

                        int counter = 1;
                        for (const auto& s : payableServices) {
                            std::stringstream ss_amt;
                            ss_amt << std::fixed << std::setprecision(2) << s->getTotalBill();
                            printRow({std::to_string(counter++), s->getServiceId(), s->getRegNumber(), "Rs." + ss_amt.str(), s->getStatus()}, widths);
                        }
                        printTableLine(widths);

                        std::cout << PADDING_STR << CONTRAST_COLOR << "\nEnter Bill Number to view details & pay (0 to go back): " << RESET;
                        int selectNum = getValidatedChoice();

                        if (selectNum == 0) break; 

                        if (selectNum > 0 && selectNum <= (int)payableServices.size()) {
                            Service* selectedService = payableServices[selectNum - 1];
                            displayBill(*selectedService);

                            std::cout << "\n" << PADDING_STR << CONTRAST_COLOR << "Proceed to Pay Rs. " << std::fixed << std::setprecision(2) << selectedService->getTotalBill() << "? (y/n): " << RESET;
                            char payChoice;
                            std::cin >> payChoice;
                            std::cin.ignore();

                            if (tolower(payChoice) == 'y') {
                                selectedService->setStatus("Paid");
                                saveServices(services);
                                std::cout << "\n" << PADDING_STR << CONTRAST_COLOR << "Payment Successful! Thank you.\n" << RESET;
                                pauseScreen(); 
                            } else {
                                std::cout << "\n" << PADDING_STR << VALIDATION_COLOR << "Payment Cancelled.\n" << RESET;
                                pauseScreen();
                            }
                        } else {
                            std::cout << VALIDATION_COLOR << "\n" << PADDING_STR << "Invalid selection.\n" << RESET;
                            pauseScreen();
                        }
                    }
                }
                break;
            }
            case 4: 
                updateCustomerProfile(loggedInUser, users, customers);
                break;
            case 5: // Inbox / Messages (New Functionality)
            {
                printHeader("My Inbox / Messages");
                bool found = false;
                std::vector<int> widths = {12, 10, 30}; // Date, Sender, Message
                
                // Collect messages for this user
                std::vector<Message> myMessages;
                for(const auto& m : messages) {
                    if(m.getReceiverId() == loggedInUser.getId()) {
                        myMessages.push_back(m);
                        found = true;
                    }
                }

                if(!found) {
                    std::cout << PADDING_STR << CONTRAST_COLOR << "No new messages.\n" << RESET;
                } else {
                    printTableLine(widths);
                    printRow({"Date", "From", "Message"}, widths);
                    printTableLine(widths);

                    // Display newest first (simple reverse iteration if file appends)
                    for(auto it = myMessages.rbegin(); it != myMessages.rend(); ++it) {
                        printRow({it->getTimestamp(), it->getSenderId(), it->getContent()}, widths);
                    }
                    printTableLine(widths);
                }
                pauseScreen();
                break;
            }
            case 6: 
                std::cout << CONTRAST_COLOR << "\n" << PADDING_STR << "Logging out...\n" << RESET;
                break;
            default:
                std::cout << VALIDATION_COLOR << "\n" << PADDING_STR << "Invalid choice. Please try again.\n" << RESET;
                pauseScreen();
        }
    } while (choice != 6);
}

// ===================================================================================
// --- MAIN PROGRAM ---
// ===================================================================================

int main() {
    std::vector<User> users = loadUsers();
    std::vector<Customer> customers = loadCustomers();
    std::vector<Mechanic> mechanics = loadMechanics(); 
    std::vector<Vehicle> vehicles = loadVehicles();
    std::vector<Service> services = loadServices();
    std::vector<Part> parts = loadParts();
    std::vector<ServiceType> serviceTypes = loadServiceTypes(); 
    std::vector<Message> messages = loadMessages(); // Load messages

    // --- First-time setup if no users exist ---
    if (users.empty()) {
        std::cout << CONTRAST_COLOR << PADDING_STR << "First time setup: Creating default accounts...\n" << RESET;
        
        users.emplace_back("A01", "admin_123", "admin123", ADMIN, "Default Admin", "N/A"); 
        users.emplace_back("M1", "mechanic", "mechanic", MECHANIC, "John Mechanic", "7777777777"); 
        users.emplace_back("C1", "cust", "cust", CUSTOMER, "John Doe", "8888888888");

        mechanics.emplace_back("M1", "John Mechanic", "7777777777", 50000.0, 10.0); 
        customers.emplace_back("C1", "John Doe", "8888888888", "123 Main St");

        parts.emplace_back("Engine Oil", 500.0, 18.0);
        parts.emplace_back("Brake Pads", 1200.0, 28.0);
        parts.emplace_back("Air Filter", 350.0, 12.0);

        saveUsers(users);
        saveMechanics(mechanics); 
        saveCustomers(customers);
        saveParts(parts);
        
        std::cout << CONTRAST_COLOR << PADDING_STR << "Admin account created (Username: admin_123, Password: admin123).\n" << RESET;
    }

    if (serviceTypes.empty()) {
        serviceTypes.emplace_back("General Service", 3500.0, 800.0);
        serviceTypes.emplace_back("Oil Change & Filters", 1200.0, 400.0);
        serviceTypes.emplace_back("Engine Work / Repair", 8000.0, 3000.0);
        serviceTypes.emplace_back("Brake Maintenance", 1500.0, 400.0);
        serviceTypes.emplace_back("Tyre & Wheel Alignment", 800.0, 200.0);
        serviceTypes.emplace_back("Battery Replacement", 500.0, 200.0);
        serviceTypes.emplace_back("Denting & Painting", 4000.0, 1500.0);
        serviceTypes.emplace_back("Washing & Cleaning", 600.0, 200.0);
        saveServiceTypes(serviceTypes);
    }

    int choice;
    do {
        printHeader("Main Menu");
        printOptionInBox(" 1. Login as Admin"); 
        printOptionInBox(" 2. Login as Mechanic"); 
        printOptionInBox(" 3. Customer Login / Register");
        printOptionInBox(" 4. Exit");
        std::cout << PADDING_STR << CONTRAST_COLOR << " +-----------------------------------------------------+" << RESET << "\n";

        choice = getValidatedChoice();

        if (choice == 1 || choice == 2) {
            std::string username, password;
            std::cout << PADDING_STR << CONTRAST_COLOR << "Enter Username: " << RESET;
            getline(std::cin, username);
            std::cout << PADDING_STR << CONTRAST_COLOR << "Enter Password: " << RESET;
            password = getPasswordInput(); 

            bool loginSuccess = false;
            User loggedInUser;
            Role targetRole = (choice == 1) ? ADMIN : MECHANIC; 

            for (const auto& user : users) {
                if (user.getUsername() == username && user.getPassword() == password && user.getRole() == targetRole) {
                    if (user.getRole() == MECHANIC) { 
                        for (const auto& mech : mechanics) {
                            if (mech.getId() == user.getId()) {
                                loggedInUser = User(mech.getId(), user.getUsername(), user.getPassword(), mech.getRole(), mech.getName(), mech.getContact());
                                loginSuccess = true;
                                break;
                            }
                        }
                    } else { 
                        loggedInUser = user;
                        loginSuccess = true;
                    }
                    if (loginSuccess) break;
                }
            }

            if (loginSuccess) {
                std::cout << CONTRAST_COLOR << "\n" << PADDING_STR << "Login successful! Redirecting...\n" << RESET;
                if (loggedInUser.getRole() == ADMIN) {
                    adminModule(users, customers, mechanics, services, parts, vehicles, serviceTypes, messages); 
                } else { 
                    mechanicModule(loggedInUser, users, customers, mechanics, services, parts, vehicles, serviceTypes); 
                }
            } else {
                std::cout << VALIDATION_COLOR << "\n" << PADDING_STR << "Invalid credentials or wrong user type selected.\n" << RESET;
                pauseScreen();
            }
        }
        else if (choice == 3) {
            std::string username;
            std::cout << PADDING_STR << CONTRAST_COLOR << "Enter Customer Username: " << RESET;
            getline(std::cin, username);

            bool userFound = false;
            for (const auto& user : users) {
                if (user.getUsername() == username && user.getRole() == CUSTOMER) {
                    userFound = true;
                    break;
                }
            }

            if (userFound) {
                std::string password;
                std::cout << PADDING_STR << CONTRAST_COLOR << "Enter Password: " << RESET;
                password = getPasswordInput(); 

                bool loginSuccess = false;
                User loggedInUser;

                for (const auto& user : users) {
                    if (user.getUsername() == username && user.getPassword() == password && user.getRole() == CUSTOMER) {
                        for (const auto& cust : customers) {
                            if (cust.getId() == user.getId()) {
                                loggedInUser = User(cust.getId(), user.getUsername(), user.getPassword(), cust.getRole(), cust.getName(), cust.getContact());
                                loginSuccess = true;
                                break;
                            }
                        }
                        if (loginSuccess) break;
                    }
                }

                if (loginSuccess) {
                    std::cout << CONTRAST_COLOR << "\n" << PADDING_STR << "Login successful! Redirecting...\n" << RESET;
                    customerModule(loggedInUser, users, customers, services, vehicles, serviceTypes, messages);
                } else {
                    std::cout << VALIDATION_COLOR << "\n" << PADDING_STR << "Incorrect password.\n" << RESET;
                    pauseScreen();
                }
            } else {
                std::cout << VALIDATION_COLOR << "\n" << PADDING_STR << "Username '" << username << "' not found.\n" << RESET;
                std::cout << PADDING_STR << CONTRAST_COLOR << "Would you like to register a new account? (y/n): " << RESET;
                char regChoice;
                std::cin >> regChoice;
                std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n'); 

                if (tolower(regChoice) == 'y') {
                    registerCustomer(users, customers);
                }
            }
        }
        else if (choice == 4) {
            std::cout << CONTRAST_COLOR << "\n" << PADDING_STR << "Exiting program. Goodbye!\n" << RESET;
        }
        else {
            std::cout << VALIDATION_COLOR << "\n" << PADDING_STR << "Invalid choice. Please select from the menu.\n" << RESET;
            pauseScreen();
        }
    } while (choice != 4);

    return 0;
}
