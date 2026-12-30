#include <catch2/catch_test_macros.hpp>
#include "vector.h"

struct Counted {
	int value;

	inline static int constructed = 0;
	inline static int copied = 0;
	inline static int moved = 0;
	inline static int destroyed = 0;

	inline static int copyAssigned = 0;
	inline static int moveAssigned = 0;

	explicit Counted(int v) : value(v) {
		++constructed;
	}

	Counted(const Counted& other) : value(other.value) {
		++copied;
	}
	
	Counted(Counted&& other) noexcept : value(other.value) {
		++moved;
	}

	~Counted() {
		++destroyed;
	}

	static void reset() {
		constructed = 0;
		copied = 0;
		moved = 0;
		destroyed = 0;
	}

	static int live() {
		return constructed + copied + moved - destroyed;
	}

	Counted() : value(0) {
		++constructed;
	}

	Counted& operator=(const Counted& other) {
		value = other.value;
		++copyAssigned;
		return *this;
	}

	Counted& operator=(Counted&& other) noexcept {
		value = other.value;
		++moveAssigned;
		return *this;
	}
};

struct Countdown {
	int value;

	inline static int live = 0;
	inline static int copiesLeft = -1;

	explicit Countdown(int v) : value(v) {
		++live;
	}

	Countdown(const Countdown& other) : value(other.value) {
		if (copiesLeft == 0) {
			throw std::runtime_error("copy failed");
		}
		if (copiesLeft > 0) {
			--copiesLeft;
		}
		++live;
	}

	~Countdown() {
		--live;
	}
};

TEST_CASE("Counted copy constructor") {
	Counted::reset();
	{
		Counted a(7);
		Counted b(a);

		REQUIRE(Counted::constructed == 1);
		REQUIRE(Counted::copied == 1);
		REQUIRE(Counted::moved == 0);
		REQUIRE(b.value == 7);
		REQUIRE(Counted::live() == 2);
	}
	REQUIRE(Counted::destroyed == 2);
	REQUIRE(Counted::live() == 0);
}

TEST_CASE("Counted move constructor") {
	Counted::reset();
	{
		Counted a(7);
		Counted b(std::move(a));

		REQUIRE(Counted::constructed == 1);
		REQUIRE(Counted::copied == 0);
		REQUIRE(Counted::moved == 1);
		REQUIRE(b.value == 7);
		REQUIRE(Counted::live() == 2);
	}
	REQUIRE(Counted::destroyed == 2);
	REQUIRE(Counted::live() == 0);
}

TEST_CASE("Counted lifetime") {
	Counted::reset();
	{
		Counted a(1);
		Counted b(a);
		Counted c(std::move(a));

		REQUIRE(Counted::live() == 3);
	}
	REQUIRE(Counted::destroyed == 3);
	REQUIRE(Counted::live() == 0);
}

TEST_CASE("Counted in vector") {
	Counted::reset();
	{
		Vector<Counted> v;
		v.push_back(Counted(1));
		v.push_back(Counted(2));
		v.push_back(Counted(3));
		REQUIRE(Counted::live() == 3);
	}
	REQUIRE(Counted::live() == 0);
}

TEST_CASE("growth relocates elements and never copies them") {
	Counted::reset();
	{
		Vector<Counted> v;
		for (int i = 0; i < 20; ++i) {
			v.push_back(Counted(i));
		}

		REQUIRE(v.size() == 20);
		REQUIRE(Counted::copied == 0);
		REQUIRE(Counted::live() == 20);
		for (int i = 0; i < 20; ++i) {
			REQUIRE(v[i].value == i);
		}
	}
	REQUIRE(Counted::live() == 0);
}

TEST_CASE("copying a vector copies each element") {
	Counted::reset();
	{
		Vector<Counted> a;
		a.push_back(Counted(1));
		a.push_back(Counted(2));
		a.push_back(Counted(3));
		int copiedBefore = Counted::copied;

		Vector<Counted> b(a);

		REQUIRE(Counted::copied - copiedBefore == 3);
		REQUIRE(Counted::live() == 6);
		REQUIRE(b.size() == 3);
		REQUIRE(b[0].value == 1);
		REQUIRE(b[1].value == 2);
		REQUIRE(b[2].value == 3);
	}
	REQUIRE(Counted::live() == 0);
}

