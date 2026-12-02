# 41443150

作業三

## 解題說明

### 問題描述

本題要求依序實作下列類別，並完成加分項：
 
1. **ChainNode**：鏈結串列的節點。
2. **Chain**：單向鏈結串列。
3. **ChainIterator**：走訪 **Chain** 的迭代器，需支援題目給的用法：

```cpp
Chain<int>::iterator xHere = x.Begin();
Chain<int>::iterator xEnd = x.End();
```

4. **Polynomial**：以「含 header node 的環狀串列」表示多項式（Circular List Representation of Polynomials），項的係數與指數放在 **Term** 中。
5. （加分）**Available Lists**：維護一條可用空間串列，節點用完後不直接 delete，而是回收再利用。

### 解題策略

1. **ChainNode**：存放 data 與 link，並用 static 成員 av 管理 available list，提供：
   - **GetNode**：av 有節點就取出使用，沒有才 new。
   - **RetNode**：歸還單一節點。
   - **RetChain**：把整條單向串列一次接到 av 前面。
   - **RetCircular**：把整條含 header 的環狀串列一次接到 av 前面。
2. **Chain**：同時保留 first 與 last 兩個指標，讓在尾端插入只要 $O(1)$；提供 **Insert**、**Delete**、**IndexOf**、**Begin**、**End**，並自行實作複製建構子、operator= 與解構子，避免重複釋放。
3. **ChainIterator**：包裝一個節點指標，實作解參考、前置與後置遞增、== 與 !=；**End** 回傳指向 NULL 的 iterator，走訪到尾端時就會與它相等。
4. **Polynomial**：
   - 每一項依指數遞減排列，串成環狀串列。
   - Header node 的指數設為 $-1$ 當作哨兵，兩個多項式相加時，只要兩邊指數同時為 $-1$ 就代表結束，不需要另外判斷 NULL。
   - 係數為 0 的項不保留，也不會出現重複指數。
5. **多項式加法**：兩條串列同步走訪、比較指數：
   - 指數相同 → 係數相加（結果為 0 則不放入）。
   - 指數不同 → 先放入指數較大的那一項。
6. **多項式乘法**：A 的每一項乘上整個 B，得到一個已排序的部分積，再與累積結果相加。
7. **多項式求值**：走訪每一個非零項，用快速冪計算 $x$ 的指數次方，再加總。
8. **輸入輸出**：
   - **>>**：先讀項數 $n$，再讀 $n$ 組「係數 指數」，每讀一項就用 **AddTerm** 併入，因此輸入不需事先排序，同指數的項也會自動合併。
   - **<<**：由高次到低次輸出成 **3x^5 + 2x^2 + 1** 的格式，並處理係數為 $\pm 1$、指數為 0 或 1、零多項式等特殊情況。
9. **Available List 的使用**：**Chain** 與 **Polynomial** 的解構子都只改幾個指標，就能把整條串列在 $O(1)$ 內還給 av；之後取得節點時先從 av 拿，沒有才 new。

## 程式實作

以下為完整程式碼：

```cpp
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
```

## 效能分析

設 **Chain** 的長度為 $n$；兩個多項式分別有 $m$、 $k$ 個非零項； $t$ 表示單一多項式的項數； $e$ 表示最大指數。

### Chain 與 ChainIterator

| 函式 | 時間複雜度 | 空間複雜度 |
|------|-----------|-----------|
| Begin、End、iterator 的解參考與遞增 | $O(1)$ | $O(1)$ |
| InsertBack（在尾端插入） | $O(1)$ | $O(1)$ |
| Insert(i, x) | $O(i)$，最差 $O(n)$ | $O(1)$ |
| Delete(i) | $O(i)$，最差 $O(n)$ | $O(1)$ |
| IndexOf(x) | $O(n)$ | $O(1)$ |
| 複製建構子、operator= | $O(n)$ | $O(n)$ |
| 解構子（整條還給 available list） | $O(1)$ | $O(1)$ |
| GetNode、RetNode | $O(1)$ | $O(1)$ |

### Polynomial

