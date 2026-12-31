// objective: test that the members of nested anonymous structs and unions without a variable name belong to the enclosing struct, see issue #12536
// check: todo.xml
// check: bug.xml
// check: struct_s.xml
// check: 190__anonymous__compound__nested_8cpp.xml

/** @file */

/** a struct */
struct S
{
  /** outer union */
  union
  {
    int a; /**< member a @todo todo item of a */
    /** inner struct */
    struct
    {
      int b; /**< member b @bug bug item of b */
      /** documentation of the type */
      struct
      {
        int c; /**< member c */
      } s; /**< documentation of the variable */
    };
    /** struct with a tag, but without a variable name */
    struct X
    {
      int x; /**< member x */
    };
    struct XY // has a name that starts with the name of the previous struct
    {
      int y; /**< member y */
    };
  };
};
