// objective: test that the C++20 conditionally explicit specifier explicit(expr) is handled as part of a constructor or conversion operator and not as a member named explicit (issue #10085)
// check: struct_explicit_test.xml

/** A test struct */
struct ExplicitTest
{
  /** plain explicit constructor */
  explicit ExplicitTest(int);
  /** conditionally explicit constructor */
  explicit(sizeof(int)==4 && (true)) ExplicitTest(long);
  /** conditionally explicit constructor with a string in the condition */
  explicit(noexcept(f(")"))) ExplicitTest(char);
  /** explicit(false) constructor */
  explicit(false) ExplicitTest(short);
  /** explicit(false) conversion operator */
  explicit(false) operator bool() const;
};
