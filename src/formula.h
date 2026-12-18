#pragma once

#include <functional>
#include <string>

// Input includes '='. The resolver receives zero-based coordinates.
// A reference reads a snapshot of the displayed value at the time of entry.
using Resolve = std::function<double(int, int)>;
double evaluate(const std::string& expression, const Resolve& resolve);
