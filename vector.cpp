#include "vector.h"

template <typename T, typename Alloc>
Vector<T, Alloc>::Vector() : alloc_(), data_(nullptr), size_(0), capacity_(0) {
}

template <typename T, typename Alloc>
Vector<T, Alloc>::Vector(const Alloc& alloc) : alloc_(alloc), data_(nullptr), size_(0), capacity_(0) {
}

template <typename T, typename Alloc>
Vector<T, Alloc>::Vector(std::size_t n) : Vector() {
	reserve(n);
	for (std::size_t i = 0; i < n; i++) {
		traits::construct(alloc_, data_ + i);
		++size_;
	}
}

template <typename T, typename Alloc>
Vector<T, Alloc>::Vector(std::size_t n, const T& value) : Vector(){
	reserve(n);
	for (std::size_t i = 0; i < n; i++) {
		traits::construct(alloc_, data_ + i, value);
		++size_;
	}
}

template <typename T, typename Alloc>
Vector<T, Alloc>::Vector(std::initializer_list<T> init) : Vector(){
	reserve(init.size());
	for (const T& x : init) {
		traits::construct(alloc_, data_ + size_, x);
		++size_;
	}
}

template <typename T, typename Alloc>
Vector<T, Alloc>::~Vector() {
	// Destroys all elements, no elements were constructed past size_
	for (std::size_t i = 0; i < size_; ++i) {
		traits::destroy(alloc_, data_ + i);
	}
	// Frees entire block of memory
	if (data_ != nullptr) {
		traits::deallocate(alloc_, data_, capacity_);
	}
}


template <typename T, typename Alloc>
Vector<T, Alloc>::Vector(const Vector& other) : Vector(traits::select_on_container_copy_construction(other.alloc_)) {
	if (other.size_ == 0) {
		return;
	}
	reserve(other.size_);
	for (std::size_t i = 0; i < other.size_; ++i) {
		traits::construct(alloc_, data_ + i, other.data_[i]);
		++size_;
	}
}

template <typename T, typename Alloc>
Vector<T, Alloc>& Vector<T, Alloc>::operator=(const Vector& other) {
	if (this == &other) {
		return *this;
	}
	Vector temp(other);
	std::swap(this->data_, temp.data_);
	std::swap(this->capacity_, temp.capacity_);
	std::swap(this->size_, temp.size_);
	return *this;
}

template <typename T, typename Alloc>
Vector<T, Alloc>::Vector(Vector&& other) noexcept : alloc_(std::move(other.alloc_)), data_(other.data_), size_(other.size_), capacity_(other.capacity_){
	other.data_ = nullptr;
	other.size_ = 0;
	other.capacity_ = 0;
}

template <typename T, typename Alloc>
Vector<T, Alloc>& Vector<T, Alloc>::operator=(Vector&& other) noexcept {
	if (this == &other) {
		return *this;
	}
	Vector temp(std::move(other));
	std::swap(this->alloc_, temp.alloc_);
	std::swap(this->data_, temp.data_);
	std::swap(this->size_, temp.size_);
	std::swap(this->capacity_, temp.capacity_);
	return *this;
}
template <typename T, typename Alloc>
std::size_t Vector<T, Alloc>::size() const noexcept {
	return size_;
}

template <typename T, typename Alloc>
std::size_t Vector<T, Alloc>::capacity() const noexcept {
	return capacity_;
}

template <typename T, typename Alloc>
bool Vector<T, Alloc>::empty() const noexcept {
	return size_ == 0;
}

template <typename T, typename Alloc>
void Vector<T, Alloc>::reserve(std::size_t new_cap) {
	if (capacity_ >= new_cap) {
		return;
	}
	reallocate(new_cap);
}

template <typename T, typename Alloc>
void Vector<T, Alloc>::push_back(const T& value) {
	// Reserve must be called if there's no capacity left
	if (size_ == capacity_) {
		// Saved to temp in case value is an element of the current vector, as reserve frees the old block of memory
		T temp = value;
		// Grow by a factor of 2, other than when starting empty
		if (capacity_ == 0) {
			reserve(1);
		}
		else {
			reserve(capacity_ * 2);
		}
		// Since temp is going to be destroyed, use move for faster speed.
		traits::construct(alloc_, data_ + size_, std::move(temp));
	}
	else {
		traits::construct(alloc_, data_ + size_, value);
	}
	++size_;
}