TEST_CASE("moving a vector moves no elements") {
	Counted::reset();
	{
		Vector<Counted> a;
		a.push_back(Counted(1));
		a.push_back(Counted(2));
		a.push_back(Counted(3));
		int constructedBefore = Counted::constructed;
		int copiedBefore = Counted::copied;
		int movedBefore = Counted::moved;
		int destroyedBefore = Counted::destroyed;

		Vector<Counted> b(std::move(a));

		REQUIRE(Counted::constructed == constructedBefore);
		REQUIRE(Counted::copied == copiedBefore);
		REQUIRE(Counted::moved == movedBefore);
		REQUIRE(Counted::destroyed == destroyedBefore);
		REQUIRE(Counted::live() == 3);
		REQUIRE(b.size() == 3);
		REQUIRE(a.size() == 0);
	}
	REQUIRE(Counted::live() == 0);
}

TEST_CASE("copy assignment destroys the old contents") {
	Counted::reset();
	{
		Vector<Counted> a;
		a.push_back(Counted(1));
		a.push_back(Counted(2));
		a.push_back(Counted(3));

		Vector<Counted> b;
		b.push_back(Counted(10));
		b.push_back(Counted(20));

		b = a;

		REQUIRE(b.size() == 3);
		REQUIRE(b[0].value == 1);
		REQUIRE(b[1].value == 2);
		REQUIRE(b[2].value == 3);
		REQUIRE(Counted::live() == 6);
	}
	REQUIRE(Counted::live() == 0);
}

struct Thrower {
	int value;

	inline static int live = 0;
	inline static int poison = -1;

	explicit Thrower(int v) : value(v) {
		++live;
	}

	Thrower(const Thrower& other) : value(other.value) {
		if (other.value == poison) {
			throw std::runtime_error("copy failed");
		}
		++live;
	}

	~Thrower() {
		--live;
	}
};

TEST_CASE("a throw during growth leaves the vector unchanged") {
	Thrower::live = 0;
	Thrower::poison = -1;
	{
		Vector<Thrower> v;
		v.push_back(Thrower(1));
		v.push_back(Thrower(2));
		REQUIRE(v.capacity() == 2);

		Thrower::poison = 2;
		REQUIRE_THROWS_AS(v.push_back(Thrower(3)), std::runtime_error);
		Thrower::poison = -1;

		REQUIRE(v.size() == 2);
		REQUIRE(v.capacity() == 2);
		REQUIRE(v[0].value == 1);
		REQUIRE(v[1].value == 2);
		REQUIRE(Thrower::live == 2);
	}
	REQUIRE(Thrower::live == 0);
}

TEST_CASE("push_back of an element from the same vector") {
	Vector<std::string> v;
	v.push_back("a string long enough to avoid small string optimization");
	v.push_back(v[0]);
	v.push_back(v[1]);

	REQUIRE(v.size() == 3);
	REQUIRE(v[0] == "a string long enough to avoid small string optimization");
	REQUIRE(v[1] == v[0]);
	REQUIRE(v[2] == v[0]);
}

TEST_CASE("reserve zero does nothing") {
	Vector<int> v;
	v.reserve(0);

	REQUIRE(v.capacity() == 0);
	REQUIRE(v.size() == 0);
}
TEST_CASE("new vector is empty") {
	Vector<int> v;
	REQUIRE(v.size() == 0);
	REQUIRE(v.capacity() == 0);
	REQUIRE(v.empty());
}

TEST_CASE("push_back") {
	Vector<int> v;
	SECTION("size increases, and elements are correct") {
		v.push_back(1);
		v.push_back(2);
		REQUIRE(v.size() == 2);
		REQUIRE(v[0] == 1);
		REQUIRE(v[1] == 2);
	}
	SECTION("Capacity increases at correct rate") {
		v.push_back(1);
		REQUIRE(v.capacity() == 1);
		v.push_back(2);
		REQUIRE(v.capacity() == 2);
		v.push_back(3);
		REQUIRE(v.capacity() == 4);
	}
}

TEST_CASE("reserve") {
	Vector<int> v;
	SECTION("capacity changes, not size") {
		v.reserve(10);
		REQUIRE(v.capacity() == 10);
		REQUIRE(v.size() == 0);
	}
	SECTION("capacity never gets smaller") {
		v.reserve(10);
		v.reserve(2);
		REQUIRE(v.capacity() == 10);
	}
}

TEST_CASE("copy constructor") {
	Vector<int> a;
	a.push_back(0);
	a.push_back(1);
	a.push_back(2);

	Vector<int> b(a);

	REQUIRE(b.size() == a.size());
	REQUIRE(b[0] == 0);
	REQUIRE(b[1] == 1);
	REQUIRE(b[2] == 2);
}

