// objective: preserve enum documentation across initializers and nested comment constructs
// check: struct_adversarial_enum_comments.xml
// config: MULTILINE_CPP_IS_BRIEF = YES
// config: TAB_SIZE = 4
// config: STRIP_CODE_COMMENTS = NO
// config: ENABLED_SECTIONS = SHOW
// config: ALIASES += "expanded=**Expanded** prose.^^Second line."

constexpr int PickForIndentation(int a,int b) { return a+b; }

/// Adversarial enum documentation.
struct AdversarialEnumComments
{
  /// Values.
  enum class Slash
  {
    expression = (1 << 7), ///< @brief An expression initializer.
        ///<
	///<     Execute();
 ///<         Nested();


    attributed [[maybe_unused]] = PickForIndentation(1, 2), ///< @brief An attributed initializer.
        ///<
	///< **Details**: see @ref AdversarialEnumComments.


    multiline = (1 +
        2), ///< @brief A multiline initializer.
        ///<
	///< <pre>
 ///<   first
///<     second
        ///< </pre>


    lambda = [] { return 1; }(), ///< @brief Literal comment syntax.
        ///<
	///< @code{.cpp}
 ///< /// a documentation comment
///< int x; //!< a trailing comment
        ///< /* a block comment */
	///< @endcode


    conditional = 4, ///< @brief Conditional documentation.
        ///<
	///< @if SHOW
 ///< **Visible** prose.
///< @else
        ///< Hidden text.
	///< @endif


    included = sizeof(int), ///< @brief Expanded and included documentation.
        ///<
	///< @expanded
 ///<
///< @include{doc} enum_comment_body.md


    nested = 16, ///< @brief A nested list.
        ///<
	///< - first
 ///<   - nested
///<     continuation
        ///< - last


    finalValue = 32 ///< @brief A final example.
        ///<
	///< @verbatim
 ///<   first
///<     second
        ///< @endverbatim


  };
  /// Values.
  enum class Exclamation
  {
    expression = (1 << 7), //!< @brief An expression initializer.
        //!<
	//!<     Execute();
 //!<         Nested();


    attributed [[maybe_unused]] = PickForIndentation(1, 2), //!< @brief An attributed initializer.
        //!<
	//!< **Details**: see @ref AdversarialEnumComments.


    multiline = (1 +
        2), //!< @brief A multiline initializer.
        //!<
	//!< <pre>
 //!<   first
//!<     second
        //!< </pre>


    lambda = [] { return 1; }(), //!< @brief Literal comment syntax.
        //!<
	//!< @code{.cpp}
 //!< /// a documentation comment
//!< int x; //!< a trailing comment
        //!< /* a block comment */
	//!< @endcode


    conditional = 4, //!< @brief Conditional documentation.
        //!<
	//!< @if SHOW
 //!< **Visible** prose.
//!< @else
        //!< Hidden text.
	//!< @endif


    included = sizeof(int), //!< @brief Expanded and included documentation.
        //!<
	//!< @expanded
 //!<
//!< @include{doc} enum_comment_body.md


    nested = 16, //!< @brief A nested list.
        //!<
	//!< - first
 //!<   - nested
//!<     continuation
        //!< - last


    finalValue = 32 //!< @brief A final example.
        //!<
	//!< @verbatim
 //!<   first
//!<     second
        //!< @endverbatim


  };
};
