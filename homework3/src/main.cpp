#include <iostream>
#include <sstream>
using namespace std;

//前置宣告
template <class T> class Chain;
template <class T> class ChainIterator;
template <class T> class Polynomial;

//1. ChainNode：鏈結串列的節點，同時負責管理「可用空間串列 (available list)」
template <class T>
class ChainNode {
    friend class Chain<T>;
    friend class ChainIterator<T>;
    template <class U> friend class Polynomial;

public:
    ChainNode() : data(), link(0) {}
    ChainNode(const T& data) : data(data), link(0) {}
    ChainNode(const T& data, ChainNode<T>* link) : data(data), link(link) {}

    //以下三個函式只用來觀察 / 清理 available list
    static int TotalNodes() { return total; }          //目前從 heap 配置、尚未 delete 的節點數
    static int AvailCount() {                          //available list 目前有幾個節點
        int n = 0;
        for (ChainNode<T>* p = av; p != 0; p = p->link) n++;
        return n;
    }
    static void FreeAvailable() {                      //真正 delete available list 內的所有節點
        while (av != 0) {
            ChainNode<T>* next = av->link;
            delete av;
            av = next;
            total--;
        }
    }

private:
    T data;
    ChainNode<T>* link;

    static ChainNode<T>* av;//available list 的開頭
    static int total;

    //取得一個節點：available list 有就拿，沒有才 new
    static ChainNode<T>* GetNode() {
        if (av != 0) {
            ChainNode<T>* x = av;
            av = av->link;
            x->link = 0;
            return x;
        }
        total++;
        return new ChainNode<T>();
    }
    //歸還一個節點，O(1)
    static void RetNode(ChainNode<T>* x) {
        x->link = av;
        av = x;
    }
    //歸還一整條「單向鏈結串列」(first ~ last)，O(1)
    static void RetChain(ChainNode<T>* first, ChainNode<T>* last) {
        last->link = av;
        av = first;
    }
    //歸還一整條「含 header node 的環狀串列」(連 header 一起)，O(1)
    //head -> t1 -> ... -> tn -> head，改成 t1 -> ... -> tn -> head -> (舊 av)
    static void RetCircular(ChainNode<T>* head) {
        ChainNode<T>* second = head->link;
        head->link = av;
        av = second;
    }
};

template <class T> ChainNode<T>* ChainNode<T>::av = 0;
template <class T> int ChainNode<T>::total = 0;

//2. ChainIterator：走訪 Chain 的迭代器
template <class T>
class ChainIterator {
public:
    ChainIterator(ChainNode<T>* startNode = 0) : current(startNode) {}

    T& operator*() const {
        if (current == 0) throw "Dereference End()";
        return current->data;
    }
    T* operator->() const {
        if (current == 0) throw "Dereference End()";
        return &current->data;
    }
    ChainIterator<T>& operator++() {    //前置 ++
        if (current == 0) throw "Increment End()";
        current = current->link;
        return *this;
    }
    ChainIterator<T> operator++(int) {  //後置 ++
        ChainIterator<T> old = *this;
        ++(*this);
        return old;
    }
    bool operator==(const ChainIterator<T>& r) const { return current == r.current; }
    bool operator!=(const ChainIterator<T>& r) const { return current != r.current; }

private:
    ChainNode<T>* current;
};

// 3. Chain：單向鏈結串列(保留 first / last，InsertBack 為 O(1))
template <class T>
class Chain {
public:
    typedef ChainIterator<T> iterator;

    Chain() : first(0), last(0), size(0) {}
    Chain(const Chain<T>& rhs) : first(0), last(0), size(0) { Copy(rhs); }
    Chain<T>& operator=(const Chain<T>& rhs) {
        if (this != &rhs) {
            Clear();
            Copy(rhs);
        }
        return *this;
    }
    ~Chain() { Clear(); }

    bool IsEmpty() const { return first == 0; }
    int Length() const { return size; }

    iterator Begin() { return iterator(first); }
    iterator End() { return iterator(0); }

    int IndexOf(const T& x) const {
        int i = 0;
        for (ChainNode<T>* p = first; p != 0; p = p->link, i++)
            if (p->data == x) return i;
        return -1;
    }

    void InsertBack(const T& x) {
        ChainNode<T>* n = ChainNode<T>::GetNode();
        n->data = x;
        n->link = 0;
        if (last != 0) last->link = n;
        else first = n;
        last = n;
        size++;
    }

