// objective: test that a function documented with \relatesalso for a class in the same namespace is listed only once in that namespace (issue #11369)
// check: namespacens.xml
// check: structns_1_1_a.xml
// check: namespacea_1_1b.xml

namespace ns
{
  /** A class */
  struct A {};

  /** Function related to class A.
   *  \relatesalso A
   */
  inline void make_impl(A &) {}
}

namespace a
{
  namespace b
  {
    /** Nested class */
    struct N {};

    /** Function related to the nested class.
     *  \relatesalso N
     */
    inline void nested_func(N &) {}
  }
}
