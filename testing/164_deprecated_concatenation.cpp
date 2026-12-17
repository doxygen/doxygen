// objective: concatenate adjacent string literals in deprecated attribute messages
// check: struct_deprecated_messages.xml
// check: deprecated.xml

/// Deprecation message parsing.
struct DeprecatedMessages
{
  [[deprecated("Use replacement() instead.")]]
  void single();

  [[deprecated("Use " "replacement() instead.")]]
  void adjacent();

  [[deprecated(
      "Use "
      "replacement()"
      " instead.")]]
  void multiline();

  [[deprecated("Use " /* between literals */ "replacement() instead.")]]
  void with_comment();

  [[deprecated("Use " "" "replacement() instead.")]]
  void empty_fragment();

  [[deprecated("Use \"replacement()\" " "instead.")]]
  void escaped_quotes();

  [[deprecated("Use " "replacement() instead."), nodiscard("Other message")]]
  int following_attribute();

  [[deprecated("er\"r")]]
  void single_escaped_quote();

  /// Replacement operation.
  void replacement();
};