TEST_CASE("copy is independent of the original") {
	Vector<int> a;
	a.push_back(0);
	a.push_back(1);

	Vector<int> b(a);
	b[0] = 99;
	b.push_back(5);

	REQUIRE(a.size() == 2);
	REQUIRE(a[0] == 0);
	REQUIRE(a[1] == 1);
}

TEST_CASE("copy of an empty vector") {
	Vector<int> a;
	Vector<int> b(a);

	REQUIRE(b.size() == 0);
	REQUIRE(b.capacity() == 0);
}

TEST_CASE("copy assignment") {
	Vector<int> a;
	a.push_back(0);
	a.push_back(1);
	a.push_back(2);

	Vector<int> b;
	b.push_back(7);
	b.push_back(8);
	b.push_back(9);
	b.push_back(10);

	b = a;

	REQUIRE(b.size() == 3);
	REQUIRE(b[0] == 0);
	REQUIRE(b[1] == 1);
	REQUIRE(b[2] == 2);
}

TEST_CASE("self assignment") {
	Vector<int> a;
	a.push_back(4);
	a.push_back(5);

	Vector<int>& ref = a;
	a = ref;

	REQUIRE(a.size() == 2);
	REQUIRE(a[0] == 4);
	REQUIRE(a[1] == 5);
}

TEST_CASE("move constructor") {
	Vector<int> a;
	a.push_back(0);
	a.push_back(1);
	a.push_back(2);

	Vector<int> b(std::move(a));

	REQUIRE(b.size() == 3);
	REQUIRE(b[0] == 0);
	REQUIRE(b[1] == 1);
	REQUIRE(b[2] == 2);
	REQUIRE(a.size() == 0);
	REQUIRE(a.capacity() == 0);
}

TEST_CASE("move assignment") {
	Vector<int> a;
	a.push_back(0);
	a.push_back(1);
	a.push_back(2);

	Vector<int> b;
	b.push_back(7);

	b = std::move(a);

	REQUIRE(b.size() == 3);
	REQUIRE(b[0] == 0);
	REQUIRE(b[1] == 1);
	REQUIRE(b[2] == 2);
	REQUIRE(a.size() == 0);
}

TEST_CASE("moved-from vector is still usable") {
	Vector<int> a;
	a.push_back(1);
	Vector<int> b(std::move(a));

	a.push_back(42);

	REQUIRE(a.size() == 1);
	REQUIRE(a[0] == 42);
	REQUIRE(b.size() == 1);
	REQUIRE(b[0] == 1);
}

TEST_CASE("iterators") {
	Vector<int> v;
	v.push_back(1);
	v.push_back(2);
	v.push_back(3);

	SECTION("range-for visits every element in order") {
		int sum = 0;
		int last = 0;
		for (int x : v) {
			sum += x;
			last = x;
		}
		REQUIRE(sum == 6);
		REQUIRE(last == 3);
	}

	SECTION("end minus begin equals size") {
		REQUIRE(static_cast<std::size_t>(v.end() - v.begin()) == v.size());
	}

	SECTION("const vector can be iterated") {
		const Vector<int>& cv = v;
		int sum = 0;
		for (int x : cv) {
			sum += x;
		}
		REQUIRE(sum == 6);
		REQUIRE(cv.begin() == cv.cbegin());
	}

	SECTION("cbegin and cend on a non-const vector") {
		int sum = 0;
		for (auto it = v.cbegin(); it != v.cend(); ++it) {
			sum += *it;
		}
		REQUIRE(sum == 6);
	}

	SECTION("empty vector has begin equal to end") {
		Vector<int> e;
		REQUIRE(e.begin() == e.end());
	}
}

TEST_CASE("data is null on a new vector") {
	Vector<int> v;

	REQUIRE(v.data() == nullptr);
}

TEST_CASE("data, front, and back") {
	Vector<int> v;
	v.push_back(1);
	v.push_back(2);
	v.push_back(3);

	REQUIRE(*v.data() == 1);
	REQUIRE(v.data()[2] == 3);
	REQUIRE(v.front() == 1);
	REQUIRE(v.back() == 3);
}

TEST_CASE("front and back return references") {
	Vector<int> v;
	v.push_back(1);
	v.push_back(2);
	v.push_back(3);

	v.front() = 99;
	v.back() = 77;

	REQUIRE(v[0] == 99);
	REQUIRE(v[2] == 77);
}

TEST_CASE("front and back are the same slot with one element") {
	Vector<int> v;
	v.push_back(5);

	REQUIRE(&v.front() == &v.back());
}

TEST_CASE("const access") {
	Vector<int> v;
	v.push_back(4);
	v.push_back(5);
	v.push_back(6);
	const Vector<int>& cv = v;

	REQUIRE(cv.front() == 4);
	REQUIRE(cv.back() == 6);
	REQUIRE(cv.data()[1] == 5);
	REQUIRE(cv.at(2) == 6);
}

