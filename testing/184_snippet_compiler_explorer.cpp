// objective: test the \snippet command
// check: indexpage.xml
// config: COMPILER_EXPLORER = YES
// config: COMPILER_EXPLORER_PATH = $INPUTDIR

/** \mainpage
 *  Test 184: Snippet Compiler Explorer
 *
 *  A bubble sort algorithm on compiler_explorer, default client state, link
 *  \snippet{ce} snippet_compiler_explorer_test.cpp input
 *
 *  A bubble sort algorithm on compiler_explorer, default client state, iframe
 *  \snippet{ce:iframe} snippet_compiler_explorer_test.cpp input
 *
 *  A bubble sort algorithm on compiler_explorer, simple custom client state, link
 *  \snippet{ce:link,ce_client_state:simple_on_ce} snippet_compiler_explorer_test.cpp input
 *
 *  A bubble sort algorithm on compiler_explorer, client state for three compilers parallel, link
 *  \snippet{ce:link,ce_client_state:three_compilers_on_ce} snippet_compiler_explorer_test.cpp input
 */
