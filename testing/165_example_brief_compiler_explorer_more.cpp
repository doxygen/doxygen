// objective: test that the brief description of an \example is not repeated in its detailed description (see issue #10256)
// check: example_test_8cpp-example.xml
// config: COMPILER_EXPLORER = YES
// config: COMPILER_EXPLORER_PATH = $INPUTDIR

/** \brief A Test class. */
class Test
{
  public:
    /** \brief An example member function. */
    void example();
};

/** \example{compiler_explorer=(iframe;simple_on_ce)} example_test.cpp
 *  \brief Brief description of the example.
 *
 *  Detailed description of the example.
 */
