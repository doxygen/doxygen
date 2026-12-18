// objective: test the \include and \includelineno commands
// check: indexpage.xml
// config: STRIP_CODE_COMMENTS=NO
// config: COMPILER_EXPLORER = YES
// config: COMPILER_EXPLORER_PATH = $INPUTDIR

/** \mainpage
 *  Some text.
 *  \include{compiler_explorer} example_test.cpp
 *  More text.
 *  \include{lineno,compiler_explorer=(link;simple_on_ce)} example_test.cpp
 *  Here is the same example with stripped comments
 *  \include{compiler_explorer=(link;simple_on_ce),lineno,strip} example_test.cpp
 *  End.
 */