    //在第 i 個位置插入 x
    void Insert(int i, const T& x) {
        if (i < 0 || i > size) throw "Bad index";
        if (i == size) {    //含「空串列插入第 0 個」的情況
            InsertBack(x);
            return;
        }
        ChainNode<T>* n = ChainNode<T>::GetNode();
        n->data = x;
        if (i == 0) {
            n->link = first;
            first = n;
        }
        else {
            ChainNode<T>* p = first;
            for (int j = 0; j < i - 1; j++) p = p->link;
            n->link = p->link;
            p->link = n;
        }
        size++;
    }

    //刪除第 i 個節點
    void Delete(int i) {
        if (first == 0) throw "Can not delete from empty chain";
        if (i < 0 || i >= size) throw "Bad index";
        ChainNode<T>* deleteNode;
        if (i == 0) {
            deleteNode = first;
            first = first->link;
            if (first == 0) last = 0;
        }
        else {
            ChainNode<T>* p = first;
            for (int j = 0; j < i - 1; j++) p = p->link;
            deleteNode = p->link;
            p->link = deleteNode->link;
            if (deleteNode == last) last = p;
        }
        ChainNode<T>::RetNode(deleteNode);
        size--;
    }

    //輸出成 [a, b, c]（friend 函式不是 ChainNode 的 friend，所以實際走訪交給成員函式 Print）
    friend ostream& operator<<(ostream& os, const Chain<T>& c) {
        c.Print(os);
        return os;
    }

private:
    ChainNode<T>* first;
    ChainNode<T>* last;
    int size;

    void Print(ostream& os) const {
        os << "[";
        for (ChainNode<T>* p = first; p != 0; p = p->link) {
            os << p->data;
            if (p->link != 0) os << ", ";
        }
        os << "]";
    }
    //整條串列一次還給 available list，O(1)
    void Clear() {
        if (first != 0) {
            ChainNode<T>::RetChain(first, last);
            first = last = 0;
            size = 0;
        }
    }
    void Copy(const Chain<T>& rhs) {
        for (ChainNode<T>* p = rhs.first; p != 0; p = p->link) InsertBack(p->data);
    }
};

//4. Polynomial：以「含 header node 的環狀串列」表示，項依指數遞減排列
//   header node 的 exp = -1（哨兵），所以合併兩個多項式時不需要檢查 NULL
template <class T>
struct Term {
    T coef;
    int exp;
    Term() : coef(), exp(0) {}
    Term(const T& coef, int exp) : coef(coef), exp(exp) {}
};

template <class T>
class Polynomial {
    typedef ChainNode<Term<T> > Node;

public:
    Polynomial() { Init(); }
    Polynomial(const Polynomial<T>& rhs) {
        Init();
        Node* tail = head;
        for (Node* p = rhs.head->link; p != rhs.head; p = p->link)
            tail = Attach(tail, p->data.coef, p->data.exp);
    }
    Polynomial<T>& operator=(const Polynomial<T>& rhs) {
        if (this != &rhs) {
            Node::RetCircular(head);//O(1) 歸還舊的整條環狀串列
            Init();
            Node* tail = head;
            for (Node* p = rhs.head->link; p != rhs.head; p = p->link)
                tail = Attach(tail, p->data.coef, p->data.exp);
        }
        return *this;
    }
    ~Polynomial() { Node::RetCircular(head); }

    //加上一項 coef * x^exp，保持遞減排序、合併同次項、係數變 0 就刪除
    void AddTerm(const T& coef, int exp) {
        if (exp < 0) throw "Bad exponent";
        if (coef == T()) return;
        Node* prev = head;
        Node* cur = head->link;
        while (cur->data.exp > exp) {   //header 的 exp = -1，一定會停
            prev = cur;
            cur = cur->link;
        }
        if (cur->data.exp == exp) {
            cur->data.coef += coef;
            if (cur->data.coef == T()) {
                prev->link = cur->link;
                Node::RetNode(cur);
            }
        }
        else {
            Node* n = Node::GetNode();
            n->data = Term<T>(coef, exp);
            n->link = cur;
            prev->link = n;
        }
    }

