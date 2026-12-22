#pragma once
#include "Item.h"
#include <algorithm>
#include <queue>
#include <stack>
#include <vector>
#include <string>

// Singly linked list: owns the complete item records.
class ItemList {
    struct Node {
        Item data;
        Node* next;
        explicit Node(const Item& item) : data(item), next(nullptr) {}
    };
    Node* head = nullptr;
    Node* tail = nullptr;
    int count = 0;

public:
    ItemList() = default;
    ~ItemList() { clear(); }
    ItemList(const ItemList&) = delete;
    ItemList& operator=(const ItemList&) = delete;

    void clear() {
        while (head) {
            Node* old = head;
            head = head->next;
            delete old;
        }
        tail = nullptr;
        count = 0;
    }

    bool add(const Item& item) {
        if (find(item.id)) return false;
        Node* n = new Node(item);
        if (!head) head = tail = n;
        else { tail->next = n; tail = n; }
        ++count;
        return true;
    }

    Item* find(int id) {
        for (Node* p = head; p; p = p->next)
            if (p->data.id == id) return &p->data;
        return nullptr;
    }

    const Item* find(int id) const {
        for (Node* p = head; p; p = p->next)
            if (p->data.id == id) return &p->data;
        return nullptr;
    }

    bool remove(int id, Item* removed = nullptr) {
        Node* prev = nullptr;
        Node* cur = head;
        while (cur) {
            if (cur->data.id == id) {
                if (removed) *removed = cur->data;
                if (prev) prev->next = cur->next;
                else head = cur->next;
                if (tail == cur) tail = prev;
                delete cur;
                --count;
                return true;
            }
            prev = cur;
            cur = cur->next;
        }
        return false;
    }

    bool update(const Item& item) {
        Item* existing = find(item.id);
        if (!existing) return false;
        *existing = item;
        return true;
    }

    std::vector<Item> toVector() const {
        std::vector<Item> result;
        for (Node* p = head; p; p = p->next) result.push_back(p->data);
        return result;
    }

    std::vector<Item> searchText(const std::string& query) const {
        std::vector<Item> result;
        std::string q = query;
        std::transform(q.begin(), q.end(), q.begin(), ::tolower);
        for (Node* p = head; p; p = p->next) {
            std::string combined = p->data.name + " " + p->data.category + " " +
                                   p->data.location + " " + p->data.description;
            std::transform(combined.begin(), combined.end(), combined.begin(), ::tolower);
            if (combined.find(q) != std::string::npos) result.push_back(p->data);
        }
        return result;
    }

    int size() const { return count; }
};

// AVL tree: indexes item IDs for balanced O(log n) lookup.
class AVLTree {
    struct Node {
        int key, height;
        Node *left, *right;
        explicit Node(int k) : key(k), height(1), left(nullptr), right(nullptr) {}
    };
    Node* root = nullptr;

    int h(Node* n) const { return n ? n->height : 0; }
    int balance(Node* n) const { return n ? h(n->left) - h(n->right) : 0; }
    void fix(Node* n) { n->height = 1 + std::max(h(n->left), h(n->right)); }

