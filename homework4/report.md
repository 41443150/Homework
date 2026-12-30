# 41443150

作業四

## 解題說明

### 問題描述

本題為 Programming Project 8：使用教材本節（Sparse Matrices）的表示法，實作一個完整的稀疏矩陣鏈結串列運算系統，並包含 Exercise 6 列出的全部函式。

1. **表示法**（Figure 4.24 ~ 4.26）：
   - 每個非零項是一個元素節點，有 down、right、row、col、value。
   - 每一列的節點用 right 串成環狀的「列串列」，每一行的節點用 down 串成環狀的「行串列」。
   - 第 i 列與第 i 行共用一個標頭節點，標頭節點之間用 next 串成環，另有一個節點記錄矩陣的維度。
2. **必須實作的函式**：
   - (a) **operator>>**：讀入矩陣。第一行是矩陣維度，之後每行一個 (row, column, value)，依列遞增、同列依行遞增，一次讀一行。
   - (b) **operator<<**：輸出矩陣的所有項，依列、同列依行排序，輸出格式自行設計。
   - (c) 複製建構子、(d) 指定運算子、(e) 解構子（把所有節點還給 available-space list）。
   - (f) **operator+**、(g) **operator-**、(h) **operator\***、(i) **Transpose**。
3. Exercise 6 也問各函式的計算時間，以及其簡化表示法與本節表示法的比較，分別在「效能分析」與「申論及開發報告」說明。

題目寫的指定運算子是 const 成員函式，但指定運算子必須修改 \*this，不能宣告為 const，所以本程式實作成 Matrix& operator=(const Matrix&)。

### 解題策略

1. **資料表示**：
   - **MatrixNode** 有 down、right、head 與一個 union：標頭節點用 next 把所有標頭節點串成環；一般節點用 triple 存 (row, col, value)。
   - 標頭節點共有 max(列數, 行數) 個，第 i 個標頭節點同時是第 i 列與第 i 行的標頭。
   - **維度節點**（headnode）的 triple 存 (列數, 行數, 非零項數)，它的 right 指向第一個標頭節點。
2. 以課本 Figure 4.25 的矩陣（5 列 4 行，6 個非零項）為例：

```text
2 0 0 0
4 0 0 3
0 0 0 0
8 0 0 1
0 0 6 0
```

它的表示結構如下（對應課本 Figure 4.26）：

```text
維度節點 (列數 5, 行數 4, 非零項 6)
標頭節點串列 (next)：維度節點 -> H0 -> H1 -> H2 -> H3 -> H4 -> 維度節點

列串列 (right)：
H0 -> (0,0,2) -> H0
H1 -> (1,0,4) -> (1,3,3) -> H1
H2 -> H2                                   （整列為 0，標頭節點指向自己）
H3 -> (3,0,8) -> (3,3,1) -> H3
H4 -> (4,2,6) -> H4

行串列 (down)：
H0 -> (0,0,2) -> (1,0,4) -> (3,0,8) -> H0
H1 -> H1
H2 -> (4,2,6) -> H2
H3 -> (1,3,3) -> (3,3,1) -> H3
H4 -> H4                                   （第 4 行不存在，標頭節點指向自己）
```

3. **MatrixBuilder**：所有函式建立結果矩陣時共用的工具。它用 rowLast 記住目前這一列的最後一個節點，colLast 記住每一行的最後一個節點，所以依列優先順序加入一項只要 $O(1)$；**Finish** 再把每一列、每一行接回標頭節點，並把標頭節點串成環。加入的項若超出範圍或順序錯誤就丟出例外。
4. **operator>>**：用 getline 一次讀一行，解析成三個整數後交給 MatrixBuilder。先讀進暫時的矩陣，全部成功才交換給目標矩陣，所以輸入有錯時原本的矩陣不會被破壞。
5. **operator<<**：輸出格式與輸入相同（第一行「列數 行數 非零項數」，接著每行一項），所以輸出可以直接再讀回來。另外提供 **PrintDense**，以一般矩陣的樣子輸出，方便驗證。
6. **複製建構子、operator=、解構子**：
   - 複製建構子依列優先走訪原矩陣，一項一項加進新矩陣。
   - operator= 先複製再交換，自己指定給自己也安全。
   - 解構子把每一列（連同標頭節點）當作一條環狀串列，一次接到 available-space list 前面。
7. **operator+ 與 operator-**：兩個矩陣逐列同步往後掃，像 merge 一樣比較行號：行號相同就相加（或相減），結果為 0 則不存入；行號不同就先放較小的那一項。
8. **operator\***：結果的第 $(i, j)$ 項是 A 的第 $i$ 列與 B 的第 $j$ 行的內積。列串列與行串列都已排序，所以內積也用 merge 的方式，只計算兩邊都有的位置；A 的某一列全是 0 時整列直接略過。
9. **Transpose**：原矩陣第 $j$ 行的行串列（列由小到大），剛好就是轉置矩陣第 $j$ 列的內容（行由小到大），所以依序走訪每一個行串列，就能直接依列優先順序建出結果。
10. **Available-space list**：所有節點都經由 **GetNode** 取得，優先使用 available-space list，沒有才 new；解構子把節點還回去。

## 程式實作

以下為完整程式碼：

