// objective: keep the members of anonymous unions in different access sections and files separate
// input: more_200_anonymous_unions.cpp
// check: class_c.xml
// check: 200__anonymous__unions_8cpp.xml
// check: more__200__anonymous__unions_8cpp.xml
// config: EXTRACT_PRIVATE = YES
// config: EXTRACT_STATIC = YES

/** @file */

/** A class with two anonymous unions. */
class C
{
  public:
    union
    {
      int a; /**< Public member. */
    };

  private:
    union
    {
      int b; /**< Private member. */
    };
};

static union
{
  int x; /**< Member in the first file. */
};
