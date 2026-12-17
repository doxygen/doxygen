// objective: normalize trailing enum comment layout independently of declaration width
// check: struct_trailing_enum_comment_layout.xml
// config: MULTILINE_CPP_IS_BRIEF = YES
// config: TAB_SIZE = 4

/// Trailing comment layout.
struct TrailingEnumCommentLayout
{
  /// Values.
  enum class Slash
  {
    longEnumeratorName, ///< A brief.
                        ///<
                        ///< **Details**: formatted prose.


    unevenMarkers, ///< A brief.
	///<
        ///< **Details**: prose with uneven markers.


    indentedExample, ///< An indented example.
	///<
        ///<     Execute();
 ///<         Nested();


    tabExample, ///< A tab-indented example.
                ///<
                ///< 	Execute();
                ///< 		Nested();


    explicitExample, ///< An explicit example.
	///<
        ///< @code{.cpp}
 ///< if (enabled)
	///<     Execute();
        ///< @endcode


    finalEnumeratorName ///< A final brief.
                        ///<
                        ///< **Details**: prose without a comma.


  };
  /// Values.
  enum class Exclamation
  {
    longEnumeratorName, //!< A brief.
                        //!<
                        //!< **Details**: formatted prose.


    unevenMarkers, //!< A brief.
	//!<
        //!< **Details**: prose with uneven markers.


    indentedExample, //!< An indented example.
	//!<
        //!<     Execute();
 //!<         Nested();


    tabExample, //!< A tab-indented example.
                //!<
                //!< 	Execute();
                //!< 		Nested();


    explicitExample, //!< An explicit example.
	//!<
        //!< @code{.cpp}
 //!< if (enabled)
	//!<     Execute();
        //!< @endcode


    finalEnumeratorName //!< A final brief.
                        //!<
                        //!< **Details**: prose without a comma.


  };
};
