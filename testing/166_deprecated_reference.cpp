// objective: keep references separate from deprecation notices generated from attributes
// check: struct_bar_class.xml
// check: struct_macro_reference.xml
// check: deprecated.xml
// config: MULTILINE_CPP_IS_BRIEF = YES
// config: MACRO_EXPANSION = YES
// config: PREDEFINED = "MW_DEPRECATED(message)=[[deprecated(message)]]"

/// The replacement type.
struct FooClass {};

/// A deprecated type.
/// @note Use a standard
/// @ref FooClass.
struct [[deprecated("Use FooClass instead.")]] BarClass
{
  /// A deprecated member with a message.
  /// @note Use @ref FooClass.
  [[deprecated("Use FooClass instead.")]] void withMessage();

  /// A deprecated member without a message.
  /// @note Use @ref FooClass.
  [[deprecated]] void withoutMessage();

  /// A reference without trailing punctuation.
  /// @note Use @ref FooClass
  [[deprecated("Use FooClass instead.")]] void withoutPunctuation();
};

/// A macro-deprecated type.
/// @note Use a standard
/// @ref FooClass.
struct MW_DEPRECATED("Use FooClass instead.") MacroReference {};
