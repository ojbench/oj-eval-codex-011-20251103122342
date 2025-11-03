#ifndef SJTU_PRIORITY_QUEUE_HPP
#define SJTU_PRIORITY_QUEUE_HPP

#include <cstddef>
#include <functional>
#include "exceptions.hpp"

namespace sjtu {
/**
 * @brief a container like std::priority_queue which is a heap internal.
 * **Exception Safety**: The `Compare` operation might throw exceptions for certain data.
 * In such cases, any ongoing operation should be terminated, and the priority queue should be restored to its original state before the operation began.
 */
template<typename T, class Compare = std::less<T>>
class priority_queue {
private:
    struct Node {
        T val;
        Node *l, *r;
        int dist; // null-path length for leftist heap
        Node(const T &v) : val(v), l(nullptr), r(nullptr), dist(1) {}
    };

    Node *root = nullptr;
    size_t cnt = 0;
    Compare comp;

    static int npl(Node *x) { return x ? x->dist : 0; }

    // Merge two heaps, strong exception guarantee:
    // No structural changes are made prior to all potentially-throwing comparisons beneath.
    Node* merge_nodes(Node *a, Node *b) {
        if (!a) return b;
        if (!b) return a;
        // Choose the root with higher priority (max-heap under std::less)
        // If comp(a->val, b->val) == true, then b has higher priority.
        if (comp(a->val, b->val)) {
            Node *tmp = a; a = b; b = tmp;
        }
        // Recurse on right child; do not mutate 'a' until recursion succeeds
        Node *mergedRight = merge_nodes(a->r, b);
        // Safe to mutate now
        a->r = mergedRight;
        // Maintain leftist property: npl(left) >= npl(right)
        if (npl(a->l) < npl(a->r)) {
            Node *tmp = a->l; a->l = a->r; a->r = tmp;
        }
        a->dist = npl(a->r) + 1;
        return a;
    }

    static void delete_nodes(Node *x) {
        if (!x) return;
        delete_nodes(x->l);
        delete_nodes(x->r);
        delete x;
    }

    static Node* clone_nodes(Node *x) {
        if (!x) return nullptr;
        Node *nx = new Node(x->val);
        nx->dist = x->dist;
        nx->l = clone_nodes(x->l);
        nx->r = clone_nodes(x->r);
        return nx;
    }
public:
	/**
	 * @brief default constructor
	 */
	priority_queue() {}

	/**
	 * @brief copy constructor
	 * @param other the priority_queue to be copied
	 */
	priority_queue(const priority_queue &other) : root(nullptr), cnt(0), comp(other.comp) {
        if (other.root) {
            root = clone_nodes(other.root);
            cnt = other.cnt;
        }
    }

	/**
	 * @brief deconstructor
	 */
	~priority_queue() { delete_nodes(root); root = nullptr; cnt = 0; }

	/**
	 * @brief Assignment operator
	 * @param other the priority_queue to be assigned from
	 * @return a reference to this priority_queue after assignment
	 */
	priority_queue &operator=(const priority_queue &other) {
        if (this == &other) return *this;
        // Copy-and-swap style with manual temp to ensure strong guarantee
        Node *newRoot = nullptr;
        size_t newCnt = other.cnt;
        if (other.root) newRoot = clone_nodes(other.root);
        // Release old
        delete_nodes(root);
        root = newRoot;
        cnt = newCnt;
        comp = other.comp;
        return *this;
    }

	/**
	 * @brief get the top element of the priority queue.
	 * @return a reference of the top element.
	 * @throws container_is_empty if empty() returns true
	 */
	const T & top() const {
        if (!root) throw container_is_empty();
        return root->val;
    }

	/**
	 * @brief push new element to the priority queue.
	 * @param e the element to be pushed
	 */
	void push(const T &e) {
        Node *node = nullptr;
        try {
            node = new Node(e);
            // merge may throw (via Compare). Ensure strong guarantee.
            Node *newRoot = merge_nodes(root, node);
            root = newRoot;
            ++cnt;
        } catch (...) {
            // If merge throws due to Compare, root is unchanged (strong guarantee),
            // but we must free the newly allocated node if it wasn't linked.
            if (node) {
                // If node is still isolated (i.e., not part of the heap), delete it.
                // Given strong guarantee in merge_nodes, node is never linked on failure.
                delete_nodes(node);
            }
            throw runtime_error();
        }
    }

	/**
	 * @brief delete the top element from the priority queue.
	 * @throws container_is_empty if empty() returns true
	 */
	void pop() {
        if (!root) throw container_is_empty();
        Node *oldRoot = root;
        try {
            Node *newRoot = merge_nodes(root->l, root->r);
            // Now safe to mutate and delete old root
            root = newRoot;
            delete oldRoot;
            --cnt;
        } catch (...) {
            // Root and its children remain intact due to strong guarantee
            throw runtime_error();
        }
    }

	/**
	 * @brief return the number of elements in the priority queue.
	 * @return the number of elements.
	 */
	size_t size() const { return cnt; }

	/**
	 * @brief check if the container is empty.
	 * @return true if it is empty, false otherwise.
	 */
	bool empty() const { return cnt == 0; }

	/**
	 * @brief merge another priority_queue into this one.
	 * The other priority_queue will be cleared after merging.
	 * The complexity is at most O(logn).
	 * @param other the priority_queue to be merged.
	 */
	void merge(priority_queue &other) {
        if (&other == this) return; // Merging with self: nothing to do
        // Attempt to merge roots with strong exception guarantee
        Node *a = root;
        Node *b = other.root;
        try {
            Node *newRoot = merge_nodes(a, b);
            root = newRoot;
            cnt += other.cnt;
            // Clear other
            other.root = nullptr;
            other.cnt = 0;
        } catch (...) {
            // On failure, both heaps must remain unchanged
            throw runtime_error();
        }
    }
};

}

#endif
