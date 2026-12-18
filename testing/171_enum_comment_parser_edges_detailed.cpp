// objective: preserve complex enum comments in detailed mode
// check: struct_adversarial_enum_comments.xml
// input: 170_enum_comment_parser_edges.cpp
// config: MULTILINE_CPP_IS_BRIEF = NO
// config: TAB_SIZE = 4
// config: STRIP_CODE_COMMENTS = NO
// config: ENABLED_SECTIONS = SHOW
// config: ALIASES += "expanded=**Expanded** prose.^^Second line."
// Detailed-mode verbatim retains raw comment markers, as required by test 112.