TEST_CASE("at") {
	Vector<int> v;
	v.push_back(10);
	v.push_back(20);
	v.push_back(30);

	SECTION("valid indices return the element") {
		REQUIRE(v.at(0) == 10);
		REQUIRE(v.at(2) == 30);
	}
	SECTION("index equal to size throws") {
		REQUIRE_THROWS_AS(v.at(3), std::out_of_range);
	}
	SECTION("index far past the end throws") {
		REQUIRE_THROWS_AS(v.at(100), std::out_of_range);
	}
	SECTION("empty vector throws") {
		Vector<int> e;
		REQUIRE_THROWS_AS(e.at(0), std::out_of_range);
	}
	SECTION("at returns a reference") {
		v.at(1) = 5;
		REQUIRE(v[1] == 5);
	}
}

TEST_CASE("pop_back destroys one element and keeps capacity") {
	Counted::reset();
	{
		Vector<Counted> v;
		v.push_back(Counted(1));
		v.push_back(Counted(2));
		v.push_back(Counted(3));
		std::size_t cap = v.capacity();
		int destroyedBefore = Counted::destroyed;

		v.pop_back();

		REQUIRE(Counted::destroyed - destroyedBefore == 1);
		REQUIRE(v.size() == 2);
		REQUIRE(v.capacity() == cap);
		REQUIRE(v.back().value == 2);
		REQUIRE(Counted::live() == 2);
	}
	REQUIRE(Counted::live() == 0);
}

TEST_CASE("clear destroys everything and keeps capacity") {
	Counted::reset();
	{
		Vector<Counted> v;
		v.push_back(Counted(1));
		v.push_back(Counted(2));
		v.push_back(Counted(3));
		v.push_back(Counted(4));
		std::size_t cap = v.capacity();

		v.clear();

		REQUIRE(v.size() == 0);
		REQUIRE(v.empty());
		REQUIRE(v.capacity() == cap);
		REQUIRE(Counted::live() == 0);

		v.push_back(Counted(9));

		REQUIRE(v.capacity() == cap);
		REQUIRE(v[0].value == 9);
		REQUIRE(Counted::live() == 1);
	}
	REQUIRE(Counted::live() == 0);
}

TEST_CASE("clear on an empty vector") {
	Vector<int> v;
	v.clear();

	REQUIRE(v.size() == 0);
	REQUIRE(v.capacity() == 0);
}

TEST_CASE("emplace_back constructs in place when there is room") {
	Counted::reset();
	{
		Vector<Counted> v;
		v.reserve(4);

		v.emplace_back(5);

		REQUIRE(Counted::constructed == 1);
		REQUIRE(Counted::copied == 0);
		REQUIRE(Counted::moved == 0);
		REQUIRE(v[0].value == 5);
		REQUIRE(Counted::live() == 1);
	}
	REQUIRE(Counted::live() == 0);
}

TEST_CASE("emplace_back copies an lvalue and moves an rvalue") {
	Counted::reset();
	{
		Vector<Counted> v;
		v.reserve(4);
		Counted x(7);

		v.emplace_back(x);

		REQUIRE(Counted::copied == 1);
		REQUIRE(Counted::moved == 0);

		v.emplace_back(std::move(x));

		REQUIRE(Counted::copied == 1);
		REQUIRE(Counted::moved == 1);
		REQUIRE(v[0].value == 7);
		REQUIRE(v[1].value == 7);
	}
	REQUIRE(Counted::live() == 0);
}

TEST_CASE("emplace_back when full relocates without copying") {
	Counted::reset();
	{
		Vector<Counted> v;
		v.push_back(Counted(1));
		REQUIRE(v.size() == v.capacity());
		int constructedBefore = Counted::constructed;
		int copiedBefore = Counted::copied;
		int movedBefore = Counted::moved;

		v.emplace_back(2);

		REQUIRE(Counted::constructed - constructedBefore == 1);
		REQUIRE(Counted::copied == copiedBefore);
		REQUIRE(Counted::moved - movedBefore == 2);
		REQUIRE(v[0].value == 1);
		REQUIRE(v[1].value == 2);
		REQUIRE(Counted::live() == 2);
	}
	REQUIRE(Counted::live() == 0);
}

TEST_CASE("emplace_back forwards several arguments") {
	Vector<std::string> v;
	v.emplace_back(3, 'a');

	REQUIRE(v.size() == 1);
	REQUIRE(v[0] == "aaa");
}

