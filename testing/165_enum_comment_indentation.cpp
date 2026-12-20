// objective: distinguish source indentation from Markdown indentation in C++ enum comments
// check: struct_enum_comment_indent.xml
// config: MULTILINE_CPP_IS_BRIEF = YES

/// Comment indentation regression cases.
struct EnumCommentIndent
{
    /// Values documented using spaces before the comment markers.
    enum class Direction
    {
        /// A single-line brief.
        ///
        /// **Restrictions**: Use @ref Direction::multiline.
        singleLine,

        /// A brief spanning
        /// two lines.
        ///
        /// **Restrictions**: Keep this as formatted prose.
        multiline,

        /// @brief An explicit brief.
        ///
        /// **Restrictions**: Keep this as formatted prose.
        explicitBrief,

        //! A single-line brief using exclamation markers.
        //!
        //! **Restrictions**: Keep this as formatted prose.
        exclamation,

        /// An intentionally indented example.
        ///
        ///     Calculate();
        intentionalCode,

        /// An explicit code block.
        ///
        /// @code{.cpp}
        /// if (enabled)
        ///     Calculate();
        /// @endcode
        explicitCode,

        /// A list after a single-line brief.
        ///
        /// - first item
        /// - second item
        list,

        trailing ///< A trailing description.
    };

    /// Values documented using tabs before the comment markers.
    enum class TabbedDirection
    {
		/// A single-line brief.
		///
		/// **Restrictions**: Keep this as formatted prose.
		singleLine,

		/// An intentionally indented example.
		///
		///     Calculate();
		intentionalCode
    };

    /// A member description.
    ///
    /// **Restrictions**: Keep this as formatted prose.
    void member();
};
