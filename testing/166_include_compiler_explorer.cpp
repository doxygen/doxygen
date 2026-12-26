// objective: test the \include and \includelineno commands
// check: indexpage.xml
// config: STRIP_CODE_COMMENTS=NO
// config: COMPILER_EXPLORER = YES
// config: COMPILER_EXPLORER_PATH = $INPUTDIR

/** \mainpage
 *  Some text.
 *  \include{ce} example_test.cpp
 *  More text.
 *  \include{lineno,ce:link,ce_client_state:simple_on_ce} example_test.cpp
 *  Here is the same example with stripped comments
 *  \include{ce:link,ce_client_state:simple_on_ce,lineno,strip} example_test.cpp
 *  End.
 */
