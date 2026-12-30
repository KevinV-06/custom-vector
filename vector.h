#pragma once

#include <cstddef>
#include <memory>
#include <utility>
#include <stdexcept>
#include <initializer_list>
#include <algorithm>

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

	std::size_t size() const noexcept;
	std::size_t capacity() const noexcept;
	bool empty() const noexcept;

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
	void pop_back() noexcept;
	void clear() noexcept;
	template <typename... Args>
	void emplace_back(Args&&... args);

	void resize(std::size_t n);
	void resize(std::size_t n, const T& value);

	void shrink_to_fit();

	iterator erase(const_iterator pos);
	iterator erase(const_iterator first, const_iterator last);

	iterator insert(const_iterator pos, const T& value);
	iterator insert(const_iterator pos, T&& value);

	Alloc get_allocator() const noexcept;
	std::size_t max_size() const noexcept;

	void swap(Vector& other) noexcept;

private:
	Alloc alloc_;
	// Start of the allocated block of memory.
	T* data_;
	// Number of elements currently in the vector.
	std::size_t size_;
	// Number of elements that can be stored in the currently allocated memory block.
	std::size_t capacity_;

	//Shared by reserve and shrink_to_fit
	void reallocate(std::size_t new_cap);
};

template <typename T, typename Alloc>
void swap(Vector<T, Alloc>& a, Vector<T, Alloc>& b) noexcept;

template <typename T, typename Alloc>
bool operator==(const Vector<T, Alloc>& a, const Vector<T, Alloc>& b);

template <typename T, typename Alloc>
bool operator!=(const Vector<T, Alloc>& a, const Vector<T, Alloc>& b);

template <typename T, typename Alloc>
bool operator<(const Vector<T, Alloc>& a, const Vector<T, Alloc>& b);

#include "vector.cpp"    