```cpp
#include <iostream>
#include <sstream>
#include <string>
using namespace std;

//---------------------------------------------------------------
//稀疏矩陣：以環狀鏈結串列表示
//
//1. 每個非零項是一個節點，存放 (row, col, value)。
//2. 同一列的節點用 right 串成環狀串列（列串列），同一行的節點用 down 串成環狀串列（行串列）。
//3. 第 i 列與第 i 行共用同一個標頭節點 head[i]；標頭節點共有 max(列數, 行數) 個。
//4. 標頭節點之間再用 next 串成環狀串列，並多一個「維度節點」記錄 (列數, 行數, 非零項數)。
//5. 用過的節點不 delete，而是還給 available-space list（av），下次要用時優先取用。
//---------------------------------------------------------------
struct Triple {
    int row, col, value;
};

class Matrix;
class MatrixBuilder;

class MatrixNode {
    friend class Matrix;
    friend class MatrixBuilder;

public:
    //以下三個函式只用來觀察 / 清理 available-space list
    static int TotalNodes() { return total; }          //目前從 heap 配置、尚未 delete 的節點數
    static int AvailCount() {                          //available-space list 目前有幾個節點
        int n = 0;
        for (MatrixNode* p = av; p != 0; p = p->right) n++;
        return n;
    }
    static void FreeAvailable() {                      //真正 delete available-space list 內的所有節點
        while (av != 0) {
            MatrixNode* nxt = av->right;
            delete av;
            av = nxt;
            total--;
        }
    }

private:
    MatrixNode* down;     //行串列（同一行，列由小到大）
    MatrixNode* right;    //列串列（同一列，行由小到大）
    bool head;            //是否為標頭節點
    union {
        MatrixNode* next;     //標頭節點：串起所有標頭節點
        Triple triple;        //一般節點：(row, col, value)；維度節點：(列數, 行數, 非零項數)
    };

    MatrixNode() : down(0), right(0), head(false) { next = 0; }

    static MatrixNode* av;    //available-space list（以 right 串起來）
    static int total;

    //取得一個節點：available-space list 有就拿，沒有才 new
    static MatrixNode* GetNode(bool isHead, const Triple* t) {
        MatrixNode* x;
        if (av != 0) {
            x = av;
            av = av->right;
        }
        else {
            x = new MatrixNode();
            total++;
        }
        x->head = isHead;
        if (isHead) {
            x->right = x->down = x;       //空的列串列與行串列：指向自己
            x->next = 0;
        }
        else {
            x->triple = *t;
            x->right = x->down = 0;
        }
        return x;
    }
};

MatrixNode* MatrixNode::av = 0;
int MatrixNode::total = 0;

class Matrix {
    friend class MatrixBuilder;

public:
    Matrix();                                //0 x 0 的矩陣
    Matrix(int rows, int cols);              //rows x cols 的零矩陣
    Matrix(const Matrix& a);                 //(c) 複製建構子
    Matrix& operator=(const Matrix& a);      //(d) 指定運算子
    ~Matrix();                               //(e) 解構子

    Matrix operator+(const Matrix& b) const { return AddSub(b, 1); }    //(f)
    Matrix operator-(const Matrix& b) const { return AddSub(b, -1); }   //(g)
    Matrix operator*(const Matrix& b) const;                            //(h)
    Matrix Transpose() const;                                           //(i)
    bool operator==(const Matrix& b) const;                             //測試兩矩陣是否相同

    int Rows() const { return headnode->triple.row; }
    int Cols() const { return headnode->triple.col; }
    int Terms() const { return headnode->triple.value; }

    void PrintDense(ostream& os) const;      //測試用：以一般矩陣的樣子輸出

    //(a) 輸入、(b) 輸出：friend 函式不是 MatrixNode 的 friend，所以實際工作交給成員函式
    friend istream& operator>>(istream& is, Matrix& m) {
        m.Read(is);
        return is;
    }
    friend ostream& operator<<(ostream& os, const Matrix& m) {
        m.Print(os);
        return os;
    }

private:
    enum Uninit { UNINIT };
    explicit Matrix(Uninit) : headnode(0) {}  //還沒建立結構的空殼，之後交給 MatrixBuilder

    MatrixNode* headnode;                     //維度節點

    void Swap(Matrix& other) {
        MatrixNode* t = headnode;
        headnode = other.headnode;
        other.headnode = t;
    }
    Matrix AddSub(const Matrix& b, int sign) const;
    void Read(istream& is);
    void Print(ostream& os) const;
};

//MatrixBuilder：依「列優先」的順序一項一項加入非零項，最後 Finish 把所有串列接成環狀。
//加入每一項只需要 O(1)，因為用 rowLast / colLast 記住每一列、每一行的最後一個節點。
class MatrixBuilder {
public:
    MatrixBuilder(Matrix& matrix, int r, int c) : m(matrix), rows(r), cols(c),
        head(0), colLast(0), rowLast(0), curRow(0), lastCol(-1), count(0), finished(false) {
        if (r < 0 || c < 0) throw "Bad dimension";
        p = (r > c) ? r : c;
        Triple dim = { r, c, 0 };
        m.headnode = MatrixNode::GetNode(false, &dim);
        m.headnode->right = m.headnode;
        head = new MatrixNode*[p];
        colLast = new MatrixNode*[p];
        for (int i = 0; i < p; i++) {
            head[i] = MatrixNode::GetNode(true, 0);
            colLast[i] = head[i];
        }
        if (p > 0) rowLast = head[0];
    }
    ~MatrixBuilder() {
        Finish();                     //即使中途丟出例外，也讓結構保持完整，之後才能正確釋放
        delete [] head;
        delete [] colLast;
    }

    //加入 (row, col, value)；必須依列優先、同列行遞增的順序，value 為 0 的項不會存入
    void Add(int row, int col, int value) {
        if (row < 0 || row >= rows || col < 0 || col >= cols)
            throw "Bad term: index out of range";
        if (row < curRow) throw "Bad term: not in row-major order";
        if (row > curRow) {                       //換到新的一列：先把舊的一列接回它的標頭節點
            rowLast->right = head[curRow];
            curRow = row;
            rowLast = head[row];
            lastCol = -1;
        }
        if (col <= lastCol) throw "Bad term: not in row-major order";
        if (value == 0) return;

        Triple t = { row, col, value };
        MatrixNode* n = MatrixNode::GetNode(false, &t);
        rowLast->right = n;                       //接到列串列的尾端
        rowLast = n;
        colLast[col]->down = n;                   //接到行串列的尾端
        colLast[col] = n;
        lastCol = col;
        count++;
    }

    //把最後一列接回標頭節點、所有行串列接回標頭節點，並把標頭節點串成環
    void Finish() {
        if (finished) return;
        finished = true;
        if (p == 0) {
            m.headnode->right = m.headnode;
            return;
        }
        rowLast->right = head[curRow];
        for (int i = 0; i < p; i++) colLast[i]->down = head[i];
        for (int i = 0; i < p - 1; i++) head[i]->next = head[i + 1];
        head[p - 1]->next = m.headnode;
        m.headnode->right = head[0];
        m.headnode->triple.value = count;
    }

private:
    Matrix& m;
    int rows, cols, p;
    MatrixNode** head;        //head[i]：第 i 列 / 第 i 行共用的標頭節點
    MatrixNode** colLast;     //colLast[j]：第 j 行目前最後一個節點
    MatrixNode* rowLast;      //目前這一列最後一個節點
    int curRow, lastCol, count;
    bool finished;
};

// 輸入用：讀下一個非空白行、把一行解析成 n 個整數
static bool NextLine(istream& is, string& line) {
    while (getline(is, line))
        if (line.find_first_not_of(" \t\r") != string::npos) return true;
    return false;
}

static bool ParseInts(const string& line, int* v, int n) {
    istringstream ss(line);
    for (int i = 0; i < n; i++)
        if (!(ss >> v[i])) return false;
    string extra;
    return !(ss >> extra);             //一行不能有多餘的內容
}

// Matrix 的成員函式
Matrix::Matrix() : headnode(0) {
    MatrixBuilder b(*this, 0, 0);
    b.Finish();
}

Matrix::Matrix(int rows, int cols) : headnode(0) {
    MatrixBuilder b(*this, rows, cols);
    b.Finish();
}

//(c) 複製建構子：依列優先走訪 a，一項一項加進新矩陣，O(max(r, c) + t)
Matrix::Matrix(const Matrix& a) : headnode(0) {
    MatrixBuilder b(*this, a.Rows(), a.Cols());
    MatrixNode* x = a.headnode->right;
    while (x != a.headnode) {
        for (MatrixNode* y = x->right; y != x; y = y->right)
            b.Add(y->triple.row, y->triple.col, y->triple.value);
        x = x->next;
    }
    b.Finish();
}

//(d) 指定運算子：先複製再交換，自己指定給自己也安全
Matrix& Matrix::operator=(const Matrix& a) {
    if (this != &a) {
        Matrix tmp(a);
        Swap(tmp);
    }
    return *this;
}

//(e) 解構子：把整個矩陣還給 available-space list。
//每一列（連同它的標頭節點）是一條環狀串列，可以一次接到 av 前面，所以只要 O(max(r, c))。
Matrix::~Matrix() {
    if (headnode == 0) return;
    MatrixNode* x = headnode->right;
    headnode->right = MatrixNode::av;          //先歸還維度節點
    MatrixNode::av = headnode;
    while (x != headnode) {                    //再一列一列歸還
        MatrixNode* y = x->right;
        x->right = MatrixNode::av;
        MatrixNode::av = y;
        x = x->next;
    }
    headnode = 0;
}

//(a) 輸入：第一行是「列數 行數 非零項數」，接著每行一個 (row, col, value)，依列優先排列。
//先讀進暫時的矩陣，全部成功才交換給 *this，所以輸入有錯時原本的矩陣不會被破壞。
void Matrix::Read(istream& is) {
    string line;
    int v[3];
    if (!NextLine(is, line) || !ParseInts(line, v, 3))
        throw "Bad input: first line must be: rows cols terms";
    if (v[0] < 0 || v[1] < 0 || v[2] < 0)
        throw "Bad input: negative number";
    int n = v[2];

    Matrix tmp(UNINIT);
    MatrixBuilder b(tmp, v[0], v[1]);
    for (int i = 0; i < n; i++) {
        if (!NextLine(is, line) || !ParseInts(line, v, 3))
            throw "Bad input: missing or malformed triple";
        b.Add(v[0], v[1], v[2]);
    }
    b.Finish();
    Swap(tmp);
}

//(b) 輸出：和輸入相同的格式（可以直接再讀回來），依列、同列依行遞增
void Matrix::Print(ostream& os) const {
    os << Rows() << " " << Cols() << " " << Terms() << "\n";
    MatrixNode* x = headnode->right;
    while (x != headnode) {
        for (MatrixNode* y = x->right; y != x; y = y->right)
            os << y->triple.row << " " << y->triple.col << " " << y->triple.value << "\n";
        x = x->next;
    }
}

//測試用：輸出成一般矩陣的樣子（沒有項的位置補 0）
void Matrix::PrintDense(ostream& os) const {
    MatrixNode* x = headnode->right;
    for (int i = 0; i < Rows(); i++, x = x->next) {
        MatrixNode* p = x->right;
        for (int j = 0; j < Cols(); j++) {
            if (j > 0) os << " ";
            if (p != x && p->triple.col == j) {
                os << p->triple.value;
                p = p->right;
            }
            else os << 0;
        }
        os << "\n";
    }
}

//(f)(g) 加法與減法：每一列像 merge 一樣，兩條列串列同步往後掃
Matrix Matrix::AddSub(const Matrix& b, int sign) const {
    if (Rows() != b.Rows() || Cols() != b.Cols()) throw "Matrix dimensions do not match";
    Matrix c(UNINIT);
    MatrixBuilder builder(c, Rows(), Cols());
    MatrixNode* xa = headnode->right;
    MatrixNode* xb = b.headnode->right;
    for (int i = 0; i < Rows(); i++, xa = xa->next, xb = xb->next) {
        MatrixNode* pa = xa->right;
        MatrixNode* pb = xb->right;
        while (pa != xa || pb != xb) {
            int ca = (pa != xa) ? pa->triple.col : Cols();      //走回標頭節點就當作行號無限大
            int cb = (pb != xb) ? pb->triple.col : Cols();
            if (ca == cb) {
                builder.Add(i, ca, pa->triple.value + sign * pb->triple.value);   //和為 0 時不會存入
                pa = pa->right;
                pb = pb->right;
            }
            else if (ca < cb) {
                builder.Add(i, ca, pa->triple.value);
                pa = pa->right;
            }
            else {
                builder.Add(i, cb, sign * pb->triple.value);
                pb = pb->right;
            }
        }
    }
    builder.Finish();
    return c;
}

//(h) 乘法：C(i, j) = A 的第 i 列 與 B 的第 j 行 的內積。
//列串列與行串列都依序排列，所以內積也用 merge 的方式，只看雙方都有的位置。
Matrix Matrix::operator*(const Matrix& b) const {
    if (Cols() != b.Rows()) throw "Matrix dimensions do not match for multiplication";
    Matrix c(UNINIT);
    MatrixBuilder builder(c, Rows(), b.Cols());
    MatrixNode* ra = headnode->right;
    for (int i = 0; i < Rows(); i++, ra = ra->next) {
        if (ra->right == ra) continue;                 //A 的這一列全是 0，結果的這一列也全是 0
        MatrixNode* cb = b.headnode->right;
        for (int j = 0; j < b.Cols(); j++, cb = cb->next) {
            MatrixNode* pa = ra->right;
            MatrixNode* pb = cb->down;
            int sum = 0;
            while (pa != ra && pb != cb) {
                if (pa->triple.col == pb->triple.row) {
                    sum += pa->triple.value * pb->triple.value;
                    pa = pa->right;
                    pb = pb->down;
                }
                else if (pa->triple.col < pb->triple.row) pa = pa->right;
                else pb = pb->down;
            }
            if (sum != 0) builder.Add(i, j, sum);
        }
    }
    builder.Finish();
    return c;
}

//(i) 轉置：第 j 行的行串列（列由小到大），剛好就是轉置後第 j 列的內容（行由小到大）
Matrix Matrix::Transpose() const {
    Matrix t(UNINIT);
    MatrixBuilder builder(t, Cols(), Rows());
    MatrixNode* x = headnode->right;
    for (int j = 0; j < Cols(); j++, x = x->next)
        for (MatrixNode* y = x->down; y != x; y = y->down)
            builder.Add(j, y->triple.row, y->triple.value);
    builder.Finish();
    return t;
}

bool Matrix::operator==(const Matrix& b) const {
    if (Rows() != b.Rows() || Cols() != b.Cols() || Terms() != b.Terms()) return false;
    MatrixNode* xa = headnode->right;
    MatrixNode* xb = b.headnode->right;
    while (xa != headnode) {
        MatrixNode* pa = xa->right;
        MatrixNode* pb = xb->right;
        while (pa != xa && pb != xb) {
            if (pa->triple.col != pb->triple.col || pa->triple.value != pb->triple.value)
                return false;
            pa = pa->right;
            pb = pb->right;
        }
        if (pa != xa || pb != xb) return false;
        xa = xa->next;
        xb = xb->next;
    }
    return true;
}

//測試
static const char* A_TEXT = "3 4 5\n0 0 1\n0 3 2\n1 1 3\n2 0 4\n2 2 5\n";
static const char* B_TEXT = "3 4 4\n0 0 -1\n0 1 6\n1 1 -3\n2 3 7\n";
static const char* C_TEXT = "4 2 4\n0 0 2\n1 1 3\n2 0 -1\n3 1 5\n";

Matrix Make(const char* text) {
    istringstream in(text);
    Matrix m;
    in >> m;
    return m;
}

const char* YesNo(bool b) { return b ? "true" : "false"; }

void TestInputOutput() {
    cout << "=== Test 1: operator>> / operator<< ===\n";
    Matrix a = Make(A_TEXT);
    cout << "A (triples):\n" << a;
    cout << "A (dense):\n";
    a.PrintDense(cout);

    ostringstream out;
    out << a;
    istringstream in(out.str());
    Matrix again;
    in >> again;
    cout << "print then read back, equal to A: " << YesNo(again == a) << "\n";

    Matrix tall = Make("4 2 3\n0 1 7\n2 0 -4\n3 1 9\n");
    cout << "4 x 2 matrix (dense):\n";
    tall.PrintDense(cout);
}

void TestCopyAssign() {
    cout << "\n=== Test 2: copy constructor / operator= / destructor ===\n";
    Matrix a = Make(A_TEXT);
    Matrix* p = new Matrix(a);
    cout << "copy equals original: " << YesNo(*p == a) << "\n";
    delete p;
    cout << "original after deleting the copy:\n";
    a.PrintDense(cout);

    Matrix d;
    d = a;
    cout << "d = a, equal: " << YesNo(d == a) << "\n";
    d = d;
    cout << "self assignment, equal: " << YesNo(d == a) << "\n";
    d = Make("2 2 1\n1 1 9\n");
    cout << "assign a different size (2 x 2):\n";
    d.PrintDense(cout);
    cout << "A unchanged, equal: " << YesNo(a == Make(A_TEXT)) << "\n";
}

void TestTranspose() {
    cout << "\n=== Test 3: Transpose ===\n";
    Matrix a = Make(A_TEXT);
    Matrix t = a.Transpose();
    cout << "A^T (" << t.Rows() << " x " << t.Cols() << "):\n";
    t.PrintDense(cout);
    cout << "transpose twice equals A: " << YesNo(t.Transpose() == a) << "\n";
}

void TestAddSub() {
    cout << "\n=== Test 4: operator+ / operator- ===\n";
    Matrix a = Make(A_TEXT);
    Matrix b = Make(B_TEXT);
    cout << "B (dense):\n";
    b.PrintDense(cout);
    Matrix s = a + b;
    cout << "A + B (dense):\n";
    s.PrintDense(cout);
    cout << "A + B terms = " << s.Terms() << "\n";
    Matrix d = a - b;
    cout << "A - B (dense):\n";
    d.PrintDense(cout);
    cout << "(A + B) - B equals A: " << YesNo((a + b) - b == a) << "\n";
    Matrix z = a - a;
    cout << "A - A is the zero matrix: " << z.Rows() << " x " << z.Cols() << ", terms = " << z.Terms() << "\n";
}

void TestMult() {
    cout << "\n=== Test 5: operator* ===\n";
    Matrix a = Make(A_TEXT);
    Matrix c = Make(C_TEXT);
    Matrix p = a * c;
    cout << "A * C (" << p.Rows() << " x " << p.Cols() << ", triples):\n" << p;
    cout << "A * C (dense):\n";
    p.PrintDense(cout);
    Matrix identity = Make("4 4 4\n0 0 1\n1 1 1\n2 2 1\n3 3 1\n");
    cout << "A * I equals A: " << YesNo(a * identity == a) << "\n";
    cout << "(A * C)^T equals C^T * A^T: " << YesNo(p.Transpose() == c.Transpose() * a.Transpose()) << "\n";
    cout << "(A + B) * C equals A * C + B * C: ";
    Matrix b = Make(B_TEXT);
    cout << YesNo((a + b) * c == a * c + b * c) << "\n";
}

void TestEdgeCases() {
    cout << "\n=== Test 6: edge cases ===\n";
    Matrix empty;
    cout << "default matrix: " << empty;
    Matrix zero(3, 4);
    Matrix a = Make(A_TEXT);
    cout << "A + zero(3 x 4) equals A: " << YesNo(a + zero == a) << "\n";
    cout << "zero(3 x 4) transposed: " << zero.Transpose();
    Matrix p = Matrix(3, 0) * Matrix(0, 2);
    cout << "zero(3 x 0) * zero(0 x 2): " << p;
    Matrix one = Make("1 1 1\n0 0 -5\n");
    cout << "1 x 1 matrix squared: " << one * one;
}

void TestExceptions() {
    cout << "\n=== Test 7: exceptions ===\n";
    Matrix a = Make(A_TEXT);
    Matrix c = Make(C_TEXT);
    try { Matrix x = a + c; }
    catch (const char* msg) { cout << "Error: " << msg << "\n"; }
    try { Matrix x = a - c; }
    catch (const char* msg) { cout << "Error: " << msg << "\n"; }
    try { Matrix x = a * a; }
    catch (const char* msg) { cout << "Error: " << msg << "\n"; }

    const char* bad[] = {
        "2 2 2\n1 1 5\n0 0 3\n",     //不是列優先順序
        "2 2 1\n2 0 5\n",            //列號超出範圍
        "2 2 1\n0 x 5\n",            //格式錯誤
        "2 2 2\n0 0 1\n",            //少一個 triple
        "-1 2 0\n"                   //負的列數
    };
    for (int i = 0; i < 5; i++) {
        Matrix keep = Make(A_TEXT);
        try {
            istringstream in(bad[i]);
            in >> keep;
        }
        catch (const char* msg) {
            cout << "Error: " << msg << " (matrix unchanged: " << YesNo(keep == a) << ")\n";
        }
    }
}

void TestAvailableList() {
    cout << "\n=== Test 8: available-space list ===\n";
    MatrixNode::FreeAvailable();
    cout << "start:           total = " << MatrixNode::TotalNodes() << ", available = " << MatrixNode::AvailCount() << "\n";
    {
        Matrix m;
        istringstream in(A_TEXT);
        in >> m;
        cout << "build A:         total = " << MatrixNode::TotalNodes() << ", available = " << MatrixNode::AvailCount() << "\n";
    }
    cout << "A destroyed:     total = " << MatrixNode::TotalNodes() << ", available = " << MatrixNode::AvailCount() << "\n";
    {
        Matrix m;
        istringstream in(B_TEXT);
        in >> m;
        cout << "build B:         total = " << MatrixNode::TotalNodes() << ", available = " << MatrixNode::AvailCount() << "\n";
    }
    cout << "B destroyed:     total = " << MatrixNode::TotalNodes() << ", available = " << MatrixNode::AvailCount() << "\n";
    MatrixNode::FreeAvailable();
    cout << "FreeAvailable(): total = " << MatrixNode::TotalNodes() << ", available = " << MatrixNode::AvailCount() << "\n";
}

int main() {
    TestInputOutput();
    TestCopyAssign();
    TestTranspose();
    TestAddSub();
    TestMult();
    TestEdgeCases();
    TestExceptions();
    TestAvailableList();
    return 0;
}
```

