#include "errors/results.hpp"
#include "errors/warnings.hpp"
#include "lexer/lexer.hpp"
#include "lexer/tokens.hpp"
#include "parser/nodes.hpp"
#include "parser/parser.hpp"
#include "parser/statements.hpp"
#include "parser/expressions.hpp"
#include "parser/types.hpp"
#include "positions/positions.hpp"
#include "typechecker/typechecker.hpp"
#include "errors/errors.hpp"
#include "constant_folder/constant_folder.hpp"
#include "constant_folder/compiled_time_expressions.hpp"
#include <algorithm>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>
#include <memory>

void debug_type(const std::shared_ptr<fluke::Type> &type) {
    switch (type->type()) {
        case fluke::TypeType::IDENTIFIER: {
            const std::shared_ptr<fluke::IdentifierType> identifier_type = std::static_pointer_cast<fluke::IdentifierType>(type);
            std::cout << identifier_type->type_name();
            break;
        } default:
            std::cout << "fuck you it broke again hahahahaha\n";
    }
}

void debug_expr(const std::shared_ptr<fluke::Expression> &expr) {
    if (expr == nullptr) {
        std::cout << "NULLPTR";
        return;
    }

    switch (expr->type()) {
        case fluke::NodeType::BINARY_EXPRESSION: {
            const std::shared_ptr<fluke::BinaryExpression> binary_expression = std::static_pointer_cast<fluke::BinaryExpression>(expr);
            std::cout << "(";
            debug_expr(binary_expression->lhs());
            std::cout << " " << binary_expression->op() << " ";
            debug_expr(binary_expression->rhs());
            std::cout << ")";
            break;
        } case fluke::NodeType::UNARY_EXPRESSION: {
            const std::shared_ptr<fluke::UnaryExpression> unary_expression = std::static_pointer_cast<fluke::UnaryExpression>(expr);
            std::cout << unary_expression->op() << "(";
            debug_expr(unary_expression->value());
            std::cout << ")";
            break;
        } case fluke::NodeType::INT_EXPRESSION: {
            const std::shared_ptr<fluke::IntExpression> int_expression = std::static_pointer_cast<fluke::IntExpression>(expr);
            std::cout << int_expression->value();
            break;
        } case fluke::NodeType::FLOAT_EXPRESSION: {
            const std::shared_ptr<fluke::FloatExpression> float_expression = std::static_pointer_cast<fluke::FloatExpression>(expr);
            std::cout << float_expression->value();
            break;
        } case fluke::NodeType::IDENTIFIER_EXPRESSION: {
            const std::shared_ptr<fluke::IdentifierExpression> identifier_expression = std::static_pointer_cast<fluke::IdentifierExpression>(expr);
            std::cout << identifier_expression->symbol();
            break;
        } case fluke::NodeType::BOOLEAN_EXPRESSION: {
            const std::shared_ptr<fluke::BooleanExpression> boolean_expression = std::static_pointer_cast<fluke::BooleanExpression>(expr);
            std::cout << (boolean_expression->value() ? "true" : "false");
            break;
        } default:
            std::cout << "fuck you it broke hahahahhaha\n";
            break;
    }
}

