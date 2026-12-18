# From the 2023 submission to the current implementation

I wrote the original data structures project in C++ and Qt Widgets. The sections below reproduce selected lines of the original `qtwidgetsapplication2.cpp` with whitespace normalized. They document how the design evolved. The executable implementation is in [src](../src).

## One coordinate in two chains

In `ten_list`, a nonempty cell joined the row chain headed by `xia` and the column chain headed by `shang`. The names `hang` and `lie` correspond to row and column. The code below follows a search for the insertion position in the row.

```cpp
vertics_items* newnode = new vertics_items();
newnode->note_hang = row; newnode->note_lie = lie;
if (q != nullptr)
{
    q->next_right = newnode;
}
else { xia[row].next = newnode; }
newnode->next_right = p;

p = shang[lie].next;
q = nullptr;
while (p != nullptr)
{
    if (p->note_hang < row) { q = p; p = p->next_down; }
    else if (p->note_hang > row) { break; }
}
//插入
if (q != nullptr)
{
    q->next_down = newnode;
}
else { shang[lie].next = newnode; }
newnode->next_down = p;
```

[The extracted index](../src/index.cpp) keeps this invariant. Searching through pointers to links removes the special cases for insertion and deletion at each head. It releases each node exactly once by walking rows during cleanup. The current tests exercise transitions between empty, populated and overwritten cells.

## A row sum

The original `rowsummary_2` sums occupied entries before the destination cell. The ordered chain lets this loop stop at the destination column.

```cpp
double sum = 0;

vertics_items* p = xia[hang].next;
while (p != nullptr && p->note_lie < lie)
{
    sum = sum + ui.tableWidget_rinselog->item(p->note_hang, p->note_lie)->text().toDouble();
    p = p->next_right;
}
```

[Window::aggregate](../src/window.cpp) uses row and column visitors to handle sums, means and extrema. The new visitors walk the entire chosen chain and filter by coordinate. Numeric conversion now distinguishes text from a numeric zero, which matters for the mean.

## Formula order

The original `formatI` parsed an expression into a postfix vector. Its binary operator branch popped the right operand first. Preserving operand order matters for subtraction and division.

```cpp
std::vector<std::string>new_vv=MiddleToEndExpr(men);

 //栈计算逆波兰表达式
std::stack<double>doublenumber;
for (std::string sdr : new_vv)
{
    if (sdr.size() == 1 && (sdr[0] == '+' || sdr[0] == '-' || sdr[0] == '*' || sdr[0] == '/'))
    {
        //遇到运算符了，开始运算
        double right = doublenumber.top();
        doublenumber.pop();

        double left = doublenumber.top();
        doublenumber.pop();

        doublenumber.push(calc(left, right, sdr[0]));
    }
    // ... remaining operand handling omitted
}
```

[The revised evaluator](../src/formula.cpp) uses typed tokens and rejects unmatched parentheses, missing operands, division by zero and non-finite results. The GUI resolves references while committing an edit and stores the displayed value.

## Partitioning

The original `Partation` routine used the leftmost element for the pivot. The current [numeric sorter](../src/quicksort.cpp) retains this approach. The pivot choice can produce highly unbalanced partitions on sorted data. The benchmark concerns the sparse index alone.