## 效能分析

設矩陣有 $r$ 列、$c$ 行、$t$ 個非零項，$p = \max(r, c)$ 為標頭節點的個數。兩個矩陣相運算時，A 有 $t_A$ 個非零項，B 有 $t_B$ 個非零項，結果有 $t_C$ 個非零項。

| 函式 | 時間複雜度 | 空間複雜度 |
|------|-----------|-----------|
| Matrix(rows, cols)（零矩陣） | $O(p)$ | $O(p)$ |
| 加入一項（MatrixBuilder） | $O(1)$ | $O(1)$ |
| operator>>（讀入 $t$ 項） | $O(p+t)$ | $O(p+t)$ |
| operator<< | $O(p+t)$ | $O(1)$ |
| 複製建構子、operator= | $O(p+t)$ | $O(p+t)$ |
| 解構子 | $O(p)$ | $O(1)$ |
| operator+、operator- | $O(p+t_A+t_B)$ | $O(p+t_A+t_B)$ |
| operator\* | $O(rc+ct_A+rt_B)$ | $O(p+t_C)$ |
| Transpose | $O(p+t)$ | $O(p+t)$ |
| operator== | $O(p+t)$ | $O(1)$ |

說明：

1. 標頭節點有 $p$ 個，建立矩陣時一定要配置它們，所以每個建立新矩陣的函式都有 $O(p)$ 的成本。
2. 解構子只需要處理 $p$ 條列串列，每一條（含其上所有節點）在 $O(1)$ 內接到 available-space list，所以是 $O(p)$，與非零項數 $t$ 無關。
3. 加減法每一列做一次 merge，所有列合計走訪 $t_A + t_B$ 個節點，再加上走訪 $r$ 列與建立標頭節點的成本，所以是 $O(p + t_A + t_B)$。
4. 乘法中，A 的第 $i$ 列與 B 的第 $j$ 行做內積，成本不超過兩條串列的長度和。設 $a_i$ 為 A 第 $i$ 列的項數，$b_j$ 為 B 第 $j$ 行的項數，所有 $(i, j)$ 合計為 $\sum_{i}\sum_{j}(a_i + b_j) = c \cdot t_A + r \cdot t_B$，再加上走訪所有 $(i, j)$ 的 $O(rc)$，所以是 $O(rc + c t_A + r t_B)$。結果最多 $rc$ 個非零項，所以 $t_C \le rc$。
5. 轉置只走訪每一個節點一次，加上建立 $p$ 個標頭節點，所以是 $O(p + t)$。

