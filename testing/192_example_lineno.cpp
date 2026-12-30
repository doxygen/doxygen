// objective: test that the lineno option of \example is accepted without a warning
// check: example_test_8cpp-example.xml

/** \brief A Test class. */
class Test
{
  public:
    /** \brief An example member function. */
    void example();
};

/** \example{lineno} example_test.cpp
 *  \brief Brief description of the example.
 *
 *  Detailed description of the example.
 */
