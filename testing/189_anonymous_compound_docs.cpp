// objective: test that the documentation of an anonymous struct or union without a variable name is shown, see issue #12536
// check: struct_s.xml
// check: 189__anonymous__compound__docs_8cpp.xml
// check: namespacens.xml
// config: EXTRACT_STATIC = YES

/** @file */

/** a struct */
struct S
{
  /** @brief leading brief
   *
   *  leading details
   */
  union
  {
    int a; /**< member a */
  };
  union
  {
    int b; /**< member b */
  }; /**< trailing details */

  /// leading brief before a trailing comment
  struct
  {
    int c; /**< member c */
  }; ///< trailing brief

  /** leading details before a trailing comment */
  union
  {
    int h; /**< member h */
  }; /**< more details */

  union
  {
    int d; /**< member d of an undocumented union */
  };

  /** documentation of the type */
  union
  {
    int e; /**< member e */
  } u; /**< documentation of the variable */
};

/** a union at file scope */
static union
{
  int f; /**< member f */
};

/** a namespace */
namespace ns
{
  /** a union at namespace scope */
  static union
  {
    int g; /**< member g */
  };
}