## 測試與驗證

### 測試案例

測試資料已寫在 main 的測試函式中，不需要另外輸入。矩陣的輸入格式為：第一行「列數 行數 非零項數」，之後每行一項「row col value」。以下的 A、B、C 分別為：

1. A 是 3 列 4 行的矩陣，輸入為「3 4 5」、「0 0 1」、「0 3 2」、「1 1 3」、「2 0 4」、「2 2 5」。
2. B 是 3 列 4 行的矩陣，輸入為「3 4 4」、「0 0 -1」、「0 1 6」、「1 1 -3」、「2 3 7」。
3. C 是 4 列 2 行的矩陣，輸入為「4 2 4」、「0 0 2」、「1 1 3」、「2 0 -1」、「3 1 5」。

| 測試案例 | 測試目的 | 輸入或操作 | 預期輸出 | 實際輸出 |
|----------|----------|------------|----------|----------|
| 測試一 | operator>> 與 operator<<：輸出再讀回來 | 讀入 A，輸出 A，再把輸出讀回 | 3 4 5<br>0 0 1<br>0 3 2<br>1 1 3<br>2 0 4<br>2 2 5<br>一般形式：<br>1 0 0 2<br>0 3 0 0<br>4 0 5 0<br>讀回後相同：true | 3 4 5<br>0 0 1<br>0 3 2<br>1 1 3<br>2 0 4<br>2 2 5<br>一般形式：<br>1 0 0 2<br>0 3 0 0<br>4 0 5 0<br>讀回後相同：true |
| 測試二 | 列數大於行數的矩陣（標頭節點數取較大者） | 4 2 3<br>0 1 7<br>2 0 -4<br>3 1 9 | 0 7<br>0 0<br>-4 0<br>0 9 | 0 7<br>0 0<br>-4 0<br>0 9 |
| 測試三 | 複製建構子與解構子 | 複製 A 得到複本，刪除複本後再看 A | 複本與 A 相同：true<br>刪除複本後 A 仍為<br>1 0 0 2<br>0 3 0 0<br>4 0 5 0 | 複本與 A 相同：true<br>刪除複本後 A 仍為<br>1 0 0 2<br>0 3 0 0<br>4 0 5 0 |
| 測試四 | 指定運算子 | d = A<br>d = d<br>d 改指定為 2 列 2 行、只有 (1,1,9) 的矩陣 | d 與 A 相同：true<br>自己指定自己仍相同：true<br>0 0<br>0 9<br>A 不變：true | d 與 A 相同：true<br>自己指定自己仍相同：true<br>0 0<br>0 9<br>A 不變：true |
| 測試五 | Transpose | A 的轉置，再轉置一次 | 4 列 3 行：<br>1 0 4<br>0 3 0<br>0 0 5<br>2 0 0<br>轉置兩次等於 A：true | 4 列 3 行：<br>1 0 4<br>0 3 0<br>0 0 5<br>2 0 0<br>轉置兩次等於 A：true |
| 測試六 | 加法（有兩項相消） | A + B | 0 6 0 2<br>0 0 0 0<br>4 0 5 7<br>非零項數 = 5 | 0 6 0 2<br>0 0 0 0<br>4 0 5 7<br>非零項數 = 5 |
| 測試七 | 減法、完全相消 | A - B<br>(A + B) - B<br>A - A | 2 -6 0 2<br>0 6 0 0<br>4 0 5 -7<br>(A + B) - B 等於 A：true<br>A - A 為 3 列 4 行的零矩陣，非零項數 = 0 | 2 -6 0 2<br>0 6 0 0<br>4 0 5 -7<br>(A + B) - B 等於 A：true<br>A - A 為 3 列 4 行的零矩陣，非零項數 = 0 |
| 測試八 | 乘法（3 列 4 行 乘 4 列 2 行） | A \* C | 3 2 4<br>0 0 2<br>0 1 10<br>1 1 9<br>2 0 3<br>一般形式：<br>2 10<br>0 9<br>3 0 | 3 2 4<br>0 0 2<br>0 1 10<br>1 1 9<br>2 0 3<br>一般形式：<br>2 10<br>0 9<br>3 0 |
| 測試九 | 乘法的代數性質 | I 為 4 列 4 行的單位矩陣 | A \* I 等於 A：true<br>(A\*C) 的轉置等於 C 的轉置乘 A 的轉置：true<br>(A+B)\*C 等於 A\*C + B\*C：true | A \* I 等於 A：true<br>(A\*C) 的轉置等於 C 的轉置乘 A 的轉置：true<br>(A+B)\*C 等於 A\*C + B\*C：true |
| 測試十 | 邊界情況 | 預設建構的矩陣<br>A + 3 列 4 行零矩陣<br>零矩陣的轉置<br>3 列 0 行乘 0 列 2 行<br>1 列 1 行的 -5 平方 | 0 0 0<br>等於 A：true<br>4 3 0<br>3 2 0<br>1 1 1<br>0 0 25 | 0 0 0<br>等於 A：true<br>4 3 0<br>3 2 0<br>1 1 1<br>0 0 25 |
| 測試十一 | 維度不符 | A + C<br>A - C<br>A \* A | Error: Matrix dimensions do not match<br>Error: Matrix dimensions do not match<br>Error: Matrix dimensions do not match for multiplication | Error: Matrix dimensions do not match<br>Error: Matrix dimensions do not match<br>Error: Matrix dimensions do not match for multiplication |
| 測試十二 | 輸入錯誤，且原本的矩陣不被破壞 | 依序輸入：<br>順序顛倒（先 1 1 5 再 0 0 3）<br>列號超出範圍（2 0 5）<br>格式錯誤（0 x 5）<br>少一個 triple<br>列數為 -1 | Error: Bad term: not in row-major order<br>Error: Bad term: index out of range<br>Error: Bad input: missing or malformed triple<br>Error: Bad input: missing or malformed triple<br>Error: Bad input: negative number<br>每次矩陣都不變：true | Error: Bad term: not in row-major order<br>Error: Bad term: index out of range<br>Error: Bad input: missing or malformed triple<br>Error: Bad input: missing or malformed triple<br>Error: Bad input: negative number<br>每次矩陣都不變：true |
| 測試十三 | Available-space list：節點是否被重複使用 | 建立 A 後釋放<br>再建立 B 後釋放<br>FreeAvailable() | 一開始 total = 0, available = 0<br>建立 A：total = 11（A 的 10 個節點加預設矩陣的 1 個）<br>釋放後 available = 11<br>建立 B 後 total 仍為 11（沒有新的 new）<br>FreeAvailable() 後 total = 0, available = 0 | start: total = 0, available = 0<br>build A: total = 11, available = 1<br>A destroyed: total = 11, available = 11<br>build B: total = 11, available = 2<br>B destroyed: total = 11, available = 11<br>FreeAvailable(): total = 0, available = 0 |

