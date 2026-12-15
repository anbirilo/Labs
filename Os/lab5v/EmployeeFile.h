#pragma once

#include "Common.h"
#include <iostream>
#include <fstream>
#include <string>
#include <unordered_map>
#include <stdexcept>
#include <cstring>

using MapIndexesOfEmployees = std::unordered_map<int, std::size_t>;

MapIndexesOfEmployees createEmployeeFile(const std::string& filename, int count) {
    std::ofstream file(filename, std::ios::binary);

    if (!file) {
        throw std::runtime_error("Cannot create file");
    }

    MapIndexesOfEmployees index;

    for (int i = 0; i < count; ++i) {
        employee emp{};
        std::string name;
        
        std::cout << "\nEmployee " << i + 1 << '\n';
        std::cout << "ID: ";
        std::cin >> emp.id;
        if (!std::cin) {
            throw std::runtime_error("Invalid input");
        }

        if (index.contains(emp.id)) {
            std::cout << "ID already exists!\n";
            --i;
            continue;
        }

        std::cout << "Name: ";
        std::cin >> name;

        if (name.size() >= sizeof(emp.name)) {
            std::cout << "Name is too long!\n";
            --i;
            continue;
        }

        std::strcpy(emp.name, name.c_str());

        std::cout << "Hours: ";
        std::cin >> emp.hours;

        if (!std::cin) {
            throw std::runtime_error("Invalid input");
        }

        file.write(reinterpret_cast<const char*>(&emp), sizeof(employee));

        if (!file) {
            throw std::runtime_error("Write error");
        }

        index.emplace(emp.id, i);
    }

    return index;
}

void printEmployeeFile(const std::string& filename) {
    std::ifstream file(filename, std::ios::binary);

    if (!file) {
        throw std::runtime_error("Cannot open file");
    }

    employee emp{};

    while (file.read(reinterpret_cast<char*>(&emp), sizeof(employee))) {
        printEmployee(emp);
    }
}

employee readEmployee(const std::string& filename, std::size_t position) {
    std::ifstream file(filename, std::ios::binary);

    if (!file) {
        throw std::runtime_error("Cannot open file");
    }

    file.seekg(position * sizeof(employee), std::ios::beg);

    employee emp{};

    file.read(reinterpret_cast<char*>(&emp), sizeof(employee));

    if (!file) {
        throw std::runtime_error("Read error");
    }

    return emp;
}

void writeEmployee(const std::string& filename, std::size_t position, const employee& emp) {
    std::fstream file(filename, std::ios::binary | std::ios::in | std::ios::out);

    if (!file) {
        throw std::runtime_error("Cannot open file");
    }

    file.seekp(position * sizeof(employee), std::ios::beg);

    file.write(reinterpret_cast<const char*>(&emp), sizeof(employee));
    file.flush();

    if (!file) {
        throw std::runtime_error("Write error");
    }
}