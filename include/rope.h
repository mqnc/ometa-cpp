#pragma once

#include <variant>
#include <memory>
#include <array>
#include <stack>
#include <string_view>
#include <ranges>
#include <cassert>

#include "source.h"

namespace ometa {

template <typename T>
class Rope {

	using iterator_type = decltype(std::ranges::cbegin(std::declval<T&>()));
	using sentinel_type = decltype(std::ranges::cend(std::declval<T&>()));
	using Leaf = std::ranges::subrange<iterator_type, iterator_type>;

	struct Children{Rope<T> left; Rope<T> right;};

	class Empty{};
	using Node = const std::variant<Empty, Leaf, Children>;
	using NodePtr = std::shared_ptr<Node>;
	NodePtr node;

	iterator_type endToIterator(iterator_type begin, sentinel_type end){
		iterator_type endIt = begin;
		while(endIt != end){endIt++;}
		return endIt;
	}

	Rope(Rope<T> left, Rope<T> right):
	node{std::make_shared<Node>(Children{std::move(left), std::move(right)})} {}

	static bool isEmpty(const Node& n) { return std::holds_alternative<Empty>(n); }
	static bool isLeaf(const Node& n) { return std::holds_alternative<Leaf>(n); }
	static bool hasChildren(const Node& n) { return std::holds_alternative<Children>(n); }
	static const Leaf& getLeaf(const Node& n) { return std::get<Leaf>(n); }
	static const Rope<T>& getLeftChild(const Node& n) { return std::get<Children>(n).left; }
	static const Rope<T>& getRightChild(const Node& n) { return std::get<Children>(n).right; }

	class SentinelTag{};
	class LeafTag{};

	Rope(Leaf subrange, LeafTag):
	node{subrange.empty()
		? std::make_shared<Node>(Empty{})
		: std::make_shared<Node>(subrange)} {}

public:

	Rope():
	node{std::make_shared<Node>(Empty{})} {}

	Rope(iterator_type begin, iterator_type end):
	Rope{Leaf(begin, end), LeafTag{}} {}

	Rope(iterator_type begin, sentinel_type end)
	requires (!std::same_as<iterator_type, sentinel_type>):
	Rope{begin, endToIterator(begin, end)} {}

	Rope(const T& data): Rope(data.begin(), data.end()) {}

	size_t size() const {
		if (isEmpty(*node)){ return 0; }
		else if (isLeaf(*node)){ return getLeaf(*node).size(); }
		else { return getLeftChild(*node).size() + getRightChild(*node).size(); }
	}

	friend Rope<T> operator+(const Rope<T>& lhs, const Rope<T>& rhs) {
		// ensure that only a top level Rope can be empty, never a child
		if (isEmpty(*rhs.node)){return lhs;}
		if (isEmpty(*lhs.node)){return rhs;}
		return Rope<T>(lhs, rhs);
	}

	class Iterator {

		const Node* rootNode = nullptr;
		const Node* currentNode = nullptr;

		// stack of nodes where we still have to traverse the right subtree
		std::stack<const Node*> pendingRightChildren;

		// subrange over which we still have to iterate within the current leaf
		Leaf currentLeafRest;

		size_t position = SIZE_MAX; // SIZE_MAX = reached end

		void descendLeft(){
			while (hasChildren(*currentNode)) {
				pendingRightChildren.push(currentNode);
				currentNode = getLeftChild(*currentNode).node.get();
			}
			currentLeafRest = getLeaf(*currentNode);
		}

		void tryPopPendingRightChild(){
			if (!pendingRightChildren.empty()){
				currentNode = getRightChild(*pendingRightChildren.top()).node.get();
				pendingRightChildren.pop();
			}
			else {
				currentNode = nullptr;
				position = SIZE_MAX;
			}
		}

	public:

		using value_type = std::remove_cvref_t<decltype(*std::declval<iterator_type>())>;
		using difference_type = std::ptrdiff_t;

		Iterator(){}

		Iterator(const Rope<T>& root):
			rootNode{root.node.get()}
		{
			if(!isEmpty(*root.node)){
				currentNode = rootNode;
				position = 0;
				descendLeft();
			}
		}

		Iterator(const Rope<T>& root, SentinelTag):
			rootNode{root.node.get()} {}

		auto operator*() const {
			assert(currentNode != nullptr);
			return *currentLeafRest.begin();
		}

		Iterator& operator++() {
			currentLeafRest.advance(1);
			position++;
			if (currentLeafRest.empty()) {
				tryPopPendingRightChild();
				if(position != SIZE_MAX){
					descendLeft();
				}
			}
			return *this;
		}

		Iterator operator++(int) { auto tmp = *this; ++*this; return tmp; }

		bool operator==(const Iterator& other) const {
			return rootNode == other.rootNode && position == other.position;
		}

		std::ptrdiff_t operator-(const Iterator& other) const {
			return position - other.position;
		}
	};

	Iterator begin() const {
		return Iterator(*this);
	}

	Iterator end() const {
		return Iterator(*this, SentinelTag{});
	}

};

template<std::size_t N>
Rope(const char (&)[N]) -> Rope<std::string_view>;

Rope(const char*) -> Rope<std::string_view>;

auto operator""_rope_(const char* str, size_t len) {
	return Rope(wrapSource(std::string_view(str, len)));
}

auto operator+(const Rope<std::string_view>& lhs, const char* rhs) {
	return lhs + Rope(rhs);
}

auto operator+(const char* lhs, const Rope<std::string_view>& rhs) {
	return Rope(lhs) + rhs;
}

template <typename T>
auto operator*(int n, const Rope<T>& rhs) {
	auto result = Rope<T>{};
	for(int i=0; i<n; ++i){
		result = result + rhs;
	}
	return result;
}

template <typename T>
auto operator*(const Rope<T>& lhs, int n) {
	return n*lhs;
}

template <typename T>
std::ostream& operator<<(std::ostream& os, const Rope<T>& rope) {
	for (const auto& elem: rope){
		os << elem;
	}
	return os;
}

template <typename T, typename TOther>
bool operator==(const Rope<T>& lhs, const TOther& rhs) {
	if (lhs.size() != rhs.size()) return false;
	auto it = lhs.begin();
	for (const auto& elem: rhs) {
		if (elem != *it) return false;
		++it;
	}
	return true;
}

template <typename T>
bool operator==(const Rope<T>& lhs, const char* rhs) {
	return lhs == std::string_view(rhs);
}

}

namespace std {
	// so a Rope can be a key in a map
	template<typename T>
	struct hash<ometa::Rope<T>> {
		std::size_t operator()(const ometa::Rope<T>& rope) const {
			std::string s;
			s.reserve(rope.size());
			for (const char c : rope){s += c;}
			return std::hash<std::string>{}(s);
		}
	};
}