手算驗證乘法：A 的第 0 列為 (1, 0, 0, 2)，C 的第 0 行為 (2, 0, -1, 0)、第 1 行為 (0, 3, 0, 5)，所以 $(A \times C)_{0,0} = 1 \times 2 = 2$，$(A \times C)_{0,1} = 2 \times 5 = 10$；A 的第 1 列為 (0, 3, 0, 0)，所以 $(A \times C)_{1,1} = 3 \times 3 = 9$；A 的第 2 列為 (4, 0, 5, 0)，所以 $(A \times C)_{2,0} = 4 \times 2 + 5 \times (-1) = 3$，其餘為 0，與程式輸出相同。

### 編譯與執行指令

```shell
$ g++ -g main.cpp -o main.exe
$ .\main.exe
=== Test 1: operator>> / operator<< ===
A (triples):
3 4 5
0 0 1
0 3 2
1 1 3
2 0 4
2 2 5
A (dense):
1 0 0 2
0 3 0 0
4 0 5 0
print then read back, equal to A: true
4 x 2 matrix (dense):
0 7
0 0
-4 0
0 9

=== Test 2: copy constructor / operator= / destructor ===
copy equals original: true
original after deleting the copy:
1 0 0 2
0 3 0 0
4 0 5 0
d = a, equal: true
self assignment, equal: true
assign a different size (2 x 2):
0 0
0 9
A unchanged, equal: true

=== Test 3: Transpose ===
A^T (4 x 3):
1 0 4
0 3 0
0 0 5
2 0 0
transpose twice equals A: true

=== Test 4: operator+ / operator- ===
B (dense):
-1 6 0 0
0 -3 0 0
0 0 0 7
A + B (dense):
0 6 0 2
0 0 0 0
4 0 5 7
A + B terms = 5
A - B (dense):
2 -6 0 2
0 6 0 0
4 0 5 -7
(A + B) - B equals A: true
A - A is the zero matrix: 3 x 4, terms = 0

=== Test 5: operator* ===
A * C (3 x 2, triples):
3 2 4
0 0 2
0 1 10
1 1 9
2 0 3
A * C (dense):
2 10
0 9
3 0
A * I equals A: true
(A * C)^T equals C^T * A^T: true
(A + B) * C equals A * C + B * C: true

=== Test 6: edge cases ===
default matrix: 0 0 0
A + zero(3 x 4) equals A: true
zero(3 x 4) transposed: 4 3 0
zero(3 x 0) * zero(0 x 2): 3 2 0
1 x 1 matrix squared: 1 1 1
0 0 25

=== Test 7: exceptions ===
Error: Matrix dimensions do not match
Error: Matrix dimensions do not match
Error: Matrix dimensions do not match for multiplication
Error: Bad term: not in row-major order (matrix unchanged: true)
Error: Bad term: index out of range (matrix unchanged: true)
Error: Bad input: missing or malformed triple (matrix unchanged: true)
Error: Bad input: missing or malformed triple (matrix unchanged: true)
Error: Bad input: negative number (matrix unchanged: true)

=== Test 8: available-space list ===
start:           total = 0, available = 0
build A:         total = 11, available = 1
A destroyed:     total = 11, available = 11
build B:         total = 11, available = 2
B destroyed:     total = 11, available = 11
FreeAvailable(): total = 0, available = 0
```