TEST_CASE("emplace_back of an element from the same vector") {
	Vector<std::string> v;
	v.emplace_back("a string long enough to avoid small string optimization");
	v.emplace_back(v[0]);
	v.emplace_back(v[1]);
	v.emplace_back(v[0]);

	REQUIRE(v.size() == 4);
	for (std::size_t i = 0; i < v.size(); ++i) {
		REQUIRE(v[i] == "a string long enough to avoid small string optimization");
	}
}
TEST_CASE("Vector(n) value-initializes n elements") {
	Vector<int> v(3);

	REQUIRE(v.size() == 3);
	REQUIRE(v[0] == 0);
	REQUIRE(v[1] == 0);
	REQUIRE(v[2] == 0);
}

TEST_CASE("Vector(n) constructs each element once") {
	Counted::reset();
	{
		Vector<Counted> v(3);

		REQUIRE(Counted::constructed == 3);
		REQUIRE(Counted::copied == 0);
		REQUIRE(Counted::moved == 0);
		REQUIRE(Counted::live() == 3);
	}
	REQUIRE(Counted::live() == 0);
}

TEST_CASE("Vector(0) is empty and allocates nothing") {
	Vector<int> v(0);

	REQUIRE(v.size() == 0);
	REQUIRE(v.capacity() == 0);
}

TEST_CASE("Vector(n, value) fills with copies") {
	Vector<int> v(3, 7);

	REQUIRE(v.size() == 3);
	REQUIRE(v[0] == 7);
	REQUIRE(v[1] == 7);
	REQUIRE(v[2] == 7);
}

TEST_CASE("Vector(n, value) copies the value once per element") {
	Counted::reset();
	{
		Counted seed(5);
		Vector<Counted> v(3, seed);

		REQUIRE(Counted::constructed == 1);
		REQUIRE(Counted::copied == 3);
		REQUIRE(Counted::moved == 0);
		REQUIRE(Counted::live() == 4);
	}
	REQUIRE(Counted::live() == 0);
}

TEST_CASE("Vector(n, value) cleans up when a copy throws") {
	Countdown::live = 0;
	Countdown::copiesLeft = -1;
	{
		Countdown seed(1);
		Countdown::copiesLeft = 2;

		REQUIRE_THROWS_AS(Vector<Countdown>(5, seed), std::runtime_error);

		Countdown::copiesLeft = -1;
		REQUIRE(Countdown::live == 1);
	}
	REQUIRE(Countdown::live == 0);
}

TEST_CASE("initializer list constructor") {
	Vector<int> v{1, 2, 3};

	REQUIRE(v.size() == 3);
	REQUIRE(v[0] == 1);
	REQUIRE(v[1] == 2);
	REQUIRE(v[2] == 3);
}

TEST_CASE("initializer list works with copy-list-initialization") {
	Vector<int> v = {4, 5};

	REQUIRE(v.size() == 2);
	REQUIRE(v[1] == 5);
}

TEST_CASE("empty braces make an empty vector") {
	Vector<int> v{};

	REQUIRE(v.size() == 0);
	REQUIRE(v.capacity() == 0);
}

TEST_CASE("parentheses and braces choose different constructors") {
	Vector<int> a(3, 7);
	Vector<int> b{3, 7};

	REQUIRE(a.size() == 3);
	REQUIRE(b.size() == 2);
	REQUIRE(b[0] == 3);
	REQUIRE(b[1] == 7);
}

TEST_CASE("initializer list copies each element once") {
	Counted::reset();
	{
		Vector<Counted> v{Counted(1), Counted(2)};

		REQUIRE(Counted::constructed == 2);
		REQUIRE(Counted::copied == 2);
		REQUIRE(Counted::moved == 0);
		REQUIRE(Counted::live() == 2);
	}
	REQUIRE(Counted::live() == 0);
}

TEST_CASE("resize smaller destroys the extra elements and keeps capacity") {
	Counted::reset();
	{
		Vector<Counted> v;
		v.push_back(Counted(1));
		v.push_back(Counted(2));
		v.push_back(Counted(3));
		v.push_back(Counted(4));
		std::size_t cap = v.capacity();
		int destroyedBefore = Counted::destroyed;

		v.resize(2);

		REQUIRE(Counted::destroyed - destroyedBefore == 2);
		REQUIRE(v.size() == 2);
		REQUIRE(v.capacity() == cap);
		REQUIRE(v[0].value == 1);
		REQUIRE(v[1].value == 2);
		REQUIRE(Counted::live() == 2);
	}
	REQUIRE(Counted::live() == 0);
}