    Node* rotateRight(Node* y) {
        Node* x = y->left; Node* t = x->right;
        x->right = y; y->left = t; fix(y); fix(x); return x;
    }
    Node* rotateLeft(Node* x) {
        Node* y = x->right; Node* t = y->left;
        y->left = x; x->right = t; fix(x); fix(y); return y;
    }
    Node* insertNode(Node* n, int key) {
        if (!n) return new Node(key);
        if (key < n->key) n->left = insertNode(n->left, key);
        else if (key > n->key) n->right = insertNode(n->right, key);
        else return n;
        fix(n);
        int b = balance(n);
        if (b > 1 && key < n->left->key) return rotateRight(n);
        if (b < -1 && key > n->right->key) return rotateLeft(n);
        if (b > 1 && key > n->left->key) { n->left = rotateLeft(n->left); return rotateRight(n); }
        if (b < -1 && key < n->right->key) { n->right = rotateRight(n->right); return rotateLeft(n); }
        return n;
    }
    Node* minNode(Node* n) { while (n && n->left) n = n->left; return n; }
    Node* eraseNode(Node* n, int key) {
        if (!n) return nullptr;
        if (key < n->key) n->left = eraseNode(n->left, key);
        else if (key > n->key) n->right = eraseNode(n->right, key);
        else {
            if (!n->left || !n->right) {
                Node* child = n->left ? n->left : n->right;
                delete n; return child;
            }
            Node* successor = minNode(n->right);
            n->key = successor->key;
            n->right = eraseNode(n->right, successor->key);
        }
        fix(n);
        int b = balance(n);
        if (b > 1 && balance(n->left) >= 0) return rotateRight(n);
        if (b > 1 && balance(n->left) < 0) { n->left = rotateLeft(n->left); return rotateRight(n); }
        if (b < -1 && balance(n->right) <= 0) return rotateLeft(n);
        if (b < -1 && balance(n->right) > 0) { n->right = rotateRight(n->right); return rotateLeft(n); }
        return n;
    }
    bool containsNode(Node* n, int key) const {
        if (!n) return false;
        if (key == n->key) return true;
        return key < n->key ? containsNode(n->left, key) : containsNode(n->right, key);
    }
    void destroy(Node* n) {
        if (!n) return;
        destroy(n->left); destroy(n->right); delete n;
    }
public:
    ~AVLTree() { destroy(root); }
    void clear() { destroy(root); root = nullptr; }
    void insert(int key) { root = insertNode(root, key); }
    void remove(int key) { root = eraseNode(root, key); }
    bool contains(int key) const { return containsNode(root, key); }
};

// FIFO claim queue.
class ClaimQueue {
    std::queue<Claim> q;
public:
    void enqueue(const Claim& c) { q.push(c); }
    bool empty() const { return q.empty(); }
    Claim front() const { return q.empty() ? Claim{} : q.front(); }
    bool dequeue(Claim& out) {
        if (q.empty()) return false;
        out = q.front(); q.pop(); return true;
    }
    std::vector<Claim> toVector() const {
        std::queue<Claim> copy = q;
        std::vector<Claim> result;
        while (!copy.empty()) { result.push_back(copy.front()); copy.pop(); }
        return result;
    }
    void rebuild(const std::vector<Claim>& claims) {
        q = {};
        for (const auto& c : claims) if (c.status == "Pending") q.push(c);
    }
};

// Stack stores snapshots for undo.
struct Snapshot {
    std::vector<Item> items;
    std::vector<Claim> claims;
};
class UndoStack {
    std::stack<Snapshot> history;
public:
    void push(const Snapshot& s) { history.push(s); }
    bool pop(Snapshot& s) {
        if (history.empty()) return false;
        s = history.top(); history.pop(); return true;
    }
    bool empty() const { return history.empty(); }
};

// Max heap: larger priority number is served first.
class PriorityHeap {
    std::vector<Item> heap;
    static bool higher(const Item& a, const Item& b) {
        if (a.priority != b.priority) return a.priority > b.priority;
        return a.id < b.id;
    }
    void siftUp(int i) {
        while (i > 0) {
            int p = (i - 1) / 2;
            if (!higher(heap[i], heap[p])) break;
            std::swap(heap[i], heap[p]); i = p;
        }
    }
    void siftDown(int i) {
        while (true) {
            int l = 2*i+1, r = 2*i+2, best = i;
            if (l < (int)heap.size() && higher(heap[l], heap[best])) best = l;
            if (r < (int)heap.size() && higher(heap[r], heap[best])) best = r;
            if (best == i) break;
            std::swap(heap[i], heap[best]); i = best;
        }
    }
public:
    void clear() { heap.clear(); }
    void insert(const Item& item) { heap.push_back(item); siftUp((int)heap.size()-1); }
    bool pop(Item& out) {
        if (heap.empty()) return false;
        out = heap.front(); heap.front() = heap.back(); heap.pop_back();
        if (!heap.empty()) siftDown(0);
        return true;
    }
    std::vector<Item> sortedItems() const {
        PriorityHeap copy = *this;
        std::vector<Item> result; Item item;
        while (copy.pop(item)) result.push_back(item);
        return result;
    }
};