### 結論

1. **operator>>** 與 **operator<<** 能正確讀寫矩陣，輸出可以直接再讀回來；輸入有錯時會丟出例外，且原本的矩陣不會被破壞。
2. 複製建構子、指定運算子、解構子都是深層複製與正確釋放，刪除複本不影響原矩陣，自己指定給自己也沒有問題。
3. 加、減、乘、轉置的結果都與手算相符，包含項相消、零矩陣、非方陣與維度為 0 的情況，維度不符時會丟出例外。
4. **Available-space list** 確實讓節點被重複使用，第二次建立矩陣時沒有新的 new。

## 申論及開發報告

### 為何使用環狀鏈結串列表示稀疏矩陣

稀疏矩陣大部分是 0，只儲存非零項最省空間。鏈結串列表示法的好處是：同一個節點同時在「列串列」與「行串列」中，所以可以沿著列走，也可以沿著行走，不需要像陣列那樣先轉置；而且加入或刪除一項不需要搬移其他資料。代價是每個節點多了兩個指標，標頭節點也需要 $O(\max(r, c))$ 的空間。

### 為何列與行共用標頭節點、並使用環狀串列

1. 第 $i$ 列與第 $i$ 行共用標頭節點 $H_i$，用一排標頭節點就能同時從列方向與行方向進入矩陣，節省空間。
2. 每條串列都是環狀的，走回標頭節點就代表結束，不需要另外判斷 NULL。空的列或行就是標頭節點指向自己，與非空的情況結構一致。
3. 環狀串列讓歸還節點很簡單：一列（連標頭節點）是一個環，只要改兩個指標就能整條接到 available-space list。

