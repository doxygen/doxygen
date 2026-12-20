// objective: ignore source indentation while preserving Markdown indentation in enum comments
// check: struct_uneven_enum_comment_indent.xml
// config: MULTILINE_CPP_IS_BRIEF = YES
// config: TAB_SIZE = 4

/// Uneven comment marker alignment.
struct UnevenEnumCommentIndent
{
  /// Values.
  enum class Values
  {
    /// An explicit example.
        ///
        /// @code{.cpp}
        /// if (enabled)
        ///     Execute();
        /// @endcode
    increasedCode,

        //! An explicit example.
    //!
    //! @code{.cpp}
    //! if (enabled)
    //!     Execute();
    //! @endcode
    decreasedCode,

/// A brief.
    //!
        /// **Details**: ordinary prose.
    alternatingProse,

    /// An indented example.
///
        ///     Execute();
	///         Nested();
    markdownCode,

        //! A list.
//!
    //! - first
	//!   - nested
 //!     continuation
            //! - second
    nestedList,

    /// A verbatim example.
///
        /// @verbatim
 ///   a
	///     b
    /// @endverbatim
    verbatim,

//! A fenced example.
    //!
	//! ```cpp
 //! if (enabled)
        //!     Execute();
//! ```
    fencedCode,

        ///
 /// A brief.
///
    /// **Details**: prose after an empty first line.
    blankFirst,

	/// A tab-indented example.
//!
        /// 	Execute();
 //! 		Nested();
    tabIndentedCode,

  };
};