template <typename T, typename Alloc>
void Vector<T, Alloc>::push_back(T&& value) {
	if (size_ == capacity_) {
		// Same as const T& version.
		T temp = std::move(value);
		if (capacity_ == 0) {
			reserve(1);
		}
		else {
			reserve(capacity_ * 2);
		}
		traits::construct(alloc_, data_ + size_, std::move(temp));
	}
	else {
		// Since value has a name it's treated as an lvalue, so move makes it an rvalue so the move constructor runs
		traits::construct(alloc_, data_ + size_, std::move(value));
	}
	++size_;
}

template <typename T, typename Alloc>
T& Vector<T, Alloc>::operator[](std::size_t index) {
	return data_[index];
}

template <typename T, typename Alloc>
const T& Vector<T, Alloc>::operator[](std::size_t index) const {
	return data_[index];
}

template <typename T, typename Alloc>
typename Vector<T, Alloc>::iterator Vector<T, Alloc>::begin() noexcept{
	return data_;
}

template <typename T, typename Alloc>
typename Vector<T, Alloc>::iterator Vector<T, Alloc>::end() noexcept {
	return data_ + size_;
}

template <typename T, typename Alloc>
typename Vector<T, Alloc>::const_iterator Vector<T, Alloc>::begin() const noexcept {
	return data_;
}

template <typename T, typename Alloc>
typename Vector<T, Alloc>::const_iterator Vector<T, Alloc>::end() const noexcept {
	return data_ + size_;
}

template <typename T, typename Alloc>
typename Vector<T, Alloc>::const_iterator Vector<T, Alloc>::cbegin() const noexcept {
	return begin();
}

template <typename T, typename Alloc>
typename Vector<T, Alloc>::const_iterator Vector<T, Alloc>::cend() const noexcept {
	return end();
}

template <typename T, typename Alloc>
T* Vector<T, Alloc>::data() noexcept {
	return data_;
}

template <typename T, typename Alloc>
const T* Vector<T, Alloc>::data() const noexcept {
	return data_;
}

template <typename T, typename Alloc>
T& Vector<T, Alloc>::front() noexcept {
	return data_[0];
}

template <typename T, typename Alloc>
const T& Vector<T, Alloc>::front() const noexcept {
	return data_[0];
}

template <typename T, typename Alloc>
T& Vector<T, Alloc>::back() noexcept {
	return data_[size_ - 1];
}

template <typename T, typename Alloc>
const T& Vector<T, Alloc>::back() const noexcept {
	return data_[size_ - 1];
}

template <typename T, typename Alloc>
T& Vector<T, Alloc>::at(std::size_t index) {
	if (index < size_) {
		return data_[index];
	}
	throw std::out_of_range("Out of bounds");
}

template <typename T, typename Alloc>
const T& Vector<T, Alloc>::at(std::size_t index) const{
	if (index < size_) {
		return data_[index];
	}
	throw std::out_of_range("Out of bounds");
}

template <typename T, typename Alloc>
void Vector<T, Alloc>::pop_back() noexcept {
	traits::destroy(alloc_, data_ + size_ - 1);
	--size_;
}

template <typename T, typename Alloc>
void Vector<T, Alloc>::clear() noexcept {
	for (std::size_t i = 0; i < size_; ++i) {
		traits::destroy(alloc_, data_ + i);
	}
	size_ = 0;
}

template <typename T, typename Alloc>
template <typename... Args>
void Vector<T, Alloc>::emplace_back(Args&&... args) {
	if (size_ == capacity_) {
		T temp(std::forward<Args>(args)...);
		if (capacity_ == 0) {
			reserve(1);
		}
		else {
			reserve(capacity_ * 2);
		}
		traits::construct(alloc_, data_ + size_, std::move(temp));
	}
	else {
		traits::construct(alloc_, data_ + size_, std::forward<Args>(args)...);
	}
	++size_;
}

template <typename T, typename Alloc>
void Vector<T, Alloc>::resize(std::size_t n, const T& value) {
	if (n < size_) {
		while (n < size_) {
			pop_back();
		}
		return;
	}
	T temp(value);
	if (n > capacity_) {
		reserve(n);
	}
	while (size_ < n) {
		traits::construct(alloc_, data_ + size_, temp);
		++size_;
	}
}

template <typename T, typename Alloc>
void Vector<T, Alloc>::resize(std::size_t n) {
	if (n <= size_) {
		while (size_ > n) {
			pop_back();
		}
		return;
	}
	if (n > capacity_) {
		reserve(n);
	}
	while (size_ < n) {
		traits::construct(alloc_, data_ + size_);
		++size_;
	}
}

