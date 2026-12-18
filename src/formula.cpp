#include "formula.h"

#include <charconv>
#include <cmath>
#include <stack>
#include <stdexcept>
#include <vector>

namespace {
struct Token {
    char op;  // zero denotes a numeric operand
    double value;
};

int priority(char c) {
    if (c == '~') return 3; // unary minus
    if (c == '*' || c == '/') return 2;
    if (c == '+' || c == '-') return 1;
    return 0;
}

bool digit(char c) { return c >= '0' && c <= '9'; }

std::vector<Token> postfix(const std::string& s, const Resolve& lookup) {
    if (s.empty() || s.front() != '=') throw std::invalid_argument("Expected =");
    std::vector<Token> out;
    std::stack<char> ops;
    const auto emit = [&] {
        out.push_back({ops.top(), 0});
        ops.pop();
    };
    bool needValue = true;
    const char* p = s.data() + 1;
    const char* end = s.data() + s.size();
    while (p < end) {
        char c = *p++;
        if (c == ' ' || c == '\t') continue;
        if (needValue) {
            if (c == '(' || c == '-') {
                ops.push(c == '-' ? '~' : c);
                continue;
            }
            if (c == '+') continue;
            double value = 0;
            if (digit(c) || c == '.') {
                auto result = std::from_chars(p - 1, end, value);
                if (result.ec != std::errc{}) throw std::invalid_argument("Invalid number");
                p = result.ptr;
            } else {
                if (c >= 'a' && c <= 'z') c -= 'a' - 'A';
                if (c < 'A' || c > 'Z' || p == end || !digit(*p))
                    throw std::invalid_argument("Invalid reference");
                int row = 0;
                auto result = std::from_chars(p, end, row);
                if (result.ec != std::errc{} || row == 0) throw std::invalid_argument("Invalid row");
                value = lookup(row - 1, c - 'A');
                p = result.ptr;
            }
            if (!std::isfinite(value)) throw std::domain_error("Non-finite value");
            out.push_back({0, value});
            needValue = false;
        } else if (c == ')') {
            while (!ops.empty() && ops.top() != '(') emit();
            if (ops.empty()) throw std::invalid_argument("Unmatched )");
            ops.pop();
        } else {
            if (!priority(c) || c == '~') throw std::invalid_argument("Expected an operator");
            while (!ops.empty() && priority(ops.top()) >= priority(c)) emit();
            ops.push(c);
            needValue = true;
        }
    }
    if (needValue) throw std::invalid_argument("Missing operand");
    while (!ops.empty()) {
        if (ops.top() == '(') throw std::invalid_argument("Unmatched (");
        emit();
    }
    return out;
}
} // namespace

double evaluate(const std::string& expression, const Resolve& resolve) {
    std::stack<double> values;
    for (const Token& token : postfix(expression, resolve)) {
        if (!token.op) {
            values.push(token.value);
            continue;
        }
        if (values.empty()) throw std::invalid_argument("Missing operand");
        if (token.op == '~') {
            values.top() = -values.top();
            continue;
        }
        double right = values.top();
        values.pop();
        if (values.empty()) throw std::invalid_argument("Missing operand");
        double& left = values.top();
        switch (token.op) {
        case '+': left += right; break;
        case '-': left -= right; break;
        case '*': left *= right; break;
        case '/':
            if (right == 0) throw std::domain_error("Division by zero");
            left /= right;
            break;
        default: throw std::invalid_argument("Unknown operator");
        }
        if (!std::isfinite(left)) throw std::overflow_error("Overflow");
    }
    if (values.size() != 1) throw std::invalid_argument("Malformed expression");
    return values.top();
}