| 函式 | 時間複雜度 | 空間複雜度 |
|------|-----------|-----------|
| Polynomial() | $O(1)$ | $O(1)$ |
| 複製建構子、operator=、解構子 | $O(t)$、 $O(t)$、 $O(1)$ | $O(t)$ |
| AddTerm | $O(t)$ | $O(1)$ |
| operator+（加法） | $O(m+k)$ | $O(m+k)$（結果最多 $m+k$ 項） |
| operator\*（乘法） | $O(m^2k)$ | $O(mk)$ |
| Eval | $O(m\log e)$ | $O(1)$ |
| operator<< | $O(t)$ | $O(1)$ |
| operator>>（讀入 $t$ 項） | $O(t^2)$ | $O(t)$ |

說明：

1. 乘法中，第 $i$ 個部分積加進累積結果時，累積結果最多有 $i \times k$ 項，所以相加成本為 $O(ik + k)$，總成本為 $\sum_{i=1}^{m} O(ik) = O(m^2 k)$；結果最多有 $mk$ 項，所以空間為 $O(mk)$。
2. 加法的兩條串列各只走訪一次，所以是 $O(m + k)$。
3. 使用 available list 後，節點不會立刻還給作業系統，直到呼叫 FreeAvailable，因此程式會多保留「歷史最高使用量」的節點數，這是用空間換取配置與釋放速度的取捨。

## 測試與驗證

### 測試案例

測試資料已寫在 main 的測試函式中，不需要另外輸入。多項式以「項數 係數 指數 係數 指數 ...」的格式讀入，例如 **3 3 5 2 2 1 0** 代表 $3x^5 + 2x^2 + 1$。**Eval** 以 $x = 2$ 代入。
 