### 為何使用 MatrixBuilder

輸入、複製、加減乘與轉置，都是「依列優先的順序，一項一項產生結果」。把這件事集中到 **MatrixBuilder**，每個函式只要專心決定「下一項是什麼」，不必重複處理指標的串接；rowLast 與 colLast 讓每次加入只要 $O(1)$；順序與範圍的檢查也集中在同一個地方。另外它的解構子會自動呼叫 **Finish**，所以即使中途丟出例外，矩陣的結構仍然是完整的，之後可以正確釋放。

### 為何轉置可以直接走行串列

第 $j$ 行的行串列依列由小到大排列，每個節點的 (row, col) 轉置後變成 (col, row)，也就是轉置矩陣第 $j$ 列中，行號由小到大的各項。所以依序走訪每條行串列，就能直接依列優先的順序加入結果，不需要額外排序。

### 為何乘法使用 merge 的方式做內積

A 的列串列與 B 的行串列都已經依序排列，兩邊同步往後掃，只在列號與行號相同的位置做乘法，其餘位置的乘積必為 0，可以直接跳過，每次內積只需要兩條串列的長度和，而不是矩陣的維度。

### 與 Exercise 6 簡化表示法的比較

Exercise 6 的簡化表示法，是整個矩陣只用一條列串列（依列、同列依行）和一條行串列（依行、同行依列），兩條共用一個標頭節點。本程式沒有實作它，以下是理論分析：

