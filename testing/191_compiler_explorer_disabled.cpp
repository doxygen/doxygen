// objective: test that the Compiler Explorer options have no effect when COMPILER_EXPLORER is set to NO (see issue #12540)
// check: indexpage.xml
// check: example_test_8cpp-example.xml
// config: COMPILER_EXPLORER = NO
// config: COMPILER_EXPLORER_PATH = $INPUTDIR

/** \mainpage
 *  \code{.py,ce}
 *  # comment in Python
 *  class Python:
 *    pass
 *  \endcode
 *
 *  \code{.cpp,ce:iframe,ce_client_state:simple_on_ce}
 *  // comment in a code block
 *  int main() {}
 *  \endcode
 *
 *  \include{ce} example_test.cpp
 *
 *  \include{lineno,ce:iframe} example_test.cpp
 *
 *  \snippet{ce} snippet_test.cpp input
 *
 *  \snippet{lineno,ce:iframe} snippet_test.cpp input
 */

/** \brief A Test class. */
class Test
{
  public:
    /** \brief An example member function. */
    void example();
};

/** \example{ce} example_test.cpp
 *  \brief Brief description of the example.
 *
 *  Detailed description of the example.
 */
