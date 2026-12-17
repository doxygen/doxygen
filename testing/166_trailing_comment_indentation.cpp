// objective: preserve Markdown in aligned multiline trailing enum comments
// check: struct_trailing_comment_indent.xml
// config: MULTILINE_CPP_IS_BRIEF = YES

/// Trailing comment indentation.
struct TrailingCommentIndent
{
  /// Values with slash markers.
  enum class Slash
  {
    a, ///< A brief.
       ///<
       ///< **Details**: prose after a comma.
    b ///< A final brief.
      ///<
      ///< **Details**: prose without a comma.
  };

  /// Values with exclamation markers.
  enum class Exclamation
  {
    a, //!< A brief.
       //!<
       //!< **Details**: prose after a comma.
    b //!< A final brief.
      //!<
      //!< **Details**: prose without a comma.
  };
};