TEST_CASE("resize to zero empties the vector and keeps capacity") {
	Vector<int> v{ 1, 2, 3 };
	std::size_t cap = v.capacity();

	v.resize(0);

	REQUIRE(v.size() == 0);
	REQUIRE(v.capacity() == cap);
}

TEST_CASE("resize larger keeps old elements and value-initializes new ones") {
	Vector<int> v{ 1, 2, 3 };

	v.resize(5);

	REQUIRE(v.size() == 5);
	REQUIRE(v[0] == 1);
	REQUIRE(v[1] == 2);
	REQUIRE(v[2] == 3);
	REQUIRE(v[3] == 0);
	REQUIRE(v[4] == 0);
}

TEST_CASE("resize with a value fills the new slots with copies") {
	Vector<int> v{ 1, 2 };

	v.resize(4, 9);

	REQUIRE(v.size() == 4);
	REQUIRE(v[0] == 1);
	REQUIRE(v[1] == 2);
	REQUIRE(v[2] == 9);
	REQUIRE(v[3] == 9);
}

TEST_CASE("resize with an element of the same vector") {
	Vector<std::string> v;
	v.push_back("a string long enough to avoid small string optimization");

	v.resize(50, v[0]);

	REQUIRE(v.size() == 50);
	for (std::size_t i = 0; i < v.size(); ++i) {
		REQUIRE(v[i] == "a string long enough to avoid small string optimization");
	}
}

TEST_CASE("resize keeps size consistent when a copy throws") {
	Countdown::live = 0;
	Countdown::copiesLeft = -1;
	{
		Countdown seed(1);
		Vector<Countdown> v;
		Countdown::copiesLeft = 3;

		REQUIRE_THROWS_AS(v.resize(5, seed), std::runtime_error);

		Countdown::copiesLeft = -1;
		REQUIRE(v.size() == 2);
		REQUIRE(Countdown::live == 3);
	}
	REQUIRE(Countdown::live == 0);
}

TEST_CASE("shrink_to_fit reduces capacity to size without copying") {
	Counted::reset();
	{
		Vector<Counted> v;
		v.reserve(10);
		v.push_back(Counted(1));
		v.push_back(Counted(2));
		v.push_back(Counted(3));
		int copiedBefore = Counted::copied;

		v.shrink_to_fit();

		REQUIRE(v.capacity() == 3);
		REQUIRE(v.size() == 3);
		REQUIRE(Counted::copied == copiedBefore);
		REQUIRE(v[0].value == 1);
		REQUIRE(v[2].value == 3);
		REQUIRE(Counted::live() == 3);
	}
	REQUIRE(Counted::live() == 0);
}

TEST_CASE("shrink_to_fit on an empty vector frees the block") {
	Vector<int> v;
	v.reserve(8);

	v.shrink_to_fit();

	REQUIRE(v.size() == 0);
	REQUIRE(v.capacity() == 0);
	REQUIRE(v.data() == nullptr);
}

TEST_CASE("shrink_to_fit does nothing when capacity already equals size") {
	Vector<int> v{ 1, 2, 3 };
	int* before = v.data();

	v.shrink_to_fit();

	REQUIRE(v.capacity() == 3);
	REQUIRE(v.data() == before);
}

TEST_CASE("erase in the middle shifts the tail left") {
	Vector<int> v{ 10, 20, 30, 40 };

	auto it = v.erase(v.begin() + 1);

	REQUIRE(v.size() == 3);
	REQUIRE(v[0] == 10);
	REQUIRE(v[1] == 30);
	REQUIRE(v[2] == 40);
	REQUIRE(it == v.begin() + 1);
	REQUIRE(*it == 30);
}

TEST_CASE("erase of the last element returns end") {
	Vector<int> v{ 1, 2, 3 };

	auto it = v.erase(v.begin() + 2);

	REQUIRE(v.size() == 2);
	REQUIRE(v[1] == 2);
	REQUIRE(it == v.end());
}

TEST_CASE("erase of the only element leaves an empty vector") {
	Vector<int> v{ 5 };

	v.erase(v.begin());

	REQUIRE(v.empty());
	REQUIRE(v.begin() == v.end());
}

TEST_CASE("erase a range removes it and closes the gap") {
	Vector<int> v{ 1, 2, 3, 4, 5 };

	auto it = v.erase(v.begin() + 1, v.begin() + 3);

	REQUIRE(v.size() == 3);
	REQUIRE(v[0] == 1);
	REQUIRE(v[1] == 4);
	REQUIRE(v[2] == 5);
	REQUIRE(*it == 4);
}