    //多項式相加：O(m + n)
    Polynomial<T> operator+(const Polynomial<T>& b) const {
        Polynomial<T> c;
        Node* pa = head->link;
        Node* pb = b.head->link;
        Node* tail = c.head;
        for (;;) {
            if (pa->data.exp == pb->data.exp) {
                if (pa->data.exp == -1) break;//兩邊都回到 header，結束
                T sum = pa->data.coef + pb->data.coef;
                if (sum != T()) tail = c.Attach(tail, sum, pa->data.exp);
                pa = pa->link;
                pb = pb->link;
            }
            else if (pa->data.exp > pb->data.exp) {
                tail = c.Attach(tail, pa->data.coef, pa->data.exp);
                pa = pa->link;
            }
            else {
                tail = c.Attach(tail, pb->data.coef, pb->data.exp);
                pb = pb->link;
            }
        }
        return c;
    }

    //多項式相乘：A 的每一項乘上整個 B 得到一個已排序的部分積，再與累積結果相加
    Polynomial<T> operator*(const Polynomial<T>& b) const {
        Polynomial<T> result;
        for (Node* pa = head->link; pa != head; pa = pa->link) {
            Polynomial<T> partial;
            Node* tail = partial.head;
            for (Node* pb = b.head->link; pb != b.head; pb = pb->link)
                tail = partial.Attach(tail, pa->data.coef * pb->data.coef,
                                      pa->data.exp + pb->data.exp);
            result = result + partial;
        }
        return result;
    }

    //代入 x 求值
    T Eval(const T& x) const {
        T sum = T();
        for (Node* p = head->link; p != head; p = p->link)
            sum += p->data.coef * Power(x, p->data.exp);
        return sum;
    }

    //輸入格式：先輸入項數 n，再輸入 n 組「係數 指數」
    friend istream& operator>>(istream& is, Polynomial<T>& p) {
        int n;
        is >> n;
        p = Polynomial<T>();
        for (int i = 0; i < n; i++) {
            T coef;
            int exp;
            is >> coef >> exp;
            p.AddTerm(coef, exp);
        }
        return is;
    }

    //輸出成 3x^5 + 2x^2 - 1，零多項式輸出 0
    //（friend 函式不是 ChainNode 的 friend，所以實際走訪交給成員函式 Print）
    friend ostream& operator<<(ostream& os, const Polynomial<T>& p) {
        p.Print(os);
        return os;
    }

private:
    Node* head;//header node，exp = -1

    void Print(ostream& os) const {
        if (head->link == head) {
            os << 0;
            return;
        }
        bool firstTerm = true;
        for (Node* q = head->link; q != head; q = q->link) {
            T c = q->data.coef;
            int e = q->data.exp;
            bool neg = c < T();
            T a = neg ? -c : c;
            if (firstTerm) { if (neg) os << "-"; }
            else os << (neg ? " - " : " + ");
            firstTerm = false;
            if (e == 0 || a != T(1)) os << a;
            if (e >= 1) os << "x";
            if (e > 1) os << "^" << e;
        }
    }

    void Init() {
        head = Node::GetNode();
        head->data = Term<T>(T(), -1);
        head->link = head;//空多項式：header 指向自己
    }
    //在 tail 後面接一個新節點，並維持「最後一個節點指回 header」
    Node* Attach(Node* tail, const T& coef, int exp) {
        Node* n = Node::GetNode();
        n->data = Term<T>(coef, exp);
        n->link = head;
        tail->link = n;
        return n;
    }
    static T Power(T x, int e) {    //快速冪，O(log e)
        T r = T(1);
        while (e > 0) {
            if (e & 1) r = r * x;
            x = x * x;
            e >>= 1;
        }
        return r;
    }
};