template <typename T, typename Alloc>
void Vector<T, Alloc>::reallocate(std::size_t new_cap) {
	T* new_data = nullptr;
	if (new_cap > 0) {
		new_data = traits::allocate(alloc_, new_cap);
	}
	// Moves if the move constructor is noexcept, copies otherwise, so a throw doesn't lose the original state
	std::size_t i = 0;
	try {
		for (; i < size_; ++i) {
			traits::construct(alloc_, new_data + i, std::move_if_noexcept(data_[i]));
		}
	}
	catch (...) {
		// If an exception is thrown, destroy all elements that were constructed in the new block and free the memory
		for (std::size_t j = 0; j < i; ++j) {
			traits::destroy(alloc_, new_data + j);
		}
		traits::deallocate(alloc_, new_data, new_cap);
		throw;
	}
	for (std::size_t j = 0; j < size_; ++j) {
		traits::destroy(alloc_, data_ + j);
	}
	if (data_ != nullptr) {
		traits::deallocate(alloc_, data_, capacity_);
	}
	data_ = new_data;
	capacity_ = new_cap;
}

template <typename T, typename Alloc>
void Vector<T, Alloc>::shrink_to_fit() {
	if (size_ == capacity_) {
		return;
	}
	reallocate(size_);
}

template <typename T, typename Alloc>
typename Vector<T, Alloc>::iterator Vector<T, Alloc>::erase(const_iterator pos) {
	return erase(pos, pos + 1);
}

template <typename T, typename Alloc>
typename Vector<T, Alloc>::iterator Vector<T, Alloc>::erase(const_iterator first, const_iterator last) {
	std::size_t index = first - cbegin();
	std::size_t count = last - first;
	if (count == 0) {
		return data_ + index;
	}
	for (std::size_t i = index; i + count < size_; ++i) {
		data_[i] = std::move(data_[i + count]);
	}
	for (std::size_t k = 0; k < count; ++k) {
		pop_back();
	}
	return data_ + index;
}

template <typename T, typename Alloc>
typename Vector<T, Alloc>::iterator Vector<T, Alloc>::insert(const_iterator pos, const T& value) {
	T temp(value);
	return insert(pos, std::move(temp));
}

template <typename T, typename Alloc>
typename Vector<T, Alloc>::iterator Vector<T, Alloc>::insert(const_iterator pos, T&& value) {
	std::size_t index = pos - cbegin();
	if (index == size_) {
		push_back(std::move(value));
		return data_ + index;
	}
	if (size_ == capacity_){
		if (capacity_ == 0) {
			reserve(1);
		}
		else {
			reserve(capacity_ * 2);
		}
	}
	traits::construct(alloc_, data_ + size_, std::move(data_[size_ - 1]));
	++size_;
	for (std::size_t i = size_ - 2; i > index; i--) {
		data_[i] = std::move(data_[i - 1]);
	}
	data_[index] = std::move(value);
	return data_ + index;
}

template <typename T, typename Alloc>
Alloc Vector<T, Alloc>::get_allocator() const noexcept {
	return alloc_;
}

template <typename T, typename Alloc>
std::size_t Vector<T, Alloc>::max_size() const noexcept {
	return traits::max_size(alloc_);
}

template <typename T, typename Alloc>
void Vector<T, Alloc>::swap(Vector& other) noexcept {
	std::swap(this->data_, other.data_);
	std::swap(this->size_, other.size_);
	std::swap(this->capacity_, other.capacity_);
	std::swap(this->alloc_, other.alloc_);
}

template <typename T, typename Alloc>
void swap(Vector<T, Alloc>& a, Vector<T, Alloc>& b) noexcept {
	a.swap(b);
}

template <typename T, typename Alloc>
bool operator==(const Vector<T, Alloc>& a, const Vector<T, Alloc>& b) {
	if (a.size() != b.size()) {
		return false;
	}
	return std::equal(a.begin(), a.end(), b.begin());
}

template <typename T, typename Alloc>
bool operator!=(const Vector<T, Alloc>& a, const Vector<T, Alloc>& b) {
	return !(a == b);
}

template <typename T, typename Alloc>
bool operator<(const Vector<T, Alloc>& a, const Vector<T, Alloc>& b) {
	return std::lexicographical_compare(a.begin(), a.end(), b.begin(), b.end());
}
