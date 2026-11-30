// objective: test that in an alias using Y = typename D<T>::X the part ::X after the template arguments is linked to the member of D and not to a member X of the enclosing class (issue #10806)
// check: struct_holder161.xml

/** Dependent type provider */
template<class T> struct Dep161
{
  /** X of Dep161 */
  struct X {};
  /** W of Dep161 */
  struct W {};
};

/** Class with its own X */
template<class T> struct Holder161
{
  /** X of Holder161 */
  struct X {};
  /** alias to the X of Dep161 */
  using Y = typename Dep161<T>::X;
  /** alias with nested template arguments */
  using Z = typename Dep161<Dep161<T>>::W;
  /** alias with a tab between the class and the template arguments */
  using W = typename Dep161<int>	::X;
};
