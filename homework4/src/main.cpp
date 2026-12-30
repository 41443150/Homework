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