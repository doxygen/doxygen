// objective: show the reason of the nodiscard attribute in the detailed description
// check: struct_nodiscard_reasons.xml
// check: struct_guard.xml

/// Nodiscard reason parsing.
struct NodiscardReasons
{
  [[nodiscard("Without a comment block.")]]
  int undocumented();

  /// Attribute after the comment block.
  /// @return the result
  [[nodiscard("The result of `undocumented()` *must* be used.")]]
  int after_comment();

  [[nodiscard("Attribute first.")]]
  /// Attribute before the comment block.
  ///
  /// More details.
  int before_comment();

  /// Attribute after a list.
  /// - one
  /// - two
  [[nodiscard("Not part of the list.")]]
  int after_list();

  /// Adjacent string literals.
  [[nodiscard("Use "
              "the \"result\".")]]
  int adjacent();

  /// Combined with deprecated in one attribute list.
  [[nodiscard("Check the result."), deprecated("Use adjacent() instead.")]]
  int one_list();

  /// Combined with another attribute list.
  [[nodiscard("Only shown once.")]] [[maybe_unused]]
  int two_lists();

  /// Attribute after the name.
  int after_name [[nodiscard("After the name.")]] ();

  /// No reason.
  [[nodiscard]]
  int no_reason();

  /// Empty reason.
  [[nodiscard("")]]
  int empty_reason();
};

/// Nodiscard on a type.
struct [[nodiscard("Keep the guard alive.")]] Guard
{
};
