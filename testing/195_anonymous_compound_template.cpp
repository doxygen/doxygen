// objective: test that an anonymous union without a variable name is not shown as a separate member of a template instance, see issue #12536
// check: struct_base.xml
// check: struct_derived.xml
// config: INLINE_INHERITED_MEMB = YES

/** a template */
template<class T>
struct Base
{
  /** a union */
  union
  {
    T a; /**< member a */
  };
};

/** a struct */
struct Derived : public Base<int>
{
  int b; /**< member b */
};
