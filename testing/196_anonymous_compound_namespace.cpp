// objective: test that the members of an anonymous union in an undocumented namespace belong to the scope that shows them, see issue #12536
// check: namespacens.xml
// check: namespaceundocumented.xml

/** @file */

/** a namespace */
namespace ns
{
  inline namespace v1
  {
    /** a union in an inline namespace */
    union
    {
      int a; /**< member a */
    };
  }
}

namespace undocumented
{
  /** a union in an undocumented namespace */
  union
  {
    int b; /**< member b */
  };
}