TEST_CASE("erase of an empty range does nothing") {
	Vector<int> v{ 1, 2, 3 };

	auto it = v.erase(v.begin() + 1, v.begin() + 1);

	REQUIRE(v.size() == 3);
	REQUIRE(v[0] == 1);
	REQUIRE(v[1] == 2);
	REQUIRE(v[2] == 3);
	REQUIRE(it == v.begin() + 1);
}

TEST_CASE("erase destroys exactly the removed elements and keeps capacity") {
	Counted::reset();
	{
		Vector<Counted> v;
		v.push_back(Counted(1));
		v.push_back(Counted(2));
		v.push_back(Counted(3));
		v.push_back(Counted(4));
		std::size_t cap = v.capacity();
		int destroyedBefore = Counted::destroyed;

		v.erase(v.begin() + 1, v.begin() + 3);

		REQUIRE(Counted::destroyed - destroyedBefore == 2);
		REQUIRE(v.size() == 2);
		REQUIRE(v.capacity() == cap);
		REQUIRE(v[0].value == 1);
		REQUIRE(v[1].value == 4);
		REQUIRE(Counted::live() == 2);
	}
	REQUIRE(Counted::live() == 0);
}

TEST_CASE("insert in the middle shifts the tail right and returns the new element") {
	Vector<int> v{ 1, 2, 3, 4 };

	auto it = v.insert(v.begin() + 1, 9);

	REQUIRE(v.size() == 5);
	REQUIRE(v[0] == 1);
	REQUIRE(v[1] == 9);
	REQUIRE(v[2] == 2);
	REQUIRE(v[3] == 3);
	REQUIRE(v[4] == 4);
	REQUIRE(it == v.begin() + 1);
	REQUIRE(*it == 9);
}

TEST_CASE("insert at the front") {
	Vector<int> v{ 1, 2, 3 };

	v.insert(v.begin(), 0);

	REQUIRE(v.size() == 4);
	REQUIRE(v[0] == 0);
	REQUIRE(v[1] == 1);
	REQUIRE(v[3] == 3);
}

TEST_CASE("insert at the end") {
	Vector<int> v{ 1, 2 };

	auto it = v.insert(v.end(), 3);

	REQUIRE(v.size() == 3);
	REQUIRE(v[2] == 3);
	REQUIRE(*it == 3);
}

TEST_CASE("insert into an empty vector") {
	Vector<int> v;

	auto it = v.insert(v.begin(), 7);

	REQUIRE(v.size() == 1);
	REQUIRE(v[0] == 7);
	REQUIRE(*it == 7);
}

TEST_CASE("insert uses spare capacity without reallocating") {
	Vector<int> v{ 1, 2, 3 };
	v.reserve(10);
	int* before = v.data();

	v.insert(v.begin() + 1, 9);

	REQUIRE(v.data() == before);
	REQUIRE(v.capacity() == 10);
	REQUIRE(v[1] == 9);
}

TEST_CASE("insert into a full vector grows and keeps every element") {
	Vector<int> v{ 1, 2, 3, 4 };
	REQUIRE(v.size() == v.capacity());

	v.insert(v.begin() + 2, 9);

	REQUIRE(v.size() == 5);
	REQUIRE(v.capacity() == 8);
	REQUIRE(v[0] == 1);
	REQUIRE(v[1] == 2);
	REQUIRE(v[2] == 9);
	REQUIRE(v[3] == 3);
	REQUIRE(v[4] == 4);
}

TEST_CASE("insert of an rvalue never copies") {
	Counted::reset();
	{
		Vector<Counted> v;
		v.reserve(8);
		v.push_back(Counted(1));
		v.push_back(Counted(2));
		v.push_back(Counted(3));
		int copiedBefore = Counted::copied;

		v.insert(v.begin() + 1, Counted(9));

		REQUIRE(Counted::copied == copiedBefore);
		REQUIRE(v.size() == 4);
		REQUIRE(v[0].value == 1);
		REQUIRE(v[1].value == 9);
		REQUIRE(v[2].value == 2);
		REQUIRE(v[3].value == 3);
		REQUIRE(Counted::live() == 4);
	}
	REQUIRE(Counted::live() == 0);
}

TEST_CASE("insert of an lvalue copies it once") {
	Counted::reset();
	{
		Vector<Counted> v;
		v.reserve(8);
		v.push_back(Counted(1));
		v.push_back(Counted(2));
		Counted x(9);
		int copiedBefore = Counted::copied;

		v.insert(v.begin() + 1, x);

		REQUIRE(Counted::copied - copiedBefore == 1);
		REQUIRE(v[1].value == 9);
		REQUIRE(Counted::live() == 4);
	}
	REQUIRE(Counted::live() == 0);
}

