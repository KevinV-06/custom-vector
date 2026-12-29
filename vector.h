#pragma once

#include <cstddef>
#include <memory>
#include <utility>
#include <stdexcept>
#include <initializer_list>

template <typename T, typename Alloc = std::allocator<T>>
class Vector {
public:
	using traits = std::allocator_traits<Alloc>;
	using iterator = T*;
	using const_iterator = const T*;

	Vector();
	// Lets user pass a specific allocator instance to the vector.
	explicit Vector(const Alloc& alloc);
	~Vector();
	
	Vector(const Vector& other);
	Vector& operator=(const Vector& other);

	Vector(Vector&& other) noexcept;
	Vector& operator=(Vector&& other) noexcept;

	explicit Vector(std::size_t n);
	Vector(std::size_t n, const T& value);
	Vector(std::initializer_list<T> init);

	std::size_t size() const;
	std::size_t capacity() const;
	bool empty() const;

	void reserve(std::size_t new_cap);
	void push_back(const T& value);
	void push_back(T&& value);
	T& operator[](std::size_t index);
	const T& operator[](std::size_t index) const;

	iterator begin() noexcept;
	iterator end() noexcept;
	const_iterator begin() const noexcept;
	const_iterator end() const noexcept;
	const_iterator cbegin() const noexcept;
	const_iterator cend() const noexcept;

	T* data() noexcept;
	const T* data() const noexcept;
	T& front() noexcept;
	const T& front() const noexcept;
	T& back() noexcept;
	const T& back() const noexcept;
	T& at(std::size_t index);
	const T& at(std::size_t index) const;
	void pop_back();
	void clear();
	template <typename... Args>
	void emplace_back(Args&&... args);

	void resize(std::size_t n);
	void resize(std::size_t n, const T& value);

	void shrink_to_fit();

	iterator erase(const_iterator pos);
	iterator erase(const_iterator first, const_iterator last);

	iterator insert(const_iterator pos, const T& value);
	iterator insert(const_iterator pos, T&& value);

private:
	Alloc alloc_;
	// Start of the allocated block of memory.
	T* data_;
	// Number of elements currently in the vector.
	std::size_t size_;
	// Number of elements that can be stored in the currently allocated memory block.
	std::size_t capacity_;

	//Helper for shrink_to_fit
	void reallocate(std::size_t new_cap);
};

#include "vector.cpp"    