#include <iostream>
#include <vector>
#include <string>
#include <fstream>
#include <sstream>
#include <stdexcept>

// --- I. CORE TEMPLATE AND STATIC MEMBERS ---

// Template Class for managing collections of objects (items in the vault)
template <typename T>
class VaultRepository {
private:
    std::vector<T*> items;
public:
    // Destructor (handles dynamic memory cleanup)
    ~VaultRepository() {
        for (T* item : items) {
            delete item; // Dynamic Memory Allocation: Use delete operator
        }
    }
    void add(T* item) { items.push_back(item); }
    const std::vector<T*>& getItems() const { return items; }
};

// --- II. INHERITANCE AND ABSTRACT/VIRTUAL BASE CLASS SETUP ---

// Abstract Base Class (VIRTUAL base for the diamond problem)
class Asset {
protected:
    std::string name;
    int assetId;
    static int nextId; // Static data member
public:
    Asset(const std::string& n) : name(n), assetId(nextId++) {}
    virtual ~Asset() {}

    // Pure Virtual Function (makes Asset abstract)
    virtual void displayDetails() const = 0;

    // Const Member Function
    std::string getName() const { return name; }
    int getId() const { return assetId; }
};

int Asset::nextId = 5001; // Static member initialization

// Intermediate Base Class 1: Credentials
class Credential : virtual public Asset {
protected:
    std::string username;
public:
    Credential(const std::string& n, const std::string& u)
        : Asset(n), username(u) {}

    // Function Overloading (simple search/lookup)
    void lookup(const std::string& u) const {
        if (u == username) {
            std::cout << "\nFound username: " << username << " for asset: " << getName();
        } else {
            std::cout << "\nUsername mismatch.";
        }
    }
};

// Intermediate Base Class 2: PhysicalItem
class PhysicalItem : virtual public Asset {
protected:
    std::string location;
public:
    PhysicalItem(const std::string& n, const std::string& l)
        : Asset(n), location(l) {}
};

// --- III. MULTIPLE INHERITANCE & CONCRETE CLASS ---

// Represents an encrypted physical device (e.g., a secured hard drive)
class EncryptedDevice : public Credential, public PhysicalItem {
private:
    std::string encryptionKey;
public:
    // Constructor uses initialization list and 'this' pointer
    EncryptedDevice(const std::string& n, const std::string& u, const std::string& l, const std::string& key)
        : Asset(n), Credential(n, u), PhysicalItem(n, l) // Virtual Base Class handles Asset construction
    {
        this->encryptionKey = key; // Using this pointer
        
        // ***** FIX 1: Corrected function call *****
        // Called getId() directly, not Asset::getId()
        std::cout << "DEBUG: Device '" << n << "' created with ID " << getId() << std::endl;
    }

    // Function Overriding & Dynamic Binding
    void displayDetails() const override {
        std::cout << "\n--- Encrypted Device ---\n";
        std::cout << "ID: " << getId() << ", Name: " << getName() << "\n";
        std::cout << "User: " << username << ", Key: " << encryptionKey << "\n";
        std::cout << "Location: " << location << "\n";
    }
};

// --- IV. OPERATOR OVERLOADING & FRIEND FUNCTION ---

class User {
private:
    std::string userPass;
public:
    User(const std::string& p) : userPass(p) {}

    // Function Overloading (for access check)
    bool checkAccess(const std::string& p) const { // <-- Made const
        return p == userPass;
    }

    // ***** FIX 2: Corrected ambiguous overload call *****
    bool checkAccess(const std::string& p, bool verbose = false) const { // <-- Made const
        bool result = (p == userPass); // Re-check logic directly
        if (verbose) {
            std::cout << (result ? "Access granted." : "Access denied.");
        }
        return result;
    }

    // Operator Overloading: Overload '==' to compare users by password
    bool operator==(const User& other) const {
        return this->userPass == other.userPass;
    }

    // Friend Function (granting special access for system log)
    friend void logUserActivity(const User& u, const std::string& activity);
};

// Friend Function Definition
void logUserActivity(const User& u, const std::string& activity) {
    std::cout << "[LOG] User with password hash '" << u.userPass.substr(0, 3) << "...' performed: " << activity << std::endl;
}


// --- V. FILE HANDLING & EXCEPTION HANDLING ---

void saveInventory(const VaultRepository<Asset>& repo) {
    std::ofstream file("vault_data.txt"); // Stream class
    if (!file.is_open()) {
        throw std::runtime_error("Error opening file for saving!"); // Exception Handling
    }

    file << "INVENTORY_COUNT:" << repo.getItems().size() << "\n";
    // In a real project, we would serialize all item data here
    file.close();
    logUserActivity(User("masterkey"), "Saved inventory data.");
}

// --- VI. MAIN EXECUTION ---

int main() {
    std::cout << "===== Secure Vault and Inventory System =====" << std::endl;

    // 1. Dynamic Memory Allocation and Static/Template Use
    VaultRepository<Asset> vault;

    // Dynamic Memory Allocation using 'new'
    Asset* device1 = new EncryptedDevice("Backup-Drive-1", "admin@vault", "Server-Rack-1A", "Key-XYZ-789");
    Asset* device2 = new EncryptedDevice("Password-List-Vault", "guest", "Local-PC", "Key-PQR-123");

    vault.add(device1);
    vault.add(device2);

    // 2. Polymorphism (Dynamic Binding)
    std::cout << "\n--- Displaying Inventory (Polymorphism) ---\n";
    for (const auto& item : vault.getItems()) {
        item->displayDetails(); // Calls EncryptedDevice::displayDetails()
    }

    // 3. Function/Operator Overloading and Default Arguments
    User masterUser("masterkey");
    User checkUser("masterkey");

    std::cout << "\n--- Access and Overloading Demo ---\n";
    if (masterUser == checkUser) { // Operator Overloading
        std::cout << "Users are identical (via operator==).\n";
    }
    masterUser.checkAccess("masterkey", true); // Function with Default Argument

    // 4. Friend Function and Exception Handling
    try {
        logUserActivity(masterUser, "Checked user access."); // Friend Function call
        saveInventory(vault); // File Handling & Exception Handling
    } catch (const std::runtime_error& e) {
        std::cerr << "SYSTEM ERROR: " << e.what() << std::endl;
    }

    // Destructor of VaultRepository is called here, automatically cleaning up
    // device1 and device2 via the 'delete' operator.
    std::cout << "\n===== System Shutting Down (Memory Cleaned) =====\n";
    return 0;
}