void debug_stmt(const std::shared_ptr<fluke::Statement> &stmt, const size_t indentation = 0) {
    for (size_t i = 0; i < indentation; i++) {
        std::cout << "    ";
    }

    switch (stmt->type()) {
        case fluke::NodeType::BLOCK_STATEMENT: {
            const std::shared_ptr<fluke::BlockStatement> block_statement = std::static_pointer_cast<fluke::BlockStatement>(stmt);
            std::cout << "(BLOCK STATEMENT, len=" << block_statement->body().size() << ") {\n";
            for (const std::shared_ptr<fluke::Statement> &line : block_statement->body()) {
                debug_stmt(line, indentation+1);
                std::cout << "\n";
            }

            for (size_t i = 0; i < indentation; i++) {
                std::cout << "    ";
            }
            
            std::cout << "}";
            break;
        } case fluke::NodeType::NORMAL_VARIABLE_DECLARATION_STATEMENT: {
            const std::shared_ptr<fluke::NormalVariableDeclaration> normal_variable_declaration = std::static_pointer_cast<fluke::NormalVariableDeclaration>(stmt);
            std::cout << "LET " << normal_variable_declaration->var_name() << ": ";
            debug_type(normal_variable_declaration->var_type());
            std::cout << " = ";
            debug_expr(normal_variable_declaration->value());
            break;
        } case fluke::NodeType::VARIABLE_DECLARATION_WITH_EXPRESSION_CONDITION_STATEMENT: {
            const std::shared_ptr<fluke::VariableDeclarationWithExpressionCondition> variable_declaration_with_expression_condition = std::static_pointer_cast<fluke::VariableDeclarationWithExpressionCondition>(stmt);
            std::cout << "LET " << variable_declaration_with_expression_condition->var_name() << ": ";
            debug_type(variable_declaration_with_expression_condition->var_type());
            std::cout << " WHERE ";
            debug_expr(variable_declaration_with_expression_condition->condition());
            std::cout << " := ";
            debug_expr(variable_declaration_with_expression_condition->value());
            break;
        } case fluke::NodeType::IF_ELSE_STATEMENT: {
            const std::shared_ptr<fluke::IfElseStatement> if_else_statement = std::static_pointer_cast<fluke::IfElseStatement>(stmt);
            std::cout << "IF ";
            debug_expr(if_else_statement->condition());
            std::cout << "\n";
            debug_stmt(if_else_statement->body(), indentation+1);
            if (if_else_statement->else_body() != nullptr) {
                std::cout << "\n";
                for (size_t i = 0; i < indentation; i++) {
                    std::cout << "    ";
                }

                std::cout << "ELSE\n";
                debug_stmt(if_else_statement->else_body(), indentation+1);
            }

            break;
        } case fluke::NodeType::WHILE_STATEMENT: {
            const std::shared_ptr<fluke::WhileStatement> while_statement = std::static_pointer_cast<fluke::WhileStatement>(stmt);
            std::cout << "WHILE ";
            debug_expr(while_statement->condition());
            std::cout << "\n";
            debug_stmt(while_statement->body(), indentation+1);
            break;
        } case fluke::NodeType::BREAK_STATEMENT:
            std::cout << "BREAK";
            break;
        case fluke::NodeType::CONTINUE_STATEMENT:
            std::cout << "CONTINUE";
            break;
        case fluke::NodeType::FOREVER_STATEMENT: {
            const std::shared_ptr<fluke::ForeverStatement> forever = std::static_pointer_cast<fluke::ForeverStatement>(stmt);
            std::cout << "FOREVER\n";
            if (forever->body() == nullptr) std::cout << "cooked";
            else debug_stmt(forever->body(), indentation+1);
            break;
        } case fluke::NodeType::ASSIGNMENT_STATEMENT: {
            const std::shared_ptr<fluke::AssignmentStatement> assignment = std::static_pointer_cast<fluke::AssignmentStatement>(stmt);
            debug_expr(assignment->assigner());
            std::cout << " = ";
            debug_expr(assignment->assignee());
            break;
        } default: {
            const std::shared_ptr<fluke::Expression> expr = std::dynamic_pointer_cast<fluke::Expression>(stmt);
            if (expr) {
                debug_expr(expr);
            } else {
                std::cout << "unimplemented node " << static_cast<int>(stmt->type());
            }
        }
    }
}

void debug_constant_folder_expr(const std::shared_ptr<fluke::CompiledTimeExpression> &expr) {
    if (expr == nullptr) {
        std::cout << "NULLPTR";
        return;
    }

    switch (expr->type()) {
        case fluke::CompiledTimeNodeType::BINARY_EXPRESSION: {
            const std::shared_ptr<fluke::CompiledTimeBinaryExpression> binary_expression = std::static_pointer_cast<fluke::CompiledTimeBinaryExpression>(expr);
            std::cout << "(";
            debug_constant_folder_expr(binary_expression->lhs());
            std::cout << " " << binary_expression->op() << " ";
            debug_constant_folder_expr(binary_expression->rhs());
            std::cout << ")";
            break;
        } case fluke::CompiledTimeNodeType::UNARY_EXPRESSION: {
            const std::shared_ptr<fluke::CompiledTimeUnaryExpression> unary_expression = std::static_pointer_cast<fluke::CompiledTimeUnaryExpression>(expr);
            std::cout << unary_expression->op() << "(";
            debug_constant_folder_expr(unary_expression->value());
            std::cout << ")";
            break;
        } case fluke::CompiledTimeNodeType::INT: {
            const std::shared_ptr<fluke::CompiledTimeIntExpression> int_expression = std::static_pointer_cast<fluke::CompiledTimeIntExpression>(expr);
            std::cout << int_expression->value();
            break;
        } case fluke::CompiledTimeNodeType::FLOAT: {
            const std::shared_ptr<fluke::CompiledTimeFloatExpression> float_expression = std::static_pointer_cast<fluke::CompiledTimeFloatExpression>(expr);
            std::cout << float_expression->value();
            break;
        } case fluke::CompiledTimeNodeType::IDENTIFIER: {
            const std::shared_ptr<fluke::CompiledTimeIdentifierExpression> identifier_expression = std::static_pointer_cast<fluke::CompiledTimeIdentifierExpression>(expr);
            std::cout << identifier_expression->symbol();
            break;
        } case fluke::CompiledTimeNodeType::BOOLEAN: {
            const std::shared_ptr<fluke::CompiledTimeBooleanExpression> boolean_expression = std::static_pointer_cast<fluke::CompiledTimeBooleanExpression>(expr);
            std::cout << (boolean_expression->value() ? "true" : "false");
            break;
        } default:
            std::cout << "fuck you it broke hahahahhaha\n";
            break;
    }
}