| 測試案例 | 測試目的 | 輸入或操作 | 預期輸出 | 實際輸出 |
|----------|----------|------------|----------|----------|
| 測試一 | Chain 插入與搜尋 | Insert(0, 10)<br>Insert(0, 30)<br>Insert(1, 20)<br>IndexOf(30)、IndexOf(99) | chain = [30, 20, 10], Length = 3<br>IndexOf(30) = 0<br>IndexOf(99) = -1 | chain = [30, 20, 10], Length = 3<br>IndexOf(30) = 0<br>IndexOf(99) = -1 |
| 測試二 | iterator 走訪 | 用 Begin() 與 End() 走訪並加總 | iterate: 30 20 10 \| sum = 60 | iterate: 30 20 10 \| sum = 60 |
| 測試三 | 透過 iterator 修改、尾端插入 | 每個元素乘 2<br>InsertBack(5) | [60, 40, 20]<br>[60, 40, 20, 5] | [60, 40, 20]<br>[60, 40, 20, 5] |
| 測試四 | 刪除頭、中、尾，並驗證 last 指標 | Delete(1)<br>Delete(0)<br>Delete(1)（最後一個節點）<br>InsertBack(7) | [60, 20, 5]<br>[20, 5]<br>[20]<br>[20, 7] | [60, 20, 5]<br>[20, 5]<br>[20]<br>[20, 7] |
| 測試五 | 複製建構子與 operator= | c = [20, 7]<br>d 為 c 的複本後在最前面插入 99<br>e = d 後刪除第一個 | c = [20, 7]<br>d = [99, 20, 7]<br>e = [20, 7] | c = [20, 7]<br>d = [99, 20, 7]<br>e = [20, 7] |
| 測試六 | Chain 與 iterator 例外 | 空串列 Delete(0)<br>Insert(5, 1)<br>Delete(10)<br>解參考 End() | Error: Can not delete from empty chain<br>Error: Bad index<br>Error: Bad index<br>Error: Dereference End() | Error: Can not delete from empty chain<br>Error: Bad index<br>Error: Bad index<br>Error: Dereference End() |
| 測試七 | Available List：節點是否被重複使用 | 建 5 個節點後釋放<br>再建 3 個節點後釋放<br>FreeAvailable() | total = 5, available = 5<br>total = 5, available = 2（沒有新的 new）<br>total = 5, available = 5<br>total = 0, available = 0 | total = 5, available = 5<br>total = 5, available = 2<br>total = 5, available = 5<br>total = 0, available = 0 |
| 測試八 | 一般情況：加法中有高次項相消 | A: 3 3 5 2 2 1 0<br>B: 4 -3 5 5 3 1 1 4 0 | A = 3x^5 + 2x^2 + 1<br>B = -3x^5 + 5x^3 + x + 4<br>A + B = 5x^3 + 2x^2 + x + 5 | A = 3x^5 + 2x^2 + 1<br>B = -3x^5 + 5x^3 + x + 4<br>A + B = 5x^3 + 2x^2 + x + 5 |
| 測試九 | 乘法與求值 | 同測試八的 A、B | A \* B = -9x^10 + 15x^8 - 6x^7 + 3x^6 + 19x^5 + 7x^3 + 8x^2 + x + 4<br>A(2) = 105, B(2) = -50<br>(A+B)(2) = 55<br>(A\*B)(2) = -5250 | A \* B = -9x^10 + 15x^8 - 6x^7 + 3x^6 + 19x^5 + 7x^3 + 8x^2 + x + 4<br>A(2) = 105, B(2) = -50<br>(A+B)(2) = 55<br>(A\*B)(2) = -5250 |
| 測試十 | 輸入未排序、有重複指數 | C: 4 2 1 3 4 1 1 -2 4 | C = x^4 + 3x | C = x^4 + 3x |
| 測試十一 | 零多項式與完全抵銷 | Z: 2 5 2 -5 2 | Z = 0<br>A + Z = 3x^5 + 2x^2 + 1<br>A \* Z = 0 | Z = 0<br>A + Z = 3x^5 + 2x^2 + 1<br>A \* Z = 0 |
| 測試十二 | Polynomial 的複製建構子與 operator= | copy 為 A 的複本，再加上 7x^9<br>assigned = copy，再加上 -3x^5 | A 維持不變<br>copy = 7x^9 + 3x^5 + 2x^2 + 1<br>assigned = 7x^9 + 2x^2 + 1 | A = 3x^5 + 2x^2 + 1<br>copy = 7x^9 + 3x^5 + 2x^2 + 1<br>assigned = 7x^9 + 2x^2 + 1 |
| 測試十三 | 係數型別為 double | D = 0.5x^2 + 1.5，Eval(2.0) | D = 0.5x^2 + 1.5<br>D(2.0) = 3.5 | D = 0.5x^2 + 1.5<br>D(2.0) = 3.5 |
| 測試十四 | 指數為負數 | 輸入 1 2 -1 | Error: Bad exponent | Error: Bad exponent |

手算驗證乘法： $(3x^5 + 2x^2 + 1)(-3x^5 + 5x^3 + x + 4) = -9x^{10} + 15x^8 - 6x^7 + 3x^6 + 19x^5 + 7x^3 + 8x^2 + x + 4$，且 $A(2) \times B(2) = 105 \times (-50) = -5250$，與程式的 $(A \times B)(2)$ 相同。

### 編譯與執行指令

```shell
$ cl.exe /Zi /EHsc /nologo /Fe:main.exe main.cpp
$ .\main.exe
=== Test 1: Chain / ChainIterator ===
chain = [30, 20, 10], Length = 3
IndexOf(30) = 0
IndexOf(99) = -1
iterate: 30 20 10 | sum = 60
after *2 via iterator: [60, 40, 20]
InsertBack(5): [60, 40, 20, 5]
Delete(1): [60, 20, 5]
Delete(0): [20, 5]
Delete(1) (last node): [20]
InsertBack(7): [20, 7]
c = [20, 7], d = [99, 20, 7], e = [20, 7]
Error: Can not delete from empty chain
Error: Bad index
Error: Bad index
Error: Dereference End()

=== Test 2: Available list ===
start:             total = 0, available = 0
build 5 nodes:     total = 5, available = 0
chain destroyed:   total = 5, available = 5
build 3 nodes:     total = 5, available = 2
chain destroyed:   total = 5, available = 5
FreeAvailable():   total = 0, available = 0

=== Test 3: Polynomial (circular list with header node) ===
A = 3x^5 + 2x^2 + 1
B = -3x^5 + 5x^3 + x + 4
A + B = 5x^3 + 2x^2 + x + 5
A * B = -9x^10 + 15x^8 - 6x^7 + 3x^6 + 19x^5 + 7x^3 + 8x^2 + x + 4
A(2) = 105, B(2) = -50
(A+B)(2) = 55
(A*B)(2) = -5250, A(2)*B(2) = -5250
unsorted input -> C = x^4 + 3x
cancel to zero -> Z = 0
A + Z = 3x^5 + 2x^2 + 1, A * Z = 0
A = 3x^5 + 2x^2 + 1, copy = 7x^9 + 3x^5 + 2x^2 + 1, assigned = 7x^9 + 2x^2 + 1
double poly D = 0.5x^2 + 1.5, D(2.0) = 3.5
Error: Bad exponent
```

