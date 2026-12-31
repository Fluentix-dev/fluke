#pragma once
#include "compiled_time_nodes.hpp"
#include <vector>
#include <memory>
namespace fluke {
    struct CompiledTimeBlockStatement : public CompiledTimeNode {
    public:
        CompiledTimeBlockStatement(const Position &start, const Position &end, std::vector<std::shared_ptr<CompiledTimeNode>> &body);
        std::vector<std::shared_ptr<CompiledTimeNode>>& body();
    private:
        std::vector<std::shared_ptr<CompiledTimeNode>> body_;
    };
}