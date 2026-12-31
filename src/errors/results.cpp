#include "results.hpp"
#include "errors.hpp"
#include "../lexer/tokens.hpp"
#include "../parser/nodes.hpp"
#include "../parser/statements.hpp"
#include "../parser/types.hpp"
#include "../constant_folder/compiled_time_nodes.hpp"
#include "../constant_folder/compiled_time_statements.hpp"
#include <vector>
#include <memory>
namespace fluke {
    template<typename T>
    Result<T>::Result(const T &result, const Error &error) : result_(result), error_(error) {}

    template<typename T>
    const T& Result<T>::result() const {
        return this->result_;
    }

    template<typename T>
    const Error& Result<T>::error() const {
        return this->error_;
    }

    template struct Result<std::vector<Token>>;
    template struct Result<std::shared_ptr<Statement>>;
    template struct Result<std::shared_ptr<Expression>>;
    template struct Result<std::shared_ptr<BlockStatement>>;
    template struct Result<std::shared_ptr<Type>>;
    template struct Result<std::string>;
    template struct Result<std::shared_ptr<CompiledTimeNode>>;
    template struct Result<std::shared_ptr<CompiledTimeBlockStatement>>;
    template struct Result<std::shared_ptr<CompiledTimeExpression>>;
}