void debug_constant_folder_stmt(const std::shared_ptr<fluke::CompiledTimeNode> &stmt, const size_t indentation = 0) {
    for (size_t i = 0; i < indentation; i++) {
        std::cout << "    ";
    }
    
    switch (stmt->type()) {
        case fluke::CompiledTimeNodeType::BLOCK_STATEMENT: {
            const std::shared_ptr<fluke::CompiledTimeBlockStatement> block_statement = std::static_pointer_cast<fluke::CompiledTimeBlockStatement>(stmt);
            std::cout << "(BLOCK STATEMENT, len=" << block_statement->body().size() << ") {\n";
            for (const std::shared_ptr<fluke::CompiledTimeNode> &line : block_statement->body()) {
                debug_constant_folder_stmt(line, indentation+1);
                std::cout << "\n";
            }

            for (size_t i = 0; i < indentation; i++) {
                std::cout << "    ";
            }
            
            std::cout << "}";
            break;
        } default: {
            const std::shared_ptr<fluke::CompiledTimeExpression> expr = std::dynamic_pointer_cast<fluke::CompiledTimeExpression>(stmt);
            if (expr) {
                debug_constant_folder_expr(expr);
            } else {
                std::cout << "unimplemented constant folder node " << static_cast<int>(stmt->type());
            }
        }
    }
}

int main(int argc, char* argv[]) {
    if (argc == 1) {
        std::cout << "Fluke is a language that programmers hate the most, even more than Brainfuck...\nType 'fluke help' to show all the commands\n";
        return 0;
    }

    const std::string command = argv[1];
    if (command == "help") {
        std::cout << "List of commands:\n[1] fluke --version: Shows the version of fluke that you are using\n[2] fluke help: Shows all the commands you can use\n[3] fluke clean: Clears the terminal\n[4] fluke conv <file_name>: Transpiles the code to C++\n";
        return 0;
    }

    if (command == "--version") {
        std::cout << "Fluke version Alpha - In development...\n";
        return 0;
    }

    if (command == "clean") {
        #ifdef _WIN32
            system("cls");
        #else
            std::cout << "\033[2J\033[H" << std::flush;
        #endif
        return 0;
    }

    if (command == "conv") {
        if (argc == 2) {
            std::cout << "File name required\n";
            return 0;
        }

        const std::string file_name = argv[2];
        std::ifstream src(file_name);
        if (!src) {
            std::cout << "File '" << file_name << "' cannot be found\n";
            return 0;
        }

        std::stringstream code;
        std::string line;
        while (src.is_open() && std::getline(src, line)) {
            code << line << "\n";
        }

        std::string real = code.str();
        if (!real.empty()) {
            real.erase(std::prev(real.end()));
        }

        fluke::Lexer lexer = fluke::Lexer(file_name, real);
        const fluke::Result<std::vector<fluke::Token>> tokens = lexer.tokenize();
        if (!tokens.error().type().empty()) {
            tokens.error().display_error();
            return 1;
        }

        fluke::Parser parser = fluke::Parser(tokens.result());
        const fluke::Result<std::shared_ptr<fluke::BlockStatement>> ast = parser.generate_ast();
        if (!ast.error().type().empty()) {
            ast.error().display_error();
            return 1;
        }

        // only uncomment this when you need debugging on the parser
        // debug_stmt(ast.result(), 0ULL);
        // std::cout << "\n";

        fluke::Typechecker typechecker = fluke::Typechecker(ast.result());
        const fluke::Error typechecker_error = typechecker.typecheck();
        if (!typechecker_error.type().empty()) {
            typechecker_error.display_error();
            return 1;
        }

        std::vector<fluke::Warning> warnings = typechecker.warnings();
        if (warnings.empty()) {
            std::cout << "Transpiling '\033[1m" << file_name << "\033[0m' to C++ code is a \033[1m\033[32msuccess\033[0m because your code is better than \033[1m\033[32m99.999%\033[0m of Fluke coders in the \033[1mwhole world\033[0m!\n";
        } else {
            std::sort(warnings.begin(), warnings.end(), [](const fluke::Warning &a, const fluke::Warning &b){
                const fluke::Position a_start = a.start();
                const fluke::Position b_start = b.start();
                if (a_start.file_name() != b_start.file_name()) {
                    return a_start.file_name() < b_start.file_name();
                }

                if (a_start.line() != b_start.line()) {
                    return a_start.line() < b_start.line();
                }

                return a_start.column() < b_start.column();
            });

            for (const fluke::Warning &warning : warnings) {
                warning.display_warning();
                std::cout << "\n";
            }

            std::cout << "Your code received \033[1m" << warnings.size() << " \033[35mwarnings\033[0m. Scroll up to take a look at the warnings\n";
        }

        // only uncomment this when you need debugging on the typechecker
        debug_stmt(ast.result(), 0ULL);
        std::cout << "\n";

        fluke::ConstantFolder constant_folder = fluke::ConstantFolder(ast.result());
        const fluke::Result<std::shared_ptr<fluke::CompiledTimeBlockStatement>> passed_in_asm = constant_folder.fold();
        if (!passed_in_asm.error().type().empty()) {
            passed_in_asm.error().display_error();
            return 1;
        }

        debug_constant_folder_stmt(passed_in_asm.result());
        // im going to pass in passed_in_asm.result() which is a std::shared_ptr<fluke::CompiledTimeBlockStatement>
        return 0;
    }

    std::cout << "Command '" << command << "' not found\n";
    return 0;
}
