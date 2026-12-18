#include <catch2/catch_test_macros.hpp>
#include "vector.h"

struct Counted {
	int value;

	inline static int constructed = 0;
	inline static int copied = 0;
	inline static int moved = 0;
	inline static int destroyed = 0;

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

