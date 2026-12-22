#pragma once
#include <string>

struct Item {
    int id = 0;
    std::string name;
    std::string category;
    std::string type;        // Lost or Found
    std::string location;
    std::string date;
    std::string description;
    std::string status = "Available";
    int priority = 1;        // 1 = Normal, 2 = High, 3 = Urgent
    std::string videoPath;  // Relative path to optional video evidence for Found items
};

struct Claim {
    int claimId = 0;
    int itemId = 0;
    std::string claimant;
    std::string details;
    std::string status = "Pending";
};