//測試
void TestChain() {
    cout << "=== Test 1: Chain / ChainIterator ===\n";
    Chain<int> c;
    c.Insert(0, 10);
    c.Insert(0, 30);
    c.Insert(1, 20);
    cout << "chain = " << c << ", Length = " << c.Length() << "\n";
    cout << "IndexOf(30) = " << c.IndexOf(30) << "\n";
    cout << "IndexOf(99) = " << c.IndexOf(99) << "\n";

    Chain<int>::iterator xHere = c.Begin();
    Chain<int>::iterator xEnd = c.End();
    int sum = 0;
    cout << "iterate:";
    for (; xHere != xEnd; ++xHere) {
        cout << " " << *xHere;
        sum += *xHere;
    }
    cout << " | sum = " << sum << "\n";

    for (Chain<int>::iterator it = c.Begin(); it != c.End(); it++) *it *= 2;
    cout << "after *2 via iterator: " << c << "\n";

    c.InsertBack(5);
    cout << "InsertBack(5): " << c << "\n";
    c.Delete(1);
    cout << "Delete(1): " << c << "\n";
    c.Delete(0);
    cout << "Delete(0): " << c << "\n";
    c.Delete(1);
    cout << "Delete(1) (last node): " << c << "\n";
    c.InsertBack(7);
    cout << "InsertBack(7): " << c << "\n";

    Chain<int> d(c);
    d.Insert(0, 99);
    Chain<int> e;
    e = d;
    e.Delete(0);
    cout << "c = " << c << ", d = " << d << ", e = " << e << "\n";

    Chain<int> empty;
    try { empty.Delete(0); }
    catch (const char* msg) { cout << "Error: " << msg << "\n"; }
    try { c.Insert(5, 1); }
    catch (const char* msg) { cout << "Error: " << msg << "\n"; }
    try { c.Delete(10); }
    catch (const char* msg) { cout << "Error: " << msg << "\n"; }
    try { Chain<int>::iterator it = c.End(); *it; }
    catch (const char* msg) { cout << "Error: " << msg << "\n"; }
}

void TestAvailableList() {
    cout << "\n=== Test 2: Available list ===\n";
    typedef ChainNode<int> N;
    N::FreeAvailable();
    cout << "start:             total = " << N::TotalNodes() << ", available = " << N::AvailCount() << "\n";
    {
        Chain<int> c;
        for (int i = 0; i < 5; i++) c.InsertBack(i);
        cout << "build 5 nodes:     total = " << N::TotalNodes() << ", available = " << N::AvailCount() << "\n";
    }
    cout << "chain destroyed:   total = " << N::TotalNodes() << ", available = " << N::AvailCount() << "\n";
    {
        Chain<int> c;
        for (int i = 0; i < 3; i++) c.InsertBack(i);
        cout << "build 3 nodes:     total = " << N::TotalNodes() << ", available = " << N::AvailCount() << "\n";
    }
    cout << "chain destroyed:   total = " << N::TotalNodes() << ", available = " << N::AvailCount() << "\n";
    N::FreeAvailable();
    cout << "FreeAvailable():   total = " << N::TotalNodes() << ", available = " << N::AvailCount() << "\n";
}

void TestPolynomial() {
    cout << "\n=== Test 3: Polynomial (circular list with header node) ===\n";
    typedef Polynomial<int> Poly;

    istringstream inA("3  3 5  2 2  1 0");
    istringstream inB("4  -3 5  5 3  1 1  4 0");
    Poly a, b;
    inA >> a;
    inB >> b;
    cout << "A = " << a << "\n";
    cout << "B = " << b << "\n";
    cout << "A + B = " << a + b << "\n";
    cout << "A * B = " << a * b << "\n";
    cout << "A(2) = " << a.Eval(2) << ", B(2) = " << b.Eval(2) << "\n";
    cout << "(A+B)(2) = " << (a + b).Eval(2) << "\n";
    cout << "(A*B)(2) = " << (a * b).Eval(2) << ", A(2)*B(2) = " << a.Eval(2) * b.Eval(2) << "\n";

    istringstream inC("4  2 1  3 4  1 1  -2 4");//亂序、同次項要合併
    Poly c;
    inC >> c;
    cout << "unsorted input -> C = " << c << "\n";

    istringstream inZ("2  5 2  -5 2");//係數互相抵消
    Poly z;
    inZ >> z;
    cout << "cancel to zero -> Z = " << z << "\n";
    cout << "A + Z = " << a + z << ", A * Z = " << a * z << "\n";

    Poly copy(a);
    copy.AddTerm(7, 9);
    Poly assigned;
    assigned = copy;
    assigned.AddTerm(-3, 5);
    cout << "A = " << a << ", copy = " << copy << ", assigned = " << assigned << "\n";

    Polynomial<double> d;
    d.AddTerm(0.5, 2);
    d.AddTerm(1.5, 0);
    cout << "double poly D = " << d << ", D(2.0) = " << d.Eval(2.0) << "\n";

    istringstream inBad("1  2 -1");
    Poly bad;
    try { inBad >> bad; }
    catch (const char* msg) { cout << "Error: " << msg << "\n"; }

}

int main() {
    TestChain();
    TestAvailableList();
    TestPolynomial();
    ChainNode<int>::FreeAvailable();
    ChainNode<Term<int> >::FreeAvailable();
    ChainNode<Term<double> >::FreeAvailable();
    return 0;
}