TEST_CASE("insert of an element from the same vector") {
	const std::string big = "a string long enough to avoid small string optimization";
	Vector<std::string> v{ "b", big };
	REQUIRE(v.size() == v.capacity());

	v.insert(v.begin(), v[1]);

	REQUIRE(v.size() == 3);
	REQUIRE(v[0] == big);
	REQUIRE(v[1] == "b");
	REQUIRE(v[2] == big);
}

TEST_CASE("swap exchanges contents and capacity without touching elements") {
	Counted::reset();
	{
		Vector<Counted> a;
		a.push_back(Counted(1));
		a.push_back(Counted(2));
		Vector<Counted> b;
		b.push_back(Counted(9));
		std::size_t capA = a.capacity();
		std::size_t capB = b.capacity();
		int constructedBefore = Counted::constructed;
		int copiedBefore = Counted::copied;
		int movedBefore = Counted::moved;
		int destroyedBefore = Counted::destroyed;
		int copyAssignedBefore = Counted::copyAssigned;
		int moveAssignedBefore = Counted::moveAssigned;

		a.swap(b);

		REQUIRE(a.size() == 1);
		REQUIRE(a[0].value == 9);
		REQUIRE(b.size() == 2);
		REQUIRE(b[0].value == 1);
		REQUIRE(b[1].value == 2);
		REQUIRE(a.capacity() == capB);
		REQUIRE(b.capacity() == capA);
		REQUIRE(Counted::constructed == constructedBefore);
		REQUIRE(Counted::copied == copiedBefore);
		REQUIRE(Counted::moved == movedBefore);
		REQUIRE(Counted::destroyed == destroyedBefore);
		REQUIRE(Counted::copyAssigned == copyAssignedBefore);
		REQUIRE(Counted::moveAssigned == moveAssignedBefore);
		REQUIRE(Counted::live() == 3);
	}
	REQUIRE(Counted::live() == 0);
}

TEST_CASE("swap with an empty vector") {
	Vector<int> a{ 1, 2, 3 };
	Vector<int> b;

	a.swap(b);

	REQUIRE(a.empty());
	REQUIRE(a.capacity() == 0);
	REQUIRE(a.data() == nullptr);
	REQUIRE(b.size() == 3);
	REQUIRE(b[0] == 1);
	REQUIRE(b[2] == 3);
}

TEST_CASE("non-member swap") {
	Vector<int> a{ 1, 2 };
	Vector<int> b{ 3 };

	swap(a, b);

	REQUIRE(a.size() == 1);
	REQUIRE(a[0] == 3);
	REQUIRE(b.size() == 2);
	REQUIRE(b[1] == 2);
}

TEST_CASE("equality compares size and every element") {
	Vector<int> a{ 1, 2, 3 };

	SECTION("equal vectors") {
		Vector<int> b{ 1, 2, 3 };
		REQUIRE(a == b);
		REQUIRE_FALSE(a != b);
	}
	SECTION("same size, different element") {
		Vector<int> c{ 1, 2, 4 };
		REQUIRE(a != c);
		REQUIRE_FALSE(a == c);
	}
	SECTION("different size") {
		Vector<int> d{ 1, 2 };
		REQUIRE(a != d);
		REQUIRE_FALSE(a == d);
	}
	SECTION("two empty vectors") {
		Vector<int> e1;
		Vector<int> e2;
		REQUIRE(e1 == e2);
	}
}

TEST_CASE("less-than compares lexicographically") {
	SECTION("first difference decides") {
		Vector<int> a{ 1, 2 };
		Vector<int> b{ 1, 3 };
		REQUIRE(a < b);
		REQUIRE_FALSE(b < a);
	}
	SECTION("a prefix is smaller") {
		Vector<int> a{ 1, 2 };
		Vector<int> b{ 1, 2, 3 };
		REQUIRE(a < b);
		REQUIRE_FALSE(b < a);
	}
	SECTION("an earlier difference beats length") {
		Vector<int> a{ 1, 3 };
		Vector<int> b{ 1, 2, 3 };
		REQUIRE_FALSE(a < b);
		REQUIRE(b < a);
	}
	SECTION("equal vectors are not less than each other") {
		Vector<int> a{ 1, 2 };
		Vector<int> b{ 1, 2 };
		REQUIRE_FALSE(a < b);
		REQUIRE_FALSE(b < a);
	}
}

TEST_CASE("get_allocator returns an equal allocator") {
	Vector<int> v;

	REQUIRE(v.get_allocator() == std::allocator<int>());
}