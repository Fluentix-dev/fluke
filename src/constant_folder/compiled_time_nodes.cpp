#include "compiled_time_nodes.hpp"
namespace fluke {
    CompiledTimeNode::CompiledTimeNode(const Position &start, const Position &end, const CompiledTimeNodeType type) : start_(start), end_(end), type_(type) {}
    const Position& CompiledTimeNode::start() const {
        return this->start_;
    }

    const Position& CompiledTimeNode::end() const {
        return this->end_;
    }

    CompiledTimeNodeType CompiledTimeNode::type() const {
        return this->type_;
    }

    CompiledTimeExpression::CompiledTimeExpression(const Position &start, const Position &end, const CompiledTimeNodeType type) : CompiledTimeNode(start, end, type) {}
}
