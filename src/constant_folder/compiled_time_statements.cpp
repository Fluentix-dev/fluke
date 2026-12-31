#include "compiled_time_statements.hpp"
namespace fluke {
    CompiledTimeBlockStatement::CompiledTimeBlockStatement(const Position &start, const Position &end, std::vector<std::shared_ptr<CompiledTimeNode>> &body) : CompiledTimeNode(start, end, CompiledTimeNodeType::BLOCK_STATEMENT), body_(body) {}
    std::vector<std::shared_ptr<CompiledTimeNode>>& CompiledTimeBlockStatement::body() {
        return this->body_;
    }
}