| 函式 | 本節表示法（本程式） | 簡化表示法 |
|------|----------------------|------------|
| operator>> | $O(p+t)$ | $O(c+t)$ |
| operator<< | $O(p+t)$ | $O(t)$ |
| 複製建構子、operator= | $O(p+t)$ | $O(c+t)$ |
| 解構子 | $O(p)$ | $O(1)$ |
| operator+、operator- | $O(p+t_A+t_B)$ | $O(c+t_A+t_B)$ |
| operator\* | $O(rc+ct_A+rt_B)$ | $O(c+ct_A+rt_B)$ |
| Transpose | $O(p+t)$ | $O(r+t)$ |

1. 簡化版不需要 $p$ 個標頭節點。建立行串列時，要用長度等於行數的暫存陣列，先把各行分別串好再接起來。
2. 簡化版的所有節點都在同一條列串列的環上，整條接到 available-space list 只要改幾個指標，所以解構是 $O(1)$。
3. 簡化版沒有各列、各行自己的入口，要找某一行必須沿著整條行串列往後走；本節表示法每一列、每一行都是獨立的串列，比較適合針對單一列或行的操作。

### 設計上的取捨與注意事項

1. **指定運算子**：題目的簽名是 const，但它必須修改 \*this，所以改成 Matrix& operator=(const Matrix&)，並用「先複製再交換」實作。
2. **friend 函式的權限**：operator<< 與 operator>> 是 friend 函式，不是 MatrixNode 的 friend，不能直接存取節點的 private 成員，所以實際的走訪與讀取放在 Matrix 的成員函式中，friend 函式只負責呼叫它們。
3. **回傳矩陣**：operator+、operator\* 等以傳值回傳，可能呼叫複製建構子，所以複製建構子必須是深層複製，否則兩個矩陣會共用同一批節點而重複釋放。
4. **輸入檢查**：輸入若不是列優先順序、超出範圍或格式錯誤，一律丟出例外；值為 0 的項不會被存入。

### 限制與可改進之處

1. 係數型別固定為 int，沒有處理溢位，也不是 template。
2. 乘法對每一個 $(i, j)$ 都做一次內積，若 B 有很多全是 0 的行，可以先記錄非空的行，略過它們，讓時間更接近只與非零項數有關。
3. 每次運算都回傳新矩陣；若要避免多餘的複製，可以改用 C++11 的移動語意。
4. Available-space list 是所有矩陣共用的 static 成員，沒有處理多執行緒的同步問題。