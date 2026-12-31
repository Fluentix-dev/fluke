#include "nodes.hpp"
#include "../positions/positions.hpp"
namespace fluke {
    Statement::Statement(const Position &start, const Position &end, const NodeType type) : start_(start), end_(end), type_(type) {}
    const Position& Statement::start() const {
        return this->start_;
    }

    const Position& Statement::end() const {
        return this->end_;  
    }

    NodeType Statement::type() const {
        return this->type_;
    }

    void Statement::adjust_position(const Position &start, const Position &end) {
        this->start_ = start;
        this->end_ = end;
    }

    Expression::Expression(const Position &start, const Position &end, const NodeType type) : Statement(start, end, type) {}
}
