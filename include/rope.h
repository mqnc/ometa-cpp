#pragma once

#include "empty.h"
#include <variant>
#include <memory>
#include <array>
#include <stack>
#include <string_view>
#include <ranges>

namespace ometa {

template <typename T>
class Rope {
public:
	using iterator_type = decltype(std::ranges::cbegin(std::declval<T&>()));
	using sentinel_type = decltype(std::ranges::cend(std::declval<T&>()));

	using Leaf = std::ranges::subrange<iterator_type, iterator_type>;

	struct Children{
		std::shared_ptr<Rope<T>> left;
		std::shared_ptr<Rope<T>> right;
	};

private:
	std::variant<Empty, Leaf, Children> node;
public:

	bool isEmpty() const { return std::holds_alternative<Empty>(node); }
	bool isLeaf() const { return std::holds_alternative<Leaf>(node); }
	bool hasChildren() const { return std::holds_alternative<Children>(node); }
	const Leaf& getLeaf() const { return std::get<Leaf>(node); }
	const Rope<T>* getLeft() const { return std::get<Children>(node).left.get(); }
	const Rope<T>* getRight() const { return std::get<Children>(node).right.get(); }

public:

	Rope():
	node{Empty{}} {}

	Rope(Leaf seg): node(seg) {}

	Rope(iterator_type begin, iterator_type end):
	node{Leaf(begin, end)} {}

	Rope(iterator_type begin, sentinel_type end)
	requires (!std::same_as<iterator_type, sentinel_type>)
	{
		iterator_type endIt = begin;
		while(endIt != end){endIt++;}
		node = Leaf(begin, endIt);
	}

	Rope(const T& data): Rope(data.begin(), data.end()) {}

	Rope(
		std::shared_ptr<Rope<T>> left,
		std::shared_ptr<Rope<T>> right	
	):
	node{Children{std::move(left), std::move(right)}} {}

	size_t size() const {
		if (isEmpty()){ return 0; }
		else if (isLeaf()){ return getLeaf().size(); }
		else { return getLeft()->size() + getRight()->size(); }
	}

	class Sentinel {};

	class Iterator {

		const Rope<T>* node;

		// stack of nodes where we still have to traverse the right subtree
		std::stack<const Rope<T>*> pendingRightChildren;

		// subrange over which we still have to iterate within the current leaf
		Leaf currentLeafRest;

		void tryPopPendingRightChild(){
			if (pendingRightChildren.size() != 0){
				node = pendingRightChildren.top()->getRight();
				pendingRightChildren.pop();
			}
			else {
				node = nullptr;
			}
		}

		void traverse(){
			while (node != nullptr) {
				if(node->hasChildren()){
					pendingRightChildren.push(node);
					node = node->getLeft();
					continue;
				}

				if (node->isEmpty() || node->isLeaf() && node->getLeaf().empty()) {
					tryPopPendingRightChild();
					continue;
				}
				
				// node is a leaf and not empty
				currentLeafRest = node->getLeaf();
				break;
			}
		}

	public:

		Iterator(const Rope<T>* root) {
			node = root;
			traverse();
		}

		auto operator*() const {
			assert(node != nullptr);
			return *currentLeafRest.begin();
		}

		Iterator& operator++() {
			currentLeafRest.advance(1);
			
			if (currentLeafRest.empty()) {
				tryPopPendingRightChild();
				traverse();
			}
			return *this;
		}

		bool operator==(Sentinel) const {
			return node == nullptr;
		}
	};

	Iterator begin() const {
		return Iterator(this);
	}

	Sentinel end() const {
		return Sentinel{};
	}

};

auto operator""_rope_(const char* str, size_t len) {
	return Rope<std::string_view>(std::string_view(str, len));
}

template <typename T>
Rope<T> operator+(const Rope<T>& lhs, const Rope<T>& rhs) {
	// std::cout << lhs << "\n+\n" << rhs << "\n=\n" << Rope<T>({
	// 	std::make_shared<Rope<T>>(lhs),
	// 	std::make_shared<Rope<T>>(rhs)
	// }) << "\n------------\n";
	return Rope<T>({
		std::make_shared<Rope<T>>(lhs),
		std::make_shared<Rope<T>>(rhs)
	});
}

Rope<std::string_view> operator+(const Rope<std::string_view>& lhs, const char* rhs) {
	return lhs + Rope<std::string_view>(rhs);
}

Rope<std::string_view> operator+(const char* lhs, const Rope<std::string_view>& rhs) {
	return Rope<std::string_view>(lhs) + rhs;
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

// template <typename TData1, typename TData2>
// bool operator==(const Rope<TData1>& lhs, const Rope<TData2>& rhs) {
// 	return lhs == rhs;
// }

// template <typename TOther, typename T>
// bool operator==(const TOther& lhs, const Rope<T>& rhs) {
// 	return rhs == lhs;
// }

}

namespace std {
	// so a Rope<std::string_view> can be a key in a map
	template<>
	struct hash<ometa::Rope<std::string_view>> {
		std::size_t operator()(const ometa::Rope<std::string_view>& rope) const {
			std::string s;
			s.reserve(rope.size());
			for (const char c : rope){s += c;}
			return std::hash<std::string>{}(s);
		}
	};
}
