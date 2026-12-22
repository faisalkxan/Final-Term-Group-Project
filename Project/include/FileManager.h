#pragma once
#include "Item.h"
#include <fstream>
#include <sstream>
#include <vector>
#include <string>

class FileManager {
    static std::string clean(std::string s) {
        for (char& c : s) if (c == '|') c = '/';
        return s;
    }
public:
    static bool saveItems(const std::string& path, const std::vector<Item>& items) {
        std::ofstream out(path);
        if (!out) return false;
        for (const auto& i : items)
            out << i.id << '|' << clean(i.name) << '|' << clean(i.category) << '|'
                << clean(i.type) << '|' << clean(i.location) << '|' << clean(i.date) << '|'
                << clean(i.description) << '|' << clean(i.status) << '|' << i.priority
                << '|' << clean(i.videoPath) << '\n';
        return true;
    }
    static std::vector<Item> loadItems(const std::string& path) {
        std::vector<Item> items;
        std::ifstream in(path);
        std::string line;
        while (std::getline(in, line)) {
            std::stringstream ss(line); std::string part; std::vector<std::string> p;
            while (std::getline(ss, part, '|')) p.push_back(part);
            if (p.size() < 9) continue;
            try {
                Item i; i.id = std::stoi(p[0]); i.name=p[1]; i.category=p[2];
                i.type=p[3]; i.location=p[4]; i.date=p[5]; i.description=p[6];
                i.status=p[7]; i.priority=std::stoi(p[8]);
                if (p.size() >= 10) i.videoPath=p[9];
                items.push_back(i);
            } catch (...) {}
        }
        return items;
    }
    static bool saveClaims(const std::string& path, const std::vector<Claim>& claims) {
        std::ofstream out(path);
        if (!out) return false;
        for (const auto& c : claims)
            out << c.claimId << '|' << c.itemId << '|' << clean(c.claimant) << '|'
                << clean(c.details) << '|' << c.status << '\n';
        return true;
    }
    static std::vector<Claim> loadClaims(const std::string& path) {
        std::vector<Claim> claims;
        std::ifstream in(path); std::string line;
        while (std::getline(in,line)) {
            std::stringstream ss(line); std::string part; std::vector<std::string> p;
            while (std::getline(ss,part,'|')) p.push_back(part);
            if (p.size() < 5) continue;
            try {
                Claim c; c.claimId=std::stoi(p[0]); c.itemId=std::stoi(p[1]);
                c.claimant=p[2]; c.details=p[3]; c.status=p[4]; claims.push_back(c);
            } catch (...) {}
        }
        return claims;
    }
};