### 結論

1. Chain 的插入、刪除、搜尋與 iterator 走訪都正確，邊界情況（頭、尾、空串列、不合法位置）皆能處理。
2. Available list 確實讓節點被重複使用，第二次建立串列時沒有新的 new。
3. Polynomial 的加法、乘法、求值結果都與手算一致，並能正確處理合併同次項與係數抵消。

## 申論及開發報告

### 為什麼用鏈結串列表示多項式

多項式通常是稀疏的，例如 $x^{1000} + 1$，用陣列會浪費大量空間；鏈結串列只儲存非零項，而且合併兩個多項式時可以直接接上新節點，不需要搬移資料。

### 為什麼用環狀串列與 header node

1. 空多項式與非空多項式的結構一致，header 永遠存在，插入與刪除不需要特別處理第一個節點。
2. Header 的指數設為 $-1$ 當作哨兵，比較指數的迴圈自然會停在 header，加法不需要反覆檢查 NULL，程式更簡潔。
3. 環狀串列讓整條串列的歸還只要改兩個指標，達到 $O(1)$。

### 為什麼用 Available List

沒有 available list 時，解構一條長度 $n$ 的串列需要逐一 delete，成本 $O(n)$；多項式運算又會大量產生暫存節點，例如乘法的部分積。回收節點可以把釋放成本降到 $O(1)$，並減少 new 與 delete 的次數。代價是節點不會立即還給系統，所以另外提供 FreeAvailable，在程式結束前清空。

### 為什麼用 Iterator

Iterator 把「怎麼走訪」與「串列內部結構」分開，使用者不需要知道 ChainNode，只要 Begin、End、遞增、解參考就能走訪；日後若底層改成別的結構，使用端的程式碼不用改。

### 為什麼 Chain 要同時保留 first 與 last

只有 first 時，在尾端插入需要走到最後一個節點，成本 $O(n)$；多保留 last 後變成 $O(1)$，而且把整條串列接到 available list 也需要 last。代價是刪除最後一個節點時要記得更新 last，這也是測試中特別驗證的情況。

### 開發過程中修正的問題

草稿階段的程式有幾個錯誤，修正後才通過測試：

1. IndexOf 使用了不存在的成員 next，應為 link。
2. Insert 建立新節點時把索引當成資料存進去，應該存要插入的值。
3. Insert 的迴圈結構有誤，位置超出範圍時也沒有正確丟出例外。
4. Delete 只處理了刪除第一個節點，且沒有真的釋放節點。
5. 預設建構的 ChainNode 沒有初始化 link，可能留下未定義的指標值。
6. 多項式的輸出運算子不是 ChainNode 的 friend，不能直接存取節點的 private 成員，改成呼叫類別內的成員函式來走訪，解決 VS 的編譯錯誤。

### 限制與可改進之處

1. 乘法為 $O(m^2 k)$，若改用其他合併方式，可以改善最差情況。
2. 求值時每一項各自計算快速冪；若改用依指數遞減的稀疏 Horner 法，可以共用中間結果。
3. Available list 是依型別共用的 static 成員，沒有處理多執行緒的同步問題。
