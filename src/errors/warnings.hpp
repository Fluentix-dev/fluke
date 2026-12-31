#pragma once
#include "../positions/positions.hpp"
#include <string>
namespace fluke {
    struct Warning {
    public:
        Warning(const Position &start, const Position &end, const std::string &type, const std::string &details);
        const Position& start() const;
        const Position& end() const;
        const std::string& type() const;
        const std::string& details() const;
        void display_warning() const;
    private:
        Position start_;
        Position end_;
        std::string type_;
        std::string details_;
    };
};
