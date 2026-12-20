// objective: preserve comments on the first line of nested enum bodies
// check: struct_inline_enum_columns.xml
// check: struct_derived_enum_columns.xml
// config: MULTILINE_CPP_IS_BRIEF = YES
// config: TAB_SIZE = 4

/// A base class.
struct EnumColumnBase {};

/// Inline enum column coverage.
struct InlineEnumColumns { /** Values. */ enum class Values { value = (1 << 2), ///< @brief A brief.
                                                                                ///<
                                                                                ///< **Details**: formatted prose.

}; };

/// Inline enum column coverage.
	struct DerivedEnumColumns : EnumColumnBase { /** Values. */ enum class Values { value = (1 << 2), //!< @brief A brief.
                                                                                                      //!<
                                                                                                      //!< **Details**: formatted prose.

}; };
